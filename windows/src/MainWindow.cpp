#include "MainWindow.h"

#include "AccountStore.h"
#include "TdLibClient.h"
#include "TelegramLoginDialog.h"
#include "WindowsSecretStore.h"

#include <QAction>
#include <QCoreApplication>
#include <QDir>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QSettings>
#include <QSplitter>
#include <QStandardPaths>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("exteraGram");
    resize(1180, 760);
    setMinimumSize(820, 560);

    QCoreApplication::setOrganizationName("exteraGram");
    QCoreApplication::setApplicationName("exteraGram");
    QSettings settings;

    dataDirectory_ = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dataDirectory_.isEmpty()) {
        dataDirectory_ = QDir::home().filePath(QStringLiteral(".exteraGram"));
    }
    QDir().mkpath(dataDirectory_);
    accountStore_ = new AccountStore(QDir(dataDirectory_).filePath(QStringLiteral("accounts.json")));
    secretStore_ = new WindowsSecretStore(QDir(dataDirectory_).filePath(QStringLiteral("secrets")));
    QString storageError;
    if (!accountStore_->load(&storageError)) {
        QMessageBox::warning(this, QStringLiteral("Account storage"),
                             QStringLiteral("Could not load saved accounts: %1").arg(storageError));
    }

    auto *appearanceMenu = menuBar()->addMenu("Appearance");
    auto *darkThemeAction = appearanceMenu->addAction("Dark theme");
    darkThemeAction->setCheckable(true);
    const bool darkThemeEnabled = settings.value("appearance/darkTheme", true).toBool();
    darkThemeAction->setChecked(darkThemeEnabled);

    const auto applyTheme = [this](bool dark) {
        if (dark) {
            setStyleSheet(R"(
                QMainWindow, QWidget#conversation { background: #17212b; color: #f5f5f5; }
                QWidget#sidebar { background: #17212b; }
                QMenuBar { background: #17212b; color: #e6eaf0; }
                QMenuBar::item:selected, QMenu::item:selected { background: #2b5278; }
                QMenu { background: #202b36; color: #e6eaf0; border: 1px solid #344454; }
                QLabel#brand { color: #ffffff; font-size: 20px; font-weight: 650; padding: 6px 4px; }
                QLineEdit { background: #242f3d; border: 1px solid #2b3948; border-radius: 9px;
                            color: #ffffff; padding: 10px 12px; selection-background-color: #5288c1; }
                QListWidget { background: #17212b; border: none; outline: none; }
                QListWidget::item { color: #e6eaf0; padding: 10px; border-radius: 8px; }
                QListWidget::item:selected { background: #2b5278; }
                QFrame#conversationHeader { background: #17212b; border-bottom: 1px solid #263442; }
                QLabel#conversationTitle { color: #ffffff; font-size: 15px; font-weight: 600; }
                QLabel#emptyState { color: #8295a8; font-size: 14px; }
                QLabel#accountStatus { color: #8295a8; padding: 2px 4px 8px 4px; }
                QSplitter::handle { background: #263442; }
            )");
        } else {
            setStyleSheet(R"(
                QMainWindow, QWidget#conversation { background: #ffffff; color: #202b36; }
                QWidget#sidebar { background: #f4f6f8; }
                QMenuBar { background: #f4f6f8; color: #202b36; }
                QMenuBar::item:selected, QMenu::item:selected { background: #dce8f3; }
                QMenu { background: #ffffff; color: #202b36; border: 1px solid #d5dce3; }
                QLabel#brand { color: #202b36; font-size: 20px; font-weight: 650; padding: 6px 4px; }
                QLineEdit { background: #ffffff; border: 1px solid #d5dce3; border-radius: 9px;
                            color: #202b36; padding: 10px 12px; selection-background-color: #9fc5e8; }
                QListWidget { background: #f4f6f8; border: none; outline: none; }
                QListWidget::item { color: #202b36; padding: 10px; border-radius: 8px; }
                QListWidget::item:selected { background: #dce8f3; }
                QFrame#conversationHeader { background: #ffffff; border-bottom: 1px solid #e1e6eb; }
                QLabel#conversationTitle { color: #202b36; font-size: 15px; font-weight: 600; }
                QLabel#emptyState { color: #7b8792; font-size: 14px; }
                QLabel#accountStatus { color: #7b8792; padding: 2px 4px 8px 4px; }
                QSplitter::handle { background: #e1e6eb; }
            )");
        }
    };
    applyTheme(darkThemeEnabled);
    connect(darkThemeAction, &QAction::toggled, this, [applyTheme](bool enabled) {
        applyTheme(enabled);
        QSettings().setValue("appearance/darkTheme", enabled);
    });

    accountsMenu_ = menuBar()->addMenu(QStringLiteral("Accounts"));
    auto *addAccountAction = accountsMenu_->addAction(QStringLiteral("Add Telegram account…"));
    connect(addAccountAction, &QAction::triggered, this, [this] {
        auto *dialog = new TelegramLoginDialog(accountStore_, secretStore_, dataDirectory_, this);
        connect(dialog, &TelegramLoginDialog::accountAuthenticated, this,
                [this](const QString &accountId, const QString &displayName, const QString &phoneNumber) {
                    QString error;
                    accountStore_->setActiveAccount(accountId, &error);
                    accountStatus_->setText(displayName.isEmpty() ? phoneNumber : displayName);
                    refreshAccountMenu();
                });
        dialog->show();
    });
    refreshAccountMenu();

    auto *root = new QSplitter(Qt::Horizontal, this);
    root->setChildrenCollapsible(false);
    root->setHandleWidth(1);

    auto *sidebar = new QWidget(root);
    sidebar->setObjectName("sidebar");
    sidebar->setMinimumWidth(270);
    sidebar->setMaximumWidth(390);
    auto *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(12, 12, 12, 12);
    sidebarLayout->setSpacing(10);

    auto *brand = new QLabel("exteraGram");
    brand->setObjectName("brand");
    sidebarLayout->addWidget(brand);

    accountStatus_ = new QLabel(QStringLiteral("No active Telegram session"), sidebar);
    accountStatus_->setObjectName("accountStatus");
    if (accountStore_ && !accountStore_->accounts().isEmpty()) {
        const auto saved = accountStore_->accounts();
        const auto active = accountStore_->activeAccountId();
        for (const auto &account : saved) {
            if (account.id == active) {
                accountStatus_->setText(account.displayName);
                break;
            }
        }
    }
    sidebarLayout->addWidget(accountStatus_);
    restoreSavedSessions();

    search_ = new QLineEdit(sidebar);
    search_->setPlaceholderText("Search");
    sidebarLayout->addWidget(search_);

    chatList_ = new QListWidget(sidebar);
    chatList_->setObjectName("chatList");
    for (const auto &name : {"Saved Messages", "Telegram", "exteraGram News"}) {
        auto *item = new QListWidgetItem(name);
        item->setSizeHint(QSize(0, 58));
        chatList_->addItem(item);
    }
    sidebarLayout->addWidget(chatList_, 1);

    auto *conversation = new QWidget(root);
    conversation->setObjectName("conversation");
    auto *conversationLayout = new QVBoxLayout(conversation);
    conversationLayout->setContentsMargins(0, 0, 0, 0);
    conversationLayout->setSpacing(0);

    auto *header = new QFrame(conversation);
    header->setObjectName("conversationHeader");
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(20, 14, 20, 14);
    conversationTitle_ = new QLabel("Select a chat");
    conversationTitle_->setObjectName("conversationTitle");
    headerLayout->addWidget(conversationTitle_);
    headerLayout->addStretch();
    conversationLayout->addWidget(header);

    auto *emptyState = new QLabel("Your messages will appear here");
    emptyState->setObjectName("emptyState");
    emptyState->setAlignment(Qt::AlignCenter);
    conversationLayout->addWidget(emptyState, 1);

    root->addWidget(sidebar);
    root->addWidget(conversation);
    root->setStretchFactor(0, 0);
    root->setStretchFactor(1, 1);
    root->setSizes({320, 860});
    setCentralWidget(root);

    connect(chatList_, &QListWidget::currentTextChanged,
            this, [this](const QString &name) {
                conversationTitle_->setText(name.isEmpty() ? "Select a chat" : name);
            });
    connect(search_, &QLineEdit::textChanged, this, [this](const QString &query) {
        for (int i = 0; i < chatList_->count(); ++i) {
            auto *item = chatList_->item(i);
            item->setHidden(!item->text().contains(query, Qt::CaseInsensitive));
        }
    });
}

void MainWindow::refreshAccountMenu() {
    if (!accountsMenu_ || !accountStore_) {
        return;
    }
    const auto actions = accountsMenu_->actions();
    for (int i = actions.size() - 1; i >= 1; --i) {
        accountsMenu_->removeAction(actions.at(i));
        delete actions.at(i);
    }
    if (!accountStore_->accounts().isEmpty()) {
        accountsMenu_->addSeparator();
        for (const auto &account : accountStore_->accounts()) {
            const QString label = account.displayName.isEmpty()
                ? account.phoneNumber : account.displayName;
            auto *accountAction = accountsMenu_->addAction(label);
            accountAction->setData(account.id);
            accountAction->setCheckable(true);
            accountAction->setChecked(account.id == accountStore_->activeAccountId());
            connect(accountAction, &QAction::triggered, this, [this, account] {
                QString error;
                if (!accountStore_->setActiveAccount(account.id, &error)) {
                    QMessageBox::warning(this, QStringLiteral("Accounts"), error);
                    return;
                }
                if (accountStatus_) {
                    accountStatus_->setText(account.displayName.isEmpty()
                        ? account.phoneNumber : account.displayName);
                }
                for (QAction *action : accountsMenu_->actions()) {
                    if (!action->data().toString().isEmpty()) {
                        action->setChecked(action->data().toString() == account.id);
                    }
                }
            });
        }
    }
}

void MainWindow::restoreSavedSessions() {
    if (!accountStore_ || !secretStore_) {
        return;
    }

    for (const AccountInfo &account : accountStore_->accounts()) {
        QByteArray protectedPayload;
        QString error;
        if (!secretStore_->loadSecret(account.id, &protectedPayload, &error)) {
            if (account.id == accountStore_->activeAccountId()) {
                accountStatus_->setText(QStringLiteral("Saved account key unavailable"));
            }
            continue;
        }

        QJsonParseError parseError{};
        const QJsonDocument document = QJsonDocument::fromJson(protectedPayload, &parseError);
        protectedPayload.fill('\0');
        protectedPayload.clear();
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            if (account.id == accountStore_->activeAccountId()) {
                accountStatus_->setText(QStringLiteral("Saved account settings are invalid"));
            }
            continue;
        }

        const QJsonObject settings = document.object();
        const int apiId = settings.value(QStringLiteral("api_id")).toInt();
        const QString apiHash = settings.value(QStringLiteral("api_hash")).toString();
        QByteArray databaseKey = QByteArray::fromBase64(
            settings.value(QStringLiteral("database_key")).toString().toLatin1());
        if (apiId <= 0 || apiHash.isEmpty() || databaseKey.size() != 32) {
            if (account.id == accountStore_->activeAccountId()) {
                accountStatus_->setText(QStringLiteral("Saved account credentials are incomplete"));
            }
            continue;
        }

        TdLibConfiguration configuration;
        configuration.apiId = apiId;
        configuration.apiHash = apiHash;
        configuration.databaseDirectory = dataDirectory_ + QStringLiteral("/tdlib/") + account.id;
        configuration.filesDirectory = dataDirectory_ + QStringLiteral("/files/") + account.id;
        configuration.databaseEncryptionKey = databaseKey;
        TdLibClient *client = new TdLibClient(configuration, this);
        databaseKey.fill('\0');
        databaseKey.clear();
        configuration.databaseEncryptionKey.fill('\0');
        sessions_.push_back(client);

        connect(client, &TdLibClient::authorizationStateChanged, this,
                [this, client, account](const QString &state) {
                    if (state == QStringLiteral("authorizationStateReady")) {
                        client->requestCurrentUser();
                    } else if (state == QStringLiteral("authorizationStateWaitPhoneNumber")
                               && account.id == accountStore_->activeAccountId()) {
                        accountStatus_->setText(QStringLiteral("Sign in again to restore %1").arg(account.displayName));
                    }
                });
        connect(client, &TdLibClient::currentUserReceived, this,
                [this, account](const QJsonObject &user) {
                    if (account.id != accountStore_->activeAccountId()) {
                        return;
                    }
                    const QString first = user.value(QStringLiteral("first_name")).toString();
                    const QString last = user.value(QStringLiteral("last_name")).toString();
                    const QString name = (first + QLatin1Char(' ') + last).trimmed();
                    accountStatus_->setText(name.isEmpty() ? account.phoneNumber : name);
                });
        connect(client, &TdLibClient::errorOccurred, this,
                [this, account](const QString &message) {
                    if (account.id == accountStore_->activeAccountId()) {
                        accountStatus_->setText(QStringLiteral("Telegram connection error"));
                    }
                    Q_UNUSED(message);
                });

        if (!client->startClient(&error)) {
            client->deleteLater();
            sessions_.removeLast();
            if (account.id == accountStore_->activeAccountId()) {
                accountStatus_->setText(QStringLiteral("Could not start Telegram session"));
            }
        }
    }
}
