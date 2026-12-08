#include <QApplication>
#include <QStandardPaths>
#include <QDir>
#include <QMessageBox>
#include "database.h"
#include "mainwindow.h"

int main(int argc, char *argv[])
{
#ifdef Q_OS_MAC
    // Режим слоёв нужен старому Qt 5.14.2 на современных macOS.
    qputenv("QT_MAC_WANTS_LAYER", "1");
#endif
    QApplication app(argc, argv);
    app.setApplicationName("FiguresLab");
    app.setOrganizationName("StudentLab");
    QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!QDir().mkpath(folder)) {
        QMessageBox::critical(nullptr, "Ошибка", "Не удалось создать папку базы данных.");
        return 1;
    }
    Database database;
    if (!database.open(folder + "/figures.sqlite")) {
        QMessageBox::critical(nullptr, "Ошибка SQLite", database.error());
        return 1;
    }
    MainWindow window(&database);
    window.show();
    return app.exec();
}
