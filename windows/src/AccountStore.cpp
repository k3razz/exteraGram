#include "AccountStore.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

#include <algorithm>
#include <utility>

namespace {
constexpr int kStorageVersion = 1;

void setError(QString *target, const QString &message) {
    if (target) {
        *target = message;
    }
}
}

AccountStore::AccountStore(QString filePath) : filePath_(std::move(filePath)) {
}

bool AccountStore::load(QString *error) {
    accounts_.clear();
    activeAccountId_.clear();

    QFile file(filePath_);
    if (!file.exists()) {
        return true;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        setError(error, QStringLiteral("Cannot open account store: %1").arg(file.errorString()));
        return false;
    }

    QJsonParseError parseError{};
    const auto document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        setError(error, QStringLiteral("Invalid account store JSON"));
        return false;
    }

    const auto root = document.object();
    if (root.value(QStringLiteral("version")).toInt(-1) != kStorageVersion
        || !root.value(QStringLiteral("accounts")).isArray()
        || !root.value(QStringLiteral("activeAccountId")).isString()) {
        setError(error, QStringLiteral("Unsupported or malformed account store"));
        return false;
    }

    QVector<AccountInfo> loaded;
    for (const auto value : root.value(QStringLiteral("accounts")).toArray()) {
        if (!value.isObject()) {
            setError(error, QStringLiteral("Account entry must be an object"));
            return false;
        }
        const auto object = value.toObject();
        AccountInfo account{
            object.value(QStringLiteral("id")).toString(),
            object.value(QStringLiteral("displayName")).toString(),
            object.value(QStringLiteral("phoneNumber")).toString(),
            object.value(QStringLiteral("telegramUserId")).toString()
        };
        if (!validate(account, error)) {
            return false;
        }
        if (std::any_of(loaded.cbegin(), loaded.cend(), [&account](const AccountInfo &item) {
                return item.id == account.id;
            })) {
            setError(error, QStringLiteral("Duplicate account id in store"));
            return false;
        }
        loaded.push_back(std::move(account));
    }

    const QString active = root.value(QStringLiteral("activeAccountId")).toString();
    if (!active.isEmpty() && std::none_of(loaded.cbegin(), loaded.cend(),
            [&active](const AccountInfo &item) { return item.id == active; })) {
        setError(error, QStringLiteral("Active account does not exist"));
        return false;
    }

    accounts_ = std::move(loaded);
    activeAccountId_ = active;
    return true;
}

bool AccountStore::addAccount(const AccountInfo &account, QString *error) {
    if (!validate(account, error)) {
        return false;
    }
    if (contains(account.id)) {
        setError(error, QStringLiteral("Account already exists"));
        return false;
    }

    const QString previousActiveAccountId = activeAccountId_;
    accounts_.push_back(account);
    if (activeAccountId_.isEmpty()) {
        activeAccountId_ = account.id;
    }
    if (!save(error)) {
        accounts_.removeLast();
        activeAccountId_ = previousActiveAccountId;
        return false;
    }
    return true;
}

bool AccountStore::removeAccount(const QString &accountId, QString *error) {
    const auto it = std::find_if(accounts_.begin(), accounts_.end(),
        [&accountId](const AccountInfo &item) { return item.id == accountId; });
    if (it == accounts_.end()) {
        setError(error, QStringLiteral("Account not found"));
        return false;
    }

    const bool wasActive = activeAccountId_ == accountId;
    const int index = static_cast<int>(std::distance(accounts_.begin(), it));
    const AccountInfo removed = *it;
    accounts_.removeAt(index);
    if (wasActive) {
        activeAccountId_ = accounts_.isEmpty() ? QString() : accounts_.first().id;
    }
    if (!save(error)) {
        accounts_.insert(index, removed);
        if (wasActive) {
            activeAccountId_ = accountId;
        }
        return false;
    }
    return true;
}

bool AccountStore::setActiveAccount(const QString &accountId, QString *error) {
    if (!contains(accountId)) {
        setError(error, QStringLiteral("Account not found"));
        return false;
    }
    const QString previous = activeAccountId_;
    activeAccountId_ = accountId;
    if (!save(error)) {
        activeAccountId_ = previous;
        return false;
    }
    return true;
}

QVector<AccountInfo> AccountStore::accounts() const {
    return accounts_;
}

QString AccountStore::activeAccountId() const {
    return activeAccountId_;
}

bool AccountStore::contains(const QString &accountId) const {
    return std::any_of(accounts_.cbegin(), accounts_.cend(),
        [&accountId](const AccountInfo &item) { return item.id == accountId; });
}

bool AccountStore::save(QString *error) const {
    const QFileInfo info(filePath_);
    if (!QDir().mkpath(info.absolutePath())) {
        setError(error, QStringLiteral("Cannot create account store directory"));
        return false;
    }

    QJsonArray accountArray;
    for (const auto &account : accounts_) {
        QJsonObject object;
        object.insert(QStringLiteral("id"), account.id);
        object.insert(QStringLiteral("displayName"), account.displayName);
        object.insert(QStringLiteral("phoneNumber"), account.phoneNumber);
        object.insert(QStringLiteral("telegramUserId"), account.telegramUserId);
        accountArray.append(object);
    }

    QJsonObject root;
    root.insert(QStringLiteral("version"), kStorageVersion);
    root.insert(QStringLiteral("activeAccountId"), activeAccountId_);
    root.insert(QStringLiteral("accounts"), accountArray);

    QSaveFile file(filePath_);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(error, QStringLiteral("Cannot write account store: %1").arg(file.errorString()));
        return false;
    }
    const QByteArray serialized = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(serialized) != serialized.size() || !file.commit()) {
        setError(error, QStringLiteral("Cannot commit account store: %1").arg(file.errorString()));
        return false;
    }
    return true;
}

bool AccountStore::validate(const AccountInfo &account, QString *error) {
    if (account.id.trimmed().isEmpty() || account.displayName.trimmed().isEmpty()) {
        setError(error, QStringLiteral("Account id and display name are required"));
        return false;
    }
    if (account.id.size() > 128 || account.displayName.size() > 256
        || account.phoneNumber.size() > 64 || account.telegramUserId.size() > 64) {
        setError(error, QStringLiteral("Account field exceeds the allowed length"));
        return false;
    }
    return true;
}
