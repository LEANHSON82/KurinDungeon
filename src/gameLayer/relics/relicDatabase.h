#pragma once
#include <random>
#include <string>
#include <vector>
#include "relic.h"

void LoadRelics(const std::string &folder);
const Relic &GetRelic(RelicId id);

bool RollRelic(std::mt19937 &rng, const std::vector<RelicId> &owned, RelicId &relic, CardOwner owner);
