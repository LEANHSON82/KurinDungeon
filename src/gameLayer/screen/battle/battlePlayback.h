#pragma once
#include "battleScreen.h"

void UpdatePlayback(BattleScreenState &state, Battle &battle, const Assets &assets, float deltaTime);
void ShowResources(BattleScreenState &state, const Battle &battle);
bool IsPlayingBack(const BattleScreenState &state);

float GetHeadLift(const CharacterSprites &sprites);
const CharacterSprites &GetActorSprites(const Battle &battle, const Assets &assets, int actor);
int GetActorFrame(const ActorView &actor, const SpriteSheet &sheet);
