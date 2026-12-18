#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("TPU"));
    app.setApplicationName(QStringLiteral("MusicPlayer"));

    MainWindow window;
    window.show();
    return app.exec();
}
