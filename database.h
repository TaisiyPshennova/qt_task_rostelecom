#pragma once
#include <QList>
#include <QPair>
#include <QString>

// Запись о фигуре (то, что лежит в таблице shapes)
struct ShapeRec {
    int id = 0;
    QString type;      // "Ellipse" | "Rectangle" | "Polygon"
    double x = 0, y = 0;
    double w = 60, h = 40;
    int sides = 5;     // только для Polygon
};

// Весь доступ к БД собран здесь (слой "данные" отделён от интерфейса)
namespace Db {
bool open(const QString &path);
int  addShape(const ShapeRec &r);          // возвращает id или -1
bool removeShape(int id);                  // связи удаляются каскадом
bool addLink(int a, int b);
bool savePos(int id, double x, double y);
QList<ShapeRec> loadShapes();
QList<QPair<int, int>> loadLinks();
}
