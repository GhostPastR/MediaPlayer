#include "seekslider.h"

#include <QMouseEvent>
#include <QStyle>
#include <QStyleOptionSlider>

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
    // Полностью игнорируем движение мыши — перетаскивания нет.
    // Базовый класс тоже не зовём, чтобы он не начал drag.
    if (event->buttons() & Qt::LeftButton) {
        event->accept();
        return;
    }
    QSlider::mouseMoveEvent(event);
}
