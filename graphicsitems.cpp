#include "graphicsitems.h"

#include <QBrush>
#include <QGraphicsSimpleTextItem>
#include <QPen>
#include <QPolygonF>
#include <cmath>

QPainterPath makeShapePath(const QString &type, qreal w, qreal h, int sides)
{
    QPainterPath p;
    const QRectF r(-w / 2, -h / 2, w, h);
    if (type == ShapeType::Ellipse) {
        p.addEllipse(r);
    } else if (type == ShapeType::Rect) {
        p.addRect(r);
    } else {
        const qreal pi = 3.14159265358979323846;
        sides = qMax(3, sides);
        QPolygonF poly;
        for (int k = 0; k < sides; ++k) {
            const qreal a = -pi / 2 + 2 * pi * k / sides;
            poly << QPointF(w / 2 * std::cos(a), h / 2 * std::sin(a));
        }
        p.addPolygon(poly);
        p.closeSubpath();
    }
    return p;
}

QColor shapeColor(const QString &type)
{
    if (type == ShapeType::Ellipse) return QColor(120, 190, 255);
    if (type == ShapeType::Rect)    return QColor(255, 200, 110);
    return QColor(150, 220, 150);
}

// ---------------- ShapeItem ----------------

ShapeItem::ShapeItem(const ShapeRecord &r)
    : m_id(r.id), m_type(r.type)
{
    setPath(makeShapePath(r.type, r.width, r.height, r.sides));
    setBrush(shapeColor(r.type));
    setPen(QPen(Qt::black, 1.5));
    setPos(r.pos);
    savedPos = r.pos;
    setZValue(1);
    setFlags(ItemIsMovable | ItemIsSelectable | ItemSendsGeometryChanges);
    setToolTip(QObject::tr("№%1, %2").arg(r.id).arg(r.type));

    auto *label = new QGraphicsSimpleTextItem(QString::number(r.id), this);
    label->setBrush(Qt::black);
    label->setAcceptedMouseButtons(Qt::NoButton);
    label->setPos(-label->boundingRect().width() / 2, -label->boundingRect().height() / 2);
}

ShapeItem::~ShapeItem()
{
    // Удаление фигуры автоматически удаляет все её связи (линии).
    const auto copy = m_links;
    for (LinkItem *l : copy)
        delete l;
}

QVariant ShapeItem::itemChange(GraphicsItemChange change, const QVariant &value)
{
    if (change == ItemPositionHasChanged)
        for (LinkItem *l : qAsConst(m_links))
            l->updateLine();
    return QGraphicsPathItem::itemChange(change, value);
}

// ---------------- LinkItem ----------------

LinkItem::LinkItem(ShapeItem *a, ShapeItem *b) : m_a(a), m_b(b)
{
    setPen(QPen(Qt::darkGray, 2));
    setZValue(0);
    m_a->addLink(this);
    m_b->addLink(this);
    updateLine();
}

LinkItem::~LinkItem()
{
    m_a->removeLink(this);
    m_b->removeLink(this);
}

void LinkItem::updateLine()
{
    setLine(QLineF(m_a->pos(), m_b->pos()));
}

// ---------------- GraphScene ----------------

void GraphScene::mouseReleaseEvent(QGraphicsSceneMouseEvent *e)
{
    QGraphicsScene::mouseReleaseEvent(e);
    const auto sel = selectedItems();
    for (QGraphicsItem *it : sel) {
        if (it->type() != ShapeItem::Type) continue;
        auto *s = static_cast<ShapeItem *>(it);
        if (s->pos() != s->savedPos) {
            s->savedPos = s->pos();
            emit shapeMoved(s->id(), s->pos());
        }
    }
}
