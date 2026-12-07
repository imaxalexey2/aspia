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

#ifndef BASE_LEGACY_STREAM_CRYPTOR_H
#define BASE_LEGACY_STREAM_CRYPTOR_H

#include <QByteArray>
#include <QObject>

#include "base/crypto/openssl_util.h"
#include "base/crypto/secure_byte_array.h"
#include "base/legacy/legacy_cipher.h"

// AES-256-GCM / ChaCha20-Poly1305 stream ciphers of the Aspia 2.x wire format: the tag is placed
// in front of the ciphertext, there is no AAD and no periodic key ratchet. Copied from 3.0.37.

class LegacyStreamEncryptor
{
    Q_GADGET

public:
    ~LegacyStreamEncryptor() = default;

    static std::unique_ptr<LegacyStreamEncryptor> createForAes256Gcm(
        const SecureByteArray& key, const QByteArray& iv, bool ratchet = false);

    static std::unique_ptr<LegacyStreamEncryptor> createForChaCha20Poly1305(
        const SecureByteArray& key, const QByteArray& iv, bool ratchet = false);

    qint64 encryptedDataSize(qint64 in_size);
    bool encrypt(const void* in, qint64 in_size, void* out);
    bool encrypt(const void* in, qint64 in_size, const void* aad, qint64 aad_size, void* out);

private:
    LegacyStreamEncryptor(LegacyCipher type, EVP_CIPHER_CTX_ptr ctx,
                          const SecureByteArray& key, const QByteArray& iv, bool ratchet);

    const LegacyCipher type_;
    const bool ratchet_;
    EVP_CIPHER_CTX_ptr ctx_;
    SecureByteArray key_;
    QByteArray iv_;
    quint64 msg_count_ = 0;

    Q_DISABLE_COPY_MOVE(LegacyStreamEncryptor)
};

class LegacyStreamDecryptor
{
    Q_GADGET

public:
    ~LegacyStreamDecryptor() = default;

    static std::unique_ptr<LegacyStreamDecryptor> createForAes256Gcm(
        const SecureByteArray& key, const QByteArray& iv, bool ratchet = false);

    static std::unique_ptr<LegacyStreamDecryptor> createForChaCha20Poly1305(
        const SecureByteArray& key, const QByteArray& iv, bool ratchet = false);

    qint64 decryptedDataSize(qint64 in_size);
    bool decrypt(const void* in, qint64 in_size, void* out);
    bool decrypt(const void* in, qint64 in_size, const void* aad, qint64 aad_size, void* out);

private:
    LegacyStreamDecryptor(LegacyCipher type, EVP_CIPHER_CTX_ptr ctx,
                          const SecureByteArray& key, const QByteArray& iv, bool ratchet);

    const LegacyCipher type_;
    const bool ratchet_;
    EVP_CIPHER_CTX_ptr ctx_;
    SecureByteArray key_;
    QByteArray iv_;
    quint64 msg_count_ = 0;

    Q_DISABLE_COPY_MOVE(LegacyStreamDecryptor)
};

#endif // BASE_LEGACY_STREAM_CRYPTOR_H
