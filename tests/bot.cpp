#include "bot.h"
#include <algorithm>
#include "cards/cardDatabase.h"
#include "combat/autoPlan.h"
#include "events/eventDatabase.h"
#include "relics/relicDatabase.h"
#include "run/runRules.h"

const int maxBattleTurns = 60;
const int lowHpPercent = 50;

bool PlayBattle(Battle &battle)
{
    for (int i = 0; i < maxBattleTurns && !battle.IsOver(); i++)
    {
        PlanTurn(battle);
        battle.EndPlayerTurn();
        battle.TakeEvents();
    }
    return battle.GetResult() == BattleResult::Won;
}

static int GetHpPercent(const RunState &run)
{
    return GetTeamHp(run.player) * 100 / GetTeamMaxHp(run.player);
}

static int ScoreRoom(RoomType type, int hpPercent)
{
    bool hurt = hpPercent < lowHpPercent;
    switch (type)
    {
    case RoomType::Rest:
        return hurt ? 10 : 3;
    case RoomType::Treasure:
        return 8;
    case RoomType::Event:
        return 6;
    case RoomType::Shop:
        return 5;
    case RoomType::Combat:
        return hurt ? 2 : 7;
    case RoomType::Forge:
        return 6;
    case RoomType::Shrine:
        return 5;
    case RoomType::Elite:
        return hurt ? 0 : 4;
    case RoomType::Arena:
        return hurt ? 0 : 3;
    case RoomType::Boss:
        return 1;
    case RoomType::Start:
        break;
    }
    return 0;
}

static int ChooseNextRoom(const RunState &run)
{
    int best = -1;
    int bestScore = -1;
    for (int next : run.map.GetRoom(run.currentRoom).next)
    {
        int score = ScoreRoom(run.map.GetRoom(next).type, GetHpPercent(run));
        if (score > bestScore)
        {
            bestScore = score;
            best = next;
        }
    }
    return best;
}

static int ScoreOffer(const SkillOffer &offer)
{
    int rarity = static_cast<int>(GetCard(offer.card).rarity);
    return offer.upgrade ? 2 : 1 + rarity * 2;
}

static void TakeBestReward(RunState &run)
{
    int best = 0;
    for (int i = 0; i < static_cast<int>(run.rewardChoices.size()); i++)
    {
        if (ScoreOffer(run.rewardChoices[i]) > ScoreOffer(run.rewardChoices[best]))
        {
            best = i;
        }
    }
    TakeReward(run, best);
}

static void UpgradeSomeSkill(RunState &run)
{
    for (int skill = 0; skill <= baseSkillCount; skill++)
    {
        for (int hero = 0; hero < static_cast<int>(run.player.heroes.size()); hero++)
        {
            if (UpgradeSkill(run, hero, skill))
            {
                return;
            }
        }
    }
}

static void VisitRest(RunState &run)
{
    bool healIsUseful = GetHpPercent(run) <= 100 - GetRestHeal(run);
    if (healIsUseful || !CanUpgradeAnySkill(run))
    {
        RestAtFire(run);
    }
    else
    {
        UpgradeSomeSkill(run);
    }
}

static void VisitShop(RunState &run)
{
    for (int i = 0; i < static_cast<int>(run.shop.relics.size()); i++)
    {
        BuyRelic(run, i);
    }
    for (Keyword keyword : GetFuseChoices(run))
    {
        FuseRelics(run, keyword);
    }
    for (int i = 0; i < static_cast<int>(run.shop.skills.size()); i++)
    {
        BuySkill(run, i);
    }
}

static bool FightRoom(RunState &run, RunReport &report)
{
    const Room &room = run.map.GetRoom(run.currentRoom);
    Battle battle(run.player, room.enemies, run.relics, static_cast<std::uint32_t>(run.rng()), room.rule, run.hard);
    bool won = PlayBattle(battle);
    report.turns += battle.GetTurn();
    if (!won)
    {
        return false;
    }

    report.battlesWon++;
    if (room.type != RoomType::Boss || !IsLastTower(run))
    {
        GiveBattleRewards(run);
        TakeBestReward(run);
    }
    return true;
}

static bool IsRiskyChoice(const EventChoice &choice)
{
    for (const Outcome &outcome : choice.outcomes)
    {
        if (outcome.type == OutcomeType::LoseHp || outcome.type == OutcomeType::Fight)
        {
            return true;
        }
    }
    return false;
}

static int PickEventChoice(const RunState &run)
{
    const Event &event = GetEvent(run.event);
    bool hurt = GetHpPercent(run) < lowHpPercent;
    int fallback = -1;
    for (int i = 0; i < static_cast<int>(event.choices.size()); i++)
    {
        if (!CanChooseEvent(run, i))
        {
            continue;
        }
        if (!hurt || !IsRiskyChoice(event.choices[i]))
        {
            return i;
        }
        if (fallback == -1)
        {
            fallback = i;
        }
    }
    return fallback;
}

static bool VisitEvent(RunState &run, RunReport &report)
{
    ApplyEventChoice(run, PickEventChoice(run));
    if (!run.eventEnemies.empty())
    {
        Battle battle(run.player, run.eventEnemies, run.relics, static_cast<std::uint32_t>(run.rng()), BattleRule::None, run.hard);
        if (!PlayBattle(battle))
        {
            return false;
        }
        report.battlesWon++;
        GiveBattleRewards(run);
    }
    TakeBestReward(run);
    return true;
}

static bool VisitRoom(RunState &run, RunReport &report)
{
    RollRoomContents(run);
    switch (run.map.GetRoom(run.currentRoom).type)
    {
    case RoomType::Combat:
    case RoomType::Elite:
    case RoomType::Arena:
    case RoomType::Boss:
        return FightRoom(run, report);
    case RoomType::Rest:
        VisitRest(run);
        break;
    case RoomType::Forge:
        UpgradeSomeSkill(run);
        break;
    case RoomType::Shrine:
        if (GetHpPercent(run) >= lowHpPercent)
        {
            OfferBlood(run);
        }
        break;
    case RoomType::Shop:
        VisitShop(run);
        break;
    case RoomType::Event:
        return VisitEvent(run, report);
    case RoomType::Treasure:
        OpenTreasure(run);
        break;
    case RoomType::Start:
        break;
    }
    return true;
}

int GetFloorsBelow(int tower)
{
    int floors = 0;
    for (int i = 0; i < tower; i++)
    {
        floors += GetTheme(GetTowerThemes(i)[0]).floors + 1;
    }
    return floors;
}

std::vector<CharacterId> RollTeam(std::uint32_t seed, CharacterId first)
{
    std::mt19937 rng(seed);
    std::vector<CharacterId> others;
    for (int i = 0; i < characterCount; i++)
    {
        if (static_cast<CharacterId>(i) != first)
        {
            others.push_back(static_cast<CharacterId>(i));
        }
    }
    std::shuffle(others.begin(), others.end(), rng);
    others.resize(startTeamSize - 1);
    others.insert(others.begin(), first);
    return others;
}

static int RollChoice(RunState &run, int count)
{
    std::uniform_int_distribution<int> pick(0, count - 1);
    return pick(run.rng);
}

RunReport PlayRun(std::uint32_t seed, RunState &run, const BotOptions &options)
{
    RunReport report;
    std::vector<CharacterId> team = options.team;
    if (team.empty())
    {
        team = RollTeam(seed, static_cast<CharacterId>(seed % characterCount));
    }
    std::vector<RelicId> gifts = GetStartingRelics();
    StartNewRun(run, seed, team, gifts[seed / characterCount % gifts.size()], options.hard);
    ChooseTheme(run, RollChoice(run, static_cast<int>(run.themeChoices.size())));

    while (true)
    {
        int next = ChooseNextRoom(run);
        if (next == -1 || !run.map.CanVisit(run.currentRoom, next))
        {
            return report;
        }

        run.currentRoom = next;
        report.lastFloor = GetFloorsBelow(run.tower) + run.map.GetRoom(next).floor;
        report.roomsVisited.push_back(run.map.GetRoom(next).type);
        if (!VisitRoom(run, report))
        {
            return report;
        }

        run.map.MarkCleared(next);
        report.hpAfterFloor.push_back(GetTeamHp(run.player));
        if (run.map.GetRoom(next).type != RoomType::Boss)
        {
            continue;
        }
        if (IsLastTower(run))
        {
            report.won = true;
            return report;
        }
        EnterNextTower(run);
        RecruitHero(run, RollChoice(run, static_cast<int>(run.joinChoices.size())));
        ChooseTheme(run, RollChoice(run, static_cast<int>(run.themeChoices.size())));
    }
}

RunReport PlayRun(std::uint32_t seed)
{
    RunState run;
    return PlayRun(seed, run);
}
