#ifndef FORMPLAYLIST_H
#define FORMPLAYLIST_H

#include <QWidget>

class QListWidgetItem;

namespace Ui {
class FormPlayList;
}

class FormPlayList : public QWidget
{
    Q_OBJECT

public:
    explicit FormPlayList(const QStringList &playList, QWidget *parent = nullptr);
    ~FormPlayList();

    void priorItem();
    bool nextItem();

    void copyPlayList(const QStringList &playList);
    void addPlayList();

signals:
    void openFile(const QString &file);

private slots:
    void on_pbAdd_clicked();
    void on_pbDelete_clicked();
    void on_playListWidget_itemDoubleClicked(QListWidgetItem *item);

private:
    Ui::FormPlayList *ui;

    int indexPlay_{};
    QStringList playList_;

    void addPlayList(const QStringList &playList);
    void remove(int index);
};

#endif // FORMPLAYLIST_H
