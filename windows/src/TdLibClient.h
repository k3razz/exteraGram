#pragma once

#include <QByteArray>
#include <QLibrary>
#include <QMutex>
#include <QObject>
#include <QString>
#include <QThread>

class QJsonObject;

struct TdLibConfiguration {
    QString libraryPath = QStringLiteral("tdjson");
    QString databaseDirectory;
    QString filesDirectory;
    QByteArray databaseEncryptionKey;
    qint32 apiId = 0;
    QString apiHash;
    QString applicationVersion = QStringLiteral("0.1.0");
};

class TdLibClient final : public QThread {
    Q_OBJECT

public:
    explicit TdLibClient(TdLibConfiguration configuration, QObject *parent = nullptr);
    ~TdLibClient() override;

    bool startClient(QString *error = nullptr);
    void sendPhoneNumber(const QString &phoneNumber);
    void submitCode(const QString &code);
    void submitPassword(const QString &password);
    void submitEmailAddress(const QString &email);
    void submitEmailCode(const QString &code);
    void registerUser(const QString &firstName, const QString &lastName);
    void requestCurrentUser();
    void loadMainChatList();
    void requestChatHistory(qint64 chatId, qint64 fromMessageId = 0);
    void sendTextMessage(qint64 chatId, const QString &text);
    void sendLocalFile(qint64 chatId, const QString &filePath);
    void downloadFile(qint32 fileId);
    void logOut();
    void closeClient();

    static bool isValidPhoneNumber(const QString &phoneNumber);
    static bool isValidAuthenticationCode(const QString &code);

signals:
    void authorizationStateChanged(const QString &state);
    void updateReceived(const QJsonObject &update);
    void currentUserReceived(const QJsonObject &user);
    void responseReceived(const QJsonObject &response);
    void errorOccurred(const QString &message);
    void clientClosed();

protected:
    void run() override;

private:
    using CreateFunction = void *(*)();
    using SendFunction = void (*)(void *, const char *);
    using ReceiveFunction = const char *(*)(void *, double);
    using DestroyFunction = void (*)(void *);

    void sendRequest(const QJsonObject &request);
    void sendTdlibParameters();
    static QJsonObject request(const QString &type);

    TdLibConfiguration configuration_;
    QLibrary library_;
    void *client_ = nullptr;
    SendFunction sendFunction_ = nullptr;
    QMutex clientMutex_;
    bool parametersSent_ = false;
};
