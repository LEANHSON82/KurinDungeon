#include "testing.h"
#include "testHelpers.h"
#include "cards/cardDatabase.h"
#include "combat/clash.h"
#include "combat/enemies/enemyAi.h"
#include "combat/enemies/enemyDatabase.h"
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
    int aimed = battle.GetSlotHero(battle.GetEnemies()[0].intent.aim);
    player.heroes[aimed].hp = 1;
    battle.EndPlayerTurn();
    CHECK_EQUAL(player.heroes[aimed].hp, 0);
    CHECK(!battle.IsHeroAlive(aimed));
    CHECK(battle.GetResult() == BattleResult::InProgress);
    CHECK_EQUAL(battle.GetFreeHeroSlot(aimed), -1);
    for (int turn = 0; turn < 3 && !battle.IsOver(); turn++)
    {
        const Enemy &enemy = battle.GetEnemies()[0];
        for (int slot = 0; slot < CountSkills(enemy); slot++)
        {
            CHECK(battle.GetSlotHero(GetSkill(enemy, slot).aim) != aimed);
        }
        battle.EndPlayerTurn();
    }
}

TEST(FallenHeroesStandUpWithOneHpAfterAWin)
{
    RunState run;
    StartTeamRun(run, 7);
    run.player.heroes[2].hp = 0;
    ReviveTeam(run.player);
    CHECK_EQUAL(run.player.heroes[2].hp, 1);
    CHECK_EQUAL(run.player.heroes[0].hp, run.player.heroes[0].maxHp);
}

TEST(HpCostsOutsideBattleHitTheHealthiestHero)
{
    RunState run;
    StartTeamRun(run, 7);
    run.player.heroes[0].hp = 5;
    int healthy = GetHealthyHero(run.player);
    int before = run.player.heroes[healthy].hp;
    HurtTeam(run.player, 6);
    CHECK_EQUAL(run.player.heroes[healthy].hp, before - 6);
    CHECK_EQUAL(run.player.heroes[0].hp, 5);
}

TEST(ASoloHeroRollsThreeSpeedDice)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    player.heroes.resize(1);
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    CHECK_EQUAL(static_cast<int>(battle.GetHeroSpeeds().size()), 3);
    for (int slot = 0; slot < 3; slot++)
    {
        CHECK_EQUAL(battle.GetSlotHero(slot), 0);
    }
    for (int card = 0; card < 3; card++)
    {
        CHECK(PlayAny(battle, 0));
    }
    CHECK(!CanPlayAny(battle, 0));
}

TEST(AFullTeamRollsOneSpeedDieEach)
{
    UseEvenDice(true);
    PlayerState player = MakeFullTeam(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    CHECK_EQUAL(static_cast<int>(battle.GetHeroSpeeds().size()), 3);
    for (int slot = 0; slot < 3; slot++)
    {
        CHECK_EQUAL(battle.GetSlotHero(slot), slot);
    }
}

TEST(EnemiesAimAtSpeedDice)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    player.heroes.resize(1);
    Battle battle(player, {EnemyId::Brute, EnemyId::Axeman}, {}, 4);
    for (const Enemy &enemy : battle.GetEnemies())
    {
        for (int slot = 0; slot < CountSkills(enemy); slot++)
        {
            int aim = GetSkill(enemy, slot).aim;
            CHECK(aim >= 0 && aim < static_cast<int>(battle.GetHeroSpeeds().size()));
        }
    }
}

static void ClashUntilEmotion(Battle &battle, int level)
{
    for (int turn = 0; turn < 40 && battle.GetEmotion(0) < level && !battle.IsOver(); turn++)
    {
        while (PlayAny(battle, 0))
        {
        }
        battle.EndPlayerTurn();
    }
}

TEST(EmotionLevelOffersPagesAndAddsADieAtLevelThree)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(900, Copies(CardId::Strike, 20));
    player.heroes.resize(1);
    Battle battle(player, {EnemyId::Werebear}, {}, 1);
    ClashUntilEmotion(battle, 1);
    CHECK(battle.GetEmotion(0) >= 1);
    CHECK(battle.IsChoosingEmotion());
    CHECK_EQUAL(static_cast<int>(battle.GetEmotionChoices().size()), Battle::emotionOffer);
    CHECK(battle.ChooseEmotion(0));
    CHECK_EQUAL(static_cast<int>(battle.GetHeroPages(0).size()), 1);
    ClashUntilEmotion(battle, Battle::emotionDieLevel);
    CHECK(battle.GetEmotion(0) >= Battle::emotionDieLevel);
    CHECK_EQUAL(battle.CountHeroDice(0), 4);
    CHECK_EQUAL(static_cast<int>(battle.GetHeroSpeeds().size()), 4);
}

TEST(EnemiesHaveLessHpWhenTheTeamIsSmall)
{
    PlayerState player = MakeFullTeam(80, Copies(CardId::Strike, 10));
    int fullHp = GetEnemyDefinition(EnemyId::Brute).maxHp;
    Battle trio(player, {EnemyId::Brute}, {}, 1);
    CHECK_EQUAL(trio.GetEnemies()[0].maxHp, (fullHp * Battle::trioEnemyHpPercent + 99) / 100);
    player.heroes.resize(2);
    Battle pair(player, {EnemyId::Brute}, {}, 1);
    CHECK_EQUAL(pair.GetEnemies()[0].maxHp, (fullHp * Battle::pairEnemyHpPercent + 99) / 100);
    player.heroes.resize(1);
    Battle solo(player, {EnemyId::Brute}, {}, 1);
    CHECK_EQUAL(solo.GetEnemies()[0].maxHp, (fullHp * Battle::soloEnemyHpPercent + 99) / 100);
    CHECK(solo.GetEnemies()[0].maxHp < pair.GetEnemies()[0].maxHp);
    CHECK(pair.GetEnemies()[0].maxHp < trio.GetEnemies()[0].maxHp);
}
