#include "TelegramLoginDialog.h"

#include "AccountStore.h"
#include "TdLibClient.h"
#include "WindowsSecretStore.h"

#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRandomGenerator>
#include <QVBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUuid>

#include <utility>

TelegramLoginDialog::TelegramLoginDialog(AccountStore *accounts, WindowsSecretStore *secrets,
                                         QString dataDirectory, QWidget *parent)
    : QDialog(parent),
      accounts_(accounts),
      secrets_(secrets),
      dataDirectory_(std::move(dataDirectory)) {
    setWindowTitle(QStringLiteral("Add Telegram account"));
    setMinimumWidth(420);
    setAttribute(Qt::WA_DeleteOnClose, true);

    auto *layout = new QVBoxLayout(this);
    status_ = new QLabel(QStringLiteral("Enter your Telegram API credentials to connect an account."), this);
    status_->setWordWrap(true);
    layout->addWidget(status_);

    auto *startButton = new QPushButton(QStringLiteral("Continue"), this);
    layout->addWidget(startButton);
    connect(startButton, &QPushButton::clicked, this, &TelegramLoginDialog::beginLogin);

    if (!accounts_ || !secrets_) {
        startButton->setEnabled(false);
        status_->setText(QStringLiteral("Account storage is unavailable."));
    }
}

TelegramLoginDialog::~TelegramLoginDialog() {
    if (client_ && client_->isRunning()) {
        client_->closeClient();
        client_->wait(5000);
    }
    if (!authenticated_ && secrets_ && !accountId_.isEmpty()) {
        secrets_->deleteSecret(accountId_);
    }
}

void TelegramLoginDialog::beginLogin() {
    if (client_) {
        return;
    }

    QString apiIdText;
    QString apiHash;
    if (!askForText(QStringLiteral("Telegram API ID"),
                    QStringLiteral("Enter your Telegram API ID (from my.telegram.org):"),
                    &apiIdText)) {
        return;
    }
    bool apiIdOk = false;
    const int apiId = apiIdText.trimmed().toInt(&apiIdOk);
    if (!apiIdOk || apiId <= 0) {
        showError(QStringLiteral("API ID must be a positive integer."));
        return;
    }
    if (!askForText(QStringLiteral("Telegram API hash"),
                    QStringLiteral("Enter your Telegram API hash:"), &apiHash)
        || apiHash.trimmed().isEmpty()) {
        return;
    }

    accountId_ = QUuid::createUuid().toString(QUuid::WithoutBraces);
    databaseKey_.resize(32);
    for (char &byte : databaseKey_) {
        byte = static_cast<char>(QRandomGenerator::system()->generate() & 0xff);
    }

    QJsonObject protectedSettings;
    protectedSettings.insert(QStringLiteral("api_id"), apiId);
    protectedSettings.insert(QStringLiteral("api_hash"), apiHash.trimmed());
    protectedSettings.insert(QStringLiteral("database_key"),
                              QString::fromLatin1(databaseKey_.toBase64()));
    QByteArray protectedPayload = QJsonDocument(protectedSettings).toJson(QJsonDocument::Compact);
    protectedSettings = QJsonObject();

    QString error;
    if (!secrets_->storeSecret(accountId_, protectedPayload, &error)) {
        showError(QStringLiteral("Could not protect the account settings: %1").arg(error));
        protectedPayload.fill('\0');
        databaseKey_.fill('\0');
        databaseKey_.clear();
        return;
    }
    protectedPayload.fill('\0');
    protectedPayload.clear();

    TdLibConfiguration configuration;
    configuration.apiId = apiId;
    configuration.apiHash = apiHash.trimmed();
    configuration.databaseDirectory = dataDirectory_ + QStringLiteral("/tdlib/") + accountId_;
    configuration.filesDirectory = dataDirectory_ + QStringLiteral("/files/") + accountId_;
    configuration.databaseEncryptionKey = databaseKey_;
    databaseKey_.fill('\0');
    databaseKey_.clear();

    client_ = new TdLibClient(configuration, this);
    configuration.databaseEncryptionKey.fill('\0');

    connect(client_, &TdLibClient::authorizationStateChanged,
            this, &TelegramLoginDialog::handleAuthorizationState);
    connect(client_, &TdLibClient::currentUserReceived,
            this, &TelegramLoginDialog::handleCurrentUser);
    connect(client_, &TdLibClient::errorOccurred,
            this, &TelegramLoginDialog::showError);

    status_->setText(QStringLiteral("Connecting to Telegram…"));
    setWindowTitle(QStringLiteral("Telegram authorization"));
    if (!client_->startClient(&error)) {
        showError(error);
        secrets_->deleteSecret(accountId_);
        client_->deleteLater();
        client_ = nullptr;
    }
}

void TelegramLoginDialog::handleAuthorizationState(const QString &state) {
    if (!client_ || authenticated_) {
        return;
    }

    QString value;
    if (state == QStringLiteral("authorizationStateWaitPhoneNumber")) {
        if (!askForText(QStringLiteral("Phone number"),
                        QStringLiteral("Enter your phone number in international format (+380…):"),
                        &value)) {
            close();
            return;
        }
        phoneNumber_ = value.trimmed();
        client_->sendPhoneNumber(phoneNumber_);
    } else if (state == QStringLiteral("authorizationStateWaitCode")) {
        if (!askForText(QStringLiteral("Login code"),
                        QStringLiteral("Enter the code sent by Telegram:"), &value)) {
            close();
            return;
        }
        client_->submitCode(value);
    } else if (state == QStringLiteral("authorizationStateWaitPassword")) {
        if (!askForText(QStringLiteral("Two-step verification"),
                        QStringLiteral("Enter your Telegram 2-step verification password:"),
                        &value, true)) {
            close();
            return;
        }
        client_->submitPassword(value);
        value.fill(QChar());
    } else if (state == QStringLiteral("authorizationStateWaitEmailAddress")) {
        if (!askForText(QStringLiteral("Login email"),
                        QStringLiteral("Enter the email address requested by Telegram:"), &value)) {
            close();
            return;
        }
        client_->submitEmailAddress(value);
    } else if (state == QStringLiteral("authorizationStateWaitEmailCode")) {
        if (!askForText(QStringLiteral("Email code"),
                        QStringLiteral("Enter the code sent to your email:"), &value)) {
            close();
            return;
        }
        client_->submitEmailCode(value);
    } else if (state == QStringLiteral("authorizationStateWaitRegistration")) {
        QString firstName;
        QString lastName;
        if (!askForText(QStringLiteral("Registration"),
                        QStringLiteral("Enter your first name:"), &firstName)) {
            close();
            return;
        }
        askForText(QStringLiteral("Registration"),
                   QStringLiteral("Enter your last name (optional):"), &lastName);
        client_->registerUser(firstName, lastName);
    } else if (state == QStringLiteral("authorizationStateReady")) {
        status_->setText(QStringLiteral("Authorization complete. Loading your Telegram profile…"));
        client_->requestCurrentUser();
    } else if (state == QStringLiteral("authorizationStateWaitOtherDeviceConfirmation")) {
        status_->setText(QStringLiteral("Confirm the login using the Telegram link shown in the app on your other device."));
    } else if (state == QStringLiteral("authorizationStateClosed")) {
        status_->setText(QStringLiteral("Telegram session closed."));
    }
}

void TelegramLoginDialog::handleCurrentUser(const QJsonObject &user) {
    if (authenticated_ || !accounts_) {
        return;
    }
    const QString userId = QString::number(user.value(QStringLiteral("id")).toVariant().toLongLong());
    const QString firstName = user.value(QStringLiteral("first_name")).toString();
    const QString lastName = user.value(QStringLiteral("last_name")).toString();
    const QString displayName = (firstName + QLatin1Char(' ') + lastName).trimmed();
    const QString phone = user.value(QStringLiteral("phone_number")).toString();
    const AccountInfo info{accountId_, displayName.isEmpty() ? phone : displayName, phone, userId};

    QString error;
    if (!accounts_->addAccount(info, &error)) {
        showError(QStringLiteral("Telegram authorization succeeded, but account metadata could not be saved: %1")
                      .arg(error));
        return;
    }

    authenticated_ = true;
    status_->setText(QStringLiteral("Connected as %1").arg(info.displayName));
    emit accountAuthenticated(info.id, info.displayName, info.phoneNumber, client_);
    hide();
}

void TelegramLoginDialog::showError(const QString &message) {
    status_->setText(message);
    QMessageBox::warning(this, QStringLiteral("Telegram"), message);
}

bool TelegramLoginDialog::askForText(const QString &title, const QString &prompt,
                                     QString *value, bool password) {
    if (!value) {
        return false;
    }
    bool accepted = false;
    const auto echo = password ? QLineEdit::Password : QLineEdit::Normal;
    *value = QInputDialog::getText(this, title, prompt, echo, QString(), &accepted);
    return accepted;
}
