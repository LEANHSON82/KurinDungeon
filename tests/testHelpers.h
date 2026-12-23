#pragma once
#include <vector>
#include "combat/battle.h"
#include "run/runState.h"

PlayerState MakePlayer(int hp, const std::vector<CardId> &deck);
int GetHp(const PlayerState &player);
PlayerState MakeTeam(int hp, const std::vector<CardId> &deck, const std::vector<CharacterId> &heroes);
int GetTeamStrength(const Battle &battle);
std::vector<CardId> Copies(CardId card, int count);
int GetShownDamage(const Battle &battle);
int CountEvents(const std::vector<BattleEvent> &events, BattleEventType type);
int FindCard(Battle &battle, CardId card);
bool PlayFree(Battle &battle, CardId card, int target);
bool CanPlayAny(Battle &battle, int target, int slot = 0, int heroSlot = -1);
bool PlayAny(Battle &battle, int target, int slot = 0, int heroSlot = -1);
bool PlayHeroCard(Battle &battle, int hero, CardId card, int target, int slot = 0);
void StartTeamRun(RunState &run, std::uint32_t seed, bool hard = false);
