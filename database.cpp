#include "database.h"
#include <QVariant>
#include <QStringList>
#include <QDir>
#include <QMap>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <algorithm>

static QString g_error;

QString Database::lastError() { return g_error; }

bool Database::open(const QString &pathIn)
{
    QString path = pathIn;
    if (path.isEmpty()) {
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(dir);
        path = dir + "/shapes.db";
    }

    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(path);
    if (!db.open()) {
        g_error = db.lastError().text();
        return false;
    }

    QSqlQuery q(db);
    q.exec("PRAGMA foreign_keys = ON");

    bool ok = q.exec(
        "CREATE TABLE IF NOT EXISTS shapes ("
        " id         INTEGER PRIMARY KEY AUTOINCREMENT,"
        " type       TEXT    NOT NULL,"
        " width      REAL    NOT NULL,"
        " height     REAL    NOT NULL,"
        " sides      INTEGER NOT NULL DEFAULT 0,"
        " x          REAL    NOT NULL DEFAULT 0,"
        " y          REAL    NOT NULL DEFAULT 0,"
        " links      TEXT    NOT NULL DEFAULT '',"
        " type_count INTEGER NOT NULL DEFAULT 0)");
    ok = ok && q.exec(
        "CREATE TABLE IF NOT EXISTS links ("
        " a INTEGER NOT NULL REFERENCES shapes(id) ON DELETE CASCADE,"
        " b INTEGER NOT NULL REFERENCES shapes(id) ON DELETE CASCADE,"
        " PRIMARY KEY (a, b),"
        " CHECK (a < b))");
    if (!ok) {
        g_error = q.lastError().text();
        return false;
    }
    refreshDerived();
    return true;
}

int Database::addShape(const QString &type, double w, double h, int sides, const QPointF &pos)
{
    QSqlQuery q;
    q.prepare("INSERT INTO shapes(type, width, height, sides, x, y) VALUES(?,?,?,?,?,?)");
    q.addBindValue(type);
    q.addBindValue(w);
    q.addBindValue(h);
    q.addBindValue(sides);
    q.addBindValue(pos.x());
    q.addBindValue(pos.y());
    if (!q.exec()) {
        g_error = q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toInt();
}

bool Database::removeShape(int id)
{
    QSqlDatabase db = QSqlDatabase::database();
    db.transaction();
    QSqlQuery q(db);
    q.prepare("DELETE FROM links WHERE a=? OR b=?");   // дублирует каскад на случай FK=OFF
    q.addBindValue(id);
    q.addBindValue(id);
    bool ok = q.exec();
    QSqlQuery d(db);
    d.prepare("DELETE FROM shapes WHERE id=?");
    d.addBindValue(id);
    ok = ok && d.exec();
    if (ok) db.commit(); else { g_error = d.lastError().text(); db.rollback(); }
    return ok;
}

bool Database::addLink(int a, int b)
{
    if (a == b) return false;
    if (a > b) std::swap(a, b);
    QSqlQuery q;
    q.prepare("INSERT OR IGNORE INTO links(a, b) VALUES(?,?)");
    q.addBindValue(a);
    q.addBindValue(b);
    return q.exec() && q.numRowsAffected() > 0;
}

bool Database::updatePos(int id, const QPointF &p)
{
    QSqlQuery q;
    q.prepare("UPDATE shapes SET x=?, y=? WHERE id=?");
    q.addBindValue(p.x());
    q.addBindValue(p.y());
    q.addBindValue(id);
    return q.exec();
}

QList<ShapeRecord> Database::shapes()
{
    QList<ShapeRecord> res;
    QSqlQuery q("SELECT id, type, width, height, sides, x, y FROM shapes ORDER BY id");
    while (q.next()) {
        ShapeRecord r;
        r.id     = q.value(0).toInt();
        r.type   = q.value(1).toString();
        r.width  = q.value(2).toDouble();
        r.height = q.value(3).toDouble();
        r.sides  = q.value(4).toInt();
        r.pos    = QPointF(q.value(5).toDouble(), q.value(6).toDouble());
        res << r;
    }
    return res;
}

QList<QPair<int, int>> Database::links()
{
    QList<QPair<int, int>> res;
    QSqlQuery q("SELECT a, b FROM links");
    while (q.next())
        res << qMakePair(q.value(0).toInt(), q.value(1).toInt());
    return res;
}

void Database::refreshDerived()
{
    QSqlDatabase db = QSqlDatabase::database();
    db.transaction();

    QSqlQuery q(db);
    q.exec("UPDATE shapes SET type_count = "
           "(SELECT COUNT(*) FROM shapes s WHERE s.type = shapes.type)");

    QMap<int, QList<int>> adj;
    q.exec("SELECT id FROM shapes");
    while (q.next()) adj[q.value(0).toInt()];

    QSqlQuery ql(db);
    ql.exec("SELECT a, b FROM links");
    while (ql.next()) {
        const int a = ql.value(0).toInt(), b = ql.value(1).toInt();
        adj[a].append(b);
        adj[b].append(a);
    }

    QSqlQuery u(db);
    u.prepare("UPDATE shapes SET links = ? WHERE id = ?");
    for (auto it = adj.begin(); it != adj.end(); ++it) {
        QList<int> v = it.value();
        std::sort(v.begin(), v.end());
        QStringList s;
        for (int x : v) s << QString::number(x);
        u.addBindValue(s.join(","));
        u.addBindValue(it.key());
        u.exec();
    }
    db.commit();
}
