#include "testing.h"
#include "testHelpers.h"
#include "cards/cardDatabase.h"
#include "combat/enemies/enemyAi.h"
#include "combat/enemies/enemyDatabase.h"
#include "map/dungeonMap.h"
#include "map/theme.h"

static const std::vector<CharacterId> fullTeam{CharacterId::Knight, CharacterId::Archer, CharacterId::Wizard, CharacterId::Duelist, CharacterId::Assassin};

static int CountNotes(const std::vector<BattleEvent> &events, BattleNote note)
{
    int count = 0;
    for (const BattleEvent &event : events)
    {
        count += event.type == BattleEventType::Note && event.value == static_cast<int>(note) ? 1 : 0;
    }
    return count;
}

static void WaitForCharge(Battle &battle)
{
    for (int turn = 0; turn < 10 && !IsCharging(battle.GetEnemies()[0], battle.GetEnemies()[0].intent); turn++)
    {
        battle.EndPlayerTurn();
    }
    battle.TakeEvents();
}

static void WaitForSpecial(Battle &battle)
{
    WaitForCharge(battle);
    battle.EndPlayerTurn();
    battle.TakeEvents();
}

TEST(EveryBossAndEliteHasASpecialWithAnAnswer)
{
    for (int i = 0; i < themeCount; i++)
    {
        const Theme &theme = GetTheme(static_cast<ThemeId>(i));
        std::vector<std::vector<EnemyId>> groups = theme.bossGroups;
        groups.insert(groups.end(), theme.eliteGroups.begin(), theme.eliteGroups.end());
        for (const std::vector<EnemyId> &group : groups)
        {
            const EnemyDefinition &enemy = GetEnemyDefinition(group[0]);
            CHECK_EQUAL(static_cast<int>(enemy.specials.size()), IsBoss(enemy.id) ? 2 : 1);
            CHECK(enemy.trait != EnemyTrait::None || enemy.anger > 0);
            CHECK(enemy.chargeDie > 0);
        }
    }
}

TEST(ASpecialIsAnnouncedOneTurnBefore)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(9999, CharacterId::Wizard, CardId::Meteor);
    Battle battle(player, {EnemyId::Axeman}, {}, 1);
    CHECK(!battle.GetEnemies()[0].intent.special);
    CHECK(!IsCharging(battle.GetEnemies()[0], battle.GetEnemies()[0].intent));
    WaitForCharge(battle);
    CHECK_EQUAL(battle.GetTurn(), 2);
    battle.EndPlayerTurn();
    CHECK(battle.GetEnemies()[0].intent.special);
    CHECK(battle.GetEnemies()[0].intent.name == "Execution");
    battle.EndPlayerTurn();
    CHECK(!battle.GetEnemies()[0].intent.special);
}

TEST(WinningTheChargeDieStopsTheSpecial)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(9999, CharacterId::Wizard, CardId::Meteor);
    Battle battle(player, {EnemyId::Axeman}, {}, 1);
    WaitForCharge(battle);
    CHECK(UseSkill(battle, 0, CardId::Meteor, 0, 0));
    battle.EndPlayerTurn();
    CHECK_EQUAL(CountNotes(battle.TakeEvents(), BattleNote::Stopped), 1);
    CHECK(!battle.GetEnemies()[0].intent.special);
    CHECK(!IsCharging(battle.GetEnemies()[0], battle.GetEnemies()[0].intent));
}

TEST(AWideSpecialHitsTheWholeTeam)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(9999, fullTeam);
    Battle battle(player, {EnemyId::HammerDemon}, {}, 1);
    WaitForSpecial(battle);
    CHECK(battle.GetEnemies()[0].intent.wide);
    std::vector<int> before;
    for (const HeroState &hero : player.heroes)
    {
        before.push_back(hero.hp);
    }
    battle.EndPlayerTurn();
    for (int i = 0; i < static_cast<int>(before.size()); i++)
    {
        CHECK(player.heroes[i].hp < before[i]);
    }
}

TEST(BossesUseTheirSecondSpecialBelowHalfHp)
{
    Enemy lord = CreateEnemy(EnemyId::DemonLord);
    std::vector<Enemy> group{lord};
    group[0].hp = group[0].maxHp / 2;
    group[0].wait = 0;
    ChooseSkills(group[0], group, 3);
    CHECK(IsCharging(group[0], group[0].intent));
    CHECK(GetComingSpecial(group[0]).name == "Throne of Fire");
    CHECK_EQUAL(CountSkills(group[0]), 3);
}

TEST(WardenRaisesTheFallen)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(9999, CharacterId::Wizard, CardId::Meteor);
    Battle battle(player, {EnemyId::Warden, EnemyId::Bat}, {}, 1);
    for (int turn = 0; turn < 30 && battle.IsEnemyAlive(1) && battle.GetEnemies()[1].id == EnemyId::Bat; turn++)
    {
        UseSkill(battle, 0, CardId::Meteor, 1);
        battle.EndPlayerTurn();
    }
    bool blunt = GetCard(CardId::Meteor).hit == HitType::Blunt;
    CHECK_EQUAL(CountNotes(battle.TakeEvents(), BattleNote::Grave) > 0, !blunt);
}

TEST(WerebearChangesStanceEveryTwoTurns)
{
    PlayerState player = MakeTeam(9999, fullTeam);
    Battle battle(player, {EnemyId::Werebear}, {}, 1);
    CHECK(!battle.GetEnemies()[0].stance);
    battle.EndPlayerTurn();
    CHECK(!battle.GetEnemies()[0].stance);
    battle.EndPlayerTurn();
    CHECK(battle.GetEnemies()[0].stance);
    CHECK_EQUAL(battle.GetEnemies()[0].block, stanceBlock);
    battle.EndPlayerTurn();
    battle.EndPlayerTurn();
    CHECK(!battle.GetEnemies()[0].stance);
    CHECK_EQUAL(battle.GetEnemies()[0].block, 0);
}

TEST(HellKnightGrowsWhenNobodyTakesTheChallenge)
{
    PlayerState player = MakeTeam(9999, fullTeam);
    Battle battle(player, {EnemyId::HellKnight}, {}, 1);
    CHECK_EQUAL(battle.GetEnemies()[0].intent.aim, battle.GetEnemies()[0].mark);
    battle.EndPlayerTurn();
    CHECK_EQUAL(CountNotes(battle.TakeEvents(), BattleNote::Stronger), 1);
    CHECK(battle.GetEnemies()[0].status.strength >= challengeGain);
}

TEST(TheFloorBurnsOnTheThirdTurn)
{
    PlayerState player = MakeTeam(9999, fullTeam);
    Battle battle(player, {EnemyId::DemonLord}, {}, 1);
    battle.EndPlayerTurn();
    battle.EndPlayerTurn();
    CHECK_EQUAL(CountNotes(battle.TakeEvents(), BattleNote::FloorBurns), 0);
    CHECK_EQUAL(battle.GetEnemies()[0].stack, floorTurns);
    battle.EndPlayerTurn();
    CHECK_EQUAL(CountNotes(battle.TakeEvents(), BattleNote::FloorBurns), 1);
    CHECK_EQUAL(battle.GetEnemies()[0].stack, 1);
}

TEST(HeadsmanHitsHurtHeroesHarder)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(100, CharacterId::Wizard, CardId::Meteor);
    Battle battle(player, {EnemyId::Axeman}, {}, 1);
    DiceRange healthy = battle.GetEnemyDice(0, 0, 0);
    player.heroes[0].hp = 50;
    CHECK(battle.GetEnemyDice(0, 0, 0).high > healthy.high);
}

TEST(OrcRiderGathersMomentumAndSpendsIt)
{
    PlayerState player = MakeSolo(9999, CharacterId::Wizard, CardId::Meteor);
    Battle battle(player, {EnemyId::OrcRider}, {}, 1);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].stack, 1);
    WaitForSpecial(battle);
    CHECK_EQUAL(battle.GetEnemies()[0].stack, 2);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].stack, 0);
}

TEST(AWarlockWithFollowersTakesHalfDamage)
{
    PlayerState player = MakeTeam(100, fullTeam);
    Battle lonely(player, {EnemyId::Warlock}, {}, 1);
    Battle guarded(player, {EnemyId::Warlock, EnemyId::Hellbat}, {}, 1);
    CHECK_EQUAL(guarded.GetEnemyPercent(0, HitType::Pierce, Heart::Dream) * 2, lonely.GetEnemyPercent(0, HitType::Pierce, Heart::Dream));
}

TEST(DarkKissLocksTheSpecialsForOneTurn)
{
    PlayerState player = MakeSolo(9999, CharacterId::Wizard, CardId::Meteor);
    Battle battle(player, {EnemyId::Demoness}, {}, 1);
    WaitForSpecial(battle);
    CHECK(!battle.IsLocked(0));
    battle.EndPlayerTurn();
    CHECK(battle.IsLocked(0));
    battle.EndPlayerTurn();
    CHECK(!battle.IsLocked(0));
}

TEST(TheHotCoreErupts)
{
    PlayerState player = MakeTeam(9999, fullTeam);
    Battle battle(player, {EnemyId::FlameGolem}, {}, 1);
    int erupted = 0;
    for (int turn = 0; turn < 15 && !battle.IsOver(); turn++)
    {
        for (int hero = 0; hero < battle.GetHeroCount(); hero++)
        {
            battle.Choose(hero, 0, 0, 0);
        }
        battle.EndPlayerTurn();
        erupted += CountNotes(battle.TakeEvents(), BattleNote::CoreErupts);
    }
    CHECK(erupted > 0);
}

TEST(SacrificeKillsTheFollowers)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(9999, CharacterId::Wizard, CardId::Meteor);
    Battle battle(player, {EnemyId::Warlock, EnemyId::Hellbat}, {}, 1);
    WaitForSpecial(battle);
    CHECK(battle.CountFollowers(0) > 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(CountNotes(battle.TakeEvents(), BattleNote::Charging), 0);
    CHECK_EQUAL(battle.CountFollowers(0), 0);
}
