#ifndef AUDIOSLIDER_H
#define AUDIOSLIDER_H

#include <QSlider>

class QMouseEvent;

class AudioSlider : public QSlider
{
    Q_OBJECT
public:
    explicit AudioSlider(QWidget *parent = nullptr);

signals:
    void clickedAt(int value);

protected:
    void mousePressEvent(QMouseEvent *event) override;
};
#endif // AUDIOSLIDER_H
