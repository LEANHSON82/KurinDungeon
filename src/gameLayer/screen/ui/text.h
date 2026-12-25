#pragma once
#include <string>
#include <vector>
#include <raylib.h>

float FitSize(const Font &font, const char *text, float size, float maxWidth);
void DrawTextLeft(const Font &font, const char *text, Vector2 topLeft, float size, Color color);
void DrawTextLeftFit(const Font &font, const char *text, Vector2 topLeft, float size, float maxWidth, Color color);
void DrawTextCenter(const Font &font, const char *text, Vector2 center, float size, Color color);
void DrawTextOutlined(const Font &font, const char *text, Vector2 center, float size, Color color);
void DrawTextFit(const Font &font, const char *text, Vector2 center, float size, float maxWidth, Color color);
void DrawTextLines(const Font &font, const char *text, Vector2 firstLine, float size, float maxWidth, float lineHeight, Color color);
float DrawTextLinesLeft(const Font &font, const char *text, Vector2 topLeft, float size, float maxWidth, float lineHeight, Color color);
int CountTextLines(const Font &font, const char *text, float size, float maxWidth);
std::vector<std::string> SplitEffects(const std::string &effects);
int CountEffectLines(const Font &font, const std::string &effects, float size, float maxWidth);
void DrawEffectLines(const Font &font, const std::string &effects, Vector2 firstLine, float size, float maxWidth, float lineHeight, Color color);
void DrawHeading(const Font &titleFont, const char *text, Vector2 center, float size, Color color);
