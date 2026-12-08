#
# Aspia Project
# Copyright (C) 2016-2026 Dmitry Chapyshev <dmitry@aspia.ru>
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program. If not, see <https://www.gnu.org/licenses/>.
#

list(APPEND SOURCE_BASE_LEGACY
    legacy/legacy_authenticator.cc
    legacy/legacy_authenticator.h
    legacy/legacy_channel.cc
    legacy/legacy_channel.h
    legacy/legacy_cipher.cc
    legacy/legacy_cipher.h
    legacy/legacy_server.cc
    legacy/legacy_server.h
    legacy/legacy_server_authenticator.cc
    legacy/legacy_server_authenticator.h
    legacy/legacy_stream_cryptor.cc
    legacy/legacy_stream_cryptor.h
    legacy/legacy_stream_cryptor_decryptor.cc
    legacy/legacy_tcp_channel.cc
    legacy/legacy_tcp_channel.h)
