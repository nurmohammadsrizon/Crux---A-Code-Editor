#include "crux/mainwindow.h"
#include <QApplication>
#include <QFileInfo>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("Crux");
    app.setOrganizationName("Crux");
    app.setStyle("Fusion");
    QString workspace;
    QString file;
    if (argc > 1) {
        const QString argument = QString::fromLocal8Bit(argv[1]);
        const QFileInfo info(argument);
        if (info.isDir()) workspace = info.absoluteFilePath();
        else if (info.isFile()) { workspace = info.absolutePath(); file = info.absoluteFilePath(); }
    }
    crux::MainWindow window(workspace, file);
    window.show();
    return app.exec();
}
