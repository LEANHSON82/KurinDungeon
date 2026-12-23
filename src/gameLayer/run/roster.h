#pragma once
#include <vector>
#include "runState.h"

void FillRoster(RunState &run, const std::vector<CharacterId> &team);
int GetRosterSize(const RunState &run);
const HeroState &GetRosterHero(const RunState &run, int index);
HeroState &GetRosterHero(RunState &run, int index);
int FindRosterHero(const RunState &run, CharacterId id);
bool IsInTeam(const RunState &run, CharacterId id);
int CountLivingHeroes(const RunState &run);
int GetWantedTeamSize(const RunState &run);

bool CanFieldTeam(const RunState &run, const std::vector<CharacterId> &team);
bool FieldTeam(RunState &run, const std::vector<CharacterId> &team);
void BenchFallenHeroes(RunState &run);
