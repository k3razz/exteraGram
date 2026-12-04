#include "WindowsSecretStore.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <utility>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dpapi.h>
#endif

namespace {
void setError(QString *target, const QString &message) {
    if (target) *target = message;
}
}

WindowsSecretStore::WindowsSecretStore(QString directoryPath)
    : directoryPath_(std::move(directoryPath)) {
}

bool WindowsSecretStore::storeSecret(const QString &accountId, const QByteArray &secret,
                                      QString *error) const {
    if (!validateAccountId(accountId, error)) return false;
    if (secret.isEmpty() || secret.size() > 4096) {
        setError(error, QStringLiteral("Secret size must be between 1 byte and 4096 bytes"));
        return false;
    }
#ifdef Q_OS_WIN
    DATA_BLOB input{};
    input.cbData = static_cast<DWORD>(secret.size());
    input.pbData = reinterpret_cast<BYTE *>(const_cast<char *>(secret.constData()));
    DATA_BLOB encrypted{};
    if (!CryptProtectData(&input, L"exteraGram account secret", nullptr, nullptr, nullptr,
                          CRYPTPROTECT_UI_FORBIDDEN, &encrypted)) {
        setError(error, QStringLiteral("DPAPI protect failed (Windows error %1)").arg(GetLastError()));
        return false;
    }
    const QByteArray bytes(reinterpret_cast<const char *>(encrypted.pbData),
                           static_cast<qsizetype>(encrypted.cbData));
    LocalFree(encrypted.pbData);
    if (!QDir().mkpath(directoryPath_)) {
        setError(error, QStringLiteral("Cannot create secret storage directory"));
        return false;
    }
    QSaveFile file(secretPath(accountId));
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        file.cancelWriting();
        setError(error, QStringLiteral("Cannot save protected account secret"));
        return false;
    }
    return true;
#else
    Q_UNUSED(secret);
    setError(error, QStringLiteral("Windows DPAPI is only available on Windows"));
    return false;
#endif
}

bool WindowsSecretStore::loadSecret(const QString &accountId, QByteArray *secret,
                                    QString *error) const {
    if (!validateAccountId(accountId, error)) return false;
    if (!secret) {
        setError(error, QStringLiteral("Secret output pointer is required"));
        return false;
    }
#ifdef Q_OS_WIN
    QFile file(secretPath(accountId));
    if (!file.open(QIODevice::ReadOnly)) {
        setError(error, QStringLiteral("Cannot read protected secret: %1").arg(file.errorString()));
        return false;
    }
    if (file.size() <= 0 || file.size() > 1024 * 1024) {
        setError(error, QStringLiteral("Protected secret file has an invalid size"));
        return false;
    }
    const QByteArray encryptedBytes = file.readAll();
    if (encryptedBytes.isEmpty()) {
        setError(error, QStringLiteral("Protected secret is empty"));
        return false;
    }
    DATA_BLOB input{};
    input.cbData = static_cast<DWORD>(encryptedBytes.size());
    input.pbData = reinterpret_cast<BYTE *>(const_cast<char *>(encryptedBytes.constData()));
    DATA_BLOB decrypted{};
    if (!CryptUnprotectData(&input, nullptr, nullptr, nullptr, nullptr,
                            CRYPTPROTECT_UI_FORBIDDEN, &decrypted)) {
        setError(error, QStringLiteral("DPAPI unprotect failed (Windows error %1)").arg(GetLastError()));
        return false;
    }
    *secret = QByteArray(reinterpret_cast<const char *>(decrypted.pbData),
                         static_cast<qsizetype>(decrypted.cbData));
    SecureZeroMemory(decrypted.pbData, decrypted.cbData);
    LocalFree(decrypted.pbData);
    return true;
#else
    setError(error, QStringLiteral("Windows DPAPI is only available on Windows"));
    return false;
#endif
}

bool WindowsSecretStore::deleteSecret(const QString &accountId, QString *error) const {
    if (!validateAccountId(accountId, error)) return false;
    const QString path = secretPath(accountId);
    if (!QFile::exists(path)) return true;
    if (!QFile::remove(path)) {
        setError(error, QStringLiteral("Cannot delete protected account secret"));
        return false;
    }
    return true;
}

QString WindowsSecretStore::secretPath(const QString &accountId) const {
    const auto digest = QCryptographicHash::hash(accountId.toUtf8(), QCryptographicHash::Sha256);
    return QDir(directoryPath_).filePath(QString::fromLatin1(digest.toHex()) + QStringLiteral(".dpapi"));
}

bool WindowsSecretStore::validateAccountId(const QString &accountId, QString *error) {
    if (accountId.trimmed().isEmpty() || accountId.size() > 128) {
        setError(error, QStringLiteral("Invalid account ID"));
        return false;
    }
    return true;
}
