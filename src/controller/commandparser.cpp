#include "commandparser.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <regex>
#include <stdexcept>

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>

#include <QDebug>

static Command commandFromString(const std::string& name) {
    static const std::unordered_map<std::string, Command> names = {
        {"Stop", Command::Stop},
        {"Resume", Command::Resume},
        {"VolumeUp", Command::VolumeUp},
        {"VolumeDown", Command::VolumeDown},
        {"Mute", Command::Mute},
        {"Unmute", Command::Unmute},
        {"Next", Command::Next},
        {"Previous", Command::Previous},
        {"SeekForward", Command::SeekForward},
        {"SeekBackward", Command::SeekBackward},
        {"SpeedUp", Command::SpeedUp},
        {"SpeedDown", Command::SpeedDown},
        {"SetSpeed", Command::SetSpeed},
        {"SetTime", Command::SetTime},
        {"OpenPlaylist", Command::OpenPlaylist},
        {"ClosePlaylist", Command::ClosePlaylist},
        {"MinimizeWindow", Command::MinimizeWindow},
        {"RestoreWindow", Command::RestoreWindow},
        {"MaximizeWindow", Command::MaximizeWindow},
        {"CloseApp", Command::CloseApp},
        {"DisableVoiceControl", Command::DisableVoiceControl},
        {"KeepAspectRatio", Command::KeepAspectRatio},
        {"StretchVideo", Command::StretchVideo}
    };
    auto it = names.find(name);
    return it != names.end() ? it->second : Command::None;
}

bool CommandParser::loadFromFile(const std::string& path) {
    QFile file(QString::fromStdString(path));
    if (!file.open(QIODevice::ReadOnly)){
        return false;
    }

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()){
        return false;
    }

    QJsonArray commands = doc.object().value("commands").toArray();
    for (const QJsonValue& cmdVal : commands) {
        QJsonObject cmdObj = cmdVal.toObject();
        std::string cmdName = cmdObj.value("command").toString().toStdString();
        Command cmd = commandFromString(cmdName);
        if (cmd == Command::None){
            continue;
        }

        QJsonArray phrases = cmdObj.value("phrases").toArray();
        for (const QJsonValue& phraseVal : phrases) {
            std::string phrase = phraseVal.toString().toStdString();
            std::transform(phrase.begin(), phrase.end(), phrase.begin(),
                           [](unsigned char c) { return std::tolower(c); });
            map_[phrase] = cmd;
        }

        // Если команда SetSpeed — загружаем verbs и word
        if (cmd == Command::SetSpeed) {
            std::vector<std::string> verbsSpeed;
            std::string wordSpeed;

            QJsonArray verbs = cmdObj.value("verbs").toArray();
            for (const QJsonValue& v : verbs) {
                std::string verb = v.toString().toStdString();
                std::transform(verb.begin(), verb.end(), verb.begin(),
                               [](unsigned char c) { return std::tolower(c); });
                verbsSpeed.push_back(verb);
            }

            wordSpeed = cmdObj.value("word").toString().toStdString();
            std::transform(wordSpeed.begin(), wordSpeed.end(), wordSpeed.begin(),
                           [](unsigned char c) { return std::tolower(c); });

            patternSpeed_.setData(wordSpeed, verbsSpeed);
            patternSpeed_.build();
        }
        if (cmd == Command::SetTime) {
            std::vector<std::string> verbsTime;
            std::string word;
            std::vector<std::string> extraWords;

            QJsonArray verbs = cmdObj.value("verbs").toArray();
            for (const QJsonValue& v : verbs) {
                std::string verb = v.toString().toStdString();
                std::transform(verb.begin(), verb.end(), verb.begin(),
                               [](unsigned char c) { return std::tolower(c); });
                verbsTime.push_back(verb);
            }

            word = cmdObj.value("word").toString().toStdString();
            std::transform(word.begin(), word.end(), word.begin(),
                           [](unsigned char c) { return std::tolower(c); });

            QJsonArray extra = cmdObj.value("extraWords").toArray();
            for (const QJsonValue& e : extra) {
                std::string w = e.toString().toStdString();
                std::transform(w.begin(), w.end(), w.begin(),
                               [](unsigned char c) { return std::tolower(c); });
                extraWords.push_back(w);
            }

            patternTime_.setData(word, extraWords, verbsTime);
            patternTime_.build();
        }
    }
    return true;
}

bool CommandParser::loadNumbersFromFile(const std::string& path) {
    QFile file(QString::fromStdString(path));
    if (!file.open(QIODevice::ReadOnly)) return false;

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) return false;

    QJsonObject numbers = doc.object().value("numbers").toObject();
    wordNumbers_.clear();
    for (auto it = numbers.begin(); it != numbers.end(); ++it) {
        std::string word = it.key().toStdString();
        std::string digit = it.value().toString().toStdString();
        std::transform(word.begin(), word.end(), word.begin(),
                       [](unsigned char c) { return std::tolower(c); });
        wordNumbers_[word] = digit;
    }
    return true;
}

CommandParser::Result CommandParser::parseWithParam(const std::string& text) const {
    std::string lower = text;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    lower = replaceWordNumbers(lower);
    qDebug() << "after replace:" << QString::fromStdString(lower);

    const auto patternSpeed = patternSpeed_.pattern();
    if (!patternSpeed.empty()) {
        std::regex speedRe(patternSpeed, std::regex::icase);
        std::smatch m;
        if (std::regex_search(lower, m, speedRe)) {
            std::string num = m[2].str(); // группа 2 — число
            std::replace(num.begin(), num.end(), ',', '.');
            double val = std::clamp(std::stod(num), 0.5, 4.0);
            return {Command::SetSpeed, val};
        }
    }

    const auto patternTime = patternTime_.pattern();
    if (!patternTime.empty()) {
        std::regex timeRe(patternTime, std::regex::icase);
        std::smatch m;
        if (std::regex_search(lower, m, timeRe)) {
            double total = 0.0;

            auto addUnit = [&](const std::ssub_match& numMatch,
                               const std::ssub_match& unitMatch) {
                if (!numMatch.matched || numMatch.str().empty()) return;
                double num = std::stod(numMatch.str());
                std::string unit = unitMatch.matched ? unitMatch.str() : "";
                if (unit.find("час") != std::string::npos) total += num * 3600;
                else if (unit.find("мин") != std::string::npos) total += num * 60;
                else total += num; // секунды или без единицы
            };

            addUnit(m[3], m[4]); // первое число
            addUnit(m[5], m[6]); // второе число
            addUnit(m[7], m[8]); // третье число

            return {Command::SetTime, total};
        }
    }

    auto it = map_.find(lower);
    if (it != map_.end()){
        return {it->second, 0.0};
    }

    for (const auto& [key, cmd] : map_) {
        if (lower.find(key) != std::string::npos){
            return {cmd, 0.0};
        }
    }

    return {Command::None, 0.0};
}

std::string CommandParser::replaceWordNumbers(const std::string& text) const {
    std::vector<std::string> keys;
    keys.reserve(wordNumbers_.size());
    for (const auto& [word, digit] : wordNumbers_){
        keys.push_back(word);
    }
    std::sort(keys.begin(), keys.end(),
              [](const std::string& a, const std::string& b) {
                  return a.size() > b.size();
              });

    std::string result = text;
    for (const std::string& word : keys) {
        const std::string& digit = wordNumbers_.at(word);
        size_t pos = 0;
        while ((pos = result.find(word, pos)) != std::string::npos) {
            bool leftOk = (pos == 0) || !std::isalpha(static_cast<unsigned char>(result[pos - 1]));
            bool rightOk = (pos + word.size() == result.size()) ||
                           !std::isalpha(static_cast<unsigned char>(result[pos + word.size()]));
            if (leftOk && rightOk) {
                result.replace(pos, word.size(), digit);
                pos += digit.size();
            } else {
                pos += word.size();
            }
        }
    }

    static const std::regex mergeRe(
        R"((10|20|30|40|50|60|70|80|90)\s+(\d)\s*(час[а-я]*|мин[а-я]*|сек[а-я]*))",
        std::regex::icase);

    std::string merged = result;
    std::smatch m;
    while (std::regex_search(merged, m, mergeRe)) {
        int tens = std::stoi(m[1].str());
        int units = std::stoi(m[2].str());
        int combined = tens + units;
        std::string replacement = std::to_string(combined) + " " + m[3].str();
        merged = m.prefix().str() + replacement + m.suffix().str();
    }

    return merged;
}
