#include "bot.h"
#include <algorithm>
#include "cards/cardDatabase.h"
#include "combat/autoPlan.h"
#include "events/eventDatabase.h"
#include "relics/relicDatabase.h"
#include "run/heroCheck.h"
#include "run/roster.h"
#include "run/runRules.h"

const int maxBattleTurns = 60;
const int lowHpPercent = 50;
const int healAllBelow = 70;
const int reservesWanted = 6;
const int upgradeWorth = 15;
const int worthReviving = 3;
const int goodChance = 55;

bool PlayBattle(Battle &battle, int &specials, bool useSpecials)
{
    for (int i = 0; i < maxBattleTurns && !battle.IsOver(); i++)
    {
        PlanTurn(battle, useSpecials);
        for (int hero = 0; hero < battle.GetHeroCount(); hero++)
        {
            specials += battle.GetPlan(hero).choice >= firstSpecial ? 1 : 0;
        }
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
    return offer.upgrade ? 2 : 2 + GetCard(offer.card).tier * 2;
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
    for (int skill = baseSkillCount + highestTier; skill >= 0; skill--)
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

static int CountUpgrades(const HeroState &hero)
{
    int count = static_cast<int>(hero.specials.size()) * 2;
    for (const DeckCard &skill : GetAllSkills(hero))
    {
        count += skill.upgraded ? 1 : 0;
    }
    return count;
}

static bool WantsHeal(const HeroState &hero)
{
    return hero.hp > 0 && hero.hp * 100 < hero.maxHp * lowHpPercent;
}

static void BuyCare(RunState &run, RunReport &report)
{
    int gold = run.gold;
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        if (CountLivingHeroes(run) >= reservesWanted && CountUpgrades(GetRosterHero(run, i)) < worthReviving)
        {
            continue;
        }
        report.revives += BuyRevive(run, i) ? 1 : 0;
    }
    for (int i = 0; i < static_cast<int>(run.player.heroes.size()); i++)
    {
        if (WantsHeal(run.player.heroes[i]))
        {
            report.heals += BuyHeal(run, i) ? 1 : 0;
        }
    }
    if (GetHpPercent(run) < healAllBelow)
    {
        BuyHealAll(run);
    }
    report.goldSpentOnCare += gold - run.gold;
}

static void VisitShop(RunState &run, RunReport &report)
{
    BuyCare(run, report);
    for (int i = 0; i < static_cast<int>(run.shop.skills.size()); i++)
    {
        if (!run.shop.skills[i].upgrade)
        {
            BuySkill(run, i);
        }
    }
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

static int ScoreHero(const HeroState &hero)
{
    int percent = hero.hp * 100 / hero.maxHp;
    return hero.hp <= 0 ? -1 : percent + CountUpgrades(hero) * upgradeWorth;
}

static void PickTeam(RunState &run, const std::vector<CharacterId> &keep)
{
    std::vector<CharacterId> team = keep;
    while (static_cast<int>(team.size()) < GetWantedTeamSize(run))
    {
        int best = -1;
        for (int i = 0; i < GetRosterSize(run); i++)
        {
            const HeroState &hero = GetRosterHero(run, i);
            bool taken = hero.hp <= 0 || std::find(team.begin(), team.end(), hero.character) != team.end();
            if (!taken && (best == -1 || ScoreHero(hero) > ScoreHero(GetRosterHero(run, best))))
            {
                best = i;
            }
        }
        team.push_back(GetRosterHero(run, best).character);
    }
    FieldTeam(run, team);
}

static std::vector<CharacterId> GetTeam(const RunState &run)
{
    std::vector<CharacterId> team;
    for (const HeroState &hero : run.player.heroes)
    {
        team.push_back(hero.character);
    }
    return team;
}

static bool FightRoom(RunState &run, RunReport &report)
{
    const Room &room = run.map.GetRoom(run.currentRoom);
    if (room.type == RoomType::Boss)
    {
        PickTeam(run, {});
    }
    Battle battle(run.player, room.enemies, run.relics, static_cast<std::uint32_t>(run.rng()), room.rule, run.hard);
    bool won = PlayBattle(battle, report.specials, room.type != RoomType::Combat);
    report.turns += battle.GetTurn();
    if (!won)
    {
        return false;
    }

    report.battlesWon++;
    if (room.type != RoomType::Boss || !IsLastTower(run))
    {
        GiveBattleRewards(run);
    }
    return true;
}

static int FindBestRoller(const RunState &run, int choiceIndex)
{
    const EventChoice &choice = GetEvent(run.event).choices[choiceIndex];
    int best = -1;
    int bestChance = 0;
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        int chance = CanTryCheck(run, choiceIndex, i) ? GetCheckChance(run, choice, GetRosterHero(run, i)) : 0;
        if (chance > bestChance)
        {
            best = i;
            bestChance = chance;
        }
    }
    return bestChance >= goodChance ? best : -1;
}

static bool IsFight(const EventChoice &choice)
{
    for (const Outcome &outcome : choice.outcomes)
    {
        if (outcome.type == OutcomeType::Fight)
        {
            return true;
        }
    }
    return false;
}

static void PickEventChoice(RunState &run, RunReport &report)
{
    const Event &event = GetEvent(run.event);
    int count = static_cast<int>(event.choices.size());
    if (event.choices[count - 1].hasFriend && CanChooseEvent(run, count - 1))
    {
        ApplyEventChoice(run, count - 1);
        report.friendChoices++;
        return;
    }
    for (int i = 0; i < count; i++)
    {
        const EventChoice &choice = event.choices[i];
        if (!CanChooseEvent(run, i) || (IsFight(choice) && GetHpPercent(run) < lowHpPercent))
        {
            continue;
        }
        int hero = choice.target > 0 ? FindBestRoller(run, i) : -1;
        if (choice.target == 0 || hero != -1)
        {
            EventResult result = ApplyEventChoice(run, i, hero);
            report.checksTried += result.checked ? 1 : 0;
            report.checksWon += result.checked && result.won ? 1 : 0;
            return;
        }
    }
}

static bool VisitEvent(RunState &run, RunReport &report)
{
    PickEventChoice(run, report);
    if (!run.eventEnemies.empty())
    {
        Battle battle(run.player, run.eventEnemies, run.relics, static_cast<std::uint32_t>(run.rng()), BattleRule::None, run.hard);
        if (!PlayBattle(battle, report.specials, true))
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
        VisitShop(run, report);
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
    others.resize(maxTeamSize - 1);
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
        int standing = static_cast<int>(run.player.heroes.size());
        BenchFallenHeroes(run);
        report.fallen += standing - static_cast<int>(run.player.heroes.size());
        if (run.teamPick == TeamPick::Gap)
        {
            PickTeam(run, GetTeam(run));
        }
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
        ChooseTheme(run, RollChoice(run, static_cast<int>(run.themeChoices.size())));
        FieldTeam(run, team);
    }
}

RunReport PlayRun(std::uint32_t seed)
{
    RunState run;
    return PlayRun(seed, run);
}
