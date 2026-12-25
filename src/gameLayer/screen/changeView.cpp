#include "changeView.h"
#include <algorithm>
#include <sstream>
#include <string>
#include <vector>
#include "cards/cardDatabase.h"
#include "ui/style.h"
#include "ui/text.h"

const float titleSize = 44.0f;
const float titleLine = 52.0f;
const float wordSize = 34.0f;
const float wordLine = 34.0f;
const float wordGap = 9.0f;

struct ChangeWord
{
    std::string text;
    bool isNew = false;
};

static std::vector<std::string> SplitWords(const std::string &line)
{
    std::vector<std::string> words;
    std::stringstream stream(line);
    std::string word;
    while (stream >> word)
    {
        words.push_back(word);
    }
    return words;
}

static bool HasNumber(const std::string &word)
{
    return word.find_first_of("0123456789") != std::string::npos;
}

static bool Contains(const std::vector<std::string> &lines, const std::string &line)
{
    return std::find(lines.begin(), lines.end(), line) != lines.end();
}

static bool DiffersInNumbers(const std::string &before, const std::string &after)
{
    std::vector<std::string> oldWords = SplitWords(before);
    std::vector<std::string> newWords = SplitWords(after);
    if (oldWords.size() != newWords.size())
    {
        return false;
    }
    for (std::size_t i = 0; i < newWords.size(); i++)
    {
        if (oldWords[i] != newWords[i] && !(HasNumber(oldWords[i]) && HasNumber(newWords[i])))
        {
            return false;
        }
    }
    return true;
}

static std::vector<ChangeWord> CompareLines(const std::string &before, const std::string &after)
{
    std::vector<ChangeWord> words;
    std::vector<std::string> oldWords = SplitWords(before);
    std::vector<std::string> newWords = SplitWords(after);
    for (std::size_t i = 0; i < newWords.size(); i++)
    {
        if (before.empty())
        {
            words.push_back({newWords[i], true});
            continue;
        }
        words.push_back({oldWords[i], false});
        if (oldWords[i] != newWords[i])
        {
            words.push_back({"->", false});
            words.push_back({newWords[i], true});
        }
    }
    return words;
}

static std::string TakeOldLine(std::vector<std::string> &oldLines, const std::vector<std::string> &newLines, const std::string &line)
{
    for (std::size_t i = 0; i < oldLines.size(); i++)
    {
        std::string old = oldLines[i];
        if (old == line || (!Contains(newLines, old) && DiffersInNumbers(old, line)))
        {
            oldLines.erase(oldLines.begin() + i);
            return old;
        }
    }
    return "";
}

static float DrawWords(const Font &font, const std::vector<ChangeWord> &words, Vector2 topLeft, float width)
{
    float x = topLeft.x;
    for (const ChangeWord &word : words)
    {
        float wordWidth = MeasureTextEx(font, word.text.c_str(), wordSize, 0.0f).x;
        if (x > topLeft.x && x + wordWidth > topLeft.x + width)
        {
            x = topLeft.x;
            topLeft.y += wordLine;
        }
        DrawTextEx(font, word.text.c_str(), {x, topLeft.y}, wordSize, 0.0f, word.isNew ? tealColor : textColor);
        x += wordWidth + wordGap;
    }
    return topLeft.y + wordLine;
}

void DrawSkillChange(const Assets &assets, DeckCard before, DeckCard after, Vector2 topLeft, float width)
{
    std::vector<std::string> oldLines = SplitEffects(DescribeEffects(GetCard(before)));
    std::vector<std::string> newLines = SplitEffects(DescribeEffects(GetCard(after)));
    DrawTextLeftFit(assets.font, GetCardTitle(GetCard(after)).c_str(), topLeft, titleSize, width, goldColor);
    topLeft.y += titleLine;
    for (const std::string &line : newLines)
    {
        std::string old = TakeOldLine(oldLines, newLines, line);
        topLeft.y = DrawWords(assets.font, CompareLines(old, line), topLeft, width);
    }
}
