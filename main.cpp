#include <QApplication>
#include <QMessageBox>
#include "mainwindow.h"
#include "database.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    if (!Database::open()) {
        QMessageBox::critical(nullptr, QObject::tr("Ошибка"),
                              QObject::tr("Не удалось открыть базу данных SQLite:\n%1")
                                  .arg(Database::lastError()));
        return 1;
    }

    MainWindow w;
    w.resize(1200, 750);
    w.show();
    return app.exec();
}
