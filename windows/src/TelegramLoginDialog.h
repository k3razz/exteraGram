#pragma once

#include <QByteArray>
#include <QDialog>
#include <QString>

class QJsonObject;
class QLabel;
class AccountStore;
class WindowsSecretStore;
class TdLibClient;

class TelegramLoginDialog final : public QDialog {
    Q_OBJECT

public:
    TelegramLoginDialog(AccountStore *accounts, WindowsSecretStore *secrets,
                        QString dataDirectory, QWidget *parent = nullptr);
    ~TelegramLoginDialog() override;

signals:
    void accountAuthenticated(const QString &accountId, const QString &displayName,
                              const QString &phoneNumber, TdLibClient *client);

private:
    void beginLogin();
    void handleAuthorizationState(const QString &state);
    void handleCurrentUser(const QJsonObject &user);
    void showError(const QString &message);
    bool askForText(const QString &title, const QString &prompt, QString *value,
                    bool password = false);

    AccountStore *accounts_ = nullptr;
    WindowsSecretStore *secrets_ = nullptr;
    QString dataDirectory_;
    QString accountId_;
    QString phoneNumber_;
    QByteArray databaseKey_;
    TdLibClient *client_ = nullptr;
    QLabel *status_ = nullptr;
    bool authenticated_ = false;
};
