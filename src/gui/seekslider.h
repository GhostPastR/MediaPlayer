#ifndef SEEKSLIDER_H
#define SEEKSLIDER_H

#include <QSlider>
#include <QMouseEvent>
#include <QStyle>

class SeekSlider : public QSlider
{
    Q_OBJECT
public:
    explicit SeekSlider(QWidget *parent = nullptr);

signals:
    void clickedAt(int value);
    void hoverValueChanged(const QPoint &sliderLocalPos, int value);
    void hoverLeft();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    int valueFromPos(const QPoint &pos) const;
};

#endif // SEEKSLIDER_H
