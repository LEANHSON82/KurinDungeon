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
    Battle battle(player, {EnemyId::Orc}, {}, 3);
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
    int doubled = (GetRelicPower(RelicId::PoisonVial, 1) + 5) * 2;
    CHECK_EQUAL(PlaySkill(CharacterId::Archer, CardId::DeadlyPoison, {RelicId::PoisonVial}, battle, player), 10 + 11 + doubled);
    CHECK_EQUAL(battle->GetStatuses(0).poison, doubled - 1);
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

TEST(MeteorUsesTheBurnAndSpreadsIt)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(200, CharacterId::Wizard, CardId::Meteor);
    Battle battle(player, {EnemyId::Axeman, EnemyId::Axeman}, {RelicId::MagicStaff}, 1);
    CHECK(UseSkill(battle, 0, CardId::Meteor, 0));
    battle.EndPlayerTurn();
    CHECK(battle.GetEnemies()[0].maxHp - battle.GetEnemies()[0].hp > 28);
    CHECK_EQUAL(battle.GetEnemies()[1].maxHp - battle.GetEnemies()[1].hp, GetRelicPower(RelicId::MagicStaff, 1) * 2);
}

TEST(DuelistGainsMomentumForEachClashWon)
{
    PlayerState player;
    Battle *battle = nullptr;
    CHECK_EQUAL(PlaySkill(CharacterId::Duelist, CardId::HeavyStrike, {}, battle, player), (11 + 4) / 2 + (11 + 1 + 1) / 2);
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
    CHECK_EQUAL(PlaySkill(CharacterId::Knight, CardId::ThornStrike, {}, battle, player), 7 * 3 / 2 + 8 * 3 / 2 + 3 * 3 / 2);
    CHECK_EQUAL(battle->GetStatuses(GetHeroActor(0)).thorns, 2);
}

TEST(EffectAfterADieNeedsThatDieToHit)
{
    UseEvenDice(true);
    PlayerState alchemist = MakeSolo(200, CharacterId::Alchemist, CardId::ToxicBomb);
    Battle lost(alchemist, {EnemyId::Orc}, {}, 1);
    CHECK(UseSkill(lost, 0, CardId::ToxicBomb, 0));
    lost.EndPlayerTurn();
    CHECK_EQUAL(lost.GetStatuses(0).poison, 0);
    PlayerState player;
    Battle *battle = nullptr;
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
    int poison = battle.GetStatuses(0).poison;
    int burn = battle.GetStatuses(0).burn;
    int bleed = battle.GetStatuses(0).bleed;
    CHECK(poison > 0 && burn > 0 && bleed > 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, hp - bleed * 2 - poison - burn);
    CHECK_EQUAL(battle.GetStatuses(0).poison, poison - 1);
    CHECK_EQUAL(battle.GetStatuses(0).burn, burn / 2);
    CHECK_EQUAL(battle.GetStatuses(0).bleed, bleed / 2);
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
        CHECK_EQUAL(battle.GetStatuses(GetHeroActor(hero)).strength, 2);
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
    Battle battle(player, {EnemyId::Warden}, {}, 1);
    int summoned = 0;
    for (int turn = 0; turn < 60 && !battle.IsOver(); turn++)
    {
        UseSkill(battle, 0, CardId::Meteor, 0, CountSkills(battle.GetEnemies()[0]) - 1);
        battle.EndPlayerTurn();
        summoned += CountEvents(battle.TakeEvents(), BattleEventType::Summon);
    }
    CHECK(summoned > 0);
    CHECK(battle.GetResult() == BattleResult::Won);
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

TEST(PriestHelpsAHurtFriendEveryTurn)
{
    std::vector<Enemy> group{CreateEnemy(EnemyId::Priest), CreateEnemy(EnemyId::Soldier)};
    ChooseNextIntent(group[0], group);
    CHECK(!group[0].helped);
    group[1].hp = 1;
    ChooseNextIntent(group[0], group);
    CHECK(group[0].helped);
    ChooseNextIntent(group[0], group);
    CHECK(group[0].helped);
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
    Battle practice(player, {EnemyId::Slime}, {}, 1, BattleRule::Practice);
    CHECK_EQUAL(CountSkills(practice.GetEnemies()[0]), 1);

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

TEST(KillingBlowStillRunsTheRestOfTheSkill)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(200, CharacterId::Alchemist, CardId::HealingDraught);
    player.heroes[0].hp = 100;
    Battle battle(player, {EnemyId::SmallSlime}, {}, 1);
    CHECK(UseSkill(battle, 0, CardId::HealingDraught, 0));
    while (!battle.IsOver())
    {
        int hp = player.heroes[0].hp;
        UseSkill(battle, 0, CardId::HealingDraught, 0);
        battle.EndPlayerTurn();
        std::vector<BattleEvent> events = battle.TakeEvents();
        if (battle.IsOver())
        {
            CHECK_EQUAL(CountEvents(events, BattleEventType::Heal), 1);
            CHECK(player.heroes[0].hp <= hp + 2);
        }
    }
    CHECK(battle.GetResult() == BattleResult::Won);
}

TEST(SplitEventNamesTheNewEnemy)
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
    int splits = 0;
    for (const BattleEvent &event : battle.TakeEvents())
    {
        if (event.type == BattleEventType::Split)
        {
            splits++;
            CHECK(event.newEnemy == EnemyId::SmallSlime);
            CHECK_EQUAL(event.newMaxHp, battle.GetEnemies()[event.target].maxHp);
        }
    }
    CHECK_EQUAL(splits, 2);
}

TEST(HealingAFullEnemyShowsNothing)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(9999, CharacterId::Knight, CardId::Strike);
    Battle battle(player, {EnemyId::Priest, EnemyId::Bat}, {}, 1);
    for (int turn = 0; turn < 5; turn++)
    {
        battle.EndPlayerTurn();
        for (const BattleEvent &event : battle.TakeEvents())
        {
            CHECK(event.type != BattleEventType::Heal || event.value > 0);
        }
    }
}
