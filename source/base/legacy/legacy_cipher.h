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

#ifndef BASE_LEGACY_CIPHER_H
#define BASE_LEGACY_CIPHER_H

#include <openssl/evp.h>

#include "base/crypto/openssl_util.h"

class SecureByteArray;

// Cipher choice of the Aspia 2.x protocol. The 3.x crypto helpers kept only AES-256-GCM, so the
// legacy layer carries its own factory for both algorithms.
enum class LegacyCipher
{
    AES256_GCM,
    CHACHA20_POLY1305
};

EVP_CIPHER_CTX_ptr createLegacyCipher(
    LegacyCipher type, CipherMode mode, const SecureByteArray& key, int iv_size);

#endif // BASE_LEGACY_CIPHER_H
