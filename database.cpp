#include "database.h"
#include <QDebug>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

namespace Db {

bool open(const QString &path)
{
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(path);
    if (!db.open()) {
        qWarning() << "DB open error:" << db.lastError().text();
        return false;
    }
    QSqlQuery q;
    // Без этого SQLite НЕ выполняет ON DELETE CASCADE
    q.exec("PRAGMA foreign_keys = ON");

    const char *sql[] = {
        "CREATE TABLE IF NOT EXISTS shapes ("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " type TEXT NOT NULL,"
        " x REAL, y REAL, w REAL, h REAL,"
        " sides INTEGER DEFAULT 5)",

        "CREATE TABLE IF NOT EXISTS links ("
        " a INTEGER NOT NULL REFERENCES shapes(id) ON DELETE CASCADE,"
        " b INTEGER NOT NULL REFERENCES shapes(id) ON DELETE CASCADE,"
        " CHECK (a < b),"
        " PRIMARY KEY (a, b))",

        // Представление для таблицы пользователя: id, тип, связанные id, число фигур такого типа
        "CREATE VIEW IF NOT EXISTS shapes_view AS "
        "SELECT s.id AS id, s.type AS type,"
        " COALESCE((SELECT group_concat(CASE WHEN l.a = s.id THEN l.b ELSE l.a END, ', ')"
        "           FROM links l WHERE l.a = s.id OR l.b = s.id), '') AS links,"
        " (SELECT COUNT(*) FROM shapes t WHERE t.type = s.type) AS cnt "
        "FROM shapes s"
    };
    for (const char *s : sql) {
        if (!q.exec(QString::fromUtf8(s))) {
            qWarning() << "DB init error:" << q.lastError().text();
            return false;
        }
    }
    return true;
}

int addShape(const ShapeRec &r)
{
    QSqlQuery q;
    q.prepare("INSERT INTO shapes(type,x,y,w,h,sides) VALUES(?,?,?,?,?,?)");
    q.addBindValue(r.type);
    q.addBindValue(r.x);
    q.addBindValue(r.y);
    q.addBindValue(r.w);
    q.addBindValue(r.h);
    q.addBindValue(r.sides);
    if (!q.exec()) {
        qWarning() << q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toInt();
}

bool removeShape(int id)
{
    QSqlQuery q;
    q.prepare("DELETE FROM shapes WHERE id = ?");
    q.addBindValue(id);
    return q.exec();
}

bool addLink(int a, int b)
{
    if (a == b) return false;
    if (a > b) std::swap(a, b);
    QSqlQuery q;
    q.prepare("INSERT OR IGNORE INTO links(a,b) VALUES(?,?)");
    q.addBindValue(a);
    q.addBindValue(b);
    return q.exec();
}

bool savePos(int id, double x, double y)
{
    QSqlQuery q;
    q.prepare("UPDATE shapes SET x=?, y=? WHERE id=?");
    q.addBindValue(x);
    q.addBindValue(y);
    q.addBindValue(id);
    return q.exec();
}

QList<ShapeRec> loadShapes()
{
    QList<ShapeRec> res;
    QSqlQuery q("SELECT id,type,x,y,w,h,sides FROM shapes ORDER BY id");
    while (q.next()) {
        ShapeRec r;
        r.id = q.value(0).toInt();
        r.type = q.value(1).toString();
        r.x = q.value(2).toDouble();
        r.y = q.value(3).toDouble();
        r.w = q.value(4).toDouble();
        r.h = q.value(5).toDouble();
        r.sides = q.value(6).toInt();
        res << r;
    }
    return res;
}

QList<QPair<int, int>> loadLinks()
{
    QList<QPair<int, int>> res;
    QSqlQuery q("SELECT a,b FROM links");
    while (q.next())
        res << qMakePair(q.value(0).toInt(), q.value(1).toInt());
    return res;
}

} // namespace Db
