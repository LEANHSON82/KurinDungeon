#pragma once
#include <random>
#include <string>
#include <vector>
#include "relic.h"

void LoadRelics(const std::string &folder);
const Relic &GetRelic(RelicId id);
bool HasRelic(const std::vector<RelicId> &owned, RelicId id);
bool RollRelic(std::mt19937 &rng, const std::vector<RelicId> &owned, RelicId &relic, Keyword favourite = Keyword::None);
std::vector<RelicId> GetStartingRelics();
int CountKeyword(const std::vector<RelicId> &owned, Keyword keyword);
const Relic &GetSetBonus(Keyword keyword);
RelicId GetFusedRelic(Keyword keyword);
bool CanFuse(const std::vector<RelicId> &owned, int first, int second);
