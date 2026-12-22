#include "seekslider.h"

#include <QMouseEvent>
#include <QStyle>
#include <QStyleOptionSlider>
#include <QToolTip>
#include <QLabel>
#include <QPainter>
#include <QDebug>

SeekSlider::SeekSlider(QWidget *parent) : QSlider(parent)
{
    setMouseTracking(true);
}

void SeekSlider::mousePressEvent(QMouseEvent *event)
{
    // Не левая кнопка — отдаём базовому классу как есть
    if (event->button() != Qt::LeftButton) {
        QSlider::mousePressEvent(event);
        return;
    }

    QStyleOptionSlider opt;
    initStyleOption(&opt);

    // Надёжное определение попадания в бегунок (учитывает реальную
    // геометрию хит-теста текущего стиля)
    const QStyle::SubControl sc = style()->hitTestComplexControl(
        QStyle::CC_Slider, &opt, event->pos(), this);

    if (sc == QStyle::SC_SliderHandle) {
        // Клик по бегунку — отдаём базовому классу, он начнёт drag
        QSlider::mousePressEvent(event);
        return;
    }

    // Клик по дорожке (или рядом) — ставим значение под курсор
    const QRect groove = style()->subControlRect(
        QStyle::CC_Slider, &opt, QStyle::SC_SliderGroove, this);
    const QRect handle = style()->subControlRect(
        QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle, this);

    // Защита от вырожденной геометрии (некоторые стили до первого показа
    // могут вернуть пустой QRect)
    if (groove.width() <= 0 || handle.width() <= 0) {
        QSlider::mousePressEvent(event);
        return;
    }

    // Для горизонтального слайдера. Вертикальный/инвертированный
    // здесь не поддерживается — для seek-слайдера это обычный случай.
    const int halfHandle = handle.width() / 2;
    const int pos = qBound(groove.left() + halfHandle,
                           event->pos().x(),
                           groove.right() - halfHandle);

    const int vl = QStyle::sliderValueFromPosition(
        minimum(), maximum(),
        pos - groove.left() - halfHandle,
        groove.width() - handle.width());

    if (vl != value()) {
        setValue(vl);
        emit clickedAt(vl);
    }

    event->accept();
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
    if (orientation() == Qt::Vertical) r = 1.0 - r;
    return minimum() + qRound(r * (maximum() - minimum()));
}
