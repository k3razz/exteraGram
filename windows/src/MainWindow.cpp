#include "MainWindow.h"

#include <QAction>
#include <QCoreApplication>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMenu>
#include <QMenuBar>
#include <QSettings>
#include <QSplitter>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("exteraGram");
    resize(1180, 760);
    setMinimumSize(820, 560);

    QCoreApplication::setOrganizationName("exteraGram");
    QCoreApplication::setApplicationName("exteraGram");
    QSettings settings;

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
                QListWidget { background: #17212b; border: none; outline: none; }
                QListWidget::item { color: #e6eaf0; padding: 10px; border-radius: 8px; }
                QListWidget::item:selected { background: #2b5278; }
                QFrame#conversationHeader { background: #17212b; border-bottom: 1px solid #263442; }
                QLabel#conversationTitle { color: #ffffff; font-size: 15px; font-weight: 600; }
                QLabel#emptyState { color: #8295a8; font-size: 14px; }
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
                QListWidget { background: #f4f6f8; border: none; outline: none; }
                QListWidget::item { color: #202b36; padding: 10px; border-radius: 8px; }
                QListWidget::item:selected { background: #dce8f3; }
                QFrame#conversationHeader { background: #ffffff; border-bottom: 1px solid #e1e6eb; }
                QLabel#conversationTitle { color: #202b36; font-size: 15px; font-weight: 600; }
                QLabel#emptyState { color: #7b8792; font-size: 14px; }
                QSplitter::handle { background: #e1e6eb; }
            )");
        }
    };
    applyTheme(darkThemeEnabled);
    connect(darkThemeAction, &QAction::toggled, this, [applyTheme](bool enabled) {
        applyTheme(enabled);
        QSettings().setValue("appearance/darkTheme", enabled);
    });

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

    search_ = new QLineEdit(sidebar);
    search_->setPlaceholderText("Search");
    sidebarLayout->addWidget(search_);

    chatList_ = new QListWidget(sidebar);
    chatList_->setObjectName("chatList");
    for (const auto &name : {"Saved Messages", "Telegram", "exteraGram News"}) {
        auto *item = new QListWidgetItem(name);
        item->setSizeHint(QSize(0, 58));
        chatList_->addItem(item);
    }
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

    auto *emptyState = new QLabel("Your messages will appear here");
    emptyState->setObjectName("emptyState");
    emptyState->setAlignment(Qt::AlignCenter);
    conversationLayout->addWidget(emptyState, 1);

    root->addWidget(sidebar);
    root->addWidget(conversation);
    root->setStretchFactor(0, 0);
    root->setStretchFactor(1, 1);
    root->setSizes({320, 860});
    setCentralWidget(root);

    connect(chatList_, &QListWidget::currentTextChanged,
            this, [this](const QString &name) {
                conversationTitle_->setText(name.isEmpty() ? "Select a chat" : name);
            });
    connect(search_, &QLineEdit::textChanged, this, [this](const QString &query) {
        for (int i = 0; i < chatList_->count(); ++i) {
            auto *item = chatList_->item(i);
            item->setHidden(!item->text().contains(query, Qt::CaseInsensitive));
        }
    });
}
