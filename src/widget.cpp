#include "widget.h"
#include "./ui_widget.h"

#include <QThread>
#include <QFileDialog>
#include <QStandardPaths>
#include <QTimer>

#include "decoders/decoderworker.h"
#include "gui/videowidget.h"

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

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
{
    ui->setupUi(this);
    setWindowTitle(title);

    QVBoxLayout *layout = new QVBoxLayout;
    videoWidget_ = new VideoWidget();
    layout->addWidget(videoWidget_);
    ui->wVideo->setLayout(layout);

    connect(ui->sliderTime, &SeekSlider::clickedAt, this, [this](int value) {
        emit seekRequested(value);
    });
}

Widget::~Widget()
{
    closeVideo();
    delete ui;
}

void Widget::on_pushButton_clicked()
{
    if(openVideo()){
        isPaused_ = false;

        // Запускаем поток
        decodeThread_->start();
    }
}

void Widget::on_pbPlay_clicked()
{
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

bool Widget::openVideo()
{
    QString fileName = QFileDialog::getOpenFileName(this, textTitle,
        QStandardPaths::writableLocation(QStandardPaths::MoviesLocation), mediaFile);
    if(fileName.isEmpty()){
        qDebug() << "Файл не выбран";
        return false;
    }
    closeVideo();

    decodeThread_ = new QThread(this);
    decoder_ = new DecoderWorker();

//    const QString fileName = "C:/1.avi";
//    const QString fileName = "C:/5.avi";
//    const QString fileName = "C:/3.mp3";
    auto info = decoder_->open(fileName);
    if(!info.has_value()){
        qDebug() << "Error openVideo";
        return false;
    }
    auto art = decoder_->extractCoverArt();
    videoWidget_->setFrame(art);
    if(!videoWidget_){
        qDebug() << "Error cover art";
    }
    auto codec = decoder_->createDecoders();
    decoder_->moveToThread(decodeThread_);

    if(!codec.has_value()){
        qDebug() << "Error createDecoders";
        return false;
    }
    durationVideo_ = info->duration_sec;
    ui->lbDuration->setText(timeConvert(durationVideo_));
    qDebug() << "Format = " << QString::fromStdString(info->format);
    qDebug() << "Duration = " << info->duration_sec;
    qDebug() << "Count = " << info->count_stream;

    ui->sliderTime->setMaximum(durationVideo_);

    // Соединяем сигналы
    connect(decodeThread_, &QThread::started, decoder_, [this]() {
        decoder_->start(); // путь к файлу
    });
    connect(decoder_, &DecoderWorker::frameReady, videoWidget_,
            &VideoWidget::setFrame, Qt::DirectConnection);
    connect(decoder_, &DecoderWorker::finished, decodeThread_, &QThread::quit);
    connect(decoder_, &DecoderWorker::error, this, [](const QString &msg) {
        qDebug() << "Ошибка декодера:" << msg;
    });
    connect(this, &Widget::seekRequested, decoder_, &DecoderWorker::seek, Qt::DirectConnection);

    decoder_->setSpeed(speedVideo_, -1);

    qDebug() << "Audio volume " << decoder_->volume();
    ui->audioVolume->setValue(maxAudioVolume);

    QTimer *timer = new QTimer(this);
    timer->setInterval(timeIntervalMSec);
    connect(timer, &QTimer::timeout, this, [this]() {
        if(!isPaused_ && decoder_){
            const auto sec = decoder_->getSecond();
            const auto sliderTime = ui->sliderTime->value();
            qDebug() << sec << sliderTime;
            if((sliderTime < sec + 2) && (sliderTime > sec - 2)){
                onPositionChanged(decoder_->getSecond());
            }
        }
    });
    timer->start();
    return true;
}

void Widget::closeVideo()
{
    if (decoder_) {
        decoder_->stop();  // просим декодер завершить работу
    }
    if (decodeThread_) {
        decodeThread_->quit();
        decodeThread_->wait();  // ЖДЁМ завершения потока
    }
    // Поток умер, decoder_ больше не в своём потоке. Удаляем безопасно.
    delete decoder_;
    delete decodeThread_;
}
