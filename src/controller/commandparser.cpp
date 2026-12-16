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

static const std::unordered_map<std::string, std::string> kWordNumbers = {
    // Целые
    {"ноль", "0"}, {"нуль", "0"},
    {"один", "1"}, {"одна", "1"}, {"одну", "1"},
    {"два", "2"}, {"две", "2"}, {"двух", "2"},
    {"три", "3"}, {"трёх", "3"}, {"трех", "3"},
    {"четыре", "4"}, {"четырёх", "4"}, {"четырех", "4"},
    {"пять", "5"}, {"пяти", "5"},
    {"шесть", "6"}, {"шести", "6"},
    {"семь", "7"}, {"семи", "7"},
    {"восемь", "8"}, {"восьми", "8"},
    {"девять", "9"}, {"девяти", "9"},
    {"десять", "10"}, {"десяти", "10"},
    {"одиннадцать", "11"}, {"двенадцать", "12"},
    {"тринадцать", "13"}, {"четырнадцать", "14"},
    {"пятнадцать", "15"}, {"шестнадцать", "16"},
    {"семнадцать", "17"}, {"восемнадцать", "18"},
    {"девятнадцать", "19"},
    {"двадцать", "20"}, {"двадцати", "20"},
    {"тридцать", "30"}, {"тридцати", "30"},
    {"сорок", "40"}, {"сорока", "40"},
    {"пятьдесят", "50"}, {"пятидесяти", "50"},
    {"шестьдесят", "60"}, {"семьдесят", "70"},
    {"восемьдесят", "80"}, {"девяносто", "90"},
    {"сто", "100"},

    // Половинные
    {"полтора", "1.5"}, {"полторы", "1.5"}, {"полутора", "1.5"},
    {"два с половиной", "2.5"}, {"две с половиной", "2.5"},
    {"три с половиной", "3.5"}, {"трёх с половиной", "3.5"},
    {"четыре с половиной", "4.5"},
    {"пять с половиной", "5.5"},

    // 0.5 — «половина», «пол»
    {"половина", "0.5"}, {"пол", "0.5"}, {"полсекунды", "0.5"}
};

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
        {"OpenPlaylist", Command::OpenPlaylist},
        {"ClosePlaylist", Command::ClosePlaylist}
    };
    auto it = names.find(name);
    return it != names.end() ? it->second : Command::None;
}

static std::string replaceWordNumbers(const std::string& text) {
    // Сортируем ключи по убыванию длины
    std::vector<std::string> keys;
    keys.reserve(kWordNumbers.size());
    for (const auto& [word, digit] : kWordNumbers){
        keys.push_back(word);
    }
    std::sort(keys.begin(), keys.end(), [](const std::string& a, const std::string& b) {
        return a.size() > b.size();
    });

    std::string result = text;
    for (const std::string& word : keys) {
        const std::string& digit = kWordNumbers.at(word);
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
    return result;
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
    }
    return true;
}

CommandParser::Result CommandParser::parseWithParam(const std::string& text) const {
    std::string lower = text;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return std::tolower(c); });
qDebug() << "lower" << QString::fromStdString(lower);
    lower = replaceWordNumbers(lower);
qDebug() << "+lower" << QString::fromStdString(lower);

//    std::smatch m;

//    // 1. Перемотка на N секунд: "перемотай вперёд на 30 секунд"
//    static const std::regex seekRe(
//        R"((перемотай|перемотать|промотай|промотать)\s+(вперёд|вперед|назад)\s+на\s+(\d+(?:[.,]\d+)?)\s*секунд)",
//        std::regex::icase);
//    if (std::regex_search(lower, m, seekRe)) {
//        std::string num = m[3].str();
//        std::replace(num.begin(), num.end(), ',', '.');
//        double val = std::stod(num);
//        bool forward = (m[2].str() == "вперёд" || m[2].str() == "вперед");
//        return {forward ? Command::SeekForwardBy : Command::SeekBackwardBy, val};
//    }

//    // 2. Упрощённый вариант: "вперёд на 30 секунд"
//    static const std::regex seekShortRe(
//        R"((вперёд|вперед|назад)\s+на\s+(\d+(?:[.,]\d+)?)\s*секунд)",
//        std::regex::icase);
//    if (std::regex_search(lower, m, seekShortRe)) {
//        std::string num = m[2].str();
//        std::replace(num.begin(), num.end(), ',', '.');
//        double val = std::stod(num);
//        bool forward = (m[1].str() == "вперёд" || m[1].str() == "вперед");
//        return {forward ? Command::SeekForwardBy : Command::SeekBackwardBy, val};
//    }

//    // 3. "на 30 секунд вперёд"
//    static const std::regex seekPostRe(
//        R"(на\s+(\d+(?:[.,]\d+)?)\s*секунд\s+(вперёд|вперед|назад))",
//        std::regex::icase);
//    if (std::regex_search(lower, m, seekPostRe)) {
//        std::string num = m[1].str();
//        std::replace(num.begin(), num.end(), ',', '.');
//        double val = std::stod(num);
//        bool forward = (m[2].str() == "вперёд" || m[2].str() == "вперед");
//        return {forward ? Command::SeekForwardBy : Command::SeekBackwardBy, val};
//    }

    // 4. Установка скорости: "выстави скорость 3"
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
    // 5. Обычные команды без параметров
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
