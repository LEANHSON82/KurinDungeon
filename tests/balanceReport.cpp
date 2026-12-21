#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <raylib.h>
#include "bot.h"
#include "cards/cardDatabase.h"
#include "data/gameData.h"
#include "characters/characterDatabase.h"
#include "map/dungeonMap.h"

const int defaultRuns = 500;

static void ReportCharacter(CharacterId character, int runs, bool hard)
{
    BotOptions options;
    options.hard = hard;
    int wins = 0;
    int floorCount = GetFloorsBelow(towerCount);
    std::vector<int> deaths(floorCount);
    std::vector<int> hpTotal(floorCount);
    std::vector<int> hpSamples(floorCount);

    for (int seed = 1; seed <= runs; seed++)
    {
        RunState run;
        RunReport report = PlayRun(character, static_cast<std::uint32_t>(seed), run, options);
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

static float GetWinPercent(CharacterId character, int runs, const BotOptions &options)
{
    int wins = 0;
    for (int seed = 1; seed <= runs; seed++)
    {
        RunState run;
        wins += PlayRun(character, static_cast<std::uint32_t>(seed), run, options).won ? 1 : 0;
    }
    return wins * 100.0f / runs;
}

static void ReportCards(CharacterId character, int runs)
{
    BotOptions options;
    options.randomRewards = true;
    float normal = GetWinPercent(character, runs, options);
    std::printf("\n%s, random rewards: %.1f%% wins\n", GetCharacter(character).name.c_str(), normal);
    std::printf("change in win rate when the first deck has 2 more copies of a card\n");
    for (int i = 0; i < cardCount; i++)
    {
        CardId id = static_cast<CardId>(i);
        CardOwner owner = GetCard(id).owner;
        if (owner == GetCharacter(character).cardOwner || owner == CardOwner::Neutral)
        {
            options.extraCards = {id, id};
            std::printf("%+6.1f  %s\n", GetWinPercent(character, runs, options) - normal, GetCard(id).name.c_str());
        }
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

    for (int i = 0; i < characterCount; i++)
    {
        CharacterId character = static_cast<CharacterId>(i);
        if (mode == "cards")
        {
            ReportCards(character, runs);
        }
        else
        {
            ReportCharacter(character, runs, mode == "hard");
        }
    }
    return 0;
}
