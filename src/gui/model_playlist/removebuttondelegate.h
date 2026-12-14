#ifndef REMOVEBUTTONDELEGATE_H
#define REMOVEBUTTONDELEGATE_H

#include <QStyledItemDelegate>

class RemoveButtonDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override;
    void paint(QPainter *p, const QStyleOptionViewItem &opt,
               const QModelIndex &idx) const override;
    void setPressedRow(int row);
signals:
    void repaintNeeded();

private:
    mutable int pressedRow_ = -1;
};
#endif // REMOVEBUTTONDELEGATE_H
