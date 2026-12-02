#include "seekslider.h"

#include <QStyleOptionSlider>
#include <QDebug>

void SeekSlider::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        QStyleOptionSlider opt;
        initStyleOption(&opt);

        // Геометрия дорожки и бегунка — как их рисует текущий стиль
        QRect groove = style()->subControlRect(QStyle::CC_Slider, &opt,
                                               QStyle::SC_SliderGroove, this);
        QRect handle = style()->subControlRect(QStyle::CC_Slider, &opt,
                                               QStyle::SC_SliderHandle, this);

        int halfHandle = handle.width() / 2;

        // Курсор -> позиция внутри дорожки (ограничиваем с учётом половины бегунка)
        int pos = event->pos().x();
        pos = qBound(groove.left() + halfHandle, pos, groove.right() - halfHandle);

        // Значение: центр бегунка должен оказаться под мышью
        int value = QStyle::sliderValueFromPosition(minimum(), maximum(),
                        pos - groove.left() - halfHandle,
                        groove.width() - handle.width());

        setValue(value);
        emit clickedAt(value);
        event->accept();
        return;
    }
    QSlider::mousePressEvent(event);

//    if (event->button() == Qt::LeftButton) {
//        QStyleOptionSlider opt;
//        opt.initFrom(this);                    // инициализация базовыми параметрами виджета
//        opt.orientation = orientation();       // ориентация слайдера
//        opt.minimum = minimum();               // минимум
//        opt.maximum = maximum();               // максимум
//        opt.sliderPosition = sliderPosition(); // текущая позиция ползунка
//        opt.sliderValue = value();             // текущее значение

//        QRect groove = style()->subControlRect(QStyle::CC_Slider, &opt,
//                                               QStyle::SC_SliderGroove, this);
//        int span = groove.width();
//        int pos = event->pos().x() - groove.x();
//        // Ограничиваем pos, чтобы не выйти за пределы
//        pos = qBound(0, pos, span);
//        int value = QStyle::sliderValueFromPosition(minimum(), maximum(), pos, span);
//        setValue(value);
//        emit clickedAt(value);
//        event->accept();
//        return;
//    }
//    QSlider::mousePressEvent(event);
}
