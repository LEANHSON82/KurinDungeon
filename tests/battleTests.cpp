#include "testing.h"
#include "testHelpers.h"
#include "combat/enemies/enemyAi.h"
#include "combat/enemies/enemyDatabase.h"
#include "map/dungeonMap.h"

static int PlaySkill(CharacterId hero, CardId card, const std::vector<RelicId> &relics, Battle *&result, PlayerState &player)
{
    UseEvenDice(true);
    player = MakeSolo(200, hero, card);
    static std::vector<Battle> battles;
    battles.clear();
    battles.emplace_back(player, std::vector<EnemyId>{EnemyId::Slime, EnemyId::Slime}, relics, 1);
    result = &battles.back();
    int hp = result->GetEnemies()[0].hp;
    CHECK(UseSkill(*result, 0, card, 0));
    result->EndPlayerTurn();
    return hp - result->GetEnemies()[0].hp;
}

static int CountAllSkills(const Battle &battle)
{
    int count = 0;
    for (const Enemy &enemy : battle.GetEnemies())
    {
        count += CountSkills(enemy);
    }
    return count;
}

TEST(EnemiesGetOneSkillForEachHeroAndAtLeastThree)
{
    const std::vector<EnemyId> group{EnemyId::Slime, EnemyId::Bat, EnemyId::Bat};
    PlayerState solo = MakeTeam(100, {CharacterId::Knight});
    CHECK_EQUAL(CountAllSkills(Battle(solo, group, {}, 1)), Battle::leastSkills);
    PlayerState five = MakeTeam(100, {CharacterId::Knight, CharacterId::Archer, CharacterId::Wizard, CharacterId::Duelist, CharacterId::Assassin});
    CHECK_EQUAL(CountAllSkills(Battle(five, group, {}, 1)), 5);
    five.heroes[1].hp = 0;
    CHECK_EQUAL(CountAllSkills(Battle(five, group, {}, 1)), 4);
}

TEST(ElitesAndBossesUseMoreSkillsThanTheTeam)
{
    PlayerState three = MakeTeam(100, {CharacterId::Knight, CharacterId::Archer, CharacterId::Wizard});
    Battle elite(three, {EnemyId::Brute, EnemyId::Bat, EnemyId::Bat}, {}, 1);
    CHECK_EQUAL(CountAllSkills(elite), 4);
    CHECK_EQUAL(CountSkills(elite.GetEnemies()[0]), 2);
    Battle boss(three, {EnemyId::Warden, EnemyId::Slime}, {}, 1);
    CHECK_EQUAL(CountAllSkills(boss), 4);
    CHECK_EQUAL(CountSkills(boss.GetEnemies()[0]), 3);
}

TEST(EnemiesSpreadTheirAimOverTheTeam)
{
    for (std::uint32_t seed = 1; seed <= 50; seed++)
    {
        PlayerState player = MakeTeam(100, {CharacterId::Knight, CharacterId::Archer, CharacterId::Wizard});
        Battle battle(player, {EnemyId::Slime, EnemyId::Bat, EnemyId::Bat}, {}, seed);
        int aimed[3] = {};
        for (const Enemy &enemy : battle.GetEnemies())
        {
            aimed[enemy.intent.aim]++;
        }
        CHECK(aimed[0] == 1 && aimed[1] == 1 && aimed[2] == 1);
    }
}

TEST(EnemyHpIsTheSameForASmallerTeam)
{
    std::vector<CharacterId> team;
    for (int size = 1; size <= maxTeamSize; size++)
    {
        team.push_back(CharacterId::Knight);
        PlayerState player = MakeTeam(100, team);
        CHECK_EQUAL(Battle(player, {EnemyId::Slime}, {}, 1).GetEnemies()[0].maxHp, GetEnemyDefinition(EnemyId::Slime).maxHp);
    }
}

TEST(HardModeMakesEnemiesTougher)
{
    PlayerState player = MakeTeam(100, {CharacterId::Knight, CharacterId::Archer, CharacterId::Wizard});
    Battle normal(player, {EnemyId::Warden, EnemyId::Slime}, {}, 1);
    Battle hard(player, {EnemyId::Warden, EnemyId::Slime}, {}, 1, BattleRule::None, true);
    CHECK(IsBoss(EnemyId::Warden));
    CHECK(hard.GetEnemies()[0].hp > normal.GetEnemies()[0].hp);
    CHECK(hard.GetEnemies()[1].hp > normal.GetEnemies()[1].hp);
    CHECK_EQUAL(hard.GetStatuses(0).strength, normal.GetStatuses(0).strength + Battle::hardBossStrength);
}

TEST(HeroSpeedStaysInTheirOwnRange)
{
    PlayerState player = MakeTeam(9999, {CharacterId::Knight, CharacterId::Assassin});
    Battle battle(player, {EnemyId::Slime}, {}, 3);
    for (int turn = 0; turn < 40; turn++)
    {
        CHECK(battle.GetSpeed(0) >= 2 && battle.GetSpeed(0) <= 5);
        CHECK(battle.GetSpeed(1) >= 4 && battle.GetSpeed(1) <= 7);
        battle.EndPlayerTurn();
    }
}

TEST(BattleGoesOnUntilTheWholeTeamFalls)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(30, {CharacterId::Knight, CharacterId::Archer});
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    int alone = 0;
    for (int turn = 0; turn < 20 && !battle.IsOver(); turn++)
    {
        battle.EndPlayerTurn();
        alone += battle.CountHeroesAlive() == 1 && !battle.IsOver() ? 1 : 0;
    }
    CHECK(battle.GetResult() == BattleResult::Lost);
    CHECK_EQUAL(GetTeamHp(player), 0);
    CHECK(alone > 0);
    CHECK(!battle.CanUse(0, 0));
}

TEST(ArcherAddsPoisonWithEveryFreeHit)
{
    PlayerState player;
    Battle *battle = nullptr;
    CHECK_EQUAL(PlaySkill(CharacterId::Archer, CardId::Shoot, {}, battle, player), 5 + Battle::toxicHit);
    CHECK_EQUAL(battle->GetStatuses(0).poison, 0);
}

TEST(DeadlyPoisonDoublesThePoison)
{
    PlayerState player;
    Battle *battle = nullptr;
    CHECK_EQUAL(PlaySkill(CharacterId::Archer, CardId::DeadlyPoison, {RelicId::PoisonVial}, battle, player), 5 + 8);
    CHECK_EQUAL(battle->GetStatuses(0).poison, 7);
}

TEST(VenomBurstTriggersThePoisonAndKeepsIt)
{
    PlayerState player;
    Battle *battle = nullptr;
    CHECK_EQUAL(PlaySkill(CharacterId::Archer, CardId::VenomBurst, {RelicId::PoisonVial}, battle, player), 3 / 2 + 4 + 4);
    CHECK_EQUAL(battle->GetStatuses(0).poison, 3);
}

TEST(WizardHitsBurningEnemiesHarder)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(200, CharacterId::Wizard, CardId::Spark);
    Battle cold(player, {EnemyId::Slime}, {}, 1);
    Battle burning(player, {EnemyId::Slime}, {RelicId::MagicStaff}, 1);
    CHECK_EQUAL(cold.GetHeroDice(0, {EffectType::Damage, 10}, 0).high, 15);
    CHECK_EQUAL(burning.GetHeroDice(0, {EffectType::Damage, 10}, 0).high, 18);
}

TEST(DetonateHitsForTheBurnOnTheTarget)
{
    PlayerState player;
    Battle *battle = nullptr;
    CHECK_EQUAL(PlaySkill(CharacterId::Wizard, CardId::Detonate, {RelicId::MagicStaff}, battle, player), 7 + 7 + 5);
}

TEST(WildfireSpreadsBurnToTheOtherEnemies)
{
    PlayerState player;
    Battle *battle = nullptr;
    CHECK_EQUAL(PlaySkill(CharacterId::Wizard, CardId::Wildfire, {RelicId::MagicStaff}, battle, player), 7 * 2 + 9);
    CHECK_EQUAL(battle->GetEnemies()[1].maxHp - battle->GetEnemies()[1].hp, 14);
}

TEST(DuelistGainsMomentumForEachClashWon)
{
    PlayerState player;
    Battle *battle = nullptr;
    CHECK_EQUAL(PlaySkill(CharacterId::Duelist, CardId::RecklessBlow, {}, battle, player), 11 / 2 + 11 / 2);
    CHECK_EQUAL(battle->GetStatuses(GetHeroActor(0)).momentum, 1);
}

TEST(WhirlwindHitsEveryEnemy)
{
    PlayerState player;
    Battle *battle = nullptr;
    CHECK_EQUAL(PlaySkill(CharacterId::Duelist, CardId::Whirlwind, {}, battle, player), 18 * 3 / 2);
    CHECK_EQUAL(battle->GetEnemies()[1].maxHp - battle->GetEnemies()[1].hp, 18 * 3 / 2);
}

TEST(AssassinIsStrongerAgainstSlowerSkills)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(100, {CharacterId::Assassin, CharacterId::Knight});
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    CHECK_EQUAL(battle.GetDieBonus(0, 0, 0, true), Battle::ambushDie);
    CHECK_EQUAL(battle.GetDieBonus(1, 0, 0, true), 0);
}

TEST(AlchemistHealsTheMostHurtHeroEachTurn)
{
    UseEvenDice(true);
    int hp[2] = {};
    const CharacterId heroes[2] = {CharacterId::Wizard, CharacterId::Alchemist};
    for (int i = 0; i < 2; i++)
    {
        PlayerState player = MakeTeam(200, {heroes[i]});
        player.heroes[0].hp = 100;
        Battle battle(player, {EnemyId::Slime}, {}, 1);
        battle.EndPlayerTurn();
        hp[i] = player.heroes[0].hp;
    }
    CHECK_EQUAL(hp[1], hp[0] + Battle::medicineHeal);
}

TEST(ThornsHurtTheAttackerAndPowerThornStrike)
{
    PlayerState player;
    Battle *battle = nullptr;
    CHECK_EQUAL(PlaySkill(CharacterId::Knight, CardId::ThornStrike, {}, battle, player), 2 + 1);
    CHECK_EQUAL(battle->GetStatuses(GetHeroActor(0)).thorns, 2);
}

TEST(EffectAfterADieNeedsThatDieToHit)
{
    PlayerState player;
    Battle *battle = nullptr;
    PlaySkill(CharacterId::Alchemist, CardId::ToxicBomb, {}, battle, player);
    CHECK_EQUAL(battle->GetStatuses(0).poison, 0);
    PlaySkill(CharacterId::Knight, CardId::ShieldCharge, {}, battle, player);
    CHECK_EQUAL(battle->GetStatuses(0).vulnerable, 2);
    battle->EndPlayerTurn();
    CHECK_EQUAL(battle->GetStatuses(0).vulnerable, 1);
}

TEST(PoisonBurnAndBleedFadeInTheirOwnWay)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(200, {CharacterId::Knight});
    Battle battle(player, {EnemyId::Slime}, {RelicId::PoisonVial, RelicId::MagicStaff, RelicId::BloodFang}, 1);
    int hp = battle.GetEnemies()[0].hp;
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, hp - 3 - 3 - 3 - 5);
    CHECK_EQUAL(battle.GetStatuses(0).poison, 2);
    CHECK_EQUAL(battle.GetStatuses(0).burn, 2);
    CHECK_EQUAL(battle.GetStatuses(0).bleed, 1);
}

TEST(DefendingSpendsTheHeldSkill)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(200, {CharacterId::Knight});
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    DeckCard kept = battle.GetChoice(0, 0);
    CHECK(battle.Choose(0, guardChoice, 0, 0));
    battle.SetGuardSlot(0, 1);
    battle.EndPlayerTurn();
    CHECK(battle.GetChoice(0, 0) == kept);
    CHECK_EQUAL(battle.GetGuardSlot(0), 0);
}

TEST(TeamSkillsHelpEveryHero)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(200, {CharacterId::Alchemist, CharacterId::Knight, CharacterId::Archer});
    player.heroes[0].skills = {{CardId::GrandElixir, false}};
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    CHECK(UseSkill(battle, 0, CardId::GrandElixir, 0));
    battle.EndPlayerTurn();
    for (int hero = 0; hero < 3; hero++)
    {
        CHECK_EQUAL(battle.GetStatuses(GetHeroActor(hero)).strength, 1);
    }
}

TEST(SlimeSplitsAndTheChildrenWaitATurn)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(200, std::vector<CharacterId>(3, CharacterId::Knight));
    for (HeroState &hero : player.heroes)
    {
        hero.skills = {{CardId::Execute, false}};
    }
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    for (int i = 0; i < 3; i++)
    {
        UseSkill(battle, i, CardId::Execute, 0);
    }
    battle.EndPlayerTurn();
    CHECK_EQUAL(static_cast<int>(battle.GetEnemies().size()), 2);
    CHECK(battle.GetEnemies()[0].id == EnemyId::SmallSlime);
    CHECK(battle.GetEnemies()[1].id == EnemyId::SmallSlime);
    CHECK_EQUAL(player.heroes[0].hp, 200);
    CHECK(!battle.IsOver());
}

TEST(SummonsNeverGoPastTheLimit)
{
    PlayerState player = MakeTeam(9999, {CharacterId::Knight, CharacterId::Archer, CharacterId::Wizard});
    Battle battle(player, {EnemyId::Warlock}, {}, 1);
    CHECK_EQUAL(battle.GetEnemySlots(), Battle::maxEnemies);
    for (int turn = 0; turn < 20; turn++)
    {
        battle.EndPlayerTurn();
        CHECK(static_cast<int>(battle.GetEnemies().size()) <= Battle::maxEnemies);
    }
    CHECK(battle.GetEnemies().size() > 1u);
}

TEST(MinionsFallWithTheirSummoner)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(9999, CharacterId::Wizard, CardId::Meteor);
    Battle battle(player, {EnemyId::Warlock}, {}, 1);
    int summoned = 0;
    for (int turn = 0; turn < 40 && !battle.IsOver(); turn++)
    {
        UseSkill(battle, 0, CardId::Meteor, 0, CountSkills(battle.GetEnemies()[0]) - 1);
        battle.EndPlayerTurn();
        summoned += CountEvents(battle.TakeEvents(), BattleEventType::Summon);
    }
    CHECK(summoned > 0);
    CHECK(battle.GetResult() == BattleResult::Won);
}

static bool SeesCataclysm(bool breakCharge)
{
    PlayerState player = MakeSolo(9999, CharacterId::Wizard, CardId::Meteor);
    Battle battle(player, {EnemyId::DemonLord}, {}, 1);
    for (int turn = 0; turn < 10; turn++)
    {
        int slot = CountSkills(battle.GetEnemies()[0]) - 1;
        bool charging = GetSkill(battle.GetEnemies()[0], slot).type == IntentType::Charge;
        if (charging && breakCharge)
        {
            CHECK(UseSkill(battle, 0, CardId::Meteor, 0, slot));
        }
        battle.EndPlayerTurn();
        if (charging)
        {
            return GetSkill(battle.GetEnemies()[0], 0).name == "Cataclysm";
        }
    }
    return false;
}

TEST(BreakingAChargeStopsTheBigHit)
{
    UseEvenDice(true);
    CHECK(SeesCataclysm(false));
    CHECK(!SeesCataclysm(true));
}

TEST(BossesRageBelowHalfHpAndLonelyEnemiesChangeMoves)
{
    int raging = 0;
    int alone = 0;
    for (int i = 0; i < enemyTypeCount; i++)
    {
        const EnemyDefinition &definition = GetEnemyDefinition(static_cast<EnemyId>(i));
        std::vector<Enemy> group{CreateEnemy(definition.id), CreateEnemy(EnemyId::Bat)};
        ChooseNextIntent(group[0], group);
        CHECK(!group[0].raging && !group[0].alone);
        group[0].hp = group[0].maxHp / 2;
        group[1].hp = 0;
        ChooseNextIntent(group[0], group);
        CHECK_EQUAL(group[0].raging, !definition.rageMoves.empty());
        CHECK_EQUAL(group[0].alone, !definition.aloneMoves.empty());
        raging += group[0].raging ? 1 : 0;
        alone += group[0].alone ? 1 : 0;
    }
    CHECK(raging > 0);
    CHECK(alone > 0);
}

TEST(PriestHelpsAHurtFriendButNotTwiceInARow)
{
    std::vector<Enemy> group{CreateEnemy(EnemyId::Priest), CreateEnemy(EnemyId::Soldier)};
    ChooseNextIntent(group[0], group);
    CHECK(!group[0].helped);
    group[1].hp = 1;
    ChooseNextIntent(group[0], group);
    CHECK(group[0].helped);
    ChooseNextIntent(group[0], group);
    CHECK(!group[0].helped);
}

TEST(CopiesOfAnEnemyOpenWithDifferentMoves)
{
    PlayerState player = MakeTeam(100, {CharacterId::Knight});
    Battle battle(player, {EnemyId::Skeleton, EnemyId::Skeleton}, {}, 1);
    CHECK(battle.GetEnemies()[0].intent.type != battle.GetEnemies()[1].intent.type);
}

TEST(ArenaRulesChangeTheFight)
{
    PlayerState player = MakeTeam(100, {CharacterId::Knight});
    Battle quiet(player, {EnemyId::Slime}, {}, 1, BattleRule::NoSkills);
    CHECK(!quiet.CanUse(0, guardChoice));
    CHECK(quiet.CanUse(0, 0));
    Battle strong(player, {EnemyId::Slime}, {}, 1, BattleRule::StrongEnemies);
    CHECK_EQUAL(strong.GetStatuses(0).strength, Battle::strongEnemyStrength);
}

TEST(SameSeedGivesTheSameBattle)
{
    PlayerState first = MakeTeam(100, {CharacterId::Knight, CharacterId::Archer});
    PlayerState second = first;
    Battle a(first, {EnemyId::Slime, EnemyId::Bat}, {}, 8);
    Battle b(second, {EnemyId::Slime, EnemyId::Bat}, {}, 8);
    for (int turn = 0; turn < 5; turn++)
    {
        a.EndPlayerTurn();
        b.EndPlayerTurn();
    }
    CHECK_EQUAL(GetTeamHp(first), GetTeamHp(second));
}
