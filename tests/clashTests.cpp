#include <algorithm>
#include "testing.h"
#include "testHelpers.h"
#include "combat/clash.h"
#include "combat/enemies/enemyDatabase.h"

static bool FindClash(const std::vector<BattleEvent> &events, BattleEvent &found)
{
    for (const BattleEvent &event : events)
    {
        if (event.type == BattleEventType::Clash)
        {
            found = event;
            return true;
        }
    }
    return false;
}

TEST(DiceRollFromHalfToOneAndAHalfOfTheDamage)
{
    DiceRange six = GetDiceRange(6);
    CHECK_EQUAL(six.low, 3);
    CHECK_EQUAL(six.high, 9);
    DiceRange one = GetDiceRange(1);
    CHECK_EQUAL(one.low, 1);
    CHECK_EQUAL(one.high, 2);
    CHECK_EQUAL(GetDiceRange(0).high, 0);
}

TEST(WinPercentCountsOnlyHigherRolls)
{
    CHECK_EQUAL(GetWinPercent({5, 5}, {1, 4}), 100);
    CHECK_EQUAL(GetWinPercent({1, 4}, {5, 5}), 0);
    CHECK_EQUAL(GetWinPercent({3, 3}, {3, 3}), 0);
    CHECK_EQUAL(GetWinPercent({1, 2}, {1, 2}), 25);
}

TEST(DiceCardsWaitInThePlanAndCanBeTakenBack)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    int hpBefore = battle.GetEnemies()[0].hp;
    CHECK(battle.PlayCard(0, 0));
    CHECK_EQUAL(battle.GetPlan().size(), 1u);
    CHECK_EQUAL(battle.GetEnergy(), 2);
    CHECK_EQUAL(battle.GetDeck().GetHand().size(), 4u);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, hpBefore);
    CHECK(battle.TakeBack(0));
    CHECK(battle.GetPlan().empty());
    CHECK_EQUAL(battle.GetEnergy(), 3);
    CHECK_EQUAL(battle.GetDeck().GetHand().size(), 5u);
    CHECK(!battle.TakeBack(0));
}

TEST(ClashWinnerDealsItsRollToTheLoser)
{
    int wins = 0;
    int losses = 0;
    for (std::uint32_t seed = 1; seed <= 80; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
        Battle battle(player, {EnemyId::Slime}, {}, seed);
        if (!battle.CanClash(0) || battle.GetEnemies()[0].intent.hits != 1)
        {
            continue;
        }
        int hpBefore = battle.GetEnemies()[0].hp;
        battle.PlayCard(0, 0);
        CHECK_EQUAL(battle.GetOpposedDice(0), 1);
        battle.TakeEvents();
        battle.EndPlayerTurn();
        BattleEvent clash;
        CHECK(FindClash(battle.TakeEvents(), clash));
        CHECK_EQUAL(clash.hitsLeft, 0);
        if (clash.value > clash.otherRoll)
        {
            wins++;
            CHECK_EQUAL(battle.GetEnemies()[0].hp, hpBefore - clash.value);
            CHECK_EQUAL(battle.GetPlayer().hp, 80);
        }
        else if (clash.value < clash.otherRoll)
        {
            losses++;
            CHECK_EQUAL(battle.GetEnemies()[0].hp, hpBefore);
            CHECK_EQUAL(battle.GetPlayer().hp, 80 - clash.otherRoll);
        }
        else
        {
            CHECK_EQUAL(battle.GetEnemies()[0].hp, hpBefore);
            CHECK_EQUAL(battle.GetPlayer().hp, 80);
        }
    }
    CHECK(wins > 0);
    CHECK(losses > 0);
}

TEST(EveryCardWaitsForTheEndOfTheTurn)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Ignite, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    CHECK(battle.PlayCard(0, 0));
    CHECK_EQUAL(battle.GetPlan().size(), 1u);
    CHECK_EQUAL(battle.GetEnemies()[0].status.burn, 0);
    CHECK_EQUAL(battle.GetPlannedStatus(0, StatusType::Burn), 7);
    battle.EndPlayerTurn();
    CHECK(battle.GetPlan().empty());
}

TEST(ClashesCanBeSwitchedOff)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    CHECK(!battle.CanClash(0));
    battle.PlayCard(0, 0);
    CHECK(battle.GetPlan().empty());
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyDefinition(EnemyId::Slime).maxHp - 6);
}

TEST(GuardDieAimedAtAnEnemyTakesItsRollOffTheHit)
{
    int guarded = 0;
    for (std::uint32_t seed = 1; seed <= 40; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
        Battle battle(player, {EnemyId::Slime}, {}, seed);
        if (!battle.CanClash(0) || battle.GetEnemies()[0].intent.hits != 1)
        {
            continue;
        }
        battle.PlayCard(0, 0);
        battle.TakeEvents();
        battle.EndPlayerTurn();
        for (const BattleEvent &event : battle.TakeEvents())
        {
            if (event.type == BattleEventType::Guard)
            {
                guarded++;
                CHECK_EQUAL(80 - battle.GetPlayer().hp, std::max(0, event.otherRoll - event.value));
            }
        }
    }
    CHECK(guarded > 0);
}

TEST(UnaimedGuardDieIsHeldForTheNextHit)
{
    int guarded = 0;
    for (std::uint32_t seed = 1; seed <= 40; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
        Battle battle(player, {EnemyId::Slime}, {}, seed);
        if (!battle.CanClash(0) || battle.GetEnemies()[0].intent.hits != 1)
        {
            continue;
        }
        battle.PlayCard(0, -1);
        battle.TakeEvents();
        battle.EndPlayerTurn();
        for (const BattleEvent &event : battle.TakeEvents())
        {
            if (event.type == BattleEventType::Guard)
            {
                guarded++;
                CHECK_EQUAL(80 - battle.GetPlayer().hp, std::max(0, event.otherRoll - event.value));
            }
        }
        CHECK(battle.GetGuardDice().empty());
    }
    CHECK(guarded > 0);
}

TEST(EnemyHitsDealTheirRoll)
{
    bool varied = false;
    for (std::uint32_t seed = 1; seed <= 40; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::Ignite, 10));
        Battle battle(player, {EnemyId::Slime}, {}, seed);
        if (!battle.CanClash(0) || battle.GetEnemies()[0].intent.hits != 1)
        {
            continue;
        }
        DiceRange range = battle.GetEnemyDice(0);
        battle.EndPlayerTurn();
        int lost = 80 - battle.GetPlayer().hp;
        CHECK(lost >= range.low);
        CHECK(lost <= range.high);
        varied = varied || lost != (range.low + range.high) / 2;
    }
    CHECK(varied);
}
