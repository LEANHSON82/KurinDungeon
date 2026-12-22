#include "testing.h"
#include "testHelpers.h"
#include "cards/cardDatabase.h"
#include "combat/clash.h"
#include "combat/enemies/enemyAi.h"
#include "run/runRules.h"

static PlayerState MakeFullTeam(int hp, const std::vector<CardId> &deck)
{
    return MakeTeam(hp, deck, {CharacterId::Knight, CharacterId::Archer, CharacterId::Wizard});
}

TEST(HeroCardsGoOnlyIntoTheirOwnHeroSlot)
{
    UseEvenDice(true);
    PlayerState player = MakeFullTeam(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    const Card &strike = GetCard(CardId::Strike);
    CHECK(battle.CanUseHero(strike, 0));
    CHECK(!battle.CanUseHero(strike, 1));
    CHECK(!battle.CanUseHero(strike, 2));
    CHECK(!battle.CanPlayCard(0, 0, 0, 1));
    CHECK(battle.CanPlayCard(0, 0, 0, 0));
    CHECK_EQUAL(battle.PickHeroSlot(strike, 0, 0), 0);
    CHECK(battle.PlayCard(0, 0));
    CHECK(!battle.CanPlayCard(0, 0));
}

TEST(NeutralCardsFitAnyHeroSlot)
{
    UseEvenDice(true);
    PlayerState player = MakeFullTeam(80, Copies(CardId::LeechStrike, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    for (int hero = 0; hero < battle.GetHeroCount(); hero++)
    {
        CHECK(battle.CanPlayCard(0, 0, 0, hero));
    }
}

TEST(EnemySkillHitsOnlyTheHeroItAims)
{
    UseEvenDice(true);
    int checked = 0;
    for (std::uint32_t seed = 1; seed <= 20; seed++)
    {
        PlayerState player = MakeFullTeam(80, Copies(CardId::Defend, 10));
        Battle battle(player, {EnemyId::Slime}, {}, seed);
        const Enemy &enemy = battle.GetEnemies()[0];
        std::vector<bool> aimed(player.heroes.size(), false);
        bool plain = true;
        for (int slot = 0; slot < CountSkills(enemy); slot++)
        {
            const Intent &skill = GetSkill(enemy, slot);
            plain = plain && (skill.type == IntentType::Attack || skill.type == IntentType::Defend);
            aimed[skill.aim] = aimed[skill.aim] || skill.type == IntentType::Attack;
        }
        if (!plain)
        {
            continue;
        }
        checked++;
        battle.EndPlayerTurn();
        for (int hero = 0; hero < battle.GetHeroCount(); hero++)
        {
            CHECK_EQUAL(player.heroes[hero].hp < 80, static_cast<bool>(aimed[hero]));
        }
    }
    CHECK(checked > 0);
}

TEST(PowerCardsHelpOnlyTheHeroWhoPlaysThem)
{
    UseEvenDice(true);
    PlayerState player = MakeFullTeam(80, Copies(CardId::BattleCry, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    CHECK(battle.PlayCard(0, -1));
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetStatuses(GetHeroActor(0)).strength, 2);
    CHECK_EQUAL(battle.GetStatuses(GetHeroActor(1)).strength, 0);
    CHECK_EQUAL(battle.GetStatuses(GetHeroActor(2)).strength, 0);
}

TEST(BattleGoesOnUntilTheWholeTeamFalls)
{
    UseEvenDice(true);
    PlayerState player = MakeFullTeam(80, Copies(CardId::Defend, 10));
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    int aimed = battle.GetEnemies()[0].intent.aim;
    player.heroes[aimed].hp = 1;
    battle.EndPlayerTurn();
    CHECK_EQUAL(player.heroes[aimed].hp, 0);
    CHECK(!battle.IsHeroAlive(aimed));
    CHECK(battle.GetResult() == BattleResult::InProgress);
    CHECK(!battle.IsHeroSlotFree(aimed));
    for (int turn = 0; turn < 3 && !battle.IsOver(); turn++)
    {
        const Enemy &enemy = battle.GetEnemies()[0];
        for (int slot = 0; slot < CountSkills(enemy); slot++)
        {
            CHECK(GetSkill(enemy, slot).aim != aimed);
        }
        battle.EndPlayerTurn();
    }
}

TEST(FallenHeroesStandUpWithOneHpAfterAWin)
{
    RunState run;
    StartNewRun(run, 7);
    run.player.heroes[2].hp = 0;
    ReviveTeam(run.player);
    CHECK_EQUAL(run.player.heroes[2].hp, 1);
    CHECK_EQUAL(run.player.heroes[0].hp, run.player.heroes[0].maxHp);
}

TEST(HpCostsOutsideBattleHitTheHealthiestHero)
{
    RunState run;
    StartNewRun(run, 7);
    run.player.heroes[0].hp = 5;
    int healthy = GetHealthyHero(run.player);
    int before = run.player.heroes[healthy].hp;
    HurtTeam(run.player, 6);
    CHECK_EQUAL(run.player.heroes[healthy].hp, before - 6);
    CHECK_EQUAL(run.player.heroes[0].hp, 5);
}
