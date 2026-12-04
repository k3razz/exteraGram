#include "TdLibClient.h"

#include <QDir>
#include <QFileInfo>
#include <QImageReader>
#include <QMimeDatabase>
#include <QMimeType>
#include <QStringList>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMutexLocker>
#include <QLocale>
#include <QRegularExpression>
#include <QSysInfo>

#include <utility>

namespace {
void setError(QString *target, const QString &message) {
    if (target) {
        *target = message;
    }
}
}

TdLibClient::TdLibClient(TdLibConfiguration configuration, QObject *parent)
    : QThread(parent),
      configuration_(std::move(configuration)),
      library_(configuration_.libraryPath) {
}

TdLibClient::~TdLibClient() {
    closeClient();
    if (isRunning()) {
        requestInterruption();
        wait();
    }
    configuration_.databaseEncryptionKey.fill('\0');
    configuration_.databaseEncryptionKey.clear();
}

bool TdLibClient::startClient(QString *error) {
    if (isRunning()) {
        setError(error, QStringLiteral("TDLib client is already running"));
        return false;
    }
    if (configuration_.apiId <= 0 || configuration_.apiHash.trimmed().isEmpty()) {
        setError(error, QStringLiteral("A valid Telegram API ID and API hash are required"));
        return false;
    }
    if (configuration_.databaseDirectory.trimmed().isEmpty()
        || configuration_.filesDirectory.trimmed().isEmpty()) {
        setError(error, QStringLiteral("TDLib database and files directories are required"));
        return false;
    }
    if (configuration_.databaseEncryptionKey.isEmpty()) {
        setError(error, QStringLiteral("A database encryption key is required"));
        return false;
    }
    if (!QDir().mkpath(configuration_.databaseDirectory)
        || !QDir().mkpath(configuration_.filesDirectory)) {
        setError(error, QStringLiteral("Cannot create TDLib data directories"));
        return false;
    }
    parametersSent_ = false;
    start();
    return true;
}

void TdLibClient::sendPhoneNumber(const QString &phoneNumber) {
    if (!isValidPhoneNumber(phoneNumber)) {
        emit errorOccurred(QStringLiteral("Phone number must use international format, for example +1234567890"));
        return;
    }
    auto query = request(QStringLiteral("setAuthenticationPhoneNumber"));
    query.insert(QStringLiteral("phone_number"), phoneNumber.trimmed());
    sendRequest(query);
}

void TdLibClient::submitCode(const QString &code) {
    if (!isValidAuthenticationCode(code)) {
        emit errorOccurred(QStringLiteral("The authentication code format is invalid"));
        return;
    }
    auto query = request(QStringLiteral("checkAuthenticationCode"));
    query.insert(QStringLiteral("code"), code.trimmed());
    sendRequest(query);
}

void TdLibClient::submitPassword(const QString &password) {
    if (password.isEmpty()) {
        emit errorOccurred(QStringLiteral("Password cannot be empty"));
        return;
    }
    auto query = request(QStringLiteral("checkAuthenticationPassword"));
    query.insert(QStringLiteral("password"), password);
    sendRequest(query);
}

void TdLibClient::submitEmailAddress(const QString &email) {
    if (email.trimmed().isEmpty() || !email.contains(QLatin1Char('@'))) {
        emit errorOccurred(QStringLiteral("Enter a valid email address"));
        return;
    }
    auto query = request(QStringLiteral("setAuthenticationEmailAddress"));
    query.insert(QStringLiteral("email_address"), email.trimmed());
    sendRequest(query);
}

void TdLibClient::submitEmailCode(const QString &code) {
    if (code.trimmed().isEmpty()) {
        emit errorOccurred(QStringLiteral("Email authentication code cannot be empty"));
        return;
    }
    auto query = request(QStringLiteral("checkAuthenticationEmailCode"));
    QJsonObject emailCode;
    emailCode.insert(QStringLiteral("@type"), QStringLiteral("emailAddressAuthenticationCode"));
    emailCode.insert(QStringLiteral("code"), code.trimmed());
    query.insert(QStringLiteral("code"), emailCode);
    sendRequest(query);
}

void TdLibClient::registerUser(const QString &firstName, const QString &lastName) {
    if (firstName.trimmed().isEmpty()) {
        emit errorOccurred(QStringLiteral("First name is required to register this account"));
        return;
    }
    auto query = request(QStringLiteral("registerUser"));
    query.insert(QStringLiteral("first_name"), firstName.trimmed());
    query.insert(QStringLiteral("last_name"), lastName.trimmed());
    query.insert(QStringLiteral("disable_notification"), false);
    sendRequest(query);
}

void TdLibClient::requestCurrentUser() {
    sendRequest(request(QStringLiteral("getMe")));
}

void TdLibClient::loadMainChatList() {
    auto query = request(QStringLiteral("loadChats"));
    QJsonObject chatList;
    chatList.insert(QStringLiteral("@type"), QStringLiteral("chatListMain"));
    query.insert(QStringLiteral("chat_list"), chatList);
    query.insert(QStringLiteral("limit"), 100);
    query.insert(QStringLiteral("@extra"), QStringLiteral("load_chats"));
    sendRequest(query);
}

void TdLibClient::requestChatHistory(qint64 chatId, qint64 fromMessageId) {
    if (chatId == 0) {
        return;
    }
    auto query = request(QStringLiteral("getChatHistory"));
    query.insert(QStringLiteral("chat_id"), static_cast<double>(chatId));
    query.insert(QStringLiteral("from_message_id"), static_cast<double>(fromMessageId));
    query.insert(QStringLiteral("offset"), 0);
    query.insert(QStringLiteral("limit"), 50);
    query.insert(QStringLiteral("only_local"), false);
    query.insert(QStringLiteral("@extra"), QStringLiteral("history:%1:%2").arg(chatId).arg(fromMessageId));
    sendRequest(query);
}

void TdLibClient::sendTextMessage(qint64 chatId, const QString &text) {
    if (chatId == 0 || text.trimmed().isEmpty()) {
        return;
    }
    auto query = request(QStringLiteral("sendMessage"));
    query.insert(QStringLiteral("chat_id"), static_cast<double>(chatId));
    query.insert(QStringLiteral("topic_id"), QJsonValue(QJsonValue::Null));
    query.insert(QStringLiteral("reply_to"), QJsonValue(QJsonValue::Null));
    query.insert(QStringLiteral("options"), QJsonValue(QJsonValue::Null));
    query.insert(QStringLiteral("reply_markup"), QJsonValue(QJsonValue::Null));
    QJsonObject formattedText;
    formattedText.insert(QStringLiteral("@type"), QStringLiteral("formattedText"));
    formattedText.insert(QStringLiteral("text"), text);
    formattedText.insert(QStringLiteral("entities"), QJsonArray{});
    QJsonObject inputText;
    inputText.insert(QStringLiteral("@type"), QStringLiteral("inputMessageText"));
    inputText.insert(QStringLiteral("text"), formattedText);
    inputText.insert(QStringLiteral("clear_draft"), true);
    inputText.insert(QStringLiteral("link_preview_options"), QJsonValue(QJsonValue::Null));
    query.insert(QStringLiteral("input_message_content"), inputText);
    query.insert(QStringLiteral("@extra"), QStringLiteral("send:%1").arg(chatId));
    sendRequest(query);
}

void TdLibClient::sendLocalFile(qint64 chatId, const QString &filePath) {
    const QFileInfo fileInfo(filePath);
    if (chatId == 0 || !fileInfo.exists() || !fileInfo.isFile() || !fileInfo.isReadable()) {
        emit errorOccurred(QStringLiteral("The selected file cannot be read"));
        return;
    }

    const QString suffix = fileInfo.suffix().toLower();
    QImageReader imageReader(fileInfo.absoluteFilePath());
    const QSize imageSize = imageReader.size();
    const bool supportedPhoto = QStringList{
        QStringLiteral("jpg"), QStringLiteral("jpeg"), QStringLiteral("png"),
        QStringLiteral("webp")
    }.contains(suffix) && fileInfo.size() > 0
        && fileInfo.size() <= 10 * 1024 * 1024 && imageSize.isValid();
    const int imageWidth = imageSize.isValid() ? imageSize.width() : 0;
    const int imageHeight = imageSize.isValid() ? imageSize.height() : 0;

    QJsonObject inputFile;
    inputFile.insert(QStringLiteral("@type"), QStringLiteral("inputFileLocal"));
    inputFile.insert(QStringLiteral("path"), fileInfo.absoluteFilePath());

    QJsonObject inputContent;
    const QMimeType mimeType = QMimeDatabase().mimeTypeForFile(
        fileInfo.fileName(), QMimeDatabase::MatchExtension);
    const QString mimeName = mimeType.name();
    if (supportedPhoto) {
        inputContent.insert(QStringLiteral("@type"), QStringLiteral("inputMessagePhoto"));
        inputContent.insert(QStringLiteral("photo"), inputFile);
        inputContent.insert(QStringLiteral("thumbnail"), QJsonValue(QJsonValue::Null));
        inputContent.insert(QStringLiteral("added_sticker_file_ids"), QJsonArray{});
        inputContent.insert(QStringLiteral("width"), imageWidth);
        inputContent.insert(QStringLiteral("height"), imageHeight);
        inputContent.insert(QStringLiteral("caption"), QJsonValue(QJsonValue::Null));
        inputContent.insert(QStringLiteral("show_caption_above_media"), false);
        inputContent.insert(QStringLiteral("self_destruct_type"), QJsonValue(QJsonValue::Null));
        inputContent.insert(QStringLiteral("has_spoiler"), false);
    } else if (mimeName.startsWith(QStringLiteral("video/"))) {
        inputContent.insert(QStringLiteral("@type"), QStringLiteral("inputMessageVideo"));
        inputContent.insert(QStringLiteral("video"), inputFile);
        inputContent.insert(QStringLiteral("thumbnail"), QJsonValue(QJsonValue::Null));
        inputContent.insert(QStringLiteral("cover"), QJsonValue(QJsonValue::Null));
        inputContent.insert(QStringLiteral("start_timestamp"), 0);
        inputContent.insert(QStringLiteral("added_sticker_file_ids"), QJsonArray{});
        inputContent.insert(QStringLiteral("duration"), 0);
        inputContent.insert(QStringLiteral("width"), 0);
        inputContent.insert(QStringLiteral("height"), 0);
        inputContent.insert(QStringLiteral("supports_streaming"), true);
        inputContent.insert(QStringLiteral("caption"), QJsonValue(QJsonValue::Null));
        inputContent.insert(QStringLiteral("show_caption_above_media"), false);
        inputContent.insert(QStringLiteral("self_destruct_type"), QJsonValue(QJsonValue::Null));
        inputContent.insert(QStringLiteral("has_spoiler"), false);
    } else if (mimeName.startsWith(QStringLiteral("audio/"))) {
        inputContent.insert(QStringLiteral("@type"), QStringLiteral("inputMessageAudio"));
        inputContent.insert(QStringLiteral("audio"), inputFile);
        inputContent.insert(QStringLiteral("album_cover_thumbnail"), QJsonValue(QJsonValue::Null));
        inputContent.insert(QStringLiteral("duration"), 0);
        inputContent.insert(QStringLiteral("title"), fileInfo.completeBaseName().left(64));
        inputContent.insert(QStringLiteral("performer"), QString());
        inputContent.insert(QStringLiteral("caption"), QJsonValue(QJsonValue::Null));
    } else {
        inputContent.insert(QStringLiteral("@type"), QStringLiteral("inputMessageDocument"));
        inputContent.insert(QStringLiteral("document"), inputFile);
        inputContent.insert(QStringLiteral("thumbnail"), QJsonValue(QJsonValue::Null));
        inputContent.insert(QStringLiteral("disable_content_type_detection"), false);
        inputContent.insert(QStringLiteral("caption"), QJsonValue(QJsonValue::Null));
    }
    auto query = request(QStringLiteral("sendMessage"));
    query.insert(QStringLiteral("chat_id"), static_cast<double>(chatId));
    query.insert(QStringLiteral("topic_id"), QJsonValue(QJsonValue::Null));
    query.insert(QStringLiteral("reply_to"), QJsonValue(QJsonValue::Null));
    query.insert(QStringLiteral("options"), QJsonValue(QJsonValue::Null));
    query.insert(QStringLiteral("reply_markup"), QJsonValue(QJsonValue::Null));
    query.insert(QStringLiteral("input_message_content"), inputContent);
    query.insert(QStringLiteral("@extra"), QStringLiteral("send:%1").arg(chatId));
    sendRequest(query);
}

void TdLibClient::downloadFile(qint32 fileId) {
    if (fileId <= 0) {
        return;
    }
    auto query = request(QStringLiteral("downloadFile"));
    query.insert(QStringLiteral("file_id"), fileId);
    query.insert(QStringLiteral("priority"), 1);
    query.insert(QStringLiteral("offset"), 0);
    query.insert(QStringLiteral("limit"), 0);
    query.insert(QStringLiteral("synchronous"), false);
    sendRequest(query);
}

void TdLibClient::logOut() {
    sendRequest(request(QStringLiteral("logOut")));
}

void TdLibClient::closeClient() {
    if (isRunning()) {
        sendRequest(request(QStringLiteral("close")));
    }
}

bool TdLibClient::isValidPhoneNumber(const QString &phoneNumber) {
    static const QRegularExpression expression(QStringLiteral("^\\+[1-9][0-9]{4,14}$"));
    return expression.match(phoneNumber.trimmed()).hasMatch();
}

bool TdLibClient::isValidAuthenticationCode(const QString &code) {
    static const QRegularExpression expression(QStringLiteral("^[0-9]{3,10}$"));
    return expression.match(code.trimmed()).hasMatch();
}

void TdLibClient::run() {
    if (!library_.load()) {
        emit errorOccurred(QStringLiteral("Cannot load TDLib library '%1': %2")
                               .arg(configuration_.libraryPath, library_.errorString()));
        return;
    }

    const auto create = reinterpret_cast<CreateFunction>(library_.resolve("td_json_client_create"));
    sendFunction_ = reinterpret_cast<SendFunction>(library_.resolve("td_json_client_send"));
    const auto receive = reinterpret_cast<ReceiveFunction>(library_.resolve("td_json_client_receive"));
    const auto destroy = reinterpret_cast<DestroyFunction>(library_.resolve("td_json_client_destroy"));

    if (!create || !sendFunction_ || !receive || !destroy) {
        emit errorOccurred(QStringLiteral("TDLib library is missing one or more JSON client functions"));
        library_.unload();
        return;
    }

    {
        QMutexLocker lock(&clientMutex_);
        client_ = create();
    }
    if (!client_) {
        emit errorOccurred(QStringLiteral("TDLib could not create a client instance"));
        library_.unload();
        return;
    }

    sendRequest(request(QStringLiteral("getAuthorizationState")));
    bool closed = false;
    while (!isInterruptionRequested() && !closed) {
        const char *raw = receive(client_, 0.2);
        if (!raw) {
            continue;
        }
        const QJsonDocument document = QJsonDocument::fromJson(QByteArray(raw));
        if (!document.isObject()) {
            continue;
        }
        const QJsonObject update = document.object();
        const QString updateType = update.value(QStringLiteral("@type")).toString();
        if (updateType == QStringLiteral("updateAuthorizationState")) {
            const QJsonObject auth = update.value(QStringLiteral("authorization_state")).toObject();
            const QString state = auth.value(QStringLiteral("@type")).toString();
            emit authorizationStateChanged(state);
            if (state == QStringLiteral("authorizationStateWaitTdlibParameters")) {
                sendTdlibParameters();
            } else if (state == QStringLiteral("authorizationStateClosed")) {
                closed = true;
            }
        } else if (updateType == QStringLiteral("error")) {
            const QString message = QStringLiteral("Telegram error %1: %2")
                .arg(update.value(QStringLiteral("code")).toInt())
                .arg(update.value(QStringLiteral("message")).toString());
            emit errorOccurred(message);
        } else if (updateType == QStringLiteral("user")) {
            emit currentUserReceived(update);
        }
        if (update.contains(QStringLiteral("@extra"))) {
            emit responseReceived(update);
        }
        emit updateReceived(update);
    }

    void *finishedClient = nullptr;
    {
        QMutexLocker lock(&clientMutex_);
        finishedClient = client_;
        client_ = nullptr;
        sendFunction_ = nullptr;
    }
    if (finishedClient) {
        destroy(finishedClient);
    }
    library_.unload();
    emit clientClosed();
}

void TdLibClient::sendRequest(const QJsonObject &query) {
    const QByteArray json = QJsonDocument(query).toJson(QJsonDocument::Compact);
    QMutexLocker lock(&clientMutex_);
    if (client_ && sendFunction_) {
        sendFunction_(client_, json.constData());
    } else if (isRunning()) {
        emit errorOccurred(QStringLiteral("TDLib client is not ready to accept requests"));
    }
}

void TdLibClient::sendTdlibParameters() {
    if (parametersSent_) {
        return;
    }
    parametersSent_ = true;
    auto query = request(QStringLiteral("setTdlibParameters"));
    query.insert(QStringLiteral("use_test_dc"), false);
    query.insert(QStringLiteral("database_directory"), configuration_.databaseDirectory);
    query.insert(QStringLiteral("files_directory"), configuration_.filesDirectory);
    query.insert(QStringLiteral("use_file_database"), true);
    query.insert(QStringLiteral("use_chat_info_database"), true);
    query.insert(QStringLiteral("use_message_database"), true);
    query.insert(QStringLiteral("use_secret_chats"), true);
    query.insert(QStringLiteral("api_id"), configuration_.apiId);
    query.insert(QStringLiteral("api_hash"), configuration_.apiHash);
    configuration_.apiHash.fill(QChar());
    configuration_.apiHash.clear();
    query.insert(QStringLiteral("system_language_code"), QLocale().name().replace(QLatin1Char('_'), QLatin1Char('-')));
    query.insert(QStringLiteral("device_model"), QStringLiteral("Windows Desktop"));
    query.insert(QStringLiteral("system_version"), QSysInfo::prettyProductName());
    query.insert(QStringLiteral("application_version"), configuration_.applicationVersion);
    query.insert(QStringLiteral("database_encryption_key"),
                 QString::fromLatin1(configuration_.databaseEncryptionKey.toBase64()));
    configuration_.databaseEncryptionKey.fill('\0');
    configuration_.databaseEncryptionKey.clear();
    sendRequest(query);
}

QJsonObject TdLibClient::request(const QString &type) {
    QJsonObject object;
    object.insert(QStringLiteral("@type"), type);
    return object;
}
