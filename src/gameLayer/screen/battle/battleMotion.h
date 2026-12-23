#pragma once
#include "battleScreen.h"

const float battleShrink = 1.0f;
const Vector2 clashCenter{960.0f, 735.0f};

Vector2 GetActorSpot(const BattleScreenState &state, const Battle &battle, int actor);
float GetStepLift(const ActorView &actor);
void StartDash(BattleScreenState &state, int actor, int target, float time);
void UpdateMotion(BattleScreenState &state, const Battle &battle, const Assets &assets, float deltaTime);
