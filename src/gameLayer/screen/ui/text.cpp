#include "text.h"
#include <cmath>
#include <sstream>
#include <algorithm>
#include <string>
#include <vector>
#include "language/language.h"
#include "style.h"

const float outlineRatio = 0.05f;

static void DrawCentered(const Font &font, const char *text, Vector2 center, float size, Color color)
{
    Vector2 textSize = MeasureTextEx(font, text, size, 0.0f);
    Vector2 topLeft{std::floor(center.x - textSize.x / 2.0f), std::floor(center.y - textSize.y / 2.0f)};
    DrawTextEx(font, text, topLeft, size, 0.0f, color);
}

void DrawTextLeft(const Font &font, const char *text, Vector2 topLeft, float size, Color color)
{
    DrawTextEx(font, Tr(text), topLeft, size, 0.0f, color);
}

void DrawTextCenter(const Font &font, const char *text, Vector2 center, float size, Color color)
{
    DrawCentered(font, Tr(text), center, size, color);
}

void DrawTextOutlined(const Font &font, const char *english, Vector2 center, float size, Color color)
{
    const char *text = Tr(english);
    float thickness = size * outlineRatio;
    for (int x = -1; x <= 1; x++)
    {
        for (int y = -1; y <= 1; y++)
        {
            if (x != 0 || y != 0)
            {
                DrawCentered(font, text, {center.x + x * thickness, center.y + y * thickness}, size, Fade(inkColor, color.a / 255.0f));
            }
        }
    }
    DrawCentered(font, text, center, size, color);
}

static float FitSize(const Font &font, const char *text, float size, float maxWidth)
{
    float width = MeasureTextEx(font, Tr(text), size, 0.0f).x;
    return width > maxWidth ? size * maxWidth / width : size;
}

void DrawTextFit(const Font &font, const char *text, Vector2 center, float size, float maxWidth, Color color)
{
    DrawTextCenter(font, text, center, FitSize(font, text, size, maxWidth), color);
}

void DrawTextLeftFit(const Font &font, const char *text, Vector2 topLeft, float size, float maxWidth, Color color)
{
    float fitSize = FitSize(font, text, size, maxWidth);
    DrawTextLeft(font, text, {topLeft.x, topLeft.y + (size - fitSize) / 2.0f}, fitSize, color);
}

void DrawTextLines(const Font &font, const char *text, Vector2 firstLine, float size, float maxWidth, float lineHeight, Color color)
{
    std::istringstream words(Tr(text));
    std::string word;
    std::string line;
    while (words >> word)
    {
        std::string longer = line.empty() ? word : line + " " + word;
        if (!line.empty() && MeasureTextEx(font, longer.c_str(), size, 0.0f).x > maxWidth)
        {
            DrawCentered(font, line.c_str(), firstLine, size, color);
            firstLine.y += lineHeight;
            line = word;
        }
        else
        {
            line = longer;
        }
    }
    DrawCentered(font, line.c_str(), firstLine, size, color);
}

int CountTextLines(const Font &font, const char *text, float size, float maxWidth)
{
    std::istringstream words(Tr(text));
    std::string word;
    std::string line;
    int lines = 1;
    while (words >> word)
    {
        std::string longer = line.empty() ? word : line + " " + word;
        if (!line.empty() && MeasureTextEx(font, longer.c_str(), size, 0.0f).x > maxWidth)
        {
            lines++;
            line = word;
        }
        else
        {
            line = longer;
        }
    }
    return lines;
}

static std::vector<std::string> SplitEffects(const std::string &effects)
{
    std::vector<std::string> parts;
    std::size_t start = 0;
    while (start < effects.size())
    {
        std::size_t comma = effects.find(", ", start);
        if (comma == std::string::npos)
        {
            comma = effects.size();
        }
        parts.push_back(effects.substr(start, comma - start));
        start = comma + 2;
    }
    return parts;
}

int CountEffectLines(const Font &font, const std::string &effects, float size, float maxWidth)
{
    int lines = 0;
    for (const std::string &part : SplitEffects(effects))
    {
        lines += CountTextLines(font, part.c_str(), size, maxWidth);
    }
    return std::max(1, lines);
}

void DrawEffectLines(const Font &font, const std::string &effects, Vector2 firstLine, float size, float maxWidth, float lineHeight, Color color)
{
    for (const std::string &part : SplitEffects(effects))
    {
        DrawTextLines(font, part.c_str(), firstLine, size, maxWidth, lineHeight, color);
        firstLine.y += CountTextLines(font, part.c_str(), size, maxWidth) * lineHeight;
    }
}

void DrawHeading(const Font &titleFont, const char *text, Vector2 center, float size, Color color)
{
    DrawTextOutlined(titleFont, text, center, size, color);
}
