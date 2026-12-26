#include "animationpanel.h"
#include <QWidget>
#include <QTimer>
#include <QPropertyAnimation>
#include <QVBoxLayout>
#include <QCursor>

#include "system/system_function.h"

constexpr int Duration = 250;
constexpr int Interval = 200;
constexpr int ZoneHeight = 60;

const QByteArray PropertyName = "pos";

AnimationPanel::AnimationPanel(QWidget *wControl, QWidget *parent)
{
    wControl_ = wControl;
    parent_ = parent;
}

void AnimationPanel::init()
{
    if (auto *lay = wControl_->parentWidget()->layout()) {
        mainLayout_ = qobject_cast<QVBoxLayout*>(lay);
    }
    Q_ASSERT(mainLayout_);
    controlAnim_ = new QPropertyAnimation(wControl_, PropertyName, parent_);
    controlAnim_->setDuration(Duration);
    controlAnim_->setEasingCurve(QEasingCurve::OutCubic);

    hideControlTimer_ = new QTimer(parent_);
    hideControlTimer_->setSingleShot(true);
    hideControlTimer_->setInterval(Interval);
    parent_->connect(hideControlTimer_, &QTimer::timeout, parent_, [this]{
        if (!controlUnderMouse() && !lowerZoneContainsCursor()) {
            slideOutControl();
        }
    });
}

void AnimationPanel::handlerEventFilter()
{
    if (parent_->windowState() & Qt::WindowFullScreen) {
        if (lowerZoneContainsCursor() || controlUnderMouse()) {
            slideInControl();
            hideControlTimer_->stop();
        }
        else if (controlVisible_) {
            hideControlTimer_->start();
        }
    }
}

void AnimationPanel::handlerResizeEvent()
{
    if (parent_->windowState() & Qt::WindowFullScreen) {
        const int h = wControl_->height();
        if (controlVisible_) {
            wControl_->setGeometry(0, parent_->height() - h, parent_->width(), h);
        }
        else {
            wControl_->setGeometry(0, parent_->height(), parent_->width(), h);
        }
    }
}

void AnimationPanel::enterFullScreen()
{
    // вынуть панель из layout → оверлей
    if (mainLayout_) {
        mainLayout_->removeWidget(wControl_);
    }
    wControl_->setParent(parent_);
    wControl_->setAttribute(Qt::WA_StyledBackground);
    wControl_->raise();
    wControl_->hide();
    controlVisible_ = false;

    sys::hasBorderInFullScreen(parent_);

    parent_->showFullScreen();

    // геометрия окна применяется асинхронно — пересчитать после
    QTimer::singleShot(0, parent_, [this]{
        const int h = wControl_->sizeHint().height();
        wControl_->resize(parent_->width(), h);
        wControl_->setGeometry(0, parent_->height(), parent_->width(), h);
    });
}
void AnimationPanel::exitFullScreen()
{
    controlAnim_->stop();
    controlVisible_ = false;

    // вернуть панель в layout под видео
    wControl_->setParent(parent_);
    if (mainLayout_) {
        mainLayout_->addWidget(wControl_);
    }
    wControl_->show();
}

bool AnimationPanel::lowerZoneContainsCursor() const
{
    const QPoint g = QCursor::pos();
    const QRect zone(parent_->mapToGlobal(QPoint(0, parent_->height() - ZoneHeight)),
                     QSize(parent_->width(), ZoneHeight));
    return zone.contains(g);
}

bool AnimationPanel::controlUnderMouse() const
{
    if (!controlVisible_){
        return false;
    }
    const QPoint g = QCursor::pos();
    const QRect r(wControl_->mapToGlobal(QPoint(0, 0)), wControl_->size());
    return r.contains(g);
}

void AnimationPanel::slideInControl()
{
    if (controlVisible_){
        return;
    }
    controlVisible_ = true;

    const int h = wControl_->height();
    const QRect shown(0, parent_->height() - h, parent_->width(), h);
    const QRect hidden(0, parent_->height(), parent_->width(), h);

    controlAnim_->stop();
    wControl_->setGeometry(hidden);
    wControl_->show();
    wControl_->raise();

    controlAnim_->setStartValue(hidden.topLeft());
    controlAnim_->setEndValue(shown.topLeft());
    controlAnim_->start();
}

void AnimationPanel::slideOutControl()
{
    if (!controlVisible_){
        return;
    }
    controlVisible_ = false;

    const int h = wControl_->height();
    const QRect hidden(0, parent_->height(), parent_->width(), h);

    controlAnim_->stop();
    controlAnim_->setStartValue(wControl_->pos());
    controlAnim_->setEndValue(hidden.topLeft());

    parent_->connect(controlAnim_, &QPropertyAnimation::finished, parent_, [this]{
        if (!controlVisible_){
            wControl_->hide();
        }
    });

    controlAnim_->start();
}
