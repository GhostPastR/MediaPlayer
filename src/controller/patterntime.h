#ifndef PATTERNTIME_H
#define PATTERNTIME_H

#include <string>
#include <vector>

class PatternTime
{
public:
    PatternTime();

    void setData(const std::string &word, const std::vector<std::string> &extraWords,
                 const std::vector<std::string> &verbs);
    std::string pattern() const;
    void build();
private:
    std::string pattern_;
    std::vector<std::string> verbs_;
    std::string word_;
    std::vector<std::string> extraWords_;
};

#endif // PATTERNTIME_H
