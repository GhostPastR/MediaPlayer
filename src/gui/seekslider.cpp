#include "seekslider.h"

#include <QMouseEvent>
#include <QStyle>
#include <QStyleOptionSlider>

SeekSlider::SeekSlider(QWidget *parent) : AudioSlider(parent)
{
    setMouseTracking(true);
}

void SeekSlider::mouseMoveEvent(QMouseEvent *event)
{      
    emit hoverValueChanged(event->pos(), valueFromPos(event->pos()));
    // Полностью игнорируем движение мыши — перетаскивания нет.
    // Базовый класс тоже не зовём, чтобы он не начал drag.
    if (event->buttons() & Qt::LeftButton) {
        event->accept();
        return;
    }
    QSlider::mouseMoveEvent(event);
}

void SeekSlider::leaveEvent(QEvent *event)
{
    emit hoverLeft();
    QSlider::leaveEvent(event);
}

int SeekSlider::valueFromPos(const QPoint &pos) const
{
    QStyleOptionSlider opt;
    initStyleOption(&opt);
    QRect groove = style()->subControlRect(
        QStyle::CC_Slider, &opt, QStyle::SC_SliderGroove, this);
    QRect handle = style()->subControlRect(
        QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle, this);
    int span = (orientation() == Qt::Horizontal)
                   ? groove.width()  - handle.width()
                   : groove.height() - handle.height();
    int p = (orientation() == Qt::Horizontal)
                ? (pos.x() - groove.x() - handle.width() / 2)
                : (pos.y() - groove.y() - handle.height() / 2);
    double r = span > 0 ? qBound(0.0, double(p) / span, 1.0) : 0.0;
    if (orientation() == Qt::Vertical){
        r = 1.0 - r;
    }
    return minimum() + qRound(r * (maximum() - minimum()));
}
