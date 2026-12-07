#include "formplaylist.h"
#include "ui_formplaylist.h"

#include <QFileDialog>
#include <QStandardPaths>

#include <QDebug>

FormPlayList::FormPlayList(const QStringList &playList, QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FormPlayList)
{
    ui->setupUi(this);
    copyPlayList(playList);
}

FormPlayList::~FormPlayList()
{
    delete ui;
}

void FormPlayList::priorItem()
{
    if (indexPlay_ <= 0) {
        return;                          // назад идти некуда
    }
    --indexPlay_;
    ui->playListWidget->setCurrentRow(indexPlay_);
    emit openFile(playList_[indexPlay_]);
}

bool FormPlayList::nextItem()
{
    if (indexPlay_ + 1 >= playList_.size()) {
        return false;                    // конец списка
    }
    ++indexPlay_;
    ui->playListWidget->setCurrentRow(indexPlay_);
    emit openFile(playList_[indexPlay_]);
    return true;
}

void FormPlayList::on_pbAdd_clicked()
{
    const QString mediaFile = QObject::tr("Медиафайлы (*.mp4 *.avi *.mkv *.mov *.wmv *.flv *.mp3 *.wav *.flac *.aac *.ogg *.m4a);;"
                                 "Видео (*.mp4 *.avi *.mkv *.mov *.wmv *.flv);;"
                                 "Аудио (*.mp3 *.wav *.flac *.aac *.ogg *.m4a);;"
                                 "Все файлы (*.*)");
    const QString textTitle = QObject::tr("Открыть медиафайл");
    const auto fileNames = QFileDialog::getOpenFileNames(this, textTitle,
        QStandardPaths::writableLocation(QStandardPaths::MoviesLocation), mediaFile);
    if(fileNames.empty()){
        return;
    }
    addPlayList(fileNames);
}

void FormPlayList::on_pbDelete_clicked()
{
    remove(ui->playListWidget->currentRow());
}

void FormPlayList::on_playListWidget_itemDoubleClicked(QListWidgetItem *item)
{
    indexPlay_ = ui->playListWidget->row(item);
    emit openFile(item->text());
    hide();
}

void FormPlayList::copyPlayList(const QStringList &playList)
{
    playList_ = playList;
    ui->playListWidget->clear();
    ui->playListWidget->addItems(playList_);
    indexPlay_ = 0;
    ui->playListWidget->setCurrentRow(0);
}

void FormPlayList::addPlayList()
{
    const auto isEmpty = playList_.empty();
    on_pbAdd_clicked();
    if(isEmpty && !playList_.empty()){
        indexPlay_ = 0;
        emit openFile(playList_.front());
        ui->playListWidget->setCurrentRow(0);
    }
}

void FormPlayList::addPlayList(const QStringList &playList)
{
    playList_.append(playList);
    ui->playListWidget->addItems(playList);
}

void FormPlayList::remove(int index)
{
    playList_.removeAt(index);
    delete ui->playListWidget->takeItem(index);
    if (indexPlay_ > index) {
        --indexPlay_;
    } else if (indexPlay_ >= playList_.size()) {
        indexPlay_ = playList_.size() - 1;
    }
}
