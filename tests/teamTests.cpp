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

TEST(EveryHeroGetsTheirOwnCards)
{
    UseEvenDice(true);
    std::vector<CardId> deck = {CardId::Strike, CardId::Shoot, CardId::Spark, CardId::Strike, CardId::Shoot, CardId::Spark};
    PlayerState player = MakeFullTeam(80, deck);
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    const CardId owned[] = {CardId::Strike, CardId::Shoot, CardId::Spark};
    for (int hero = 0; hero < battle.GetHeroCount(); hero++)
    {
        CHECK_EQUAL(static_cast<int>(battle.GetDeck(hero).GetHand().size()), 2);
        for (const DeckCard &card : battle.GetDeck(hero).GetHand())
        {
            CHECK(card.id == owned[hero]);
        }
    }
}

TEST(NeutralCardsGoToTheHeroWithTheFewestCards)
{
    UseEvenDice(true);
    std::vector<CardId> deck = {CardId::Strike, CardId::Strike, CardId::Shoot, CardId::LeechStrike, CardId::LeechStrike};
    PlayerState player = MakeFullTeam(80, deck);
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    CHECK_EQUAL(static_cast<int>(battle.GetDeck(0).GetHand().size()), 2);
    CHECK_EQUAL(static_cast<int>(battle.GetDeck(1).GetHand().size()), 2);
    CHECK_EQUAL(static_cast<int>(battle.GetDeck(2).GetHand().size()), 1);
}

TEST(AHeroPlaysOnlyIntoTheirOwnSlotAndPaysTheirOwnEnergy)
{
    UseEvenDice(true);
    PlayerState player = MakeFullTeam(80, {CardId::Strike, CardId::Shoot, CardId::Spark});
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    CHECK(battle.SelectHero(1));
    const Card &shoot = GetCard(CardId::Shoot);
    CHECK(!battle.CanUseHero(shoot, 0));
    CHECK(battle.CanUseHero(shoot, 1));
    CHECK(!battle.CanPlayCard(0, 0, 0, 0));
    CHECK(battle.PlayCard(0, 0, 0));
    CHECK_EQUAL(battle.GetPlan()[0].heroSlot, 1);
    CHECK_EQUAL(battle.GetEnergy(1), Battle::startingEnergy - shoot.cost);
    CHECK_EQUAL(battle.GetEnergy(0), Battle::startingEnergy);
    CHECK_EQUAL(battle.GetEnergy(2), Battle::startingEnergy);
    CHECK(battle.TakeBack(0));
    CHECK_EQUAL(battle.GetEnergy(1), Battle::startingEnergy);
    CHECK_EQUAL(static_cast<int>(battle.GetDeck(1).GetHand().size()), 1);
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

TEST(BuffCardsHelpOnlyTheHeroWhoPlaysThem)
{
    UseEvenDice(true);
    PlayerState player = MakeFullTeam(80, Copies(CardId::BattleCry, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    CHECK(PlayAny(battle, 0));
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetStatuses(GetHeroActor(0)).strength, GetCard(CardId::BattleCry).effects[0].value);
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
