#include "patterntime.h"

#include <QDebug>

PatternTime::PatternTime()
{

}

void PatternTime::setData(const std::string &word, const std::vector<std::string> &extraWords,
                          const std::vector<std::string> &verbs)
{
    verbs_ = verbs;
    word_ = word;
    extraWords_ = extraWords;
}

std::string PatternTime::pattern() const
{
    return pattern_;
}

void PatternTime::build()
{
    if (!verbs_.empty()) {
        std::string verbsPattern;
        for (const auto& v : verbs_) {
            if (!verbsPattern.empty()){
                verbsPattern += "|";
            }
            verbsPattern += v;
        }

        std::string extraPattern;
        for (const auto& e : extraWords_) {
            if (!extraPattern.empty()){
                extraPattern += "|";
            }
            extraPattern += e;
        }

        std::string pattern = "(" + verbsPattern + ")?";
        if (!extraPattern.empty()) {
            pattern += "\\s*(" + extraPattern + ")?";
        }

        // Первое число + единица (опционально)
        pattern += "\\s*(\\d+)\\s*(час[а-я]*|мин[а-я]*|сек[а-я]*)?";
        // Второе число + единица (опционально) — для "1 час 10 мин"
        pattern += "\\s*(\\d+)?\\s*(час[а-я]*|мин[а-я]*|сек[а-я]*)?";
        // Третье число + единица (опционально) — для "1 час 10 мин 30 сек"
        pattern += "\\s*(\\d+)?\\s*(час[а-я]*|мин[а-я]*|сек[а-я]*)?";
        // Группы: 1-глагол, 2-предлог, 3-число1, 4-ед1, 5-число2, 6-ед2, 7-число3, 8-ед3

        std::swap(pattern, pattern_);
    }
    else {
        qDebug() << "Не корректные данные!";
    }
}
