#pragma once
#include "combat/clash.h"
#include "events/event.h"
#include "player.h"
#include "runState.h"

const int keywordHelp = 7;
const int targetPerTower = 2;
const int highChance = 65;
const int mediumChance = 35;

bool HasKeyword(CharacterId id, Keyword keyword);
DeckCard GetStrongestSkill(const HeroState &hero);
std::vector<DiceRange> GetCheckDice(const HeroState &hero);
int GetCheckTarget(const RunState &run, const EventChoice &choice, const HeroState &hero);
int GetCheckChance(const RunState &run, const EventChoice &choice, const HeroState &hero);
const char *GetChanceName(int chance);
