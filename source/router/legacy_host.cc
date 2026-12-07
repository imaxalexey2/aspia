//
// Aspia Project
// Copyright (C) 2016-2026 Dmitry Chapyshev <dmitry@aspia.ru>
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.
//

#include "router/legacy_host.h"

#include <algorithm>

#include "base/location.h"
#include "base/logging.h"
#include "base/serialization.h"
#include "base/crypto/generic_hash.h"
#include "base/threading/worker.h"
#include "proto/router_constants.h"
#include "proto/router_legacy_host.h"
#include "router/storage/database.h"
#include "router/storage/host_store.h"
#include "router/workers/client_worker.h"

namespace {

constexpr size_t kMaxHostIdsPerSession = 32;
constexpr int kMaxIdRequests = static_cast<int>(kMaxHostIdsPerSession) + 8;

//--------------------------------------------------------------------------------------------------
qint64 createHostSessionId()
{
    static qint64 last_session_id = 0;
    ++last_session_id;
    return last_session_id;
}

} // namespace

//--------------------------------------------------------------------------------------------------
LegacyHost::LegacyHost(Database& database, LegacyChannel* channel, QObject* parent)
    : QObject(parent),
      database_(database),
      session_id_(createHostSessionId()),
      channel_(channel)
{
    CHECK(channel_);
    channel_->setParent(this);

    connect(channel_, &LegacyTcpChannel::sig_errorOccurred, this, &LegacyHost::onChannelErrorOccurred);
    connect(channel_, &LegacyTcpChannel::sig_messageReceived, this,
            &LegacyHost::onChannelMessageReceived);
    connect(Worker::current(), &Worker::sig_tick, channel_, &LegacyChannel::tick);

    LOG(INFO) << "Ctor";
}

//--------------------------------------------------------------------------------------------------
LegacyHost::~LegacyHost()
{
    finalizePendingRemovals();
    LOG(INFO) << "Dtor";
}

//--------------------------------------------------------------------------------------------------
void LegacyHost::start()
{
    start_time_ = Clock::now();
    channel_->setPaused(false);
    emit sig_started(session_id_);
    emit sig_notifyChanged(ClientWorker::NOTIFY_HOSTS);
}

//--------------------------------------------------------------------------------------------------
void LegacyHost::stop()
{
    channel_->setPaused(true);
    disconnect();
}

//--------------------------------------------------------------------------------------------------
QVersionNumber LegacyHost::version() const
{
    return channel_->peerVersion();
}

//--------------------------------------------------------------------------------------------------
const std::string& LegacyHost::osName() const
{
    return channel_->peerOsName();
}

//--------------------------------------------------------------------------------------------------
const std::string& LegacyHost::computerName() const
{
    return channel_->peerComputerName();
}

//--------------------------------------------------------------------------------------------------
const std::string& LegacyHost::architecture() const
{
    return channel_->peerArchitecture();
}

//--------------------------------------------------------------------------------------------------
const std::string& LegacyHost::address() const
{
    return channel_->peerAddress();
}

//--------------------------------------------------------------------------------------------------
bool LegacyHost::holdsHostId(HostId host_id) const
{
    return std::ranges::find(host_id_list_, host_id) != host_id_list_.end();
}

//--------------------------------------------------------------------------------------------------
HostId LegacyHost::primaryHostId() const
{
    return host_id_list_.empty() ? kInvalidHostId : host_id_list_.front();
}

//--------------------------------------------------------------------------------------------------
bool LegacyHost::hasPendingRemoval()
{
    if (!database_.isValid())
        return false;

    HostStore store(database_);
    for (HostId host_id : host_id_list_)
    {
        if (store.hasPendingRemoval(host_id))
            return true;
    }

    return false;
}

//--------------------------------------------------------------------------------------------------
void LegacyHost::sendConnectionOffer(const proto::router::legacy::ConnectionOffer& offer)
{
    proto::router::legacy::RouterToPeer message;
    message.mutable_connection_offer()->CopyFrom(offer);
    sendMessage(0, serialize(message));
}

//--------------------------------------------------------------------------------------------------
void LegacyHost::onChannelErrorOccurred(LegacyTcpChannel::ErrorCode error_code)
{
    LOG(INFO) << "Network error:" << error_code;
    emit sig_finished(session_id_);
}

//--------------------------------------------------------------------------------------------------
void LegacyHost::onChannelMessageReceived(quint8 channel_id, const QByteArray& buffer)
{
    onSessionMessage(channel_id, buffer);
}

//--------------------------------------------------------------------------------------------------
void LegacyHost::onSessionMessage(quint8 /* channel_id */, const QByteArray& buffer)
{
    proto::router::legacy::PeerToRouter message;
    if (!parse(buffer, &message))
    {
        LOG(ERROR) << "Could not read message from host";
        return;
    }

    if (message.has_host_id_request())
        readHostIdRequest(message.host_id_request());
    else if (message.has_reset_host_id())
        readResetHostId(message.reset_host_id());
    else
        LOG(ERROR) << "Unhandled message from host";
}

//--------------------------------------------------------------------------------------------------
void LegacyHost::readHostIdRequest(const proto::router::legacy::HostIdRequest& host_id_request)
{
    if (++id_request_count_ > kMaxIdRequests)
    {
        LOG(ERROR) << "Too many host id requests in one connection (" << id_request_count_
                   << "); disconnecting";
        emit sig_finished(session_id_);
        return;
    }

    if (host_id_list_.size() >= kMaxHostIdsPerSession)
    {
        LOG(ERROR) << "Rejecting host id request: per-session limit of" << kMaxHostIdsPerSession
                   << "reached";
        return;
    }

    if (!database_.isValid())
    {
        LOG(ERROR) << "Failed to connect to database; disconnecting the host";
        emit sig_finished(session_id_);
        return;
    }

    proto::router::legacy::RouterToPeer message;
    proto::router::legacy::HostIdResponse* host_id_response = message.mutable_host_id_response();

    // Legacy hosts are no longer issued new ids; they may only present an existing one.
    if (host_id_request.type() != proto::router::legacy::HostIdRequest::EXISTING_ID)
    {
        LOG(ERROR) << "Rejecting host id request from legacy host (type:"
                   << host_id_request.type() << "); only existing ids are allowed";
        host_id_response->set_error_code(proto::router::legacy::HostIdResponse::UNKNOWN);
        sendMessage(0, serialize(message));
        return;
    }

    GenericHash hash(GenericHash::BLAKE2b512);
    hash.addData(host_id_request.key());
    const QByteArray key_hash = hash.result();

    HostId host_id = kInvalidHostId;
    HostStore store(database_);
    const std::string_view error_code =
        store.findByKey(std::string_view(key_hash.constData(), key_hash.size()), &host_id);

    if (error_code == proto::router::kErrorOk)
    {
        // The legacy protocol has no router->host remove command. A reconnecting host with a
        // pending removal must not become online again; consume the pending row and tell the
        // legacy peer that the old id is gone.
        if (store.hasPendingRemoval(host_id))
        {
            LOG(INFO) << "Legacy host" << host_id << "has pending removal";
            if (store.finalizeRemoval(host_id))
            {
                host_id_response->set_error_code(proto::router::legacy::HostIdResponse::NO_HOST_FOUND);
                emit sig_notifyChanged(ClientWorker::NOTIFY_HOSTS);
            }
            else
            {
                LOG(ERROR) << "Failed to finalize pending removal for legacy host" << host_id;
                host_id_response->set_error_code(proto::router::legacy::HostIdResponse::UNKNOWN);
            }

            sendMessage(0, serialize(message));
            return;
        }

        host_id_response->set_error_code(proto::router::legacy::HostIdResponse::SUCCESS);
        host_id_response->set_host_id(host_id);

        if (!store.updateInfo(host_id, std::string_view(), computerName(), architecture(),
                              version().toString().toStdString(), osName(), address()))
        {
            LOG(WARNING) << "Failed to update host info for host_id:" << host_id;
        }

        if (!holdsHostId(host_id))
        {
            host_id_list_.emplace_back(host_id);
            emit sig_hostIdAssigned(host_id);
            emit sig_notifyChanged(ClientWorker::NOTIFY_HOSTS);
        }
    }
    else if (error_code == proto::router::kErrorNotFound)
    {
        host_id_response->set_error_code(proto::router::legacy::HostIdResponse::NO_HOST_FOUND);
    }
    else
    {
        host_id_response->set_error_code(proto::router::legacy::HostIdResponse::UNKNOWN);
    }

    sendMessage(0, serialize(message));
}

//--------------------------------------------------------------------------------------------------
void LegacyHost::readResetHostId(const proto::router::legacy::ResetHostId& reset_host_id)
{
    HostId host_id = reset_host_id.host_id();
    if (host_id == kInvalidHostId)
    {
        LOG(ERROR) << "Invalid host ID";
        return;
    }

    if (host_id_list_.empty())
    {
        LOG(ERROR) << "Empty host ID list";
        return;
    }

    if (!removeHostId(host_id))
        LOG(ERROR) << "Host ID" << host_id << "is NOT found in list";
}

//--------------------------------------------------------------------------------------------------
bool LegacyHost::removeHostId(HostId host_id)
{
    for (auto it = host_id_list_.begin(), it_end = host_id_list_.end(); it != it_end; ++it)
    {
        if (*it == host_id)
        {
            host_id_list_.erase(it);
            emit sig_hostIdRemoved(host_id);
            emit sig_notifyChanged(ClientWorker::NOTIFY_HOSTS);
            return true;
        }
    }

    return false;
}

//--------------------------------------------------------------------------------------------------
void LegacyHost::finalizePendingRemovals()
{
    if (!database_.isValid())
        return;

    HostStore store(database_);
    bool changed = false;
    for (HostId host_id : host_id_list_)
    {
        if (store.hasPendingRemoval(host_id) && store.finalizeRemoval(host_id))
            changed = true;
    }

    host_id_list_.clear();

    if (changed)
        emit sig_notifyChanged(ClientWorker::NOTIFY_HOSTS);
}

//--------------------------------------------------------------------------------------------------
void LegacyHost::sendMessage(quint8 channel_id, const QByteArray& message)
{
    if (channel_)
        channel_->send(channel_id, message);
}
