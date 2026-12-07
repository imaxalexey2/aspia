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

#include "base/legacy/legacy_cipher.h"

#include <openssl/evp.h>

#include "base/logging.h"
#include "base/crypto/secure_byte_array.h"

namespace {

//--------------------------------------------------------------------------------------------------
const EVP_CIPHER* cipherType(LegacyCipher type)
{
    switch (type)
    {
        case LegacyCipher::AES256_GCM:
            return EVP_aes_256_gcm();

        case LegacyCipher::CHACHA20_POLY1305:
            return EVP_chacha20_poly1305();

        default:
            NOTREACHED();
            return nullptr;
    }
}

//--------------------------------------------------------------------------------------------------
int cipherMode(CipherMode mode)
{
    return mode == CipherMode::ENCRYPT ? 1 : 0;
}

} // namespace

//--------------------------------------------------------------------------------------------------
EVP_CIPHER_CTX_ptr createLegacyCipher(
    LegacyCipher type, CipherMode mode, const SecureByteArray& key, int iv_size)
{
    EVP_CIPHER_CTX_ptr ctx(EVP_CIPHER_CTX_new());
    if (!ctx)
    {
        LOG(ERROR) << "EVP_CIPHER_CTX_new failed";
        return nullptr;
    }

    if (EVP_CipherInit_ex(ctx.get(), cipherType(type), nullptr, nullptr, nullptr,
                          cipherMode(mode)) != 1)
    {
        LOG(ERROR) << "EVP_CipherInit_ex failed";
        return nullptr;
    }

    if (EVP_CIPHER_CTX_set_key_length(ctx.get(), static_cast<int>(key.size())) != 1)
    {
        LOG(ERROR) << "EVP_CIPHER_CTX_set_key_length failed";
        return nullptr;
    }

    if (EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_AEAD_SET_IVLEN, iv_size, nullptr) != 1)
    {
        LOG(ERROR) << "EVP_CIPHER_CTX_ctrl failed";
        return nullptr;
    }

    if (EVP_CipherInit_ex(ctx.get(), nullptr, nullptr,
                          reinterpret_cast<const quint8*>(key.constData()), nullptr,
                          cipherMode(mode)) != 1)
    {
        LOG(ERROR) << "EVP_CipherInit_ex (key) failed";
        return nullptr;
    }

    return ctx;
}
