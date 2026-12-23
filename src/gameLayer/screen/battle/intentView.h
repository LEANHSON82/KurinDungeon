#pragma once
#include "battleScreen.h"

const int goodOdds = 65;
const int badOdds = 35;

void DrawIntentPicture(Texture2D picture, Vector2 center, float scale, IntentType type, Color tint);
int CountShownSkills(const BattleScreenState &state, int enemy);
Rectangle GetSkillTileRect(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot);
bool GetSkillUnderMouse(const BattleScreenState &state, const Battle &battle, const Assets &assets, int &enemy, int &slot);
void DrawEnemyIntent(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, const Focus &focus);
Color GetOddsColor(int winPercent);
