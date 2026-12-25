#pragma once
#include <string>
#include <vector>
#include <raylib.h>
#include "assets/assets.h"
#include "relics/relic.h"
#include "run/runState.h"

std::vector<CharacterId> GetTeamIds(const PlayerState &player);
std::string DescribeSuits(Keyword keyword, const std::vector<CharacterId> &team);
std::string DescribeSet(Keyword keyword, const std::vector<RelicId> &owned);
std::string GetRelicTitle(const Relic &relic);
void DrawRelicTooltip(const Assets &assets, const RunState &run, RelicId id, Vector2 topLeft);
void DrawGoldAmount(const Assets &assets, const char *text, Vector2 center);
