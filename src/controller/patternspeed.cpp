#include "patternspeed.h"

#include <QDebug>

PatternSpeed::PatternSpeed()
{

}

void PatternSpeed::setData(const std::string &word, const std::vector<std::string> &verbs)
{
    word_ = word;
    verbs_ = verbs;
}

std::string PatternSpeed::pattern() const
{
    return pattern_;
}

void PatternSpeed::build()
{
    std::string verbsPattern;
    for (const auto& v : verbs_) {
        if (!verbsPattern.empty()){
            verbsPattern += "|";
        }
        verbsPattern += v;
    }

    std::string pattern;
    if (!verbsPattern.empty() && !word_.empty()) {
        // Глаголы опциональны, слово «скорость» опционально, число обязательно
        pattern = "(" + verbsPattern + ")?\\s*" + word_ + "?\\s*(\\d+(?:[.,]\\d+)?)";
    }
    else if (!verbsPattern.empty()) {
        // Только глаголы + число
        pattern = "(" + verbsPattern + ")\\s*(\\d+(?:[.,]\\d+)?)";
    }
    else if (!word_.empty()) {
        // Только слово «скорость» + число
        pattern = word_ + "?\\s*(\\d+(?:[.,]\\d+)?)";
    }
    qDebug() << "111111111111111";
    qDebug() << QString::fromStdString(pattern);
    std::swap(pattern, pattern_);
    qDebug() << QString::fromStdString(pattern_);
}
