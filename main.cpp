#include "database.h"
#include "mainwindow.h"
#include <QApplication>
#include <QCoreApplication>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    if (!Db::open(QCoreApplication::applicationDirPath() + "/shapes.db")) {
        QMessageBox::critical(nullptr, "Ошибка", "Не удалось открыть базу данных SQLite.\n"
                                                  "Проверьте, что установлен драйвер QSQLITE.");
        return 1;
    }
    MainWindow w;
    w.show();
    return app.exec();
}
