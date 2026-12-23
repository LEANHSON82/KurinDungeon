#pragma once
#include <raylib.h>
#include "assets/assets.h"

struct HealthBar
{
    int hp = 0;
    float shownHp = 0.0f;
    float waitTime = 0.0f;
};

void ResetHealthBar(HealthBar &bar, int hp);
void UpdateHealthBar(HealthBar &bar, int hp, float deltaTime);
void DrawHealthBar(const Assets &assets, const HealthBar &bar, Vector2 center, float width, float height, int maxHp);
void DrawFighterBar(const Assets &assets, const HealthBar &bar, Vector2 center, float width, int maxHp);
