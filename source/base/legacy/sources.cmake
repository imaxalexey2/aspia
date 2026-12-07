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
    legacy_authenticator.cc
    legacy_authenticator.h
    legacy_channel.cc
    legacy_channel.h
    legacy_cipher.cc
    legacy_cipher.h
    legacy_server.cc
    legacy_server.h
    legacy_server_authenticator.cc
    legacy_server_authenticator.h
    legacy_stream_cryptor.cc
    legacy_stream_cryptor.h
    legacy_stream_cryptor_decryptor.cc
    legacy_tcp_channel.cc
    legacy_tcp_channel.h)
