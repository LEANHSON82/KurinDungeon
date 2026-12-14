#pragma once
#include "battleScreen.h"

void ShowHeroMood(BattleScreenState &state, Mood mood);
void ShoutCardName(BattleScreenState &state, const Card &card);
void HeroReactToDamage(BattleScreenState &state, const Battle &battle, int lost, int hpLeft);
void UpdateHeroTalk(BattleScreenState &state, float deltaTime);
