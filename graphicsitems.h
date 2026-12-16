#pragma once
#include <QColor>
#include <QGraphicsPathItem>
#include <QGraphicsLineItem>
#include <QGraphicsScene>
#include <QList>
#include <QPainterPath>
#include "database.h"

namespace ShapeType {
inline const QString Ellipse = QStringLiteral("Эллипс");
inline const QString Rect    = QStringLiteral("Прямоугольник");
inline const QString Polygon = QStringLiteral("Многоугольник");
inline QStringList all() { return { Ellipse, Rect, Polygon }; }
}

// Контур фигуры с центром в (0,0). Используется и на сцене, и в делегате.
QPainterPath makeShapePath(const QString &type, qreal w, qreal h, int sides);
QColor       shapeColor(const QString &type);

class LinkItem;

class ShapeItem : public QGraphicsPathItem
{
public:
    enum { Type = UserType + 1 };
    explicit ShapeItem(const ShapeRecord &r);
    ~ShapeItem() override;

    int type() const override { return Type; }
    int id() const { return m_id; }
    const QString &shapeType() const { return m_type; }

    void addLink(LinkItem *l)    { m_links.append(l); }
    void removeLink(LinkItem *l) { m_links.removeAll(l); }

    QPointF savedPos;    // последняя позиция, записанная в БД

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;

private:
    int     m_id;
    QString m_type;
    QList<LinkItem *> m_links;
};

class LinkItem : public QGraphicsLineItem
{
public:
    LinkItem(ShapeItem *a, ShapeItem *b);
    ~LinkItem() override;
    void updateLine();

private:
    ShapeItem *m_a;
    ShapeItem *m_b;
};

// Сцена, которая сообщает о перемещении фигур мышью.
class GraphScene : public QGraphicsScene
{
    Q_OBJECT
public:
    using QGraphicsScene::QGraphicsScene;
signals:
    void shapeMoved(int id, const QPointF &pos);
protected:
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *e) override;
};
