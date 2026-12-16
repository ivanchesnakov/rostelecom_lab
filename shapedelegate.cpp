#include "shapedelegate.h"
#include "graphicsitems.h"

#include <QApplication>
#include <QPainter>

static const int kIcon = 26;
static const int kGap  = 8;

ShapeCountDelegate::ShapeCountDelegate(int typeColumn, QObject *parent)
    : QStyledItemDelegate(parent), m_typeColumn(typeColumn) {}

int ShapeCountDelegate::iconsFor(int count)
{
    if (count <= 0)  return 0;
    if (count <= 3)  return 1;
    if (count <= 10) return 2;
    return 3;
}

void ShapeCountDelegate::paint(QPainter *p, const QStyleOptionViewItem &option,
                               const QModelIndex &index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    opt.text.clear();
    QStyle *st = opt.widget ? opt.widget->style() : QApplication::style();
    st->drawControl(QStyle::CE_ItemViewItem, &opt, p, opt.widget);   // фон/выделение

    const int n = iconsFor(index.data().toInt());
    if (n == 0) return;

    const QString type = index.sibling(index.row(), m_typeColumn).data().toString();
    const int total = n * kIcon + (n - 1) * kGap;
    qreal cx = opt.rect.center().x() - total / 2.0 + kIcon / 2.0;
    const qreal cy = opt.rect.center().y();

    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(QPen(Qt::black, 1.2));
    p->setBrush(shapeColor(type));
    const QPainterPath path = makeShapePath(type, kIcon, kIcon * 0.75, 6);
    for (int i = 0; i < n; ++i) {
        p->save();
        p->translate(cx, cy);
        p->drawPath(path);
        p->restore();
        cx += kIcon + kGap;
    }
    p->restore();
}

QSize ShapeCountDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const
{
    return QSize(3 * kIcon + 2 * kGap + 16, kIcon + 12);
}
