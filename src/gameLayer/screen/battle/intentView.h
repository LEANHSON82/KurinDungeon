#pragma once
#include "battleScreen.h"

void DrawSkillPicture(Texture2D picture, Vector2 center, float scale, IntentType type, Color tint);
Vector2 GetIntentPoint(const Battle &battle, const Assets &assets, int enemy);
Vector2 GetIntentDiePoint(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int die);
void DrawEnemyIntent(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy);
