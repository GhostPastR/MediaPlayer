#ifndef COMMANDPARSER_H
#define COMMANDPARSER_H

#include <string>
#include <unordered_map>
#include <vector>

#include "patternspeed.h"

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
    OpenPlaylist,
    ClosePlaylist
};

class CommandParser {
public:
    struct Result {
        Command cmd = Command::None;
        double param = 0.0;
    };

    // Загружает команды из JSON-файла. Возвращает true при успехе.
    bool loadFromFile(const std::string& path);

    Result parseWithParam(const std::string& text) const;

private:
    std::unordered_map<std::string, Command> map_;

    PatternSpeed patternSpeed_;

//    std::vector<std::string> speedVerbs_;
//    std::string speedWord_;
};

#endif // COMMANDPARSER_H
