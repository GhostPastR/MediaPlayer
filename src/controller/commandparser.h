#ifndef COMMANDPARSER_H
#define COMMANDPARSER_H

#include <string>
#include <unordered_map>
#include <vector>

#include "patternspeed.h"
#include "patterntime.h"

enum class Command {
    None,
    Stop,
    Resume,
    VolumeUp,
    VolumeDown,
    Mute,
    Unmute,
    Next,
    Previous,
    SeekForward,
    SeekBackward,
    SeekForwardBy,
    SeekBackwardBy,
    SpeedUp,
    SpeedDown,
    SetSpeed,
    SetTime,
    OpenPlaylist,
    ClosePlaylist,
    MinimizeWindow,
    RestoreWindow,
    MaximizeWindow,
    CloseApp,
    DisableVoiceControl,
    KeepAspectRatio,
    StretchVideo,
    Help
};

class CommandParser {
public:
    struct Result {
        Command cmd = Command::None;
        double param = 0.0;
    };

    // Загружает команды из JSON-файла. Возвращает true при успехе.
    bool loadFromFile(const std::string& path);
    bool loadNumbersFromFile(const std::string &path);
    Result parseWithParam(const std::string& text) const;
private:
    std::unordered_map<std::string, Command> map_;
    std::unordered_map<std::string, std::string> wordNumbers_;

    PatternSpeed patternSpeed_;
    PatternTime patternTime_;
    std::string replaceWordNumbers(const std::string &text) const;
};

#endif // COMMANDPARSER_H
