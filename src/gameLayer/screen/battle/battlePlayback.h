#pragma once
#include "battleScreen.h"

void UpdatePlayback(BattleScreenState &state, Battle &battle, const Assets &assets, float deltaTime);
void ShowResources(BattleScreenState &state, const Battle &battle);
bool IsPlayingBack(const BattleScreenState &state);

bool IsEntering(const BattleScreenState &state);
void FinishEntrance(BattleScreenState &state);
float GetEntranceShift(const BattleScreenState &state, int actor, int enemyCount);

const CharacterSprites &GetActorSprites(const Battle &battle, const Assets &assets, int actor);
int GetActorFrame(const ActorView &actor, const SpriteSheet &sheet);
