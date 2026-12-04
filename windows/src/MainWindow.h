#pragma once

#include <QMainWindow>

class QListWidget;
class QLineEdit;
class QLabel;

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    QListWidget *chatList_ = nullptr;
    QLineEdit *search_ = nullptr;
    QLabel *conversationTitle_ = nullptr;
};
