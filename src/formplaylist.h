#ifndef FORMPLAYLIST_H
#define FORMPLAYLIST_H

#include <QWidget>
#include "gui/model_playlist/struct_model.h"

class RemoveButtonDelegate;
class PlayingRowDelegate;
class PlaylistModel;

namespace Ui {
class FormPlayList;
}

class FormPlayList : public QWidget
{
    Q_OBJECT

public:
    FormPlayList(const std::vector<PlaylistItem> &playList, QWidget *parent = nullptr);
    ~FormPlayList();

    void priorItem();
    bool nextItem();

    void addPlayList(const QStringList &playList);
    void addFolder();

signals:
    void openFile(const QString &file);
    void stopPlayback(bool empty);

protected:
    bool eventFilter(QObject *obj, QEvent *ev) override;

private slots:
    void on_pbAdd_clicked();
    void on_pbAddFolder_clicked();

private:
    Ui::FormPlayList *ui;

    PlaylistModel* model_{};
    RemoveButtonDelegate *removeDelegate_{};
    PlayingRowDelegate *playingRowDelegate_{};
    int pressedRow_{-1};
    bool pressedOnRemove_{};

    void init(const std::vector<PlaylistItem> &playList);
};

#endif // FORMPLAYLIST_H
