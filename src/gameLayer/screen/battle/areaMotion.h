#pragma once
#include "battleScreen.h"

const float shotFrame = 0.1f;
const float flameStep = 0.13f;
const float rainStart = 0.55f;
const float rainStep = 0.08f;
const float throwTime = 0.55f;
const float burstSpeed = 1500.0f;
const float circleTime = 0.25f;
const float pillarTime = 0.75f;
const float pillarStep = 0.07f;
const float ringStart = 0.3f;
const float ringSpeed = 1300.0f;
const float noteStep = 0.12f;
const float noteFall = 0.45f;
const float noteStart = 0.25f;
const float sweepStart = 0.3f;
const float sweepSpeed = 1500.0f;
const float dashLeg = 0.17f;
const float dashRest = 0.07f;
const float dashStart = 0.15f;
const float bodyUp = 60.0f;

void StartArea(BattleScreenState &state, const Battle &battle);
void StopArea(BattleScreenState &state);
bool IsAreaHit(const BattleScreenState &state, const BattleEvent &event);
float GetAreaWait(const BattleScreenState &state, int enemy);
void UpdateArea(BattleScreenState &state, float deltaTime);
int GetDashLeg(const AreaShow &show);
