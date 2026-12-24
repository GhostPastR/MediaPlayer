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
#include <QKeyEvent>

#include "formplaylist.h"
#include "system/system_function.h"
#include "controller/voicecontroller.h"
#include "gui/videoglwidget.h"
#include "gui/helpwidget.h"
#include "gui/resourceloader.h"
#include "gui/animationpanel.h"

#include <QDebug>


constexpr int TimeIntervalMSec = 100;
constexpr int MaxAudioVolume = 100;
constexpr int StepTime = 10;
constexpr int TabSlider = 10;

const QSize SizeControlButton(32, 32);
const QSize SizeToolButton(28, 28);
const QSize SizeEmptyIcon(16, 16);
const QList<int> SizeSplitter{800, 400};

const QString NamePlayButton = "playButton";
const QString NamePrevButton = "prevButton";
const QString NameNextButton = "nextButton";
const QString NameSeekBackButton = "seekBackButton";
const QString NameSeekForwardButton = "seekForwardButton";
const QString NameOpenFileButton = "openFileButton";
const QString NamePlaylistButton = "playlistButton";
const QString NameSoundButton = "soundButton";
const QString NameSettingsButton = "settingsButton";
const QString NameSliderTime = "sliderTime";
const QString NameFullScreenButton = "fullScreenButton";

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
    setWindowTitle(gui::TextTitle);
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
    if (!parser_.loadFromFile(gui::CommandsJson.toStdString())) {
        qWarning() << QString("Failed to load %1").arg(gui::CommandsJson);
    }
    if (!parser_.loadNumbersFromFile(gui::NumbersJson.toStdString())) {
        qWarning() << QString("Failed to load %1").arg(gui::NumbersJson);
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
    splitter->setSizes(SizeSplitter);
    layout_ = new QHBoxLayout(ui->wVideo);
    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->addWidget(splitter);

    formPlayList_->hide();
    connect(formPlayList_, &FormPlayList::openFile, this, [this](const QString& file) {
        file_ = file;
        start();
    });
    connect(formPlayList_, &FormPlayList::stopPlayback, this, [this]() {
        closeVideo();
    });
    if(!listFile.empty()){
        file_ = listFile.front();
    }

    connect(ui->sliderTime, &SeekSlider::clickedAt, this, [this](int value) {
        isRewind_ = true;
        emit seekRequested(value);
    });
    connect(ui->sliderTime, &SeekSlider::hoverValueChanged, this,
            [this](const QPoint &sliderLocalPos, int value) {
        if(!valueTime_){
            valueTime_ = new QLabel(this);
            valueTime_->setObjectName(NameSliderTime);
        }
        valueTime_->setText(timeConvert(value));
        valueTime_->adjustSize();

        QPoint cursor = ui->sliderTime->mapTo(this, sliderLocalPos);

        int x = cursor.x() - valueTime_->width() / 2;
        int y = ui->sliderTime->mapTo(this, QPoint(0, 0)).y()
                - valueTime_->height() - TabSlider;

        // Ограничение по горизонтали
        x = qBound(0, x, width() - valueTime_->width());
        // Ограничение по вертикали (если родитель невысокий)
        y = qBound(0, y, height() - valueTime_->height());

        valueTime_->move(x, y);
        valueTime_->show();
        valueTime_->raise();
    });

    connect(ui->sliderTime, &SeekSlider::hoverLeft, this, [this] {
        if(valueTime_){
            valueTime_->hide();
        }
    });


    ui->pbPlay->setObjectName(NamePlayButton);
    ui->pbPlay->setIcon(QIcon(gui::IconNamePlay));
    ui->pbPlay->setIconSize(SizeControlButton);

    ui->pbBackItem->setObjectName(NamePrevButton);
    ui->pbBackItem->setIcon(QIcon(gui::IconNameVideoPrev));
    ui->pbBackItem->setIconSize(SizeControlButton);

    ui->pbNextItem->setObjectName(NameNextButton);
    ui->pbNextItem->setIcon(QIcon(gui::IconNameVideoNext));
    ui->pbNextItem->setIconSize(SizeControlButton);

    ui->pbBack->setObjectName(NameSeekBackButton);
    ui->pbBack->setIcon(QIcon(gui::IconNameSeekBack10));
    ui->pbBack->setIconSize(SizeControlButton);

    ui->pbNext->setObjectName(NameSeekForwardButton);
    ui->pbNext->setIcon(QIcon(gui::IconNameSeekForward10));
    ui->pbNext->setIconSize(SizeControlButton);

    ui->pbOpenFile->setObjectName(NameOpenFileButton);
    ui->pbOpenFile->setIcon(QIcon(gui::IconNameOpenFile));
    ui->pbOpenFile->setIconSize(SizeControlButton);

    ui->pbListFile->setObjectName(NamePlaylistButton);
    ui->pbListFile->setIcon(QIcon(gui::IconNameOpenPlaylist));
    ui->pbListFile->setIconSize(SizeControlButton);
    ui->pbListFile->setCheckable(true);
    connect(ui->pbListFile, &QPushButton::toggled, this, [this](bool checked) {
        if (checked) {
            ui->pbListFile->setIcon(QIcon(gui::IconNameClosePlaylist));
            formPlayList_->show();
        }
        else {
            ui->pbListFile->setIcon(QIcon(gui::IconNameOpenPlaylist));
            formPlayList_->hide();
        }
    });

    ui->pbFullScreen->setObjectName(NameFullScreenButton);
    ui->pbFullScreen->setIcon(QIcon(gui::IconNameExpand));
    ui->pbFullScreen->setIconSize(SizeControlButton);
    ui->pbFullScreen->setCheckable(true);
    connect(ui->pbFullScreen, &QPushButton::toggled, this, [this](bool checked) {
        if (checked) {
            isMaximized_ = windowState() & Qt::WindowMaximized;
            ui->pbFullScreen->setIcon(QIcon(gui::IconNameCollapse));
            animationPanel_->enterFullScreen();
        }
        else {
            animationPanel_->exitFullScreen();
            ui->pbFullScreen->setIcon(QIcon(gui::IconNameExpand));
            if (isMaximized_) {
                showMaximized();
            }
            else {
                showNormal();
            }
        }
    });

    ui->pbSound->setObjectName(NameSoundButton);
    ui->pbSound->setIcon(QIcon(gui::IconNameSound));
    ui->pbSound->setIconSize(SizeControlButton);
    ui->pbSound->setCheckable(true);
    connect(ui->pbSound, &QPushButton::toggled, this, [this](bool checked) {
        if (checked) {
            volumeAudio_ = ui->audioVolume->value();
            setAudioVolume(0);
            ui->audioVolume->setValue(0);
        }
        else {
            setAudioVolume(volumeAudio_);
            ui->audioVolume->setValue(volumeAudio_);
        }
    });
    connect(ui->audioVolume, &AudioSlider::clickedAt, this, [this](int value) {
        setAudioVolume(value);
    });


    ui->settingsButton->setObjectName(NameSettingsButton);
    ui->settingsButton->setIcon(QIcon(gui::IconNameSettings));
    ui->settingsButton->setIconSize(SizeToolButton);
    ui->settingsButton->setPopupMode(QToolButton::InstantPopup);

    initMenu();

    animationPanel_ = std::make_unique<AnimationPanel>(ui->wControl, this);
    animationPanel_->init();
}

void Widget::start()
{
    closeVideo();
    if(file_.isEmpty()){
        qDebug() << "Error path empty!";
        return;
    }

    decodeThread_ = QThreadPtr<QThread>(new QThread());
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

    setAudioVolume(ui->audioVolume->value());

    resetTimer();

    isPaused_ = false;
    playOnStop(true);
    videoWidget_->setCoverArt(decoder_->extractCoverArt());
    decodeThread_->start();
}

bool Widget::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::MouseMove) {
        animationPanel_->handlerEventFilter();
    }

    if (event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent*>(event);
        if(watched != qApp->focusWidget()){
            return false;
        }

        std::optional<CommandParser::Result> command;
        if ((keyEvent->key() == Qt::Key_Space) && !keyEvent->isAutoRepeat()) {
            command = {isPaused_ ? Command::Resume : Command::Stop, 0};
        }
        else if(keyEvent->key() == Qt::Key_Left){
            command = {Command::SeekBackward, 0};
        }
        else if(keyEvent->key() == Qt::Key_Right){
            command = {Command::SeekForward, 0};
        }
        else if(keyEvent->key() == Qt::Key_Up){
            command = {Command::VolumeUp, 0};
        }
        else if(keyEvent->key() == Qt::Key_Down){
            command = {Command::VolumeDown, 0};
        }
        else if((keyEvent->key() == Qt::Key_M) && !(keyEvent->modifiers() & Qt::ShiftModifier)){
            command = {Command::Mute, 0};
        }
        else if((keyEvent->key() == Qt::Key_M) && (keyEvent->modifiers() & Qt::ShiftModifier)){
            command = {Command::Unmute, 0};
        }
        else if(keyEvent->key() == Qt::Key_N){
            command = {Command::Next, 0};
        }
        else if(keyEvent->key() == Qt::Key_P){
            command = {Command::Previous, 0};
        }
        else if ((keyEvent->key() == Qt::Key_Plus) ||
            ((keyEvent->key() == Qt::Key_Equal) && (keyEvent->modifiers() & Qt::ShiftModifier))) {
            command = {Command::SpeedUp, 0};
        }
        else if (keyEvent->key() == Qt::Key_Minus) {
            command = {Command::SpeedDown, 0};
        }
        else if(keyEvent->key() == Qt::Key_F){
            command = {Command::MaximizeWindow, 0};
        }
        else if(keyEvent->key() == Qt::Key_Escape){
            command = {Command::MinimizeWindow, 0};
        }
        else if((keyEvent->key() == Qt::Key_F1) && !keyEvent->isAutoRepeat()){
            command = {Command::Help, 0};
        }
        else if((keyEvent->key() == Qt::Key_F12) && !keyEvent->isAutoRepeat()){
            command = {Command::CloseApp, 0};
        }
        else if((keyEvent->key() == Qt::Key_F2) && !keyEvent->isAutoRepeat()){
            command = {Command::OpenPlaylist, 0};
        }
        else if((keyEvent->key() == Qt::Key_F3) && !keyEvent->isAutoRepeat()){
            command = {Command::ClosePlaylist, 0};
        }
        else if((keyEvent->key() == Qt::Key_F4) && !keyEvent->isAutoRepeat()){
            openVideo();
        }
        else if((keyEvent->key() == Qt::Key_F5) && !keyEvent->isAutoRepeat()){

            formPlayList_->addFolder();
        }
        else{
            return QWidget::eventFilter(watched, event);
        }
        if(command.has_value()){
            handleCommand(command.value());
        }
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

void Widget::resizeEvent(QResizeEvent *e)
{
    QWidget::resizeEvent(e);
    animationPanel_->handlerResizeEvent();
}

void Widget::on_pbOpenFile_clicked()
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
    if(position > 0){
        volumeAudio_ = ui->audioVolume->value();
    }
    setAudioVolume(position);
    const QSignalBlocker blocker(ui->pbSound);
    ui->pbSound->setChecked(position == 0);
}

void Widget::on_pbBack_clicked()
{
    double time = ui->sliderTime->value() - StepTime;
    auto newTime = time < 0 ? 0 : time;
    if(decoder_){
        decoder_->seek(newTime);
    }
    ui->sliderTime->setValue(time);
}

void Widget::on_pbNext_clicked()
{
    double time = ui->sliderTime->value() + StepTime;
    auto newTime = time > durationVideo_ ? durationVideo_ : time;
    if(decoder_){
        decoder_->seek(newTime);
    }
    ui->sliderTime->setValue(time);
}

void Widget::on_pbNextItem_clicked()
{
    formPlayList_->nextItem();
}

void Widget::on_pbBackItem_clicked()
{
    formPlayList_->priorItem();
}

void Widget::initMenu()
{
    QMenu *menu = new QMenu(ui->settingsButton);

    QPixmap transparent(SizeEmptyIcon);
    transparent.fill(Qt::transparent);
    QIcon emptyIcon(transparent);

    // --- Подменю «Скорость» ---
    {
        speedMenu_ = menu->addMenu(gui::TextSpeed);
        speedMenu_->setIcon(emptyIcon);
        QActionGroup *speedGroup = new QActionGroup(this);
        speedGroup->setExclusive(true);

        for (const auto &s : gui::Speeds) {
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
//    menu->addAction("gui::TextSubtitles");         // если есть

    // --- Флажок «Соотношение сторон» ---
    {
        sideRatio_ = menu->addAction(gui::TextMaintainBalanceBetweenSides);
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
        audioCommands_ = menu->addAction(gui::TextTurnOnOffAudioCommands);
        audioCommands_->setCheckable(true);
        audioCommands_->setChecked(false);
        connect(audioCommands_, &QAction::triggered, this, [this](bool checked) {
            if(checked){
                loadVoice_.reset(new ResourceLoader());
                connect(loadVoice_.get(), ResourceLoader::finishedLoading, this,
                        [this](VoiceController *vc){
                    voiceController_.reset(vc);
                    voiceController_->setCommand([this](const QString& text) {
                        auto res = parser_.parseWithParam(text.toStdString());
                        handleCommand(res);
                    });
                    voiceController_->start();
                    audioCommands_->setChecked(true);
                });
                loadVoice_->start();
            }
            else{
                voiceController_.reset();
                loadVoice_.reset();
                audioCommands_->setChecked(false);
            }
        });
    }
    menu->addSeparator();
    {
        auto action = menu->addAction(gui::TextHelp);
        action->setIcon(emptyIcon);
        connect(action, &QAction::triggered, this, &Widget::showHelp);
    }

    ui->settingsButton->setMenu(menu);
}

void Widget::openVideo()
{
    const auto path = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    const auto videoFormat = gui::VideoFormats.join(" ");
    const auto audioFormat = gui::AudioFormats.join(" ");
    const auto allFormat = videoFormat + " " + audioFormat;

    const auto mediaFile = QString("%1 (%2);; %3 (%4);; %5 (%6);; %7 (*.*)")
            .arg(gui::TextMediaFile)
            .arg(allFormat)
            .arg(gui::TextVideo)
            .arg(videoFormat)
            .arg(gui::TextAudio)
            .arg(audioFormat)
            .arg(gui::TextAllFile);

    QString fileName = QFileDialog::getOpenFileName(
                this,
                gui::TextTitleOpenFileDialog,
                path,
                mediaFile,
                nullptr,
                QFileDialog::DontUseNativeDialog);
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
    videoWidget_->closeVideo();
}

void Widget::playOnStop(bool flag)
{
    if(decoder_){
        ui->pbPlay->setIcon(flag ? QIcon(gui::IconNamePause) : QIcon(gui::IconNamePlay));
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

void Widget::selectSpeedFromParam(double param)
{
    const auto& actions = speedMenu_->actions();
    auto item = std::find_if(std::begin(actions), std::end(actions), [param](const auto &it){
        return it->data().toDouble() == param;
    });
    if(item != actions.end()){
        (*item)->trigger();
    }
}

void Widget::handleCommand(const CommandParser::Result &command)
{
    if (command.cmd == Command::Stop) {
        qDebug() << "Command::Stop";
        isPaused_ = true;
        playOnStop(false);
    }
    else if (command.cmd == Command::Resume) {
        qDebug() << "Command::Resume";
        isPaused_ = false;
        playOnStop(true);
    }
    else if (command.cmd == Command::VolumeUp) {
        qDebug() << "Command::VolumeUp";
        ui->audioVolume->setValue(ui->audioVolume->value() + MaxAudioVolume * 0.1);
        on_audioVolume_sliderMoved(ui->audioVolume->value());
    }
    else if (command.cmd == Command::VolumeDown) {
        qDebug() << "Command::VolumeDown";
        ui->audioVolume->setValue(ui->audioVolume->value() - MaxAudioVolume * 0.1);
        on_audioVolume_sliderMoved(ui->audioVolume->value());
    }
    else if (command.cmd == Command::Mute) {
        emit ui->pbSound->toggled(true);
    }
    else if (command.cmd == Command::Unmute) {
        emit ui->pbSound->toggled(false);
    }
    else if (command.cmd == Command::Next) {
        qDebug() << "Command::Next";
        on_pbNextItem_clicked();
    }
    else if (command.cmd == Command::Previous) {
        qDebug() << "Command::Previous";
        on_pbBackItem_clicked();
    }
    else if (command.cmd == Command::SeekForward) {
        qDebug() << "Command::SeekForward";
        on_pbNext_clicked();
    }
    else if (command.cmd == Command::SeekBackward) {
        qDebug() << "Command::SeekBackward";
        on_pbBack_clicked();
    }
    else if (command.cmd == Command::SeekForwardBy) {
        // player->seek(player->position() + command.param);
    }
    else if (command.cmd == Command::SeekBackwardBy) {
        // player->seek(player->position() - command.param);
    }
    else if (command.cmd == Command::SpeedUp) {
        qDebug() << "Command::SpeedUp";
        const auto speed = std::clamp(speedVideo_ + 0.5, 0.5, 4.0);
        selectSpeedFromParam(speed);
    }
    else if (command.cmd == Command::SpeedDown) {
        qDebug() << "Command::SpeedDown";
        const auto speed = std::clamp(speedVideo_ - 0.5, 0.5, 4.0);
        selectSpeedFromParam(speed);
    }
    else if (command.cmd == Command::SetSpeed) {
        qDebug() << "Command::SetSpeed";
        selectSpeedFromParam(command.param);
    }
    else if (command.cmd == Command::OpenPlaylist) {
        qDebug() << "Command::OpenPlaylist";
        emit ui->pbListFile->toggled(true);
    }
    else if (command.cmd == Command::ClosePlaylist) {
        qDebug() << "Command::ClosePlaylist";
        emit ui->pbListFile->toggled(false);
    }
    else if (command.cmd == Command::MinimizeWindow) {
        qDebug() << "Command::MinimizeWindow";
        if(windowState() & Qt::WindowFullScreen){
            ui->pbFullScreen->setChecked(false);
        }
        else{
            showMinimized();
        }
    }
    else if (command.cmd == Command::RestoreWindow) {
        qDebug() << "Command::RestoreWindow";
        showNormal();
    }
    else if (command.cmd == Command::MaximizeWindow) {
        showMaximized();
    }
    else if (command.cmd == Command::CloseApp) {
        qDebug() << "Command::CloseApp";
        close();
    }
    else if (command.cmd == Command::SetTime) {
        qDebug() << "Command::SetTime";
        isRewind_ = true;
        emit seekRequested(command.param);
        onPositionChanged(command.param);
    }
    else if (command.cmd == Command::DisableVoiceControl) {
        qDebug() << "Command::DisableVoiceControl";
        emit audioCommands_->triggered(false);
    }
    else if (command.cmd == Command::KeepAspectRatio) {
        qDebug() << "Command::KeepAspectRatio";
        sideRatio_->setChecked(true);
    }
    else if (command.cmd == Command::StretchVideo) {
        qDebug() << "Command::StretchVideo";
        sideRatio_->setChecked(false);
    }
    else if (command.cmd == Command::Help) {
        qDebug() << "Command::Help";
        showHelp();
    }
    else {
        qDebug() << "Command::None";
    }
}

void Widget::showHelp()
{
    HelpWidget dialog(this);
    dialog.init();
    dialog.exec();
}

void Widget::resetTimer()
{
    if(!timer_){
        timer_ = std::make_unique<QTimer>();
        timer_->setInterval(TimeIntervalMSec);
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
}

void Widget::setAudioVolume(int volume)
{
    if(decoder_){
        decoder_->setVolume(static_cast<float>(volume) / MaxAudioVolume);
    }
    if (volume == 0) {
        ui->pbSound->setIcon(QIcon(gui::IconNameMute));
    }
    else {
        ui->pbSound->setIcon(QIcon(gui::IconNameSound));
    }
}
