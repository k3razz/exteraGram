#ifdef NDEBUG
#undef NDEBUG
#endif
#include "TdLibClient.h"

#include <QCoreApplication>

#include <cassert>

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);

    assert(TdLibClient::isValidPhoneNumber(QStringLiteral("+1234567890")));
    assert(TdLibClient::isValidPhoneNumber(QStringLiteral("+380501234567")));
    assert(!TdLibClient::isValidPhoneNumber(QStringLiteral("380501234567")));
    assert(!TdLibClient::isValidPhoneNumber(QStringLiteral("+0123456789")));
    assert(!TdLibClient::isValidPhoneNumber(QStringLiteral("+123")));
    assert(!TdLibClient::isValidPhoneNumber(QStringLiteral("+12345678901234567")));

    assert(TdLibClient::isValidAuthenticationCode(QStringLiteral("12345")));
    assert(!TdLibClient::isValidAuthenticationCode(QStringLiteral("12")));
    assert(!TdLibClient::isValidAuthenticationCode(QStringLiteral("1234a")));
    assert(!TdLibClient::isValidAuthenticationCode(QStringLiteral("12345678901")));

    TdLibConfiguration config;
    config.apiId = 0;
    config.apiHash.clear();
    config.databaseDirectory = QStringLiteral("unused-db");
    config.filesDirectory = QStringLiteral("unused-files");
    TdLibClient client(config);
    QString error;
    assert(!client.startClient(&error));
    assert(!error.isEmpty());

    return 0;
}
