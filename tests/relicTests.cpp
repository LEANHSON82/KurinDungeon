#include <algorithm>
#include "testing.h"
#include "testHelpers.h"
#include "characters/characterDatabase.h"
#include "relics/relicDatabase.h"
#include "run/runRules.h"

static const std::vector<CharacterId> pair{CharacterId::Knight, CharacterId::Archer};

static Battle StartBattle(PlayerState &player, const std::vector<RelicId> &relics)
{
    UseEvenDice(true);
    player = MakeTeam(200, pair);
    return Battle(player, {EnemyId::Slime, EnemyId::Bat}, relics, 1);
}

TEST(BattleStartRelicsWorkAtOnce)
{
    PlayerState player;
    CHECK_EQUAL(StartBattle(player, {RelicId::PoisonVial}).GetStatuses(1).poison, GetRelicPower(RelicId::PoisonVial, 1));
    CHECK_EQUAL(StartBattle(player, {RelicId::MagicStaff}).GetStatuses(1).burn, GetRelicPower(RelicId::MagicStaff, 0));
    CHECK_EQUAL(StartBattle(player, {RelicId::BloodFang}).GetStatuses(1).bleed, GetRelicPower(RelicId::BloodFang, 0));
    CHECK_EQUAL(StartBattle(player, {RelicId::OakShield}).GetHeroBlock(1), GetRelicPower(RelicId::OakShield, 1));
    CHECK_EQUAL(StartBattle(player, {RelicId::WarDrum}).GetMorale(0), 2);
    CHECK_EQUAL(StartBattle(player, {RelicId::FireRing}).GetStatuses(GetHeroActor(0)).strength, GetRelicPower(RelicId::FireRing, 0));
    CHECK_EQUAL(StartBattle(player, {RelicId::SpikedShield}).GetStatuses(GetHeroActor(1)).thorns, GetRelicPower(RelicId::SpikedShield, 1));
    CHECK_EQUAL(StartBattle(player, {RelicId::MagicBattery}).GetMoraleLimit(), Battle::moraleLimit + 1);
    CHECK_EQUAL(StartBattle(player, {RelicId::LightQuiver}).GetDieBonus(0, 0, 0, false), Battle::quiverDie);
}

TEST(ThirdTurnRelicsWaitForTheThirdTurn)
{
    PlayerState player;
    Battle battle = StartBattle(player, {RelicId::HeavyPlate});
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetHeroBlock(0), 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetHeroBlock(0), GetRelicPower(RelicId::HeavyPlate, 1));
}

TEST(AnchorKeepsBlockBetweenTurns)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(200, {CharacterId::Knight});
    Battle battle(player, {EnemyId::Slime}, {RelicId::Anchor, RelicId::IronBuckler, RelicId::OakShield}, 1);
    int start = battle.GetHeroBlock(0);
    CHECK(start > 0);
    UseSkill(battle, 0, CardId::Defend, 0);
    battle.EndPlayerTurn();
    CHECK(battle.GetHeroBlock(0) > start - 6);
}

TEST(KillRelicsWorkWhenAnEnemyDies)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(200, std::vector<CharacterId>(maxTeamSize, CharacterId::Wizard));
    for (HeroState &hero : player.heroes)
    {
        hero.skills = {{CardId::Meteor, false}};
        hero.hp = 100;
    }
    Battle battle(player, {EnemyId::Skeleton, EnemyId::Brute}, {RelicId::LootBag, RelicId::BurningInk, RelicId::VenomJar, RelicId::PoisonVial}, 1);
    for (int i = 0; i < maxTeamSize; i++)
    {
        UseSkill(battle, i, CardId::Meteor, 0);
    }
    battle.EndPlayerTurn();
    CHECK(!battle.IsEnemyAlive(0));
    CHECK_EQUAL(battle.GetStatuses(1).poison, GetRelicPower(RelicId::PoisonVial, 0) * 2 - 1);
    CHECK_EQUAL(battle.GetStatuses(1).burn, GetRelicPower(RelicId::BurningInk, 5) / 2);
    int heals = 0;
    for (const BattleEvent &event : battle.TakeEvents())
    {
        heals += event.type == BattleEventType::Heal && IsHero(event.target) ? 1 : 0;
    }
    CHECK_EQUAL(heals, 1);
}

TEST(BrawlerGlovesCountAttacks)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(9999, {CharacterId::Duelist, CharacterId::Duelist});
    Battle battle(player, {EnemyId::Brute, EnemyId::Brute}, {RelicId::BrawlerGloves}, 1);
    for (int turn = 1; turn <= 4; turn++)
    {
        CHECK_EQUAL(battle.GetStatuses(GetHeroActor(0)).strength, 0);
        battle.Choose(0, 0, battle.GetFirstEnemyAlive(), 0);
        battle.Choose(1, 0, battle.GetFirstEnemyAlive(), 0);
        battle.EndPlayerTurn();
    }
    CHECK_EQUAL(battle.GetStatuses(GetHeroActor(0)).strength, 1);
}

TEST(ThreeRelicsOfAKindGiveASetBonus)
{
    PlayerState player;
    int alone = GetRelicPower(RelicId::PoisonVial, 1);
    int bonus = GetSetBonus(Keyword::Poison).effect.value + GetSetBonus(Keyword::Poison).grow;
    CHECK_EQUAL(StartBattle(player, {RelicId::PoisonVial, RelicId::SnakeFang}).GetStatuses(0).poison, alone);
    CHECK_EQUAL(StartBattle(player, {RelicId::PoisonVial, RelicId::SnakeFang, RelicId::VenomJar}).GetStatuses(0).poison, alone + bonus);
    CHECK_EQUAL(CountKeyword({RelicId::HexAmulet, RelicId::SnakeFang}, Keyword::Poison), setSize);
    for (int i = 1; i < keywordCount; i++)
    {
        CHECK(GetSetBonus(static_cast<Keyword>(i)).effect.value > 0);
    }
}

TEST(EveryKeywordHasOneFusedRelicAndEnoughPlainOnes)
{
    for (int i = 1; i < keywordCount; i++)
    {
        Keyword keyword = static_cast<Keyword>(i);
        int plain = 0;
        int fused = 0;
        for (int id = 0; id < relicCount; id++)
        {
            const Relic &relic = GetRelic(static_cast<RelicId>(id));
            plain += relic.keyword == keyword && !relic.fused ? 1 : 0;
            fused += relic.keyword == keyword && relic.fused ? 1 : 0;
        }
        CHECK_EQUAL(fused, 1);
        CHECK(plain >= setSize);
        CHECK(GetRelic(GetFusedRelic(keyword)).fused);
    }
}

TEST(FusingTakesTwoRelicsAndGoldOnlyOnce)
{
    RunState run;
    StartTeamRun(run, 5);
    run.relics = {RelicId::LuckyCoin, RelicId::Tinder, RelicId::OilLamp, RelicId::EmberOrb, RelicId::MagicStaff};
    run.gold = fusePrice * 3;
    CHECK_EQUAL(static_cast<int>(GetFuseChoices(run).size()), 1);
    CHECK(!FuseRelics(run, Keyword::Poison));
    CHECK(FuseRelics(run, Keyword::Burn));
    CHECK_EQUAL(run.gold, fusePrice * 2);
    CHECK_EQUAL(static_cast<int>(run.relics.size()), 4);
    CHECK(HasRelic(run.relics, RelicId::AshUrn));
    CHECK(!FuseRelics(run, Keyword::Burn));
    run.relics = {RelicId::PoisonVial, RelicId::SnakeFang};
    run.gold = fusePrice - 1;
    CHECK(!FuseRelics(run, Keyword::Poison));
}

TEST(RolledRelicIsNeverOwnedOrFused)
{
    std::mt19937 rng(3);
    std::vector<RelicId> owned;
    RelicId relic = RelicId::OakShield;
    while (RollRelic(rng, owned, relic, Keyword::Burn))
    {
        CHECK(!GetRelic(relic).fused);
        CHECK(!HasRelic(owned, relic));
        owned.push_back(relic);
    }
    CHECK_EQUAL(static_cast<int>(owned.size()), relicCount - (keywordCount - 1));
}

TEST(ThemeRelicsDropMoreOften)
{
    std::mt19937 rng(3);
    int burn = 0;
    for (int i = 0; i < 1000; i++)
    {
        RelicId relic = RelicId::OakShield;
        RollRelic(rng, {}, relic, Keyword::Burn);
        burn += GetRelic(relic).keyword == Keyword::Burn ? 1 : 0;
    }
    CHECK(burn > 550 && burn < 780);
}

TEST(FirstHpLossRelicsAlsoWorkForLostHp)
{
    UseEvenDice(true);
    for (std::uint32_t seed = 1; seed <= 20; seed++)
    {
        PlayerState player = MakeSolo(200, CharacterId::Berserker, CardId::BloodPrice);
        Battle battle(player, {EnemyId::Slime}, {RelicId::WarriorScar}, seed);
        UseSkill(battle, 0, CardId::BloodPrice, 0);
        battle.EndPlayerTurn();
        bool hurt = false;
        for (const BattleEvent &event : battle.TakeEvents())
        {
            bool bleeds = event.type == BattleEventType::Status && event.status == StatusType::Bleed;
            CHECK(!bleeds || hurt);
            hurt = hurt || (event.type == BattleEventType::HpLoss && IsHero(event.target));
        }
        CHECK(hurt);
        CHECK(battle.GetStatuses(0).bleed > 0 || !battle.IsEnemyAlive(0));
    }
}

TEST(RelicsGrowWithHeroesOfTheirStyle)
{
    UseEvenDice(true);
    PlayerState none = MakeTeam(200, {CharacterId::Knight, CharacterId::Duelist, CharacterId::Monk});
    PlayerState three = MakeTeam(200, {CharacterId::Archer, CharacterId::Assassin, CharacterId::Hexer});
    CHECK_EQUAL(Battle(none, {EnemyId::Slime}, {RelicId::PoisonVial}, 1).GetStatuses(0).poison, GetRelicPower(RelicId::PoisonVial, 0));
    CHECK_EQUAL(Battle(three, {EnemyId::Slime}, {RelicId::PoisonVial}, 1).GetStatuses(0).poison, GetRelicPower(RelicId::PoisonVial, 3));
}

TEST(ClashRelicsOnlyHelpClashHeroes)
{
    PlayerState player;
    Battle battle = StartBattle(player, {RelicId::FireRing, RelicId::WarDrum, RelicId::LightQuiver});
    CHECK(battle.GetStatuses(GetHeroActor(0)).strength > 0);
    CHECK_EQUAL(battle.GetStatuses(GetHeroActor(1)).strength, 0);
    CHECK_EQUAL(battle.GetMorale(1), 0);
    CHECK_EQUAL(battle.GetDieBonus(1, 0, 0, false), 0);
}

TEST(CurseRelicsOnlyHurtCursedEnemies)
{
    PlayerState player;
    Battle plain = StartBattle(player, {RelicId::BlackCandle});
    CHECK_EQUAL(plain.GetEnemies()[0].hp, plain.GetEnemies()[0].maxHp);
    Battle cursed(player, {EnemyId::Slime}, {RelicId::CrackedMirror, RelicId::BlackCandle}, 1);
    CHECK_EQUAL(cursed.GetEnemies()[0].hp, cursed.GetEnemies()[0].maxHp - GetRelicPower(RelicId::BlackCandle, 0));
}

TEST(EveryStyleHasAHeroAndARelicGroup)
{
    for (int i = 1; i < keywordCount; i++)
    {
        int heroes = 0;
        for (int id = 0; id < characterCount; id++)
        {
            heroes += HasStyle(GetCharacter(static_cast<CharacterId>(id)), static_cast<Keyword>(i)) ? 1 : 0;
        }
        CHECK(heroes >= 2);
    }
}
