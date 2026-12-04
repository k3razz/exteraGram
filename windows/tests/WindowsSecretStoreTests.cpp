#ifdef NDEBUG
#undef NDEBUG
#endif
#include "WindowsSecretStore.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include <cassert>

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
#ifdef Q_OS_WIN
    QTemporaryDir directory;
    assert(directory.isValid());
    WindowsSecretStore store(directory.path());
    const QString accountId = QStringLiteral("account-1");
    const QByteArray original("test-database-key-material");
    QString error;

    assert(store.storeSecret(accountId, original, &error));
    const auto files = QDir(directory.path()).entryList({QStringLiteral("*.dpapi")}, QDir::Files);
    assert(files.size() == 1);

    QFile encryptedFile(QDir(directory.path()).filePath(files.first()));
    assert(encryptedFile.open(QIODevice::ReadOnly));
    assert(encryptedFile.readAll() != original);
    encryptedFile.close();

    QByteArray restored;
    assert(store.loadSecret(accountId, &restored, &error));
    assert(restored == original);
    assert(store.deleteSecret(accountId, &error));
    assert(!store.loadSecret(accountId, &restored, &error));
#else
    WindowsSecretStore store(QStringLiteral("unused"));
    QByteArray restored;
    QString error;
    assert(!store.loadSecret(QStringLiteral("account-1"), &restored, &error));
#endif
    return 0;
}
