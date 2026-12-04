#pragma once

#include <QMainWindow>
#include <QString>

class QListWidget;
class QLineEdit;
class QLabel;
class QMenu;
class AccountStore;
class WindowsSecretStore;

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void refreshAccountMenu();

    QListWidget *chatList_ = nullptr;
    QLineEdit *search_ = nullptr;
    QLabel *conversationTitle_ = nullptr;
    QLabel *accountStatus_ = nullptr;
    QMenu *accountsMenu_ = nullptr;
    AccountStore *accountStore_ = nullptr;
    WindowsSecretStore *secretStore_ = nullptr;
    QString dataDirectory_;
};
