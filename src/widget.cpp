#include "widget.h"
#include "./ui_widget.h"

#include <QThread>
#include <QFileDialog>
#include <QStandardPaths>
#include <QTimer>

#include "gui/videowidget.h"
#include "gui/videoglwidget.h"
#include "formplaylist.h"

#include <QDebug>

constexpr int timeIntervalMSec = 100;
constexpr int maxAudioVolume = 100;
constexpr int stepTime = 10;


const QString mediaFile = QObject::tr("Медиафайлы (*.mp4 *.avi *.mkv *.mov *.wmv *.flv *.mp3 *.wav *.flac *.aac *.ogg *.m4a);;"
                             "Видео (*.mp4 *.avi *.mkv *.mov *.wmv *.flv);;"
                             "Аудио (*.mp3 *.wav *.flac *.aac *.ogg *.m4a);;"
                             "Все файлы (*.*)");
const QString textTitle = QObject::tr("Открыть медиафайл");
const QString title = QObject::tr("Media Player");

QString timeConvert(int seconds){
    return QString("%1:%2.%3")
            .arg(seconds / 3600, 2, 10, QChar('0'))
            .arg((seconds % 3600) / 60, 2, 10, QChar('0'))
            .arg(seconds % 60, 2, 10, QChar('0'));
}

Widget::Widget(const QStringList &listFile, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
{
    ui->setupUi(this);
    setWindowTitle(title);

    QVBoxLayout *layout = new QVBoxLayout;
//    videoWidget_ = new VideoWidget();
//    layout->addWidget(videoWidget_);

    videoWidget_ = new VideoGLWidget();
    layout->addWidget(videoWidget_);
    ui->wVideo->setLayout(layout);

    formPlayList_ = new FormPlayList(listFile);
    connect(formPlayList_, &FormPlayList::openFile, this, [this](const QString& file) {
        file_ = file;
        start();
    });
    if(!listFile.empty()){
        file_ = listFile.front();
    }

    connect(ui->sliderTime, &SeekSlider::clickedAt, this, [this](int value) {
        isRewind_ = true;
        emit seekRequested(value);
    });

    qApp->installEventFilter(this);
}

Widget::~Widget()
{
    closeVideo();
    delete ui;
}

void Widget::start()
{
    closeVideo();
    if(file_.isEmpty()){
        qDebug() << "Error path empty!";
        return;
    }

    decodeThread_ = new QThread(this);
    decoder_ = DecoderWorkerPtr(new DecoderWorker());

    auto info = decoder_->open(file_);
    if(!info.has_value()){
        qDebug() << "Error openVideo!";
        closeVideo();
        return;
    }
//    auto art = decoder_->extractCoverArt();
//    videoWidget_->setFrame(art);
//    if(!videoWidget_){
//        qDebug() << "Error cover art";
//    }
    auto codec = decoder_->createDecoders(videoWidget_);
    decoder_->moveToThread(decodeThread_);

    if(!codec.has_value()){
        qDebug() << "Error createDecoders!";
        closeVideo();
        return;
    }
    durationVideo_ = info->duration_sec;
    ui->lbDuration->setText(timeConvert(durationVideo_));
    qDebug() << "Format = " << QString::fromStdString(info->format);
    qDebug() << "Duration = " << info->duration_sec;
    qDebug() << "Count = " << info->count_stream;

    ui->sliderTime->setMaximum(durationVideo_);

    // Соединяем сигналы
    connect(decodeThread_, &QThread::started, decoder_.get(), [this]() {
        decoder_->start(); // путь к файлу
    });
//    connect(decoder_.get(), &DecoderWorker::frameReady, videoWidget_,
//            &VideoWidget::setFrame, Qt::DirectConnection);
    connect(decoder_.get(), &DecoderWorker::finished, decodeThread_, &QThread::quit);
    connect(decoder_.get(), &DecoderWorker::error, this, [](const QString &msg) {
        qDebug() << "Ошибка декодера:" << msg;
    });
    connect(this, &Widget::seekRequested, decoder_.get(), &DecoderWorker::seek, Qt::DirectConnection);

    decoder_->setSpeed(speedVideo_, -1);

    ui->audioVolume->setValue(maxAudioVolume);

    if(!timer_){
        timer_ = std::make_unique<QTimer>();
        timer_->setInterval(timeIntervalMSec);
        connect(timer_.get(), &QTimer::timeout, this, [this]() {
            if(!isPaused_ && decoder_){
                const auto sec = decoder_->getSecond();
                if(sec > durationVideo_){
                    if(!formPlayList_->nextItem()){
                        closeVideo();
                    }
                }
                const auto sliderTime = ui->sliderTime->value();
                if(isRewind_){
                    if((sliderTime < (sec + 1)) && (sliderTime > (sec - 1))){
                        isRewind_ = false;
                        onPositionChanged(sec);
                    }
                }
                else{
                    onPositionChanged(sec);
                }

            }
        });
        timer_->start();
    }
    isPaused_ = false;
    decodeThread_->start();
}

bool Widget::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent*>(event);
        if(watched != qApp->focusWidget()){
            return false;
        }

        if ((keyEvent->key() == Qt::Key_Space) && !keyEvent->isAutoRepeat()) {
            on_pbPlay_clicked();
            return true;
        }
        if(keyEvent->key() == Qt::Key_Left){
            on_pbBack_clicked();
            return true;
        }
        if(keyEvent->key() == Qt::Key_Right){
            on_pbNext_clicked();
            return true;
        }
        if(keyEvent->key() == Qt::Key_Up){
            const auto value = std::min(ui->audioVolume->value() + 10,
                                        ui->audioVolume->maximum());
            ui->audioVolume->setValue(value);
            on_audioVolume_sliderMoved(value);
            return true;
        }
        if(keyEvent->key() == Qt::Key_Down){
            const auto value = std::max(ui->audioVolume->value() - 10,
                                        ui->audioVolume->minimum());
            ui->audioVolume->setValue(value);
            on_audioVolume_sliderMoved(value);
            return true;
        }
        if((keyEvent->key() == Qt::Key_F1) && !keyEvent->isAutoRepeat()){
            on_pushButton_clicked();
            return true;
        }

        if((keyEvent->key() == Qt::Key_F2) && !keyEvent->isAutoRepeat()){
            formPlayList_->addPlayList();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}


void Widget::on_pushButton_clicked()
{
    openVideo();
}

void Widget::on_pbPlay_clicked()
{
    if(decoder_){
        ui->pbPlay->setText(isPaused_ ? tr("Pause") : tr("Play"));
        if (isPaused_) {
            qDebug() << "Resume";
            decoder_->resume();
        } else {
            qDebug() << "Pause";
            decoder_->pause();
        }
        isPaused_ = !isPaused_;
    }
}

void Widget::onPositionChanged(int seconds)
{
    if(durationVideo_ < seconds){
        ui->sliderTime->setValue(durationVideo_);
    }
    else{
        ui->lbCurrent->setText(timeConvert(seconds));
        if (durationVideo_ > 0) {
            ui->sliderTime->setValue(seconds);
        }
    }
}

void Widget::on_sliderTime_sliderMoved(int position)
{
    ui->lbCurrent->setText(timeConvert(position));
}

void Widget::on_cbSpeedVideo_currentIndexChanged(int index)
{  
    speedVideo_ = (index + 1) * 0.5;
    if(decoder_){
        decoder_->setSpeed(speedVideo_, ui->sliderTime->value());
    }
}

void Widget::on_audioVolume_sliderMoved(int position)
{
    if(decoder_){
        auto volume = static_cast<float>(position) / ui->audioVolume->maximum();
        decoder_->setVolume(volume);
    }
}

void Widget::on_pbBack_clicked()
{
    double time = ui->sliderTime->value() - stepTime;
    auto newTime = time < 0 ? 0 : time;
    if(decoder_){
        decoder_->seek(newTime);
    }
    ui->sliderTime->setValue(time);
}

void Widget::on_pbNext_clicked()
{
    double time = ui->sliderTime->value() + stepTime;
    auto newTime = time > durationVideo_ ? durationVideo_ : time;
    if(decoder_){
        decoder_->seek(newTime);
    }
    ui->sliderTime->setValue(time);
}

void Widget::on_pbListFile_clicked()
{
    formPlayList_->show();
}

void Widget::openVideo()
{
    QString fileName = QFileDialog::getOpenFileName(this, textTitle,
        QStandardPaths::writableLocation(QStandardPaths::MoviesLocation), mediaFile);
    if(fileName.isEmpty()){
        qDebug() << "Файл не выбран";
        return;
    }
    file_ = fileName;
    formPlayList_->copyPlayList({file_});
    start();
}

void Widget::closeVideo()
{
    decoder_.reset();

    if (decodeThread_) {
        decodeThread_->quit();
        decodeThread_->wait();
    }
    delete decodeThread_;
    decodeThread_ = nullptr;

    timer_.reset();
}

void Widget::closeEvent(QCloseEvent *event) {
    if (formPlayList_) {
        formPlayList_->close();
    }
    QWidget::closeEvent(event);
}

void Widget::on_pbNextItem_clicked()
{
    formPlayList_->nextItem();
}

void Widget::on_pbBackItem_clicked()
{
    formPlayList_->priorItem();
}
