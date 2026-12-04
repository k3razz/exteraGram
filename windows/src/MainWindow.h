#pragma once

#include <QMainWindow>
#include <QString>
#include <QVector>

class QListWidget;
class QLineEdit;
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

    QListWidget *chatList_ = nullptr;
    QLineEdit *search_ = nullptr;
    QLabel *conversationTitle_ = nullptr;
    QLabel *accountStatus_ = nullptr;
    QMenu *accountsMenu_ = nullptr;
    AccountStore *accountStore_ = nullptr;
    WindowsSecretStore *secretStore_ = nullptr;
    QString dataDirectory_;
    QVector<TdLibClient *> sessions_;
};
