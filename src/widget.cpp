#include "widget.h"
#include "./ui_widget.h"

#include <QThread>
#include <QFileDialog>
#include <QStandardPaths>
#include <QTimer>
#include <QMenu>
#include <QWidgetAction>
#include <QCheckBox>
#include <QSplitter>
#include <QTextBrowser>
#include <QMessageBox>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>

#include "gui/videoglwidget.h"
#include "formplaylist.h"
#include "system/system_function.h"
#include "controller/voicecontroller.h"

#include <QDebug>


constexpr int timeIntervalMSec = 100;
constexpr int maxAudioVolume = 100;
constexpr int stepTime = 10;
const QSize sizeControlButton(32,32);
const QSize sizeToolButton(28,28);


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

struct HotkeyInfo {
    QString action;    // "Воспроизведение / Пауза"
    QString shortcut;  // "Space"
};

QList<HotkeyInfo> hotkeys = {
    {"Воспроизведение / Пауза", "Space"},
    {"Перемотать вперёд 10 сек", "Right"},
    {"Перемотать назад 10 сек", "Left"},
    {"Увеличить громкость", "Up"},
    {"Уменьшить громкость", "Down"},
    {"Выключить звук", "M"},
    {"Включить звук", "Shift+M"},
    {"Следующее видео", "N"},
    {"Предыдущее видео", "P"},
    {"Увеличить скорость", "+"},
    {"Уменьшить скорость", "-"},
    {"Развернуть на весь экран", "F"},
    {"Свернуть окно", "Esc"},
    {"Закрыть приложение", "Ctrl+Q"},
    {"Открыть плейлист", "Ctrl+P"},
    {"Закрыть плейлист", "Ctrl+Shift+P"},
    {"Добавить файл", "Ctrl+O"},
    {"Добавить директорию", "Ctrl+D"},
};

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
{
    ui->setupUi(this);
    setWindowTitle(title);
    qApp->installEventFilter(this);
    sys::preventSleep(true);
}

Widget::~Widget()
{
    closeVideo();
    delete ui;
    sys::preventSleep(false);
}

void Widget::init(const QStringList &listFile)
{
    if (!parser_.loadFromFile("resources/commands.json")) {
        qWarning() << "Failed to load commands.json";
    }
    if (!parser_.loadNumbersFromFile("resources/numbers.json")) {
        qWarning() << "Failed to load numbers.json";
    }

    std::vector<PlaylistItem> playList;
    for(const auto &i : listFile){
        auto duration = DecoderWorker::durationVideo(i);
        if(duration.has_value()){
            PlaylistItem item;
            item.url = QUrl(i);
            item.title = item.url.fileName();
            item.duration = QTime(0, 0).addSecs(duration.value());
            playList.push_back(std::move(item));
        }
    }

    QSplitter *splitter = new QSplitter(Qt::Horizontal, this);
    videoWidget_ = new VideoGLWidget(ui->wVideo);
    formPlayList_ = new FormPlayList(playList, ui->wVideo);
    splitter->addWidget(videoWidget_);
    splitter->addWidget(formPlayList_);
    splitter->setSizes({800,200});
    layout_ = new QHBoxLayout(ui->wVideo);
    layout_->addWidget(splitter);

    formPlayList_->hide();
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

    ui->pbPlay->setObjectName("playButton");
    ui->pbPlay->setIcon(QIcon(":/images/play.svg"));
    ui->pbPlay->setIconSize(sizeControlButton);

    ui->pbBackItem->setObjectName("prevButton");
    ui->pbBackItem->setIcon(QIcon(":/images/video_prev.svg"));
    ui->pbBackItem->setIconSize(sizeControlButton);

    ui->pbNextItem->setObjectName("nextButton");
    ui->pbNextItem->setIcon(QIcon(":/images/video_next.svg"));
    ui->pbNextItem->setIconSize(sizeControlButton);

    ui->pbBack->setObjectName("seekBackButton");
    ui->pbBack->setIcon(QIcon(":/images/seek_back10.svg"));
    ui->pbBack->setIconSize(sizeControlButton);

    ui->pbNext->setObjectName("seekForwardButton");
    ui->pbNext->setIcon(QIcon(":/images/seek_forward10.svg"));
    ui->pbNext->setIconSize(sizeControlButton);

    ui->pushButton->setObjectName("openFileButton");
    ui->pushButton->setIcon(QIcon(":/images/open_file.svg"));
    ui->pushButton->setIconSize(sizeControlButton);

    ui->pbListFile->setObjectName("openFileButton");
    ui->pbListFile->setIcon(QIcon(":/images/open_playlist.svg"));
    ui->pbListFile->setIconSize(sizeControlButton);
    ui->pbListFile->setCheckable(true);
    connect(ui->pbListFile, &QPushButton::toggled, this, [this](bool checked) {
        if (checked) {
            ui->pbListFile->setIcon(QIcon(":/images/close_playlist.svg"));
            formPlayList_->show();
        } else {
            ui->pbListFile->setIcon(QIcon(":/images/open_playlist.svg"));
            formPlayList_->hide();
        }
    });

    ui->pbSound->setObjectName("soundButton");
    ui->pbSound->setIcon(QIcon(":/images/sound.svg"));
    ui->pbSound->setIconSize(sizeControlButton);
    ui->pbSound->setCheckable(true);
    connect(ui->pbSound, &QPushButton::toggled, this, [this](bool checked) {
        if (checked) {
            volumeAudio_ = ui->audioVolume->value();
            on_audioVolume_sliderMoved(0);
            ui->audioVolume->setValue(0);
            ui->pbSound->setIcon(QIcon(":/images/mute.svg"));
        }
        else {
            on_audioVolume_sliderMoved(volumeAudio_);
            ui->audioVolume->setValue(volumeAudio_);
            ui->pbSound->setIcon(QIcon(":/images/sound.svg"));
        }
    });


    ui->settingsButton->setObjectName("settingsButton");
    ui->settingsButton->setIcon(QIcon(":/images/settings.svg"));
    ui->settingsButton->setIconSize(sizeToolButton);
    ui->settingsButton->setPopupMode(QToolButton::InstantPopup);

    QMenu *menu = new QMenu(ui->settingsButton);

    QPixmap transparent(16, 16);
    transparent.fill(Qt::transparent);
    QIcon emptyIcon(transparent);

    // --- Подменю «Скорость» ---
    {
        speedMenu_ = menu->addMenu("Скорость");
        speedMenu_->setIcon(emptyIcon);
        QActionGroup *speedGroup = new QActionGroup(this);
        speedGroup->setExclusive(true);

        struct SpeedItem { const char *label; double value; };
        const QList<SpeedItem> speeds = {
            {"0.5×", 0.5}, {"1.0×", 1.0},
            {"1.5×", 1.5}, {"2.0×", 2.0},
            {"2.5×", 2.5}, {"3.0×", 3.0},
            {"3.5×", 3.5}, {"4.0×", 4.0},
        };

        for (const auto &s : speeds) {
            QAction *a = speedMenu_->addAction(QString::fromUtf8(s.label));
            a->setCheckable(true);
            a->setData(s.value);
            speedGroup->addAction(a);
            if (qFuzzyCompare(s.value, 1.0)){
                a->setChecked(true);   // текущая скорость по умолчанию
            }
        }

        connect(speedGroup, &QActionGroup::triggered, this, [this](QAction *a) {
            double speed = a->data().toDouble();
            speedVideo_ = speed;
            if(decoder_){
                decoder_->setSpeed(speedVideo_, ui->sliderTime->value());
            }
        });
    }

    menu->addSeparator();
//    menu->addAction("Субтитры");         // если есть

    // --- Флажок «Соотношение сторон» ---
    {
        sideRatio_ = menu->addAction("Сохранять соотношение сторон");
        sideRatio_->setCheckable(true);
        sideRatio_->setChecked(true);
        connect(sideRatio_, &QAction::toggled, this, [this](bool checked) {
            qDebug() << "sideRatio_" << checked;
            if (checked) {
                videoWidget_->setAspectMode(AspectMode::Letterbox);
            }
            else {
                videoWidget_->setAspectMode(AspectMode::Stretch);
            }
        });
    }

    {
        audioCommands_ = menu->addAction("Вкл/Выкл Аудио команды");
        audioCommands_->setCheckable(true);
        audioCommands_->setChecked(false);
        connect(audioCommands_, &QAction::toggled, this, [this](bool checked) {
            qDebug() << "audioCommands_" << checked;
            isVoiceControl_ = checked;
            if(isVoiceControl_){
                voiceController_.reset(new VoiceController("resources/models/vosk-model-small-ru"));
                voiceController_->setCommand([this](const QString& text) {
                    handleCommand(text);
                });
                voiceController_->start();
            }
            else{
                voiceController_.reset();
            }
        });
    }
    menu->addSeparator();
    {
        auto helpMenu = menu->addMenu("Справка");
        helpMenu->setIcon(emptyIcon);

        {
            auto action = helpMenu->addAction("Голосовые команды");
            action->setIcon(emptyIcon);
            connect(action, &QAction::triggered, this, &Widget::showCommandHelp);
        }
        {
            auto action = helpMenu->addAction("Горячие клавиши");
            connect(action, &QAction::triggered, this, &Widget::showHotkeysHelp);
        }
    }

//    menu->addAction("Горячие клавиши");

    ui->settingsButton->setMenu(menu);
}

void Widget::start()
{
    closeVideo();
    if(file_.isEmpty()){
        qDebug() << "Error path empty!";
        return;
    }

    decodeThread_ = QThreadPtr(new QThread());
    decoder_ = DecoderWorkerPtr(new DecoderWorker());

    auto info = decoder_->open(file_);
    if(!info.has_value()){
        qDebug() << "Error openVideo!";
        closeVideo();
        return;
    }
    auto codec = decoder_->createDecoders(videoWidget_);
    decoder_->moveToThread(decodeThread_.get());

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

    ui->sliderTime->setValue(0);
    ui->sliderTime->setMaximum(durationVideo_);

    // Соединяем сигналы
    connect(decodeThread_.get(), &QThread::started, decoder_.get(), [this]() {
        if(decoder_){
            decoder_->start(); // путь к файлу
        }
    });
    connect(decoder_.get(), &DecoderWorker::finished, decodeThread_.get(), &QThread::quit);
    connect(decoder_.get(), &DecoderWorker::error, this, [](const QString &msg) {
        qDebug() << "Ошибка декодера:" << msg;
    });
    connect(this, &Widget::seekRequested, decoder_.get(), &DecoderWorker::seek, Qt::DirectConnection);

    decoder_->setSpeed(speedVideo_, -1);

    on_audioVolume_sliderMoved(maxAudioVolume);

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
    playOnStop(true);
    videoWidget_->setCoverArt(decoder_->extractCoverArt());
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
        if((keyEvent->key() == Qt::Key_M) && !(keyEvent->modifiers() & Qt::ShiftModifier)){
            return true;
        }
        if((keyEvent->key() == Qt::Key_M) && (keyEvent->modifiers() & Qt::ShiftModifier)){
            return true;
        }
        if(keyEvent->key() == Qt::Key_N){
            return true;
        }
        if(keyEvent->key() == Qt::Key_P){
            return true;
        }
        if ((keyEvent->key() == Qt::Key_Plus) ||
            ((keyEvent->key() == Qt::Key_Equal) && (keyEvent->modifiers() & Qt::ShiftModifier))) {
            return true;
        }
        else if (keyEvent->key() == Qt::Key_Minus) {
            return true;
        }
        if(keyEvent->key() == Qt::Key_F){
            return true;
        }
        if(keyEvent->key() == Qt::Key_Escape){
            return true;
        }

        if((keyEvent->key() == Qt::Key_F1) && !keyEvent->isAutoRepeat()){
//            on_pushButton_clicked();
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
    playOnStop(std::exchange(isPaused_, !isPaused_));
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

void Widget::on_audioVolume_sliderMoved(int position)
{
    if(decoder_){
        qDebug() << position;
        auto volume = static_cast<float>(position) / maxAudioVolume;
        decoder_->setVolume(volume);
    }
    if (position == 0) {
        ui->pbSound->setIcon(QIcon(":/images/mute.svg"));
    }
    else {
        ui->pbSound->setIcon(QIcon(":/images/sound.svg"));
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

void Widget::openVideo()
{
    QString fileName = QFileDialog::getOpenFileName(this, textTitle,
        QStandardPaths::writableLocation(QStandardPaths::MoviesLocation), mediaFile,
                                                    nullptr, QFileDialog::DontUseNativeDialog);
    if(fileName.isEmpty()){
        qDebug() << "Файл не выбран";
        return;
    }
    formPlayList_->addPlayList({fileName});
}

void Widget::closeVideo()
{
    decoder_.reset();
    decodeThread_.reset();
    timer_.reset();
}

void Widget::playOnStop(bool flag)
{
    if(decoder_){
        ui->pbPlay->setIcon(flag ? QIcon(":/images/pause.svg") : QIcon(":/images/play.svg"));
        sys::preventSleep(flag);
        if (flag) {
            qDebug() << "Resume";
            decoder_->resume();
        } else {
            qDebug() << "Pause";
            decoder_->pause();
        }
    }
}

void Widget::on_pbNextItem_clicked()
{
    formPlayList_->nextItem();
}

void Widget::on_pbBackItem_clicked()
{
    formPlayList_->priorItem();
}

void Widget::selectSpeedFromParam(double param)
{
    for (QAction* act : speedMenu_->actions()) {
        if (act->data().toDouble() == param) {
            act->trigger();
            break;
        }
    }
}

void Widget::handleCommand(const QString& text) {
    qDebug() << text;
    auto res = parser_.parseWithParam(text.toStdString());

    if (res.cmd == Command::Stop) {
        qDebug() << "Command::Stop";
        isPaused_ = true;
        playOnStop(false);
    }
    else if (res.cmd == Command::Resume) {
        qDebug() << "Command::Resume";
        isPaused_ = false;
        playOnStop(true);
    }
    else if (res.cmd == Command::VolumeUp) {
        qDebug() << "Command::VolumeUp";
        ui->audioVolume->setValue(ui->audioVolume->value() + maxAudioVolume * 0.1);
        qDebug() << ui->audioVolume->value();
        on_audioVolume_sliderMoved(ui->audioVolume->value());
    }
    else if (res.cmd == Command::VolumeDown) {
        qDebug() << "Command::VolumeDown";
        ui->audioVolume->setValue(ui->audioVolume->value() - maxAudioVolume * 0.1);
        qDebug() << ui->audioVolume->value();
        on_audioVolume_sliderMoved(ui->audioVolume->value());
    }
    else if (res.cmd == Command::Mute) {
        emit ui->pbSound->toggled(true);
    }
    else if (res.cmd == Command::Unmute) {
        emit ui->pbSound->toggled(false);
    }
    else if (res.cmd == Command::Next) {
        qDebug() << "Command::Next";
        on_pbNextItem_clicked();
    }
    else if (res.cmd == Command::Previous) {
        qDebug() << "Command::Previous";
        on_pbBackItem_clicked();
    }
    else if (res.cmd == Command::SeekForward) {
        qDebug() << "Command::SeekForward";
        on_pbNext_clicked();
    }
    else if (res.cmd == Command::SeekBackward) {
        qDebug() << "Command::SeekBackward";
        on_pbBack_clicked();
    }
    else if (res.cmd == Command::SeekForwardBy) {
        // player->seek(player->position() + res.param);
    }
    else if (res.cmd == Command::SeekBackwardBy) {
        // player->seek(player->position() - res.param);
    }
    else if (res.cmd == Command::SpeedUp) {
        qDebug() << "Command::SpeedUp";
        const auto speed = std::clamp(speedVideo_ + 0.5, 0.5, 4.0);
        selectSpeedFromParam(speed);
    }
    else if (res.cmd == Command::SpeedDown) {
        qDebug() << "Command::SpeedDown";
        const auto speed = std::clamp(speedVideo_ - 0.5, 0.5, 4.0);
        selectSpeedFromParam(speed);
    }
    else if (res.cmd == Command::SetSpeed) {
        qDebug() << "Command::SetSpeed";
        selectSpeedFromParam(res.param);
    }
    else if (res.cmd == Command::OpenPlaylist) {
        qDebug() << "Command::OpenPlaylist";
        emit ui->pbListFile->toggled(true);
    }
    else if (res.cmd == Command::ClosePlaylist) {
        qDebug() << "Command::ClosePlaylist";
        emit ui->pbListFile->toggled(false);
    }
    else if (res.cmd == Command::MinimizeWindow) {
        qDebug() << "Command::MinimizeWindow";
        showMinimized();
    }
    else if (res.cmd == Command::RestoreWindow) {
        qDebug() << "Command::RestoreWindow";
        showNormal();
    }
    else if (res.cmd == Command::MaximizeWindow) {
        showMaximized();
    }
    else if (res.cmd == Command::CloseApp) {
        qDebug() << "Command::CloseApp";
        close();
    }
    else if (res.cmd == Command::SetTime) {
        qDebug() << "Command::SetTime";
        isRewind_ = true;
        emit seekRequested(res.param);
        onPositionChanged(res.param);
    }
    else if (res.cmd == Command::DisableVoiceControl) {
        qDebug() << "Command::DisableVoiceControl";
        audioCommands_->setChecked(false);
        emit audioCommands_->toggled(false);
    }
    else if (res.cmd == Command::KeepAspectRatio) {
        qDebug() << "Command::KeepAspectRatio";
        sideRatio_->setChecked(true);
        emit sideRatio_->toggled(true);
    }
    else if (res.cmd == Command::StretchVideo) {
        qDebug() << "Command::StretchVideo";
        sideRatio_->setChecked(false);
        emit sideRatio_->toggled(false);
    }
    else {
        qDebug() << "Command::None";
    }
}

void Widget::showCommandHelp()
{
    QFile file("resources/commands.json");
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть commands.json");
        return;
    }

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    QJsonArray arr = doc.object().value("commands").toArray();

    QString html = "<h2>Голосовые команды</h2>";
    html += "<table border='1' cellpadding='6' cellspacing='0' width='100%'>";
    html += "<tr><th>Команда</th><th>Описание</th><th>Примеры</th></tr>";

    for (const QJsonValue& v : arr) {
        QJsonObject obj = v.toObject();
        QString name = obj.value("command").toString();
        QString desc = obj.value("description").toString();

        QStringList examples;
        for (const QJsonValue& e : obj.value("examples").toArray())
            examples << e.toString();
        if (examples.isEmpty()) {
            for (const QJsonValue& p : obj.value("phrases").toArray())
                examples << p.toString();
        }

        html += QString("<tr><td><b>%1</b></td><td>%2</td><td>%3</td></tr>")
                    .arg(name, desc, examples.join(", "));
    }

    html += "</table>";

    QDialog dialog(this);
    dialog.setWindowTitle("Голосовые команды");
    dialog.resize(700, 500);

    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    QTextBrowser* browser = new QTextBrowser(&dialog);
    browser->setHtml(html);
    layout->addWidget(browser);

    QPushButton* closeBtn = new QPushButton("Закрыть", &dialog);
    connect(closeBtn, &QPushButton::clicked, &dialog, &QDialog::accept);
    layout->addWidget(closeBtn, 0, Qt::AlignRight);

    dialog.exec();
}

void Widget::showHotkeysHelp()
{
    QString html = "<h2>Горячие клавиши</h2>";
    html += "<table border='1' cellpadding='6' cellspacing='0' width='100%'>";
    html += "<tr><th>Действие</th><th>Клавиша</th></tr>";

    // 👇 Ваш список hotkeys
    for (const auto& hk : hotkeys) {
        html += QString("<tr><td>%1</td><td><b>%2</b></td></tr>")
                    .arg(hk.action, hk.shortcut);
    }

    html += "</table>";

    QDialog dialog(this);
    dialog.setWindowTitle("Горячие клавиши");
    dialog.resize(600, 400);

    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    QTextBrowser* browser = new QTextBrowser(&dialog);
    browser->setHtml(html);
    layout->addWidget(browser);

    QPushButton* closeBtn = new QPushButton("Закрыть", &dialog);
    connect(closeBtn, &QPushButton::clicked, &dialog, &QDialog::accept);
    layout->addWidget(closeBtn, 0, Qt::AlignRight);

    dialog.exec();
}
