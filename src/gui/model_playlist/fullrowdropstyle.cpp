#include "fullrowdropstyle.h"

const QColor ColorLine = QColor("#ffffff");

void FullRowDropStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option,
                                     QPainter *painter, const QWidget *widget) const
{
    // Перехватываем только индикатор вставки
    if (element != QStyle::PE_IndicatorItemViewItemDrop) {
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    }

    // Если это не таблица — рисуем как обычно
    const auto *view = qobject_cast<const QAbstractItemView *>(widget);
    if (!view || option->rect.isNull()) {
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    }

    // Рисуем линию на всю ширину viewport
    painter->save();
    QPen pen(ColorLine, 2);
    painter->setPen(pen);

    // Определяем, куда именно вставляется строка (верх или низ ячейки)
    int y = option->rect.top();
    if (option->rect.height() > 0) {
        // Если курсор ниже середины — рисуем линию снизу
        // (это упрощённая логика, для точности можно сравнивать с currentIndex)
        y = option->rect.bottom();
    }

    // Линия от левого до правого края viewport
    painter->drawLine(0, y, view->viewport()->width(), y);
    painter->restore();
}
