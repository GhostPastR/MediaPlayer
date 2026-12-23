#include "removebuttondelegate.h"

#include <QApplication>
#include <QPainter>

const QSize SizeButton(32, 28);
const QColor ColorButton(231, 76, 60, 50);

constexpr int WidthNormal = 13;
constexpr int WidthMin = 11;
constexpr double WidthPress = 2.5;
constexpr double WidthNoPress = 2.;

QSize RemoveButtonDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const
{
    return SizeButton;
}

void RemoveButtonDelegate::setPressedRow(int row)
{
    pressedRow_ = row;
}

void RemoveButtonDelegate::paint(QPainter *p, const QStyleOptionViewItem &opt,
           const QModelIndex &idx) const
{
    QStyleOptionViewItem o = opt;
    initStyleOption(&o, idx);
    o.text.clear();

    // Убираем рамку фокуса
    o.state &= ~QStyle::State_HasFocus;

    // --- Фон ячейки (hover / selected) ---
    QStyle *style = o.widget ? o.widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &o, p, o.widget);

    // --- Состояние нажатия ---
    bool pressed = pressedRow_ == idx.row();

    // Цвет крестика: красный, при нажатии — темнее и с лёгким «провалом»
    QColor crossColor = pressed ? QColor("#c0392b") : QColor("#e74c3c");
    // При нажатии немного уменьшаем крестик — эффект «вдавливания»
    int s = pressed ? WidthMin : WidthNormal;

    QRect r = o.rect;
    QRect icon(r.center().x() - s/2, r.center().y() - s/2, s, s);

    // Опционально: мягкий круглый фон под крестиком при hover/нажатии
    if (pressed) {
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(Qt::NoPen);
        p->setBrush(ColorButton);   // полупрозрачный красный
        p->drawEllipse(r.center(), WidthMin, WidthMin);
        p->restore();
    }

    // Сам крестик
    QPen pen(crossColor, pressed ? WidthPress : WidthNoPress, Qt::SolidLine, Qt::RoundCap);
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(pen);
    p->drawLine(icon.topLeft(),  icon.bottomRight());
    p->drawLine(icon.topRight(), icon.bottomLeft());
    p->restore();
}
