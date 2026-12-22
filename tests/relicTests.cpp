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
    UseEvenDice(true);
    PlayerState player = MakePlayer(200, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Brute}, {RelicId::BrawlerGloves}, 1);
    PlayFirstCard(battle, 0, 3);
    CHECK_EQUAL(battle.GetStatuses(playerActor).strength, 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetStatuses(playerActor).strength, 1);
    PlayFirstCard(battle, 0, 2);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetStatuses(playerActor).strength, 1);
}

TEST(OldTomeHitsEveryEnemyOnTheThirdSkill)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Bandage, 10));
    Battle battle(player, {EnemyId::Brute, EnemyId::Axeman}, {RelicId::OldTome}, 1);
    PlayFirstCard(battle, -1, 2);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetMaxHp(EnemyId::Brute));
    PlayFirstCard(battle, -1, 1);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetMaxHp(EnemyId::Brute) - 5);
    CHECK_EQUAL(battle.GetEnemies()[1].hp, GetMaxHp(EnemyId::Axeman) - 5);
}

static int GetEnergyAfterThreePowers(std::vector<RelicId> relics)
{
    PlayerState player = MakePlayer(80, Copies(CardId::BattleCry, 10));
    Battle battle(player, {EnemyId::Brute}, relics, 1);
    PlayFirstCard(battle, -1, 3);
    CHECK_EQUAL(battle.GetEnergy(), 0);
    battle.EndPlayerTurn();
    return battle.GetEnergy();
}

TEST(PocketForgeReturnsEnergyForPowers)
{
    UseEvenDice(true);
    CHECK_EQUAL(GetEnergyAfterThreePowers({}), Battle::lightRegen);
    CHECK_EQUAL(GetEnergyAfterThreePowers({RelicId::PocketForge}), Battle::lightRegen + 3);
}

TEST(AshUrnStoresAGuardDieForEachExhaustedCard)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Surge, 10));
    Battle battle(player, {EnemyId::Brute}, {RelicId::AshUrn}, 1);
    PlayFirstCard(battle, -1, 2);
    battle.TakeEvents();
    battle.EndPlayerTurn();
    int stored = 0;
    for (const BattleEvent &event : battle.TakeEvents())
    {
        stored += event.type == BattleEventType::Block && event.otherRoll == 3 ? 1 : 0;
    }
    CHECK_EQUAL(stored, 2);
}

static void KillTheBat(std::vector<RelicId> relics, int &hp, int &hand)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Execute, 20));
    player.hp = 50;
    Battle battle(player, {EnemyId::Bat, EnemyId::Brute}, relics, 1);
    PlayFirstCard(battle, 0, 1);
    battle.EndPlayerTurn();
    CHECK(!battle.IsEnemyAlive(0));
    hp = player.hp;
    hand = static_cast<int>(battle.GetDeck().GetHand().size());
}

TEST(KillingAnEnemyHealsAndDrawsWithTheRightRelics)
{
    UseEvenDice(true);
    int plainHp = 0;
    int plainHand = 0;
    int hp = 0;
    int hand = 0;
    KillTheBat({}, plainHp, plainHand);
    KillTheBat({RelicId::BloodFang, RelicId::LootBag}, hp, hand);
    CHECK_EQUAL(hp, plainHp + 2);
    CHECK_EQUAL(hand, plainHand + 2);
}

TEST(WarriorScarDrawsOnlyOnTheFirstHpLoss)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(200, Copies(CardId::RecklessBlow, 30));
    Battle battle(player, {EnemyId::Brute, EnemyId::Brute}, {RelicId::WarriorScar}, 1);
    PlayFirstCard(battle, 0, 2);
    battle.EndPlayerTurn();
    CHECK_EQUAL(static_cast<int>(battle.GetDeck().GetHand().size()), Battle::handSize - 2 + 2 + 2);
    PlayFirstCard(battle, 1, 2);
    battle.EndPlayerTurn();
    CHECK(battle.GetResult() == BattleResult::InProgress);
    CHECK_EQUAL(static_cast<int>(battle.GetDeck().GetHand().size()), Battle::handSize - 2 + 2 + 2 - 2 + 2);
}

TEST(ThornCrownOnlyWorksWhenYourOwnCardCostsHp)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Channel, 10));
    Battle battle(player, {EnemyId::Brute}, {RelicId::ThornCrown}, 1);
    battle.EndPlayerTurn();
    CHECK(player.hp < 80);
    CHECK_EQUAL(battle.GetStatuses(playerActor).strength, 0);
    PlayFirstCard(battle, -1, 2);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetStatuses(playerActor).strength, 2);
}

TEST(HourglassGivesEnergyOnTurnThree)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
    Battle battle(player, {EnemyId::Slime}, {RelicId::Hourglass}, 1);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnergy(), 3);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnergy(), 5);
}

TEST(NightCloakStoresAGuardDieAfterATurnWithoutGuarding)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
    Battle battle(player, {EnemyId::Slime}, {RelicId::NightCloak}, 1);
    CHECK(battle.GetHeldDice().empty());
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetHeldDice().size(), 1u);
    CHECK_EQUAL(battle.GetHeldDice()[0].base, 3);
    PlayFirstCard(battle, 0, 1);
    battle.EndPlayerTurn();
    CHECK(battle.GetHeldDice().empty());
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
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Defend, 6));
    Battle battle(player, {EnemyId::Slime}, {RelicId::OldCompass}, 1);
    CHECK_EQUAL(battle.GetEnergy(), 3);
    PlayFirstCard(battle, 0, 2);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnergy(), 4);
}

static int CountKeptDice(std::vector<RelicId> relics)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Bulwark, 10));
    Battle battle(player, {EnemyId::Axeman}, relics, 1);
    PlayFirstCard(battle, 0, 1);
    battle.EndPlayerTurn();
    return static_cast<int>(battle.GetHeldDice().size());
}

TEST(AnchorKeepsOneHeldDie)
{
    UseEvenDice(true);
    CHECK_EQUAL(CountKeptDice({}), 0);
    CHECK_EQUAL(CountKeptDice({RelicId::Anchor}), Battle::anchorDice);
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
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::PoisonArrow, 10));
    std::vector<EnemyId> enemies{EnemyId::SmallSlime, EnemyId::Brute};
    Battle battle(player, enemies, {RelicId::VenomJar}, 1);
    PlayFirstCard(battle, 0, 1);
    battle.EndPlayerTurn();
    CHECK(!battle.IsEnemyAlive(0));
    CHECK_EQUAL(battle.GetEnemies()[1].hp, GetMaxHp(EnemyId::Brute) - 2);
    CHECK_EQUAL(battle.GetEnemies()[1].status.poison, 1);
}

TEST(LightQuiverDoublesOnlyTheFirstAttack)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Axeman}, {RelicId::LightQuiver}, 1);
    int guard = battle.GetEnemies()[0].intent.die;
    CHECK(battle.PlayCard(0, 0, 0, 0));
    CHECK(battle.PlayCard(0, 0, 0, 1));
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetMaxHp(EnemyId::Axeman) - (20 - guard) - 10);
}

TEST(OilLampSlowsBurnOnEnemies)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(900, Copies(CardId::Ignite, 10));
    Battle battle(player, {EnemyId::Axeman}, {RelicId::OilLamp}, 1);
    CHECK(PlayFree(battle, CardId::Ignite, 0));
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetMaxHp(EnemyId::Axeman) - 7 - 3);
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
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Bandage, 10));
    Battle battle(player, {EnemyId::Brute, EnemyId::Axeman}, {RelicId::BurningInk}, 1);
    PlayFirstCard(battle, -1, 2);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetMaxHp(EnemyId::Brute) - 3);
    CHECK_EQUAL(battle.GetEnemies()[1].hp, GetMaxHp(EnemyId::Axeman) - 3);
}
