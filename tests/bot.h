#pragma once
#include <cstdint>
#include <vector>
#include "characters/character.h"
#include "combat/battle.h"
#include "run/runState.h"

struct RunReport
{
    int specials = 0;
    bool won = false;
    int lastFloor = 0;
    int battlesWon = 0;
    int turns = 0;
    int fallen = 0;
    int revives = 0;
    int heals = 0;
    int goldSpentOnCare = 0;
    int checksTried = 0;
    int checksWon = 0;
    int friendChoices = 0;
    std::vector<int> hpAfterFloor;
    std::vector<RoomType> roomsVisited;
};

struct BotOptions
{
    bool hard = false;
    std::vector<CharacterId> team;
};

bool PlayBattle(Battle &battle, int &specials, bool useSpecials);
int GetFloorsBelow(int tower);
std::vector<CharacterId> RollTeam(std::uint32_t seed, CharacterId first);
RunReport PlayRun(std::uint32_t seed);
RunReport PlayRun(std::uint32_t seed, RunState &run, const BotOptions &options = {});
