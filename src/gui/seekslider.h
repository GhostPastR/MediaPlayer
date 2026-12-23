#ifndef SEEKSLIDER_H
#define SEEKSLIDER_H

#include "audioslider.h"


class SeekSlider : public AudioSlider
{
    Q_OBJECT
public:
    explicit SeekSlider(QWidget *parent = nullptr);

signals:
    void hoverValueChanged(const QPoint &sliderLocalPos, int value);
    void hoverLeft();

protected:
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    int valueFromPos(const QPoint &pos) const;
};

#endif // SEEKSLIDER_H
