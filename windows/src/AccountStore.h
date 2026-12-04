#pragma once

#include <QString>
#include <QVector>

struct AccountInfo {
    QString id;
    QString displayName;
    QString phoneNumber;
    QString telegramUserId;
};

class AccountStore final {
public:
    explicit AccountStore(QString filePath);

    bool load(QString *error = nullptr);
    bool addAccount(const AccountInfo &account, QString *error = nullptr);
    bool removeAccount(const QString &accountId, QString *error = nullptr);
    bool setActiveAccount(const QString &accountId, QString *error = nullptr);

    QVector<AccountInfo> accounts() const;
    QString activeAccountId() const;
    bool contains(const QString &accountId) const;

private:
    bool save(QString *error = nullptr) const;
    static bool validate(const AccountInfo &account, QString *error);

    QString filePath_;
    QVector<AccountInfo> accounts_;
    QString activeAccountId_;
};
