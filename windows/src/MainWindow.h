#pragma once

#include <QHash>
#include <QSet>
#include <QMainWindow>
#include <QString>
#include <QVector>

class QListWidget;
class QLineEdit;
class QPushButton;
class QJsonObject;
class QListWidgetItem;
class QLabel;
class QMenu;
class AccountStore;
class WindowsSecretStore;
class TdLibClient;

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void refreshAccountMenu();
    void restoreSavedSessions();
    void attachSession(const QString &accountId, TdLibClient *client, bool alreadyAuthorized = false);
    void loadChatsForActiveAccount();
    void handleTdUpdate(const QString &accountId, const QJsonObject &update);
    void handleTdResponse(const QString &accountId, const QJsonObject &response);
    void openChat(QListWidgetItem *item);
    void appendMessage(const QJsonObject &message);
    void sendCurrentMessage();
    void attachFile();
    void openAttachment(QListWidgetItem *item);

    QListWidget *chatList_ = nullptr;
    QLineEdit *search_ = nullptr;
    QLabel *conversationTitle_ = nullptr;
    QLabel *accountStatus_ = nullptr;
    QListWidget *messageList_ = nullptr;
    QLineEdit *messageInput_ = nullptr;
    QPushButton *sendButton_ = nullptr;
    QPushButton *attachButton_ = nullptr;
    QMenu *accountsMenu_ = nullptr;
    AccountStore *accountStore_ = nullptr;
    WindowsSecretStore *secretStore_ = nullptr;
    QString dataDirectory_;
    QVector<TdLibClient *> sessions_;
    QHash<QString, TdLibClient *> sessionsByAccount_;
    QString activeAccountId_;
    QSet<QString> authorizedSessions_;
    QHash<QString, QString> mediaFilePaths_;
    QSet<QString> requestedMediaFiles_;
    qint64 activeChatId_ = 0;
};
