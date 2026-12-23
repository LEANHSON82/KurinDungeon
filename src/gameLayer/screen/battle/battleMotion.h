#pragma once
#include "battleScreen.h"

const float battleShrink = 1.0f;

float Glide(float from, float goal, float &speed, float glideTime, float topSpeed, float deltaTime);
const ActorView &GetView(const BattleScreenState &state, int actor);
ActorView &GetView(BattleScreenState &state, int actor);
Vector2 GetActorSpot(const BattleScreenState &state, const Battle &battle, int actor);
bool IsWalking(const ActorView &actor);
bool IsRunningHome(const BattleScreenState &state, const Battle &battle, int actor);

float OpenDuel(BattleScreenState &state, const Battle &battle, const Assets &assets, float lean);
void StepBackInDuel(BattleScreenState &state, const Battle &battle, const Assets &assets);
void MeetInDuel(BattleScreenState &state, const Battle &battle, const Assets &assets);
void ReachInDuel(BattleScreenState &state, const Battle &battle, const Assets &assets, int mover);
void PushInDuel(BattleScreenState &state, int loser, float distance);
void StopDuel(BattleScreenState &state);

void UpdateMotion(BattleScreenState &state, const Battle &battle, float deltaTime);
