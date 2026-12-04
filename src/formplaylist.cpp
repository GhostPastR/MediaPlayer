#include "formplaylist.h"
#include "ui_formplaylist.h"

#include <QFileDialog>
#include <QStandardPaths>

#include <QDebug>

const QString mediaFile = QObject::tr("Медиафайлы (*.mp4 *.avi *.mkv *.mov *.wmv *.flv *.mp3 *.wav *.flac *.aac *.ogg *.m4a);;"
                             "Видео (*.mp4 *.avi *.mkv *.mov *.wmv *.flv);;"
                             "Аудио (*.mp3 *.wav *.flac *.aac *.ogg *.m4a);;"
                             "Все файлы (*.*)");
const QString textTitle = QObject::tr("Открыть медиафайл");

FormPlayList::FormPlayList(const QStringList &playList, QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FormPlayList)
{
    ui->setupUi(this);
    copyPlayList(playList);
    ui->playListWidget->setCurrentRow(0);
}

FormPlayList::~FormPlayList()
{
    delete ui;
}

void FormPlayList::priorItem()
{
    if(--indexPlay_ < 0 ){
        indexPlay_ = 0;
    }
    else{
        if(indexPlay_ > -1){
            ui->playListWidget->setCurrentRow(indexPlay_);
            emit openFile(playList_[indexPlay_]);
        }
        else{
            qDebug() << "Error back item!";
        }
    }
}

bool FormPlayList::nextItem()
{
    if(++indexPlay_ == ui->playListWidget->currentRow()){
        indexPlay_ = ui->playListWidget->currentRow() - 1;
    }
    else{
        if(indexPlay_ < playList_.size()){
            ui->playListWidget->setCurrentRow(indexPlay_);
            emit openFile(playList_[indexPlay_]);
            return true;
        }
        else{
            qDebug() << "Error next item!";
        }
    }
    return false;
}

void FormPlayList::on_pbAdd_clicked()
{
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
    if(index > -1 && index < ui->playListWidget->count()){
        delete ui->playListWidget->takeItem(index);
        --indexPlay_;
    }
}
