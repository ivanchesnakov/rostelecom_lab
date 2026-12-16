#pragma once
#include <QStyledItemDelegate>

// Рисует в ячейке "количество фигур типа":
//   1..3  -> одна фигура, 4..10 -> две, >10 -> три.
class ShapeCountDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit ShapeCountDelegate(int typeColumn, QObject *parent = nullptr);

    void  paint(QPainter *painter, const QStyleOptionViewItem &option,
                const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;

    static int iconsFor(int count);

private:
    int m_typeColumn;
};
