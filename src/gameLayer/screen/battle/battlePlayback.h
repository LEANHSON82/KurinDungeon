#pragma once
#include "battleScreen.h"

void UpdatePlayback(BattleScreenState &state, Battle &battle, const Assets &assets, float deltaTime);
void StartRush(BattleScreenState &state);
void ShowPanels(BattleScreenState &state, const Battle &battle);
bool IsPlayingBack(const BattleScreenState &state);

const CharacterSprites &GetActorSprites(const BattleScreenState &state, const Battle &battle, const Assets &assets, int actor);
int GetActorFrame(const ActorView &actor, const SpriteSheet &sheet);
