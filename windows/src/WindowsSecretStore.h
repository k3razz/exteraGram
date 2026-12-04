#pragma once
#include <QByteArray>
#include <QString>

class WindowsSecretStore final {
public:
    explicit WindowsSecretStore(QString directoryPath);
    bool storeSecret(const QString &accountId, const QByteArray &secret, QString *error = nullptr) const;
    bool loadSecret(const QString &accountId, QByteArray *secret, QString *error = nullptr) const;
    bool deleteSecret(const QString &accountId, QString *error = nullptr) const;
private:
    QString secretPath(const QString &accountId) const;
    static bool validateAccountId(const QString &accountId, QString *error);
    QString directoryPath_;
};
