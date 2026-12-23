#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <raylib.h>
#include "bot.h"
#include "characters/characterDatabase.h"
#include "data/gameData.h"
#include "map/dungeonMap.h"

const int defaultRuns = 500;

static void ReportTeam(int runs, bool hard, CharacterId starter)
{
    BotOptions options;
    options.hard = hard;
    int wins = 0;
    int turns = 0;
    int specials = 0;
    int battles = 0;
    int fallen = 0;
    int revives = 0;
    int heals = 0;
    int care = 0;
    int tried = 0;
    int won = 0;
    int friends = 0;
    int gold = 0;
    int floorCount = GetFloorsBelow(towerCount);
    std::vector<int> deaths(floorCount);
    std::vector<int> hpTotal(floorCount);
    std::vector<int> hpSamples(floorCount);

    for (int seed = 1; seed <= runs; seed++)
    {
        RunState run;
        options.team = RollTeam(static_cast<std::uint32_t>(seed), starter);
        RunReport report = PlayRun(static_cast<std::uint32_t>(seed), run, options);
        turns += report.turns;
        specials += report.specials;
        fallen += report.fallen;
        revives += report.revives;
        heals += report.heals;
        care += report.goldSpentOnCare;
        tried += report.checksTried;
        won += report.checksWon;
        friends += report.friendChoices;
        gold += run.gold;
        battles += report.battlesWon + (report.won ? 0 : 1);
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

    std::printf("\n%s: %d wins in %d runs (%d%%)\n", GetCharacter(starter).job.c_str(), wins, runs, wins * 100 / runs);
    std::printf("average turns in a battle: %.1f\n", static_cast<double>(turns) / battles);
    std::printf("special skills in a battle: %.1f\n", static_cast<double>(specials) / battles);
    std::printf("in a run: %.1f heroes fallen, %.1f revived, %.1f healed, %d gold spent on care, %d gold left\n", static_cast<double>(fallen) / runs, static_cast<double>(revives) / runs, static_cast<double>(heals) / runs, care / runs, gold / runs);
    std::printf("event checks won: %d of %d, friend choices: %d\n", won, tried, friends);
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
    std::string mode = argc > 2 ? argv[2] : "";
    int runs = argc > 1 ? std::atoi(argv[1]) : defaultRuns;
    if (runs <= 0)
    {
        runs = defaultRuns;
    }

    int only = argc > 3 ? std::atoi(argv[3]) : -1;
    for (int i = 0; i < characterCount; i++)
    {
        if (only != -1 && only != i)
        {
            continue;
        }
        ReportTeam(runs, mode == "hard", static_cast<CharacterId>(i));
    }
    return 0;
}
