#include <cstdio>
#include <cstdlib>
#include <raylib.h>
#include "bot.h"
#include "data/gameData.h"
#include "characters/characterDatabase.h"
#include "map/dungeonMap.h"

const int defaultRuns = 500;
const int floorCount = (mapFloors + 1) * towerCount;

static void ReportCharacter(CharacterId character, int runs, bool hard)
{
    int wins = 0;
    int deaths[floorCount] = {};
    int hpTotal[floorCount] = {};
    int hpSamples[floorCount] = {};

    for (int seed = 1; seed <= runs; seed++)
    {
        RunState run;
        RunReport report = PlayRun(character, static_cast<std::uint32_t>(seed), run, hard);
        if (report.won)
        {
            wins++;
        }
        else
        {
            deaths[report.lastFloor]++;
        }
        for (int floor = 0; floor < static_cast<int>(report.hpAfterFloor.size()); floor++)
        {
            hpTotal[floor] += report.hpAfterFloor[floor];
            hpSamples[floor]++;
        }
    }

    const CharacterDefinition &definition = GetCharacter(character);
    std::printf("\n%s (%d HP): %d wins in %d runs (%d%%)\n", definition.name.c_str(), definition.maxHp, wins, runs, wins * 100 / runs);
    std::printf("floor   average HP   deaths\n");
    for (int floor = 0; floor < floorCount; floor++)
    {
        int average = hpSamples[floor] > 0 ? hpTotal[floor] / hpSamples[floor] : 0;
        std::printf("%5d   %10d   %6d\n", floor + 1, average, deaths[floor]);
    }
}

int main(int argc, char **argv)
{
    if (!LoadGameData())
    {
        return 1;
    }
    SetTraceLogLevel(LOG_NONE);
    int runs = argc > 1 ? std::atoi(argv[1]) : defaultRuns;
    if (runs <= 0)
    {
        runs = defaultRuns;
    }

    for (int i = 0; i < characterCount; i++)
    {
        ReportCharacter(static_cast<CharacterId>(i), runs, argc > 2);
    }
    return 0;
}
