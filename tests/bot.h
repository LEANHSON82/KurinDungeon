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

struct BotOptions
{
    bool hard = false;
    bool randomRewards = false;
    CharacterId starter = CharacterId::Knight;
    std::vector<CardId> extraCards;
};

bool PlayBattle(Battle &battle);
int GetFloorsBelow(int tower);
RunReport PlayRun(std::uint32_t seed);
RunReport PlayRun(std::uint32_t seed, RunState &run, const BotOptions &options = {});
