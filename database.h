#pragma once
#include <QList>
#include <QPair>
#include <QPointF>
#include <QString>

// Запись о фигуре (основные параметры, без вычисляемых полей).
struct ShapeRecord {
    int     id = 0;
    QString type;
    double  width = 0;
    double  height = 0;
    int     sides = 0;     // только для многоугольника
    QPointF pos;
};

// Тонкая обёртка над SQLite. Таблицы:
//   shapes(id, type, width, height, sides, x, y, links, type_count)
//   links(a, b)  -- связи, ON DELETE CASCADE
class Database
{
public:
    static bool    open(const QString &path = QString());
    static QString lastError();

    static int  addShape(const QString &type, double w, double h, int sides, const QPointF &pos);
    static bool removeShape(int id);                 // физическое удаление + связей
    static bool addLink(int a, int b);               // false, если связь уже есть
    static bool updatePos(int id, const QPointF &p);

    static QList<ShapeRecord>      shapes();
    static QList<QPair<int, int>>  links();

    // Пересчитывает вычисляемые поля: links (список связанных id)
    // и type_count (общее число фигур такого типа).
    static void refreshDerived();
};
