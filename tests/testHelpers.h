#pragma once
#include "relics/relic.h"
#include <vector>
#include "combat/battle.h"
#include "run/runState.h"

PlayerState MakeTeam(int hp, const std::vector<CharacterId> &heroes);
PlayerState MakeSolo(int hp, CharacterId hero, CardId skill);
int CountEvents(const std::vector<BattleEvent> &events, BattleEventType type);
bool UseSkill(Battle &battle, int hero, CardId card, int target, int slot = 0);
void StartTeamRun(RunState &run, std::uint32_t seed, int heroes = maxTeamSize, bool hard = false);
int GetRelicPower(RelicId id, int helpers);
