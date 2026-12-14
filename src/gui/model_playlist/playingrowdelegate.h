#ifndef PLAYINGROWDELEGATE_H
#define PLAYINGROWDELEGATE_H

#include <QApplication>
#include <QStyledItemDelegate>
#include <QPainter>
#include <QIcon>

class PlayingRowDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    enum { IsPlayingRole = Qt::UserRole + 1 };

    explicit PlayingRowDelegate(QObject *parent = nullptr);

    void setPlayingRow(int row, QAbstractItemView *view);
    void paint(QPainter *p, const QStyleOptionViewItem &opt,
               const QModelIndex &idx) const override;

private slots:
    void onTick();

private:
    QTimer *timer_{};
    QAbstractItemView *view_{};
    int playingRow_ = -1;
    mutable int offset_ = 0;
    QIcon speakerIcon_;
};



class DurationDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem &opt, const QModelIndex &idx) const override {
        QSize s = QStyledItemDelegate::sizeHint(opt, idx);
        s.setWidth(qMax(s.width(), 70));
        return s;
    }
};


#endif // PLAYINGROWDELEGATE_H
