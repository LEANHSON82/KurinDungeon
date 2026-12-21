#include "testing.h"
#include "testHelpers.h"
#include "cards/cardDatabase.h"
#include "combat/enemies/enemyDatabase.h"

static int GetMaxHp(EnemyId id)
{
    return GetEnemyDefinition(id).maxHp;
}

static void PlayFirstCard(Battle &battle, int target, int times)
{
    for (int i = 0; i < times; i++)
    {
        CHECK(battle.PlayCard(0, target));
    }
}

TEST(BrawlerGlovesGiveStrengthOnTheThirdAttack)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Brute}, {RelicId::BrawlerGloves}, 1);
    battle.SetClashes(false);
    PlayFirstCard(battle, 0, 2);
    CHECK_EQUAL(battle.GetStatuses(playerActor).strength, 0);
    PlayFirstCard(battle, 0, 1);
    CHECK_EQUAL(battle.GetStatuses(playerActor).strength, 1);
    battle.EndPlayerTurn();
    PlayFirstCard(battle, 0, 2);
    CHECK_EQUAL(battle.GetStatuses(playerActor).strength, 1);
}

TEST(OldTomeHitsEveryEnemyOnTheThirdSkill)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
    Battle battle(player, {EnemyId::Brute, EnemyId::Axeman}, {RelicId::OldTome}, 1);
    battle.SetClashes(false);
    PlayFirstCard(battle, -1, 2);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetMaxHp(EnemyId::Brute));
    PlayFirstCard(battle, -1, 1);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetMaxHp(EnemyId::Brute) - 5);
    CHECK_EQUAL(battle.GetEnemies()[1].hp, GetMaxHp(EnemyId::Axeman) - 5);
}

TEST(PocketForgeReturnsEnergyForPowers)
{
    PlayerState player = MakePlayer(80, Copies(CardId::BattleCry, 10));
    Battle battle(player, {EnemyId::Brute}, {RelicId::PocketForge}, 1);
    battle.SetClashes(false);
    PlayFirstCard(battle, -1, 1);
    CHECK_EQUAL(battle.GetEnergy(), 3);
}

TEST(AshUrnGivesBlockForExhaustedCards)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Surge, 10));
    Battle battle(player, {EnemyId::Brute}, {RelicId::AshUrn}, 1);
    battle.SetClashes(false);
    PlayFirstCard(battle, -1, 2);
    CHECK_EQUAL(battle.GetPlayerBlock(), 6);
}

TEST(KillingAnEnemyHealsAndDrawsWithTheRightRelics)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Execute, 10));
    player.hp = 50;
    Battle battle(player, {EnemyId::Bat, EnemyId::Brute}, {RelicId::BloodFang, RelicId::LootBag}, 1);
    battle.SetClashes(false);
    PlayFirstCard(battle, 0, 1);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, 0);
    CHECK_EQUAL(player.hp, 52);
    CHECK_EQUAL(battle.GetDeck().GetHand().size(), 6u);
}

TEST(WarriorScarDrawsOnlyOnTheFirstHpLoss)
{
    PlayerState player = MakePlayer(80, Copies(CardId::RecklessBlow, 12));
    Battle battle(player, {EnemyId::Brute}, {RelicId::WarriorScar}, 1);
    battle.SetClashes(false);
    PlayFirstCard(battle, 0, 1);
    CHECK_EQUAL(battle.GetDeck().GetHand().size(), 6u);
    PlayFirstCard(battle, 0, 1);
    CHECK_EQUAL(battle.GetDeck().GetHand().size(), 5u);
}

TEST(ThornCrownOnlyWorksOnYourOwnTurn)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Channel, 10));
    Battle battle(player, {EnemyId::Brute}, {RelicId::ThornCrown}, 1);
    battle.SetClashes(false);
    battle.EndPlayerTurn();
    CHECK(player.hp < 80);
    CHECK_EQUAL(battle.GetStatuses(playerActor).strength, 0);
    PlayFirstCard(battle, -1, 2);
    CHECK_EQUAL(battle.GetStatuses(playerActor).strength, 2);
}

TEST(HourglassGivesEnergyOnTurnThree)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
    Battle battle(player, {EnemyId::Slime}, {RelicId::Hourglass}, 1);
    battle.SetClashes(false);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnergy(), 3);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnergy(), 5);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnergy(), 3);
}

TEST(NightCloakBlocksWhenYouHaveNone)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
    Battle battle(player, {EnemyId::Slime}, {RelicId::NightCloak}, 1);
    battle.SetClashes(false);
    int attack = battle.GetEnemies()[0].intent.value;
    battle.EndPlayerTurn();
    CHECK_EQUAL(player.hp, 80 - std::max(0, attack - 5));
    PlayFirstCard(battle, -1, 1);
    int before = player.hp;
    attack = battle.GetEnemies()[0].intent.value;
    battle.EndPlayerTurn();
    CHECK_EQUAL(player.hp, before - std::max(0, attack - 5));
}

TEST(MagicBatteryRaisesMaxEnergy)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
    Battle battle(player, {EnemyId::Slime}, {RelicId::MagicBattery}, 1);
    CHECK_EQUAL(battle.GetMaxEnergy(), 4);
    CHECK_EQUAL(battle.GetEnergy(), 3);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnergy(), 4);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnergy(), 4);
}

TEST(OldCompassGivesEnergyWhenTheDeckIsShuffled)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
    Battle battle(player, {EnemyId::Slime}, {RelicId::OldCompass}, 1);
    battle.SetClashes(false);
    CHECK_EQUAL(battle.GetEnergy(), 3);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnergy(), 3);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnergy(), 4);
}

TEST(AnchorKeepsUpToEightBlock)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Bulwark, 10));
    Battle battle(player, {EnemyId::Axeman}, {RelicId::Anchor}, 1);
    battle.SetClashes(false);
    PlayFirstCard(battle, -1, 1);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetPlayerBlock(), 8);
}

TEST(HolyHammerHitsWhenAGuardDieWins)
{
    int hammered = 0;
    for (std::uint32_t seed = 1; seed <= 40; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::Taunt, 10));
        Battle battle(player, {EnemyId::Orc}, {RelicId::HolyHammer}, seed);
        if (!battle.CanPlayCard(0, 0, 0))
        {
            continue;
        }
        battle.PlayCard(0, 0, 0);
        battle.TakeEvents();
        battle.EndPlayerTurn();
        int wins = 0;
        for (const BattleEvent &event : battle.TakeEvents())
        {
            wins += event.type == BattleEventType::Guard && event.hitsLeft >= 0 && event.value > event.otherRoll ? 1 : 0;
        }
        CHECK_EQUAL(battle.GetEnemies()[0].hp, GetMaxHp(EnemyId::Orc) - 4 * wins);
        hammered += wins;
    }
    CHECK(hammered > 0);
}

TEST(VenomJarMovesPoisonToAnotherEnemy)
{
    PlayerState player = MakePlayer(80, Copies(CardId::PoisonArrow, 10));
    std::vector<EnemyId> enemies{EnemyId::SmallSlime, EnemyId::Brute};
    Battle battle(player, enemies, {RelicId::VenomJar}, 1);
    battle.SetClashes(false);
    while (battle.GetEnemies()[0].hp > 0)
    {
        PlayFirstCard(battle, 0, 1);
    }
    CHECK(battle.GetEnemies()[1].status.poison >= 2);
}

TEST(LightQuiverDoublesOnlyTheFirstAttack)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Brute}, {RelicId::LightQuiver}, 1);
    battle.SetClashes(false);
    PlayFirstCard(battle, 0, 1);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetMaxHp(EnemyId::Brute) - 20);
    PlayFirstCard(battle, 0, 1);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetMaxHp(EnemyId::Brute) - 30);
}

TEST(OilLampSlowsBurnOnEnemies)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Ignite, 10));
    Battle battle(player, {EnemyId::Brute}, {RelicId::OilLamp}, 1);
    battle.SetClashes(false);
    PlayFirstCard(battle, 0, 1);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetMaxHp(EnemyId::Brute) - 7 - 3);
    CHECK_EQUAL(battle.GetEnemies()[0].status.burn, 5);
    for (int i = 0; i < 4; i++)
    {
        battle.EndPlayerTurn();
    }
    CHECK_EQUAL(battle.GetEnemies()[0].status.burn, 1);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].status.burn, 0);
}

TEST(BurningInkBurnsOnTheFirstSkillOnly)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
    Battle battle(player, {EnemyId::Brute, EnemyId::Axeman}, {RelicId::BurningInk}, 1);
    battle.SetClashes(false);
    PlayFirstCard(battle, -1, 2);
    CHECK_EQUAL(battle.GetEnemies()[0].status.burn, 3);
    CHECK_EQUAL(battle.GetEnemies()[1].status.burn, 3);
}
