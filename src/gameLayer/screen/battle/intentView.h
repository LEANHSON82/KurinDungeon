#pragma once
#include "battleScreen.h"

const int goodOdds = 65;
const int badOdds = 35;

void DrawIntentPicture(Texture2D picture, Vector2 center, float scale, SkillTone tone, Color tint);
int CountShownSkills(const BattleScreenState &state, int enemy);
Rectangle GetSkillTileRect(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot);
bool GetSkillUnderMouse(const BattleScreenState &state, const Battle &battle, const Assets &assets, int &enemy, int &slot);
void DrawEnemyIntent(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, const Focus &focus);
Color GetOddsColor(int winPercent);
bool ShowsSpecialName(const Battle &battle, const Intent &skill, int enemy);
bool IsUnanswered(const Battle &battle, int enemy, int slot);
void DrawTab(Rectangle tile, const std::vector<Color> &colors);
void DrawPlated(const Assets &assets, const char *text, Vector2 center, float textSize, Color color);
