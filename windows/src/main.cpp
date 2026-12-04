#include "MainWindow.h"

#include <QApplication>
#include <QCoreApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName("exteraGram");
    QCoreApplication::setOrganizationName("exteraGram");

    MainWindow window;
    window.show();
    return app.exec();
}
