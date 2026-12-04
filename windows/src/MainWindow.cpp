#include "MainWindow.h"

#include "AccountStore.h"
#include "TdLibClient.h"
#include "TelegramLoginDialog.h"
#include "WindowsSecretStore.h"

#include <QAction>
#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFrame>
#include <QFileDialog>
#include <QFileInfo>
#include <QIcon>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QPixmap>
#include <QSettings>
#include <QScrollBar>
#include <QStringList>
#include <algorithm>
#include <vector>
#include <QSplitter>
#include <QStandardPaths>
#include <QVBoxLayout>
#include <QVariant>
#include <QUrl>
#include <QWidget>

namespace {
constexpr int ChatIdRole = Qt::UserRole;
constexpr int AccountIdRole = Qt::UserRole + 1;
constexpr int MediaFileIdRole = Qt::UserRole + 2;
constexpr int ChatOrderRole = Qt::UserRole + 3;

qint64 jsonInt64(const QJsonValue &value) {
    return value.toVariant().toLongLong();
}

qint64 jsonInt64(const QVariant &value) {
    return value.toLongLong();
}

QString messagePreview(const QJsonObject &message) {
    const QJsonObject content = message.value(QStringLiteral("content")).toObject();
    const QString type = content.value(QStringLiteral("@type")).toString();
    if (type == QStringLiteral("messageText")) {
        return content.value(QStringLiteral("text")).toObject()
            .value(QStringLiteral("text")).toString();
    }
    if (type == QStringLiteral("messagePhoto")) {
        const QString caption = content.value(QStringLiteral("caption")).toObject()
            .value(QStringLiteral("text")).toString();
        return caption.isEmpty() ? QStringLiteral("📷 Photo") : QStringLiteral("📷 Photo · %1").arg(caption);
    }
    if (type == QStringLiteral("messageVideo")) {
        const QString caption = content.value(QStringLiteral("caption")).toObject()
            .value(QStringLiteral("text")).toString();
        return caption.isEmpty() ? QStringLiteral("🎬 Video") : QStringLiteral("🎬 Video · %1").arg(caption);
    }
    if (type == QStringLiteral("messageAudio")) {
        const QJsonObject audio = content.value(QStringLiteral("audio")).toObject();
        const QString title = audio.value(QStringLiteral("title")).toString();
        return title.isEmpty() ? QStringLiteral("🎵 Audio") : QStringLiteral("🎵 %1").arg(title);
    }
    if (type == QStringLiteral("messageAnimation")) return QStringLiteral("🎞 Animation");
    if (type == QStringLiteral("messageDocument")) {
        const QString name = content.value(QStringLiteral("document")).toObject()
            .value(QStringLiteral("file_name")).toString();
        return name.isEmpty() ? QStringLiteral("📎 File") : QStringLiteral("📎 %1").arg(name);
    }
    if (type == QStringLiteral("messageSticker")) return QStringLiteral("Sticker");
    if (type == QStringLiteral("messageVoiceNote")) return QStringLiteral("🎤 Voice message");
    if (type == QStringLiteral("messageLocation")) return QStringLiteral("Location");
    if (type == QStringLiteral("messageContact")) return QStringLiteral("Contact");
    return QStringLiteral("Message");
}
}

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
    activeAccountId_ = accountStore_->activeAccountId();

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
                QListWidget { background: #17212b; border: none; outline: none; color: #e6eaf0; }
                QListWidget::item { color: #e6eaf0; padding: 10px; border-radius: 8px; }
                QListWidget::item:selected { background: #2b5278; }
                QFrame#conversationHeader { background: #17212b; border-bottom: 1px solid #263442; }
                QLabel#conversationTitle { color: #ffffff; font-size: 15px; font-weight: 600; }
                QLabel#emptyState { color: #8295a8; font-size: 14px; }
                QLabel#accountStatus { color: #8295a8; padding: 2px 4px 8px 4px; }
                QLineEdit#messageInput { border-radius: 16px; }
                QPushButton { background: #2b5278; color: white; border: none; border-radius: 16px; padding: 9px 18px; }
                QPushButton:hover { background: #356a9b; }
                QPushButton:disabled { background: #344454; color: #8295a8; }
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
                QListWidget { background: #f4f6f8; border: none; outline: none; color: #202b36; }
                QListWidget::item { color: #202b36; padding: 10px; border-radius: 8px; }
                QListWidget::item:selected { background: #dce8f3; }
                QFrame#conversationHeader { background: #ffffff; border-bottom: 1px solid #e1e6eb; }
                QLabel#conversationTitle { color: #202b36; font-size: 15px; font-weight: 600; }
                QLabel#emptyState { color: #7b8792; font-size: 14px; }
                QLabel#accountStatus { color: #7b8792; padding: 2px 4px 8px 4px; }
                QPushButton { background: #3390ec; color: white; border: none; border-radius: 16px; padding: 9px 18px; }
                QPushButton:hover { background: #227acb; }
                QPushButton:disabled { background: #cbd5df; color: #7b8792; }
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
                [this](const QString &accountId, const QString &displayName,
                       const QString &phoneNumber, TdLibClient *client) {
                    QString error;
                    if (!accountStore_->setActiveAccount(accountId, &error)) {
                        QMessageBox::warning(this, QStringLiteral("Accounts"), error);
                    }
                    activeAccountId_ = accountId;
                    accountStatus_->setText(displayName.isEmpty() ? phoneNumber : displayName);
                    attachSession(accountId, client, true);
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
        for (const auto &account : accountStore_->accounts()) {
            if (account.id == activeAccountId_) {
                accountStatus_->setText(account.displayName.isEmpty()
                    ? account.phoneNumber : account.displayName);
                break;
            }
        }
    }
    sidebarLayout->addWidget(accountStatus_);

    search_ = new QLineEdit(sidebar);
    search_->setPlaceholderText("Search chats");
    sidebarLayout->addWidget(search_);

    chatList_ = new QListWidget(sidebar);
    chatList_->setObjectName("chatList");
    chatList_->setSpacing(3);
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

    loadOlderButton_ = new QPushButton(QStringLiteral("Load older messages"), conversation);
    loadOlderButton_->setEnabled(false);
    loadOlderButton_->setVisible(false);
    conversationLayout->addWidget(loadOlderButton_);
    messageList_ = new QListWidget(conversation);
    messageList_->setObjectName("messageList");
    messageList_->setSpacing(5);
    conversationLayout->addWidget(messageList_, 1);

    auto *composer = new QWidget(conversation);
    auto *composerLayout = new QHBoxLayout(composer);
    composerLayout->setContentsMargins(16, 10, 16, 14);
    composerLayout->setSpacing(10);
    messageInput_ = new QLineEdit(composer);
    messageInput_->setObjectName("messageInput");
    messageInput_->setPlaceholderText("Write a message…");
    messageInput_->setEnabled(false);
    attachButton_ = new QPushButton(QStringLiteral("Attach"), composer);
    attachButton_->setEnabled(false);
    sendButton_ = new QPushButton(QStringLiteral("Send"), composer);
    sendButton_->setEnabled(false);
    composerLayout->addWidget(attachButton_);
    composerLayout->addWidget(messageInput_, 1);
    composerLayout->addWidget(sendButton_);
    conversationLayout->addWidget(composer);

    root->addWidget(sidebar);
    root->addWidget(conversation);
    root->setStretchFactor(0, 0);
    root->setStretchFactor(1, 1);
    root->setSizes({320, 860});
    setCentralWidget(root);

    connect(chatList_, &QListWidget::itemClicked, this, &MainWindow::openChat);
    connect(chatList_->verticalScrollBar(), &QScrollBar::valueChanged, this, [this](int value) {
        QScrollBar *bar = chatList_->verticalScrollBar();
        if (bar && value >= bar->maximum() - 3) {
            loadMoreChats();
        }
    });
    connect(messageList_, &QListWidget::itemDoubleClicked, this, &MainWindow::openAttachment);
    connect(loadOlderButton_, &QPushButton::clicked, this, &MainWindow::loadOlderMessages);
    connect(search_, &QLineEdit::textChanged, this, [this](const QString &query) {
        for (int i = 0; i < chatList_->count(); ++i) {
            auto *item = chatList_->item(i);
            item->setHidden(!item->text().contains(query, Qt::CaseInsensitive));
        }
    });
    connect(attachButton_, &QPushButton::clicked, this, &MainWindow::attachFile);
    connect(sendButton_, &QPushButton::clicked, this, &MainWindow::sendCurrentMessage);
    connect(messageInput_, &QLineEdit::returnPressed, this, &MainWindow::sendCurrentMessage);

    restoreSavedSessions();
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
            accountAction->setChecked(account.id == activeAccountId_);
            connect(accountAction, &QAction::triggered, this, [this, account] {
                QString error;
                if (!accountStore_->setActiveAccount(account.id, &error)) {
                    QMessageBox::warning(this, QStringLiteral("Accounts"), error);
                    return;
                }
                activeAccountId_ = account.id;
                accountStatus_->setText(account.displayName.isEmpty()
                    ? account.phoneNumber : account.displayName);
                for (QAction *action : accountsMenu_->actions()) {
                    if (!action->data().toString().isEmpty()) {
                        action->setChecked(action->data().toString() == account.id);
                    }
                }
                loadChatsForActiveAccount();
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
            if (account.id == activeAccountId_) {
                accountStatus_->setText(QStringLiteral("Saved account key unavailable"));
            }
            continue;
        }

        QJsonParseError parseError{};
        const QJsonDocument document = QJsonDocument::fromJson(protectedPayload, &parseError);
        protectedPayload.fill('\0');
        protectedPayload.clear();
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            if (account.id == activeAccountId_) {
                accountStatus_->setText(QStringLiteral("Saved account settings are invalid"));
            }
            continue;
        }

        const QJsonObject savedSettings = document.object();
        const int apiId = savedSettings.value(QStringLiteral("api_id")).toInt();
        const QString apiHash = savedSettings.value(QStringLiteral("api_hash")).toString();
        QByteArray databaseKey = QByteArray::fromBase64(
            savedSettings.value(QStringLiteral("database_key")).toString().toLatin1());
        if (apiId <= 0 || apiHash.isEmpty() || databaseKey.size() != 32) {
            databaseKey.fill('\0');
            if (account.id == activeAccountId_) {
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
        databaseKey.fill('\0');
        databaseKey.clear();

        auto *client = new TdLibClient(configuration, this);
        configuration.databaseEncryptionKey.fill('\0');
        configuration.apiHash.fill(QChar());
        configuration.apiHash.clear();
        attachSession(account.id, client, false);
        if (!client->startClient(&error)) {
            sessionsByAccount_.remove(account.id);
            sessions_.removeAll(client);
            client->deleteLater();
            if (account.id == activeAccountId_) {
                accountStatus_->setText(QStringLiteral("Could not start Telegram session: %1").arg(error));
            }
        }
    }
    loadChatsForActiveAccount();
}

void MainWindow::attachSession(const QString &accountId, TdLibClient *client, bool alreadyAuthorized) {
    if (!client || accountId.isEmpty()) {
        return;
    }
    if (sessionsByAccount_.contains(accountId)) {
        return;
    }
    sessionsByAccount_.insert(accountId, client);
    sessions_.push_back(client);

    connect(client, &TdLibClient::authorizationStateChanged, this,
            [this, accountId, client](const QString &state) {
                if (state == QStringLiteral("authorizationStateReady")) {
                    authorizedSessions_.insert(accountId);
                    client->requestCurrentUser();
                    if (accountId == activeAccountId_) {
                        loadChatsForActiveAccount();
                    }
                } else if (state == QStringLiteral("authorizationStateClosed")) {
                    authorizedSessions_.remove(accountId);
                    if (accountId == activeAccountId_) {
                        accountStatus_->setText(QStringLiteral("Telegram session closed"));
                    }
                }
            });
    connect(client, &TdLibClient::currentUserReceived, this,
            [this, accountId](const QJsonObject &user) {
                if (accountId != activeAccountId_) {
                    return;
                }
                const QString first = user.value(QStringLiteral("first_name")).toString();
                const QString last = user.value(QStringLiteral("last_name")).toString();
                const QString phone = user.value(QStringLiteral("phone_number")).toString();
                const QString displayName = (first + QLatin1Char(' ') + last).trimmed();
                accountStatus_->setText(displayName.isEmpty() ? phone : displayName);
            });
    connect(client, &TdLibClient::updateReceived, this,
            [this, accountId](const QJsonObject &update) { handleTdUpdate(accountId, update); });
    connect(client, &TdLibClient::responseReceived, this,
            [this, accountId](const QJsonObject &response) { handleTdResponse(accountId, response); });
    connect(client, &TdLibClient::errorOccurred, this,
            [this, accountId](const QString &message) {
                if (accountId == activeAccountId_) {
                    accountStatus_->setText(QStringLiteral("Telegram: %1").arg(message));
                }
            });
    if (alreadyAuthorized) {
        authorizedSessions_.insert(accountId);
        if (accountId == activeAccountId_) {
            loadChatsForActiveAccount();
        }
    }
}

void MainWindow::loadChatsForActiveAccount() {
    chatListLoading_ = false;
    chatListHasMore_ = true;
    chatList_->clear();
    messageList_->clear();
    activeChatId_ = 0;
    conversationTitle_->setText(QStringLiteral("Select a chat"));
    messageInput_->clear();
    messageInput_->setEnabled(false);
    sendButton_->setEnabled(false);
    attachButton_->setEnabled(false);

    TdLibClient *client = sessionsByAccount_.value(activeAccountId_, nullptr);
    if (!client || !authorizedSessions_.contains(activeAccountId_)) {
        return;
    }
    chatListLoading_ = true;
    client->loadMainChatList();
}

void MainWindow::loadMoreChats() {
    if (chatListLoading_ || !chatListHasMore_ || !authorizedSessions_.contains(activeAccountId_)) {
        return;
    }
    TdLibClient *client = sessionsByAccount_.value(activeAccountId_, nullptr);
    if (!client) {
        return;
    }
    chatListLoading_ = true;
    client->loadMainChatList();
}

void MainWindow::handleTdUpdate(const QString &accountId, const QJsonObject &update) {
    if (accountId != activeAccountId_) {
        return;
    }
    const QString type = update.value(QStringLiteral("@type")).toString();

    if (type == QStringLiteral("updateNewChat")) {
        const QJsonObject chat = update.value(QStringLiteral("chat")).toObject();
        const qint64 chatId = jsonInt64(chat.value(QStringLiteral("id")));
        if (chatId == 0) return;
        QListWidgetItem *item = nullptr;
        for (int i = 0; i < chatList_->count(); ++i) {
            if (jsonInt64(chatList_->item(i)->data(ChatIdRole)) == chatId) {
                item = chatList_->item(i);
                break;
            }
        }
        if (!item) {
            item = new QListWidgetItem(chatList_);
            item->setData(ChatIdRole, QVariant::fromValue<qlonglong>(chatId));
            item->setData(AccountIdRole, accountId);
            item->setSizeHint(QSize(0, 62));
        }
        const QString title = chat.value(QStringLiteral("title")).toString();
        const QString preview = messagePreview(chat.value(QStringLiteral("last_message")).toObject());
        item->setText(preview == QStringLiteral("Message") ? title : title + QStringLiteral("\n") + preview);
        item->setToolTip(title);
        const QJsonArray positions = chat.value(QStringLiteral("positions")).toArray();
        for (const QJsonValue &positionValue : positions) {
            const QJsonObject position = positionValue.toObject();
            if (position.value(QStringLiteral("list")).toObject()
                    .value(QStringLiteral("@type")).toString() == QStringLiteral("chatListMain")) {
                item->setData(ChatOrderRole, position.value(QStringLiteral("order")).toDouble());
                break;
            }
        }
        sortChatList();
    } else if (type == QStringLiteral("updateChatTitle")) {
        const qint64 chatId = jsonInt64(update.value(QStringLiteral("chat_id")));
        for (int i = 0; i < chatList_->count(); ++i) {
            auto *item = chatList_->item(i);
            if (jsonInt64(item->data(ChatIdRole)) == chatId) {
                item->setText(update.value(QStringLiteral("title")).toString());
                item->setToolTip(item->text());
                break;
            }
        }
    } else if (type == QStringLiteral("updateChatPosition")) {
        const qint64 chatId = jsonInt64(update.value(QStringLiteral("chat_id")));
        applyChatPosition(chatId, update.value(QStringLiteral("position")).toObject());
    } else if (type == QStringLiteral("updateChatLastMessage")) {
        const qint64 chatId = jsonInt64(update.value(QStringLiteral("chat_id")));
        const QString preview = messagePreview(update.value(QStringLiteral("last_message")).toObject());
        for (int i = 0; i < chatList_->count(); ++i) {
            auto *item = chatList_->item(i);
            if (jsonInt64(item->data(ChatIdRole)) == chatId) {
                const QString title = item->toolTip().isEmpty() ? item->text().section('\n', 0, 0) : item->toolTip();
                item->setText(title + QStringLiteral("\n") + preview);
                break;
            }
        }
    } else if (type == QStringLiteral("updateNewMessage")) {
        const QJsonObject message = update.value(QStringLiteral("message")).toObject();
        if (jsonInt64(message.value(QStringLiteral("chat_id"))) == activeChatId_) {
            appendMessage(message);
        }
    } else if (type == QStringLiteral("updateMessageSendSucceeded")) {
        const QJsonObject message = update.value(QStringLiteral("message")).toObject();
        if (jsonInt64(message.value(QStringLiteral("chat_id"))) == activeChatId_) {
            appendMessage(message);
        }
    } else if (type == QStringLiteral("updateFile")) {
        const QJsonObject file = update.value(QStringLiteral("file")).toObject();
        const qint64 fileId = jsonInt64(file.value(QStringLiteral("id")));
        const QJsonObject local = file.value(QStringLiteral("local")).toObject();
        if (!local.value(QStringLiteral("is_downloading_completed")).toBool()) {
            return;
        }
        const QString path = local.value(QStringLiteral("path")).toString();
        if (path.isEmpty()) {
            return;
        }
        const QString mediaKey = activeAccountId_ + QLatin1Char(':') + QString::number(fileId);
        mediaFilePaths_.insert(mediaKey, path);
        const QPixmap preview(path);
        for (int index = 0; index < messageList_->count(); ++index) {
            QListWidgetItem *item = messageList_->item(index);
            if (jsonInt64(item->data(MediaFileIdRole)) == fileId) {
                if (!preview.isNull()) {
                    item->setIcon(QIcon(preview.scaled(180, 120, Qt::KeepAspectRatio,
                                                       Qt::SmoothTransformation)));
                } else {
                    item->setToolTip(QStringLiteral("Downloaded: %1").arg(path));
                }
            }
        }
        if (pendingMediaOpen_.remove(mediaKey)) {
            QDesktopServices::openUrl(QUrl::fromLocalFile(path));
        }
    }
}

void MainWindow::handleTdResponse(const QString &accountId, const QJsonObject &response) {
    if (accountId != activeAccountId_) {
        return;
    }
    const QString extra = response.value(QStringLiteral("@extra")).toString();
    const QString type = response.value(QStringLiteral("@type")).toString();
    if (extra == QStringLiteral("load_chats")) {
        chatListLoading_ = false;
        if (type == QStringLiteral("error")
            && response.value(QStringLiteral("code")).toInt() == 404) {
            chatListHasMore_ = false;
        }
        return;
    }
    if (type == QStringLiteral("messages") && extra.startsWith(QStringLiteral("history:"))) {
        const QStringList parts = extra.split(QLatin1Char(':'));
        bool chatOk = false;
        bool fromOk = false;
        const qint64 chatId = parts.size() > 1 ? parts.at(1).toLongLong(&chatOk) : 0;
        const qint64 fromMessageId = parts.size() > 2 ? parts.at(2).toLongLong(&fromOk) : 0;
        if (!chatOk || !fromOk || chatId != activeChatId_) {
            return;
        }
        historyLoading_ = false;
        const QJsonArray messages = response.value(QStringLiteral("messages")).toArray();
        const int previousMessageCount = messageList_->count();
        if (fromMessageId == 0) {
            messageList_->clear();
            for (qsizetype index = messages.size(); index > 0; --index) {
                const QJsonValue value = messages.at(index - 1);
                if (value.isObject()) {
                    appendMessage(value.toObject());
                }
            }
            historyHasMore_ = !messages.isEmpty();
        } else {
            QScrollBar *scrollBar = messageList_->verticalScrollBar();
            const int oldValue = scrollBar->value();
            const int oldMaximum = scrollBar->maximum();
            for (const QJsonValue &value : messages) {
                if (value.isObject()) {
                    appendMessage(value.toObject(), true);
                }
            }
            scrollBar->setValue(oldValue + (scrollBar->maximum() - oldMaximum));
            historyHasMore_ = !messages.isEmpty()
                && messageList_->count() > previousMessageCount;
        }
        loadOlderButton_->setVisible(!messages.isEmpty() || fromMessageId != 0);
        loadOlderButton_->setEnabled(historyHasMore_ && !messages.isEmpty());
        loadOlderButton_->setText(historyLoading_ ? QStringLiteral("Loading…")
                                                  : QStringLiteral("Load older messages"));
    } else if (type == QStringLiteral("message") && extra.startsWith(QStringLiteral("send:"))) {
        const QJsonObject message = response.value(QStringLiteral("message")).toObject();
        if (jsonInt64(message.value(QStringLiteral("chat_id"))) == activeChatId_) {
            appendMessage(message);
        }
    }
}

void MainWindow::openChat(QListWidgetItem *item) {
    if (!item || item->data(AccountIdRole).toString() != activeAccountId_) {
        return;
    }
    activeChatId_ = jsonInt64(item->data(ChatIdRole));
    conversationTitle_->setText(item->toolTip().isEmpty()
        ? item->text().section('\n', 0, 0) : item->toolTip());
    messageList_->clear();
    historyLoading_ = true;
    historyHasMore_ = true;
    loadOlderButton_->setVisible(true);
    loadOlderButton_->setEnabled(false);
    loadOlderButton_->setText(QStringLiteral("Loading…"));
    messageInput_->setEnabled(true);
    sendButton_->setEnabled(true);
    attachButton_->setEnabled(true);
    if (auto *client = sessionsByAccount_.value(activeAccountId_, nullptr)) {
        client->requestChatHistory(activeChatId_);
    }
}

void MainWindow::appendMessage(const QJsonObject &message, bool prepend) {
    const qint64 messageId = jsonInt64(message.value(QStringLiteral("id")));
    for (int i = 0; i < messageList_->count(); ++i) {
        if (jsonInt64(messageList_->item(i)->data(Qt::UserRole)) == messageId && messageId != 0) {
            return;
        }
    }

    const bool outgoing = message.value(QStringLiteral("is_outgoing")).toBool();
    const QString sender = outgoing ? QStringLiteral("You") : QStringLiteral("Telegram user");
    const QString body = messagePreview(message);
    const qint64 timestamp = jsonInt64(message.value(QStringLiteral("date")));
    const QString time = timestamp > 0
        ? QDateTime::fromSecsSinceEpoch(timestamp).toLocalTime().toString(QStringLiteral("HH:mm"))
        : QString();
    const QJsonObject content = message.value(QStringLiteral("content")).toObject();
    const QString contentType = content.value(QStringLiteral("@type")).toString();
    qint64 fileId = 0;
    if (contentType == QStringLiteral("messagePhoto")) {
        const QJsonArray sizes = content.value(QStringLiteral("photo")).toObject()
            .value(QStringLiteral("sizes")).toArray();
        for (const QJsonValue &sizeValue : sizes) {
            const QJsonObject photoFile = sizeValue.toObject().value(QStringLiteral("photo")).toObject();
            const qint64 candidateId = jsonInt64(photoFile.value(QStringLiteral("id")));
            if (candidateId > 0) {
                fileId = candidateId;
                break;
            }
        }
    } else if (contentType == QStringLiteral("messageDocument")) {
        const QJsonObject document = content.value(QStringLiteral("document")).toObject();
        fileId = jsonInt64(document.value(QStringLiteral("document")).toObject()
                               .value(QStringLiteral("id")));
    } else if (contentType == QStringLiteral("messageVideo")) {
        fileId = jsonInt64(content.value(QStringLiteral("video")).toObject()
                               .value(QStringLiteral("video")).toObject()
                               .value(QStringLiteral("id")));
    } else if (contentType == QStringLiteral("messageAudio")) {
        fileId = jsonInt64(content.value(QStringLiteral("audio")).toObject()
                               .value(QStringLiteral("audio")).toObject()
                               .value(QStringLiteral("id")));
    } else if (contentType == QStringLiteral("messageVoiceNote")) {
        fileId = jsonInt64(content.value(QStringLiteral("voice_note")).toObject()
                               .value(QStringLiteral("voice")).toObject()
                               .value(QStringLiteral("id")));
    } else if (contentType == QStringLiteral("messageAnimation")) {
        fileId = jsonInt64(content.value(QStringLiteral("animation")).toObject()
                               .value(QStringLiteral("animation")).toObject()
                               .value(QStringLiteral("id")));
    } else if (contentType == QStringLiteral("messageVideoNote")) {
        fileId = jsonInt64(content.value(QStringLiteral("video_note")).toObject()
                               .value(QStringLiteral("video")).toObject()
                               .value(QStringLiteral("id")));
    }

    auto *item = new QListWidgetItem(QStringLiteral("%1  %2\n%3").arg(sender, time, body));
    item->setData(Qt::UserRole, QVariant::fromValue<qlonglong>(messageId));
    item->setData(MediaFileIdRole, QVariant::fromValue<qlonglong>(fileId));
    item->setTextAlignment(outgoing ? (Qt::AlignRight | Qt::AlignVCenter)
                                    : (Qt::AlignLeft | Qt::AlignVCenter));
    item->setSizeHint(QSize(0, contentType == QStringLiteral("messagePhoto") ? 140 : 52));
    if (fileId > 0 && contentType != QStringLiteral("messagePhoto")) {
        item->setToolTip(QStringLiteral("Double-click to download and open"));
    }
    if (prepend) {
        messageList_->insertItem(0, item);
    } else {
        messageList_->addItem(item);
        messageList_->scrollToBottom();
    }

    if (fileId > 0) {
        const QString mediaKey = activeAccountId_ + QLatin1Char(':') + QString::number(fileId);
        const QString cachedPath = mediaFilePaths_.value(mediaKey);
        if (!cachedPath.isEmpty()) {
            const QPixmap preview(cachedPath);
            if (!preview.isNull()) {
                item->setIcon(QIcon(preview.scaled(180, 120, Qt::KeepAspectRatio,
                                                   Qt::SmoothTransformation)));
            }
        } else if (contentType == QStringLiteral("messagePhoto")
                   && !requestedMediaFiles_.contains(mediaKey)) {
            requestedMediaFiles_.insert(mediaKey);
            if (auto *client = sessionsByAccount_.value(activeAccountId_, nullptr)) {
                client->downloadFile(static_cast<qint32>(fileId));
            }
        }
    }
}

void MainWindow::loadOlderMessages() {
    if (historyLoading_ || !historyHasMore_ || activeChatId_ == 0 || messageList_->count() == 0) {
        return;
    }
    const qint64 oldestMessageId = jsonInt64(messageList_->item(0)->data(Qt::UserRole));
    if (oldestMessageId <= 0) {
        loadOlderButton_->setEnabled(false);
        return;
    }
    auto *client = sessionsByAccount_.value(activeAccountId_, nullptr);
    if (!client) {
        return;
    }
    historyLoading_ = true;
    loadOlderButton_->setEnabled(false);
    loadOlderButton_->setText(QStringLiteral("Loading…"));
    client->requestChatHistory(activeChatId_, oldestMessageId);
}

void MainWindow::applyChatPosition(qint64 chatId, const QJsonObject &position) {
    const QString listType = position.value(QStringLiteral("list")).toObject()
        .value(QStringLiteral("@type")).toString();
    if (listType != QStringLiteral("chatListMain")) {
        return;
    }
    const double order = position.value(QStringLiteral("order")).toDouble();
    for (int i = 0; i < chatList_->count(); ++i) {
        QListWidgetItem *item = chatList_->item(i);
        if (jsonInt64(item->data(ChatIdRole)) == chatId) {
            if (order == 0.0) {
                delete chatList_->takeItem(i);
            } else {
                item->setData(ChatOrderRole, order);
            }
            sortChatList();
            return;
        }
    }
}

void MainWindow::sortChatList() {
    std::vector<QListWidgetItem *> items;
    items.reserve(static_cast<size_t>(chatList_->count()));
    while (chatList_->count() > 0) {
        items.push_back(chatList_->takeItem(0));
    }
    std::stable_sort(items.begin(), items.end(), [](const QListWidgetItem *left,
                                                   const QListWidgetItem *right) {
        const double leftOrder = left->data(ChatOrderRole).toDouble();
        const double rightOrder = right->data(ChatOrderRole).toDouble();
        if (leftOrder != rightOrder) {
            return leftOrder > rightOrder;
        }
        return jsonInt64(left->data(ChatIdRole)) > jsonInt64(right->data(ChatIdRole));
    });
    for (QListWidgetItem *item : items) {
        chatList_->addItem(item);
    }
}

void MainWindow::attachFile() {
    if (activeChatId_ == 0) {
        return;
    }
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Attach a file"), QString(),
        QStringLiteral("Images and files (*);;Images (*.jpg *.jpeg *.png *.webp)"));
    if (path.isEmpty()) {
        return;
    }
    auto *client = sessionsByAccount_.value(activeAccountId_, nullptr);
    if (!client) {
        return;
    }
    client->sendLocalFile(activeChatId_, path);
}

void MainWindow::openAttachment(QListWidgetItem *item) {
    if (!item) {
        return;
    }
    const qint64 fileId = jsonInt64(item->data(MediaFileIdRole));
    if (fileId <= 0) {
        return;
    }
    const QString mediaKey = activeAccountId_ + QLatin1Char(':') + QString::number(fileId);
    const QString cachedPath = mediaFilePaths_.value(mediaKey);
    if (!cachedPath.isEmpty()) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(cachedPath));
        return;
    }

    pendingMediaOpen_.insert(mediaKey);
    if (!requestedMediaFiles_.contains(mediaKey)) {
        requestedMediaFiles_.insert(mediaKey);
        if (auto *client = sessionsByAccount_.value(activeAccountId_, nullptr)) {
            client->downloadFile(static_cast<qint32>(fileId));
        }
    }
    item->setToolTip(QStringLiteral("Downloading attachment…"));
}

void MainWindow::sendCurrentMessage() {
    if (activeChatId_ == 0) {
        return;
    }
    auto *client = sessionsByAccount_.value(activeAccountId_, nullptr);
    if (!client) {
        return;
    }
    const QString text = messageInput_->text();
    if (text.trimmed().isEmpty()) {
        return;
    }
    client->sendTextMessage(activeChatId_, text);
    messageInput_->clear();
}
