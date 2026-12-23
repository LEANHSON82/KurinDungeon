#pragma once
#include "battleScreen.h"

void DrawIntentPicture(Texture2D picture, Vector2 center, float scale, IntentType type, Color tint);
float GetSkillScale(const Battle &battle);
int CountShownSkills(const BattleScreenState &state, int enemy);
Vector2 GetIntentPoint(const Battle &battle, const Assets &assets, int enemy);
Rectangle GetSkillTileRect(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot);
bool GetSkillUnderMouse(const BattleScreenState &state, const Battle &battle, const Assets &assets, int &enemy, int &slot);
void DrawEnemyIntent(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy);
