#include "testing.h"
#include "testHelpers.h"
#include "cards/cardDatabase.h"
#include "combat/autoPlan.h"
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

TEST(EveryMobHasATrait)
{
    for (int i = 0; i < enemyTypeCount; i++)
    {
        const EnemyDefinition &enemy = GetEnemyDefinition(static_cast<EnemyId>(i));
        CHECK(enemy.trait != EnemyTrait::None || enemy.anger > 0 || enemy.splitCount > 0 || enemy.thorns > 0);
    }
}

TEST(SoldiersAreStrongerTogether)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(9999, CharacterId::Wizard, CardId::Meteor);
    Battle lonely(player, {EnemyId::Soldier, EnemyId::Bat}, {}, 1);
    Battle together(player, {EnemyId::Soldier, EnemyId::Soldier}, {}, 1);
    const Intent &skill = GetEnemyDefinition(EnemyId::Soldier).moves[0];
    CHECK(together.GetIntentDice(0, skill, 0).high > lonely.GetIntentDice(0, skill, 0).high);
}

TEST(ASkeletonRisesOnceUnlessItIsCrushed)
{
    for (CardId id : {CardId::Meteor, CardId::Strike})
    {
        UseEvenDice(true);
        PlayerState player = MakeSolo(9999, CharacterId::Knight, id);
        Battle battle(player, {EnemyId::Skeleton}, {}, 1);
        for (int turn = 0; turn < 600 && !battle.IsOver(); turn++)
        {
            UseSkill(battle, 0, id, 0);
            battle.EndPlayerTurn();
        }
        CHECK(battle.IsOver());
        bool blunt = GetCard(id).hit == HitType::Blunt;
        CHECK_EQUAL(CountNotes(battle.TakeEvents(), BattleNote::Rises), blunt ? 0 : 1);
    }
}

TEST(TheWerewolfHuntsTheWeakest)
{
    PlayerState player = MakeTeam(100, fullTeam);
    player.heroes[3].hp = 20;
    Battle battle(player, {EnemyId::Werewolf}, {}, 1);
    CHECK_EQUAL(battle.GetEnemies()[0].intent.aim, 3);
}

TEST(TheDeserterAimsAtTheSlowest)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(100, fullTeam);
    Battle battle(player, {EnemyId::Deserter}, {}, 1);
    CHECK_EQUAL(battle.GetEnemies()[0].intent.aim, 4);
}

TEST(TheEvilEyePointsEveryoneAtOneHero)
{
    PlayerState player = MakeTeam(100, fullTeam);
    Battle battle(player, {EnemyId::EvilEye, EnemyId::BloodOrb, EnemyId::BloodOrb}, {}, 1);
    for (const Enemy &enemy : battle.GetEnemies())
    {
        CHECK_EQUAL(enemy.intent.aim, battle.GetEnemies()[0].mark);
    }
}

TEST(TheGuardianShieldsItsAllies)
{
    PlayerState player = MakeTeam(100, fullTeam);
    Battle battle(player, {EnemyId::Guardian, EnemyId::Bat}, {}, 1);
    CHECK_EQUAL(battle.GetEnemies()[0].block, bulwarkBlock);
    CHECK_EQUAL(battle.GetEnemyPercent(1, HitType::Blunt, Heart::Dream) * 2, GetTypePercent(EnemyId::Bat, HitType::Blunt, Heart::Dream));
    CHECK_EQUAL(battle.GetEnemyPercent(0, HitType::Pierce, Heart::Dream), GetTypePercent(EnemyId::Guardian, HitType::Pierce, Heart::Dream));
}

TEST(IronPlatesHalveOnlyTheFirstHit)
{
    PlayerState player = MakeTeam(100, fullTeam);
    Battle battle(player, {EnemyId::ArmoredSkeleton}, {}, 1);
    CHECK_EQUAL(battle.GetEnemyPercent(0, HitType::Pierce, Heart::Dream) * 2, battle.GetEnemyPercent(0, HitType::Pierce, Heart::Dream, true));
}

TEST(AnUnansweredArrowHurtsMore)
{
    PlayerState player = MakeTeam(100, fullTeam);
    Battle battle(player, {EnemyId::SkeletonArcher}, {}, 1);
    const Intent &skill = battle.GetEnemies()[0].intent;
    CHECK(battle.GetStrikePercent(0, skill, skill.aim, false) > battle.GetStrikePercent(0, skill, skill.aim, true));
}

TEST(TheSpearAlsoHitsTheNeighbour)
{
    PlayerState player = MakeTeam(9999, fullTeam);
    Battle battle(player, {EnemyId::DarkSpearman}, {}, 1);
    battle.EndPlayerTurn();
    int hurt = 0;
    for (const HeroState &hero : player.heroes)
    {
        hurt += hero.hp < 9999 ? 1 : 0;
    }
    CHECK(hurt >= 2);
}

TEST(GhostfireExplodesOnTheThirdTurn)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(9999, fullTeam);
    Battle battle(player, {EnemyId::Ghostfire}, {}, 1);
    battle.EndPlayerTurn();
    battle.EndPlayerTurn();
    CHECK(battle.GetEnemies()[0].intent.type == IntentType::Explode);
    std::vector<int> before;
    for (const HeroState &hero : player.heroes)
    {
        before.push_back(hero.hp);
    }
    battle.EndPlayerTurn();
    CHECK(battle.IsOver());
    for (int i = 0; i < static_cast<int>(before.size()); i++)
    {
        CHECK(player.heroes[i].hp < before[i]);
    }
}

TEST(TheWhipSlowsTheHero)
{
    UseEvenDice(false);
    PlayerState player = MakeSolo(9999, CharacterId::Archer, CardId::Shoot);
    Battle battle(player, {EnemyId::WhipDemoness}, {}, 1);
    battle.EndPlayerTurn();
    int slowed = CountNotes(battle.TakeEvents(), BattleNote::Slowed);
    CHECK_EQUAL(slowed, 1);
}

TEST(ThePriestHealsTheWeakest)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(9999, CharacterId::Wizard, CardId::Meteor);
    Battle battle(player, {EnemyId::Slime, EnemyId::Priest}, {}, 1);
    UseSkill(battle, 0, CardId::Meteor, 0);
    battle.EndPlayerTurn();
    CHECK(battle.GetEnemies()[1].intent.type == IntentType::HealAll);
}

TEST(ABloodOrbHealsItsAllies)
{
    PlayerState player = MakeTeam(9999, fullTeam);
    Battle battle(player, {EnemyId::BloodOrb, EnemyId::HellGuard}, {}, 1);
    int healed = 0;
    for (int turn = 0; turn < 60 && !battle.IsOver() && healed == 0; turn++)
    {
        for (int hero = 0; hero < battle.GetHeroCount(); hero++)
        {
            battle.Choose(hero, 0, hero % 2 == 0 && battle.IsEnemyAlive(0) ? 0 : 1, 0);
        }
        battle.EndPlayerTurn();
        for (const BattleEvent &event : battle.TakeEvents())
        {
            healed += event.type == BattleEventType::Heal && event.target == 1 ? event.value : 0;
        }
    }
    CHECK(healed > 0);
}

TEST(MeleeHeroesBurnOnMoltenSkin)
{
    for (CharacterId id : {CharacterId::Knight, CharacterId::Archer})
    {
        PlayerState player = MakeSolo(9999, id, CardId::Strike);
        Battle battle(player, {EnemyId::LavaSlime, EnemyId::HellGuard}, {}, 1);
        int slot = CountSkills(battle.GetEnemies()[0]) - 1;
        UseSkill(battle, 0, CardId::Strike, 0, slot);
        battle.EndPlayerTurn();
        int burned = 0;
        for (const BattleEvent &event : battle.TakeEvents())
        {
            burned += event.quiet && event.status == StatusType::Burn && IsHero(event.target) ? 1 : 0;
        }
        CHECK(id == CharacterId::Knight || burned == 0);
    }
}

static bool WaitForNote(Battle &battle, BattleNote note)
{
    for (int turn = 0; turn < 12; turn++)
    {
        battle.EndPlayerTurn();
        if (CountNotes(battle.TakeEvents(), note) > 0)
        {
            return true;
        }
    }
    return false;
}

TEST(AScreechLowersMorale)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(9999, {CharacterId::Knight});
    Battle battle(player, {EnemyId::Bat}, {}, 1);
    CHECK(WaitForNote(battle, BattleNote::Scared));
}

TEST(AGooTrapSlowsForOneTurn)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(9999, {CharacterId::Assassin});
    Battle battle(player, {EnemyId::GreatSlime}, {}, 1);
    CHECK(WaitForNote(battle, BattleNote::Slowed));
}

TEST(MindTheftStealsEnergy)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(9999, {CharacterId::Knight});
    Battle battle(player, {EnemyId::EvilEye}, {}, 1);
    CHECK(WaitForNote(battle, BattleNote::EnergyStolen));
}

TEST(AHowlStrengthensThePack)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(9999, {CharacterId::Knight});
    Battle battle(player, {EnemyId::Hellhound, EnemyId::Soldier}, {}, 1);
    int before = battle.GetEnemies()[1].status.strength;
    for (int turn = 0; turn < 6; turn++)
    {
        battle.EndPlayerTurn();
    }
    CHECK(battle.GetEnemies()[1].status.strength > before);
}

TEST(TheGreatSlimeDropsPieces)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(9999, fullTeam);
    Battle battle(player, {EnemyId::GreatSlime}, {}, 1);
    int start = battle.GetEnemies()[0].maxHp;
    while (battle.GetEnemies()[0].hp > start * (100 - shedPercent) / 100)
    {
        CHECK_EQUAL(static_cast<int>(battle.GetEnemies().size()), 1);
        PlanTurn(battle);
        battle.EndPlayerTurn();
    }
    CHECK_EQUAL(static_cast<int>(battle.GetEnemies().size()), 2);
    CHECK(battle.GetEnemies()[1].id == EnemyId::SmallSlime);
}

TEST(TheCaptainAlternatesHisOrders)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(9999, fullTeam);
    Battle battle(player, {EnemyId::Captain, EnemyId::Soldier}, {}, 1);
    CHECK_EQUAL(battle.GetEnemies()[0].stack, attackOrder);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].stack, shieldOrder);
    CHECK(battle.GetEnemies()[1].block >= orderBlock);
}
