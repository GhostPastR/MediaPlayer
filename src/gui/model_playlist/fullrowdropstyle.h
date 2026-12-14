#ifndef FULLROWDROPSTYLE_H
#define FULLROWDROPSTYLE_H

#include <QProxyStyle>
#include <QPainter>
#include <QTableView>
#include <QAbstractItemView>

class FullRowDropStyle : public QProxyStyle {
public:
    using QProxyStyle::QProxyStyle;

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option,
                       QPainter *painter, const QWidget *widget) const override;
};

#endif // FULLROWDROPSTYLE_H
