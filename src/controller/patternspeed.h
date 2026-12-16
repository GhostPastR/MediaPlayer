#ifndef PATTERNSPEED_H
#define PATTERNSPEED_H

#include <string>
#include <vector>

class PatternSpeed
{
public:
    PatternSpeed();

    void setData(const std::string &word, const std::vector<std::string> &verbs);
    std::string pattern() const;
    void build();

private:
    std::string pattern_;
    std::vector<std::string> verbs_;
    std::string word_;
};

#endif // PATTERNSPEED_H
