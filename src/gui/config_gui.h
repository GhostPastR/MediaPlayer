#ifndef CONFIG_GUI_H
#define CONFIG_GUI_H

#include <QString>
#include <QStringList>

namespace gui {

struct HotkeyInfo {
    QString action;    // "Воспроизведение / Пауза"
    QString shortcut;  // "Space"
};

const QStringList videoFormats = {
    "*.mp4", "*.mkv", "*.avi", "*.mov", "*.webm", "*.flv", "*.wmv", "*.m4v"
};

const QStringList audioFormats = {
    "*.mp3", "*.wav", "*.flac", "*.aac", "*.ogg", "*.m4a", "*.opus"
};

const QStringList allFormats = videoFormats + audioFormats;

}

#endif // CONFIG_GUI_H
