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

#ifndef ROUTER_LEGACY_HOST_H
#define ROUTER_LEGACY_HOST_H

#include <QObject>
#include <QVersionNumber>

#include <vector>

#include "base/logging.h"
#include "base/legacy/legacy_channel.h"
#include "base/peer/host_id.h"
#include "base/time_types.h"

class Database;

namespace proto::router::legacy {
class ConnectionOffer;
class HostIdRequest;
class ResetHostId;
} // namespace proto::router::legacy

// A host connection of the Aspia 2.x protocol. The 3.7 router keeps only the modern host type, so
// the legacy one is a separate class: it speaks the old host protocol (HostIdRequest and the
// connection offer) over a LegacyChannel and registers the host in the same database and shared
// registry the modern host uses.
class LegacyHost final : public QObject
{
    Q_OBJECT

public:
    LegacyHost(Database& database, LegacyChannel* channel, QObject* parent);
    ~LegacyHost() override;

    void start();
    void stop();

    QVersionNumber version() const;
    const std::string& osName() const;
    const std::string& computerName() const;
    const std::string& architecture() const;
    const std::string& address() const;

    qint64 sessionId() const { return session_id_; }
    TimePoint startTime() const { return start_time_; }

    bool holdsHostId(HostId host_id) const;
    const std::vector<HostId>& hostIds() const { return host_id_list_; }
    HostId primaryHostId() const;
    bool hasPendingRemoval();

    void sendConnectionOffer(const proto::router::legacy::ConnectionOffer& offer);

signals:
    void sig_started(qint64 session_id);
    void sig_finished(qint64 session_id);
    void sig_notifyChanged(quint32 flags);
    void sig_hostIdAssigned(HostId host_id);
    void sig_hostIdRemoved(HostId host_id);

private slots:
    void onChannelErrorOccurred(LegacyTcpChannel::ErrorCode error_code);
    void onChannelMessageReceived(quint8 channel_id, const QByteArray& buffer);

private:
    void onSessionMessage(quint8 channel_id, const QByteArray& buffer);
    void readHostIdRequest(const proto::router::legacy::HostIdRequest& request);
    void readResetHostId(const proto::router::legacy::ResetHostId& request);
    void sendMessage(quint8 channel_id, const QByteArray& message);
    bool removeHostId(HostId host_id);
    void finalizePendingRemovals();

    Database& database_;
    const qint64 session_id_;
    TimePoint start_time_;
    LegacyChannel* channel_ = nullptr;
    std::vector<HostId> host_id_list_;
    int id_request_count_ = 0;

    LOG_DECLARE_CONTEXT(LegacyHost);
    Q_DISABLE_COPY_MOVE(LegacyHost)
};

#endif // ROUTER_LEGACY_HOST_H
