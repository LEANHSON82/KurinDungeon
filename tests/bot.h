#pragma once
#include <cstdint>
#include <vector>
#include "characters/character.h"
#include "combat/battle.h"
#include "run/runState.h"

struct RunReport
{
    bool won = false;
    int lastFloor = 0;
    int battlesWon = 0;
    std::vector<int> hpAfterFloor;
    std::vector<RoomType> roomsVisited;
};

bool PlayBattle(Battle &battle);
RunReport PlayRun(CharacterId character, std::uint32_t seed);
RunReport PlayRun(CharacterId character, std::uint32_t seed, RunState &run, bool hard = false);
