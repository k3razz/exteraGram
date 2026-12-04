#include "AccountStore.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir directory;
    assert(directory.isValid());

    const QString path = directory.filePath(QStringLiteral("nested/accounts.json"));
    AccountStore store(path);
    QString error;

    assert(store.load(&error));
    assert(store.accounts().isEmpty());

    const AccountInfo first{QStringLiteral("account-1"), QStringLiteral("First"),
                            QStringLiteral("+100000000"), QStringLiteral("1001")};
    const AccountInfo second{QStringLiteral("account-2"), QStringLiteral("Second"),
                             QStringLiteral("+200000000"), QStringLiteral("2002")};

    assert(store.addAccount(first, &error));
    assert(store.activeAccountId() == first.id);
    assert(store.addAccount(second, &error));
    assert(store.accounts().size() == 2);
    assert(!store.addAccount(first, &error));
    assert(store.setActiveAccount(second.id, &error));
    assert(store.activeAccountId() == second.id);

    AccountStore reloaded(path);
    assert(reloaded.load(&error));
    assert(reloaded.accounts().size() == 2);
    assert(reloaded.activeAccountId() == second.id);

    assert(reloaded.removeAccount(second.id, &error));
    assert(reloaded.activeAccountId() == first.id);
    assert(reloaded.accounts().size() == 1);

    const QString corruptPath = directory.filePath(QStringLiteral("corrupt.json"));
    QFile corrupt(corruptPath);
    assert(corrupt.open(QIODevice::WriteOnly));
    corrupt.write("{not-json");
    corrupt.close();
    AccountStore corruptStore(corruptPath);
    assert(!corruptStore.load(&error));

    const QString invalidPath = directory.filePath(QStringLiteral("invalid.json"));
    QFile invalid(invalidPath);
    assert(invalid.open(QIODevice::WriteOnly));
    invalid.write(R"({"version":1,"activeAccountId":"","accounts":[{"id":"","displayName":""}]})");
    invalid.close();
    AccountStore invalidStore(invalidPath);
    assert(!invalidStore.load(&error));

    return 0;
}
