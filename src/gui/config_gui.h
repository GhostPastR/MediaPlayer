#ifndef CONFIG_GUI_H
#define CONFIG_GUI_H

#include <QString>
#include <QStringList>

namespace gui {

struct HotkeyInfo {
    QString action;    // "Воспроизведение / Пауза"
    QString shortcut;  // "Space"
};

const QStringList VideoFormats = {
    "*.mp4", "*.mkv", "*.avi", "*.mov", "*.webm", "*.flv", "*.wmv", "*.m4v"
};

const QStringList AudioFormats = {
    "*.mp3", "*.wav", "*.flac", "*.aac", "*.ogg", "*.m4a", "*.opus"
};
const auto AllFormats = VideoFormats + AudioFormats;

struct SpeedItem {
    const char *label;
    double value;
};

const QList<SpeedItem> Speeds = {
    {"0.5×", 0.5},
    {"1.0×", 1.0},
    {"1.5×", 1.5},
    {"2.0×", 2.0},
    {"2.5×", 2.5},
    {"3.0×", 3.0},
    {"3.5×", 3.5},
    {"4.0×", 4.0},
};

const QString TextMediaFile = QObject::tr("Медиафайлы");
const QString TextVideo = QObject::tr("Видео");
const QString TextAudio = QObject::tr("Аудио");
const QString TextAllFile = QObject::tr("Все файлы");
const QString TextTitleOpenFileDialog = QObject::tr("Открыть медиафайл");
const QString TextTitle = QObject::tr("Медиаплеер");
const QString TextSpeed = QObject::tr("Скорость");
const QString TextSubtitles = QObject::tr("Субтитры");
const QString TextMaintainBalanceBetweenSides = QObject::tr("Сохранять соотношение сторон");
const QString TextTurnOnOffAudioCommands = QObject::tr("Вкл/Выкл Аудио команды");
const QString TextHelp = QObject::tr("Справка");
const QString TextDirect = QObject::tr("Выберите директорию");
const QString TextMessageBoxTitleDelete = QObject::tr("Удаление");
const QString TextMessageBoxText = QObject::tr("Остановить воспроизведение?");

const QString CommandsJson = QStringLiteral("resources/commands.json");
const QString NumbersJson = QStringLiteral("resources/numbers.json");

//const QString IconName();
const QString IconNamePlay = QStringLiteral(":/images/play.svg");
const QString IconNamePause = QStringLiteral(":/images/pause.svg");
const QString IconNameVideoPrev = QStringLiteral(":/images/video_prev.svg");
const QString IconNameVideoNext = QStringLiteral(":/images/video_next.svg");
const QString IconNameSeekBack10 = QStringLiteral(":/images/seek_back10.svg");
const QString IconNameSeekForward10 = QStringLiteral(":/images/seek_forward10.svg");
const QString IconNameOpenFile = QStringLiteral(":/images/open_file.svg");
const QString IconNameOpenPlaylist = QStringLiteral(":/images/open_playlist.svg");
const QString IconNameClosePlaylist = QStringLiteral(":/images/close_playlist.svg");
const QString IconNameSound = QStringLiteral(":/images/sound.svg");
const QString IconNameMute = QStringLiteral(":/images/mute.svg");
const QString IconNameSettings = QStringLiteral(":/images/settings.svg");
const QString IconNameFolder = QStringLiteral(":/images/folder.svg");
const QString IconNameAddPlaylist = QStringLiteral(":/images/add_playlist.svg");
const QString IconNameClearPlaylist = QStringLiteral(":/images/clear_playlist.svg");
const QString IconNameSoundOn = QStringLiteral(":/images/sound_on.svg");
const QString IconNameExpand = QStringLiteral(":/images/expand.svg");
const QString IconNameCollapse = QStringLiteral(":/images/collapse.svg");


const QString PathModel = QStringLiteral("resources/models/vosk-model-small-ru");

}

#endif // CONFIG_GUI_H
