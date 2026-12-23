#include "playingrowdelegate.h"
#include <QAbstractItemView>
#include <QTimer>

#include "../config_gui.h"

const int IconMargin = 24;
const int IconSize = 14;
const int OffsetTick = 2;
const int TextWidth = 40;
const int TimeInterval = 50;

PlayingRowDelegate::PlayingRowDelegate(QObject *parent)
    : QStyledItemDelegate(parent), speakerIcon_(gui::IconNameSoundOn)
{
    timer_ = new QTimer(this);
    timer_->setInterval(TimeInterval);
    connect(timer_, &QTimer::timeout, this, &PlayingRowDelegate::onTick);
}

void PlayingRowDelegate::setPlayingRow(int row, QAbstractItemView *view)
{
    playingRow_ = row;
    view_ = view;
    offset_ = 0;
    if (row >= 0) {
        timer_->start();
    }
    else{
        timer_->stop();
    }
    if (view_){
        view_->viewport()->update();
    }
}

void PlayingRowDelegate::paint(QPainter *p, const QStyleOptionViewItem &opt,
                               const QModelIndex &idx) const
{
    QStyleOptionViewItem o = opt;
    initStyleOption(&o, idx);
    o.state &= ~QStyle::State_HasFocus;

    const bool isPlaying = idx.data(IsPlayingRole).toBool();
    const bool isPlayingTitle = isPlaying && idx.column() == 0;
//    const bool needIcon = isPlayingTitle;

    // 1. Фон + selection на ПОЛНОМ rect
    QStyleOptionViewItem bgOpt = o;
    bgOpt.text.clear();
    QStyle *style = o.widget ? o.widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &bgOpt, p, o.widget);

    // 2. Жирный шрифт для играющего
    if (isPlaying){
        o.font.setBold(true);
    }

    // 3. Сдвигаем rect только для ТЕКСТА
    if (isPlayingTitle){
        o.rect.adjust(IconMargin, 0, 0, 0);
    }

    // 4. Текст (без повторного фона)
    if (isPlayingTitle) {
        p->save();
        p->setClipRect(o.rect);

        QFontMetrics fm(o.font);
        int textW = fm.horizontalAdvance(o.text);

        if (textW > o.rect.width()) {
            // Бегущая строка с зацикливанием
            int y = o.rect.top() + (o.rect.height() + fm.ascent() - fm.descent()) / 2;
            int x1 = o.rect.left() - offset_;
            int x2 = x1 + textW + TextWidth;

            p->setFont(o.font);
            p->setPen(o.palette.color(QPalette::Text));
            p->drawText(x1, y, o.text);
            p->drawText(x2, y, o.text);

            // Сброс, когда первый экземпляр полностью ушёл
            if (offset_ > textW + TextWidth){
                offset_ = 0;
            }
        }
        else {
            o.state &= ~QStyle::State_Selected;
            QStyledItemDelegate::paint(p, o, idx);
        }
        p->restore();
    }
    else {
        o.state &= ~QStyle::State_Selected;
        QStyledItemDelegate::paint(p, o, idx);
    }

    // 5. SVG-иконка динамика поверх всего
    if (isPlayingTitle) {
        QRect iconRect(opt.rect.left() + 5,
                       opt.rect.center().y() - IconSize / 2,
                       IconSize, IconSize);

        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setRenderHint(QPainter::SmoothPixmapTransform);
        speakerIcon_.paint(p, iconRect, Qt::AlignCenter, QIcon::Normal);
        p->restore();
    }
}

void PlayingRowDelegate::onTick()
{
    if (!view_ || playingRow_ < 0){
        return;
    }
    offset_ += OffsetTick;
    view_->viewport()->update();
}
