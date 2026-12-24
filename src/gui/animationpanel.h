#ifndef ANIMATIONPANEL_H
#define ANIMATIONPANEL_H

class QWidget;
class QTimer;
class QVBoxLayout;
class QPropertyAnimation;

class AnimationPanel final
{
public:
    AnimationPanel(QWidget *wControl, QWidget *parent);

    void init();
    void handlerEventFilter();
    void handlerResizeEvent();

    void enterFullScreen();
    void exitFullScreen();

private:
    QWidget *wControl_{};
    QWidget *parent_{};
    QVBoxLayout *mainLayout_{};
    QPropertyAnimation *controlAnim_{};
    QTimer *hideControlTimer_{};
    bool controlVisible_{};

    bool lowerZoneContainsCursor() const;
    bool controlUnderMouse() const;
    void slideInControl();
    void slideOutControl();
};

#endif // ANIMATIONPANEL_H
