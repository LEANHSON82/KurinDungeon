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

TEST(WonClashLandsTheHitAndBreaksOneEnemyHit)
{
    int wins = 0;
    int losses = 0;
    for (std::uint32_t seed = 1; seed <= 60; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
        Battle battle(player, {EnemyId::Slime}, {}, seed);
        if (!battle.CanClash(0))
        {
            continue;
        }
        int hitsBefore = battle.GetEnemies()[0].intent.hits;
        int hpBefore = battle.GetEnemies()[0].hp;
        battle.TakeEvents();
        CHECK(battle.PlayCard(0, 0));
        BattleEvent clash;
        CHECK(FindClash(battle.TakeEvents(), clash));
        if (clash.value > clash.otherRoll)
        {
            wins++;
            CHECK_EQUAL(battle.GetEnemies()[0].hp, hpBefore - clash.value);
            CHECK_EQUAL(battle.GetEnemies()[0].intent.hits, hitsBefore - 1);
        }
        else
        {
            losses++;
            CHECK_EQUAL(battle.GetEnemies()[0].hp, hpBefore);
            CHECK_EQUAL(battle.GetPlayer().hp, 80);
            CHECK_EQUAL(battle.GetPlayerBlock(), 0);
            CHECK_EQUAL(battle.GetEnemies()[0].intent.hits, hitsBefore);
        }
        CHECK_EQUAL(clash.hitsLeft, battle.GetEnemies()[0].intent.hits);
    }
    CHECK(wins > 0);
    CHECK(losses > 0);
}

TEST(BrokenAttackDealsNoDamage)
{
    bool tested = false;
    for (std::uint32_t seed = 1; seed <= 60 && !tested; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
        Battle battle(player, {EnemyId::Slime}, {}, seed);
        if (!battle.CanClash(0) || battle.GetEnemies()[0].intent.hits != 1)
        {
            continue;
        }
        battle.PlayCard(0, 0);
        if (battle.GetEnemies()[0].intent.hits == 0)
        {
            CHECK(!battle.CanClash(0));
            battle.EndPlayerTurn();
            CHECK_EQUAL(battle.GetPlayer().hp, 80);
            tested = true;
        }
    }
    CHECK(tested);
}

TEST(SkillsNeverClash)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.TakeEvents();
    battle.PlayCard(0, -1);
    BattleEvent clash;
    CHECK(!FindClash(battle.TakeEvents(), clash));
}

TEST(ClashesCanBeSwitchedOff)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    CHECK(!battle.CanClash(0));
    battle.TakeEvents();
    battle.PlayCard(0, 0);
    BattleEvent clash;
    CHECK(!FindClash(battle.TakeEvents(), clash));
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyDefinition(EnemyId::Slime).maxHp - 6);
}

TEST(BlockCardsGiveGuardDiceThatClashWithEnemyHits)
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
        CHECK_EQUAL(battle.GetPlayerBlock(), 5);
        CHECK_EQUAL(battle.GetGuardDice().size(), 1u);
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
        PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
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
