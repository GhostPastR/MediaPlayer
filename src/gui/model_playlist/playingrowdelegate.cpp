#include "playingrowdelegate.h"
#include <QAbstractItemView>
#include <QTimer>

PlayingRowDelegate::PlayingRowDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
    , speakerIcon_(":/images/sound_on.svg")
{
    timer_ = new QTimer(this);
    timer_->setInterval(50);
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
    const bool needIcon = isPlayingTitle;
    const int iconMargin = 24;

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
    if (needIcon){
        o.rect.adjust(iconMargin, 0, 0, 0);
    }

    // 4. Текст (без повторного фона)
    if (isPlayingTitle) {
        p->save();
        p->setClipRect(o.rect);

        QFontMetrics fm(o.font);
        int textW = fm.horizontalAdvance(o.text);
        int cellW = o.rect.width();

        if (textW > cellW) {
            // Бегущая строка с зацикливанием
            int y = o.rect.top()
                    + (o.rect.height() + fm.ascent() - fm.descent()) / 2;
            int x1 = o.rect.left() - offset_;
            int x2 = x1 + textW + 40;

            p->setFont(o.font);
            p->setPen(o.palette.color(QPalette::Text));
            p->drawText(x1, y, o.text);
            p->drawText(x2, y, o.text);

            // Сброс, когда первый экземпляр полностью ушёл
            if (offset_ > textW + 40) offset_ = 0;
        } else {
            o.state &= ~QStyle::State_Selected;
            QStyledItemDelegate::paint(p, o, idx);
        }
        p->restore();
    } else {
        o.state &= ~QStyle::State_Selected;
        QStyledItemDelegate::paint(p, o, idx);
    }

    // 5. SVG-иконка динамика поверх всего
    if (needIcon) {
        const int iconSize = 14;
        QRect iconRect(opt.rect.left() + 5,
                       opt.rect.center().y() - iconSize / 2,
                       iconSize, iconSize);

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
    offset_ += 2;
    view_->viewport()->update();
}
