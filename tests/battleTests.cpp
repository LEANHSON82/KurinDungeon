#include "testing.h"
#include "testHelpers.h"
#include "cards/cardDatabase.h"
#include "combat/enemies/enemyAi.h"
#include "combat/enemies/enemyDatabase.h"

static int GetEnemyMaxHp(EnemyId id)
{
    return GetEnemyDefinition(id).maxHp;
}

TEST(BattleStartsWithFiveCardsAndThreeEnergy)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    CHECK_EQUAL(battle.GetDeck().GetHand().size(), 5u);
    CHECK_EQUAL(battle.GetEnergy(), 3);
    CHECK_EQUAL(battle.GetTurn(), 1);
    CHECK(battle.GetResult() == BattleResult::InProgress);
}

TEST(StrikeCostsEnergyAndDealsDamage)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    CHECK(battle.PlayCard(0, 0));
    CHECK_EQUAL(battle.GetEnergy(), 3 - GetCard(CardId::Strike).cost);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Slime) - 10);
    CHECK_EQUAL(battle.GetDeck().GetHand().size(), 4u);
    CHECK_EQUAL(battle.GetDeck().GetDiscardPile().size(), 1u);
}

TEST(CardCannotBePlayedWithoutEnergy)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Meteor, 10));
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    battle.SetClashes(false);
    CHECK(battle.PlayCard(0, 0));
    CHECK(!battle.CanPlayCard(0, 0));
    CHECK(!battle.PlayCard(0, 0));
    CHECK_EQUAL(battle.GetEnergy(), 3 - GetCard(CardId::Meteor).cost);
}

TEST(AttackNeedsALivingTarget)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    CHECK(!battle.CanPlayCard(0, 5));
    CHECK(!battle.CanPlayCard(0, -1));
}

TEST(DefendGivesBlockThatIsGoneNextTurn)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    battle.PlayCard(0, -1);
    battle.PlayCard(0, -1);
    CHECK_EQUAL(battle.GetPlayerBlock(), 18);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetPlayerBlock(), 0);
    CHECK_EQUAL(player.hp, 80);
}

TEST(EnemyDealsTheDamageShownInItsIntent)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    const Intent &intent = battle.GetEnemies()[0].intent;
    CHECK(intent.type == IntentType::Attack);
    int shown = battle.ModifyDamage(0, playerActor, intent.value);
    battle.EndPlayerTurn();
    CHECK_EQUAL(player.hp, 80 - shown);
    CHECK_EQUAL(battle.GetTurn(), 2);
}

TEST(BatHitsTwice)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Bat}, {}, 1);
    battle.SetClashes(false);
    Intent intent = battle.GetEnemies()[0].intent;
    CHECK_EQUAL(intent.hits, 2);
    battle.EndPlayerTurn();
    CHECK_EQUAL(player.hp, 80 - intent.value * 2);
}

TEST(BattleIsWonWhenEveryEnemyIsDead)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Execute, 10));
    Battle battle(player, {EnemyId::Bat}, {}, 1);
    battle.SetClashes(false);
    battle.PlayCard(0, 0);
    CHECK(battle.GetResult() == BattleResult::Won);
    CHECK(!battle.CanPlayCard(0, 0));
}

TEST(BattleIsLostWhenPlayerHpReachesZero)
{
    PlayerState player = MakePlayer(3, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    battle.EndPlayerTurn();
    CHECK_EQUAL(player.hp, 0);
    CHECK(battle.GetResult() == BattleResult::Lost);
}

TEST(CleaveHitsEveryEnemy)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Cleave, 10));
    Battle battle(player, {EnemyId::Slime, EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    battle.PlayCard(0, -1);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Slime) - 10);
    CHECK_EQUAL(battle.GetEnemies()[1].hp, GetEnemyMaxHp(EnemyId::Slime) - 10);
}

TEST(VulnerableEnemyTakesMoreDamage)
{
    PlayerState player = MakePlayer(80, {CardId::PiercingArrow, CardId::PiercingArrow, CardId::PiercingArrow, CardId::PiercingArrow, CardId::PiercingArrow});
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    battle.SetClashes(false);
    battle.PlayCard(0, 0);
    CHECK_EQUAL(battle.GetEnemies()[0].status.vulnerable, 1);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Brute) - 6);
    battle.PlayCard(0, 0);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Brute) - 6 - 9);
}

TEST(WeakEnemyDealsLessDamage)
{
    PlayerState player = MakePlayer(80, Copies(CardId::WarningShot, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    int normal = battle.GetEnemies()[0].intent.value;
    battle.PlayCard(0, 0);
    battle.EndPlayerTurn();
    int block = GetCard(CardId::WarningShot).effects[0].value;
    CHECK_EQUAL(player.hp, 80 - std::max(0, normal * 3 / 4 - block));
    CHECK_EQUAL(battle.GetEnemies()[0].status.weak, 1);
}

TEST(StrengthAddsToEveryHitOfTripleThrust)
{
    PlayerState player = MakePlayer(80, {CardId::BattleCry, CardId::TripleShot, CardId::TripleShot, CardId::TripleShot, CardId::TripleShot});
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    battle.SetClashes(false);
    const std::vector<DeckCard> &hand = battle.GetDeck().GetHand();
    for (int i = 0; i < static_cast<int>(hand.size()); i++)
    {
        if (hand[i].id == CardId::BattleCry)
        {
            battle.PlayCard(i, -1);
            break;
        }
    }
    CHECK_EQUAL(battle.GetStatuses(playerActor).strength, 2);
    battle.PlayCard(0, 0);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Brute) - 21);
}

TEST(PowerCardIsExhaustedAfterPlay)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Focus, 5));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    battle.PlayCard(0, -1);
    CHECK_EQUAL(battle.GetDeck().GetExhaustPile().size(), 1u);
    CHECK_EQUAL(battle.GetDeck().GetDiscardPile().size(), 0u);
}

TEST(HealNeverGoesAboveMaxHp)
{
    PlayerState player = MakePlayer(80, Copies(CardId::SecondWind, 5));
    player.hp = 70;
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    battle.PlayCard(0, -1);
    CHECK_EQUAL(player.hp, 77);
    battle.PlayCard(0, -1);
    CHECK_EQUAL(player.hp, 80);
}

TEST(DrawAndEnergyCardsWork)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Adrenaline, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    battle.PlayCard(0, -1);
    CHECK_EQUAL(battle.GetEnergy(), 4);
    CHECK_EQUAL(battle.GetDeck().GetHand().size(), 6u);
}

TEST(OakShieldStoresAGuardDieAtBattleStart)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {RelicId::OakShield}, 1);
    CHECK_EQUAL(battle.GetHeldDice().size(), 1u);
    CHECK_EQUAL(battle.GetHeldDice()[0].base, 8);
    CHECK(!battle.GetHeldDice()[0].attack);
    CHECK_EQUAL(battle.GetPlayerBlock(), 0);
}

TEST(WolfFangWeakensEveryEnemyAtBattleStart)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Bat, EnemyId::Bat}, {RelicId::WolfFang}, 1);
    battle.SetClashes(false);
    CHECK_EQUAL(battle.GetEnemies()[0].status.weak, 1);
    CHECK_EQUAL(battle.GetEnemies()[1].status.weak, 1);
}

TEST(IronBucklerStoresAGuardDieEveryTurn)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Brute}, {RelicId::IronBuckler}, 1);
    CHECK_EQUAL(battle.GetHeldDice().size(), 1u);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetHeldDice().size(), 1u);
    CHECK_EQUAL(battle.GetHeldDice()[0].base, 3);
}

TEST(WarDrumGivesBlockForEachAttack)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Brute}, {RelicId::WarDrum}, 1);
    battle.SetClashes(false);
    battle.PlayCard(0, 0);
    battle.PlayCard(0, 0);
    CHECK_EQUAL(battle.GetPlayerBlock(), 4);
}

TEST(EnemyFollowsItsOwnMoveListAndRepeatsIt)
{
    const std::vector<Intent> &moves = GetEnemyDefinition(EnemyId::Slime).moves;
    Enemy enemy = CreateEnemy(EnemyId::Slime);
    for (int i = 0; i < static_cast<int>(moves.size()) * 2; i++)
    {
        ChooseNextIntent(enemy);
        CHECK(enemy.intent.type == moves[i % moves.size()].type);
        CHECK_EQUAL(enemy.intent.value, moves[i % moves.size()].value);
    }
}

TEST(BossSwitchesToRageMovesBelowHalfHp)
{
    const EnemyDefinition &definition = GetEnemyDefinition(EnemyId::Werebear);
    Enemy boss = CreateEnemy(EnemyId::Werebear);
    ChooseNextIntent(boss);
    CHECK(!boss.raging);
    boss.hp = definition.maxHp / 2;
    ChooseNextIntent(boss);
    CHECK(boss.raging);
    CHECK(boss.intent.type == definition.rageMoves[0].type);
    CHECK_EQUAL(boss.intent.hits, definition.rageMoves[0].hits);
    ChooseNextIntent(boss);
    CHECK(boss.intent.type == definition.rageMoves[1].type);
}

TEST(SoldierUsesOtherMovesOnceItIsAlone)
{
    const EnemyDefinition &definition = GetEnemyDefinition(EnemyId::Soldier);
    std::vector<Enemy> group{CreateEnemy(EnemyId::Soldier), CreateEnemy(EnemyId::Bat)};
    ChooseNextIntent(group[0], group);
    CHECK(!group[0].alone);
    CHECK(group[0].intent.type == definition.moves[0].type);
    group[1].hp = 0;
    ChooseNextIntent(group[0], group);
    CHECK(group[0].alone);
    CHECK(group[0].intent.type == definition.aloneMoves[0].type);
    ChooseNextIntent(group[0], group);
    CHECK(group[0].intent.type == definition.aloneMoves[1].type);
}

TEST(PriestHealsOnlyWhenAnAllyIsHurtAndNeverTwiceInARow)
{
    const EnemyDefinition &definition = GetEnemyDefinition(EnemyId::Priest);
    std::vector<Enemy> group{CreateEnemy(EnemyId::Priest), CreateEnemy(EnemyId::Skeleton)};
    group[0].hp = 1;
    ChooseNextIntent(group[0], group);
    CHECK(group[0].intent.type == definition.moves[0].type);
    group[1].hp = group[1].maxHp / 2;
    ChooseNextIntent(group[0], group);
    CHECK(group[0].intent.type == IntentType::HealAll);
    ChooseNextIntent(group[0], group);
    CHECK(group[0].intent.type == definition.moves[1].type);
    ChooseNextIntent(group[0], group);
    CHECK(group[0].intent.type == IntentType::HealAll);
    group[1].hp = 0;
    ChooseNextIntent(group[0], group);
    ChooseNextIntent(group[0], group);
    CHECK(group[0].intent.type != IntentType::HealAll);
}

TEST(BloodFiendSplitsIntoBloodOrbs)
{
    PlayerState player = MakePlayer(200, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::BloodFiend}, {}, 1);
    battle.SetClashes(false);
    while (battle.GetEnemies()[0].id == EnemyId::BloodFiend)
    {
        player.hp = 200;
        if (!battle.PlayCard(0, 0))
        {
            battle.EndPlayerTurn();
        }
    }
    CHECK_EQUAL(static_cast<int>(battle.GetEnemies().size()), 2);
    CHECK(battle.GetEnemies()[0].id == EnemyId::BloodOrb);
    CHECK(battle.GetEnemies()[1].id == EnemyId::BloodOrb);
    CHECK(battle.GetResult() == BattleResult::InProgress);
}

TEST(TemplarKeepsItsShownMoveWhenItsAllyDies)
{
    PlayerState player = MakePlayer(200, Copies(CardId::Meteor, 10));
    Battle battle(player, {EnemyId::Templar, EnemyId::Bat}, {}, 1);
    battle.SetClashes(false);
    CHECK(battle.GetEnemies()[0].intent.type == IntentType::DefendAll);
    CHECK(battle.PlayCard(0, 1));
    CHECK(!battle.IsEnemyAlive(1));
    CHECK(battle.GetEnemies()[0].intent.type == IntentType::DefendAll);
    battle.EndPlayerTurn();
    CHECK(battle.GetEnemies()[0].intent.type == IntentType::Pierce);
}

TEST(ChargingEnemyWaitsThenHitsHard)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
    Battle battle(player, {EnemyId::Axeman}, {}, 1);
    battle.SetClashes(false);
    CHECK(battle.GetEnemies()[0].intent.type == IntentType::Charge);
    battle.EndPlayerTurn();
    CHECK_EQUAL(player.hp, 80);
    Intent big = battle.GetEnemies()[0].intent;
    CHECK(big.type == IntentType::Attack);
    battle.EndPlayerTurn();
    CHECK_EQUAL(player.hp, 80 - big.value);
}

TEST(DrainHealsTheEnemyByTheHpYouLose)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Bat}, {}, 1);
    battle.SetClashes(false);
    battle.PlayCard(0, 0);
    battle.EndPlayerTurn();
    Intent drain = battle.GetEnemies()[0].intent;
    CHECK(drain.type == IntentType::Drain);
    int hpBefore = battle.GetEnemies()[0].hp;
    int playerBefore = player.hp;
    battle.EndPlayerTurn();
    CHECK_EQUAL(player.hp, playerBefore - drain.value);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, hpBefore + drain.value);
}

TEST(DrainHealsNothingWhenFullyBlocked)
{
    PlayerState player = MakePlayer(80, {CardId::Strike, CardId::Strike, CardId::Strike, CardId::Strike, CardId::Strike, CardId::Bulwark, CardId::Bulwark, CardId::Bulwark, CardId::Bulwark, CardId::Bulwark});
    Battle battle(player, {EnemyId::Bat}, {}, 1);
    battle.SetClashes(false);
    while (battle.GetEnemies()[0].intent.type != IntentType::Drain)
    {
        battle.EndPlayerTurn();
    }
    for (int i = 0; i < Battle::handSize; i++)
    {
        if (battle.GetDeck().GetHand()[i].id == CardId::Bulwark)
        {
            battle.PlayCard(i, -1);
            break;
        }
    }
    CHECK(battle.GetPlayerBlock() > 0);
    int hpBefore = battle.GetEnemies()[0].hp;
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, hpBefore);
}

TEST(GuardianGivesBlockToEveryEnemy)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Guardian, EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    Intent intent = battle.GetEnemies()[0].intent;
    CHECK(intent.type == IntentType::DefendAll);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].block, intent.value);
    CHECK_EQUAL(battle.GetEnemies()[1].block, intent.value);
}

TEST(PierceIgnoresYourBlock)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Bulwark, 10));
    Battle battle(player, {EnemyId::BlackLancer}, {}, 1);
    battle.SetClashes(false);
    Intent intent = battle.GetEnemies()[0].intent;
    CHECK(intent.type == IntentType::Pierce);
    battle.PlayCard(0, -1);
    int block = battle.GetPlayerBlock();
    battle.EndPlayerTurn();
    CHECK_EQUAL(player.hp, 80 - intent.value);
    CHECK(block > 0);
}

TEST(AngryEnemyGainsStrengthForEachHitThatHurtsIt)
{
    PlayerState player = MakePlayer(80, Copies(CardId::DoubleShot, 10));
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    battle.SetClashes(false);
    int anger = GetEnemyDefinition(EnemyId::Brute).anger;
    CHECK(anger > 0);
    battle.PlayCard(0, 0);
    CHECK_EQUAL(battle.GetEnemies()[0].status.strength, anger * 2);
}

TEST(PoisonDoesNotMakeAnEnemyAngry)
{
    PlayerState player = MakePlayer(80, Copies(CardId::PoisonDart, 10));
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    battle.SetClashes(false);
    battle.PlayCard(0, 0);
    battle.EndPlayerTurn();
    CHECK(battle.GetEnemies()[0].hp < GetEnemyMaxHp(EnemyId::Brute));
    CHECK_EQUAL(battle.GetEnemies()[0].status.strength, 0);
}

TEST(EnemyWithThornsHurtsYouWhenYouAttackIt)
{
    PlayerState player = MakePlayer(80, Copies(CardId::DoubleShot, 10));
    Battle battle(player, {EnemyId::Mercenary}, {}, 1);
    battle.SetClashes(false);
    int thorns = GetEnemyDefinition(EnemyId::Mercenary).thorns;
    CHECK(thorns > 0);
    battle.PlayCard(0, 0);
    CHECK_EQUAL(player.hp, 80 - thorns * 2);
}

TEST(EnemyBurnHurtsYouAtTheStartOfYourTurn)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Bulwark, 10));
    Battle battle(player, {EnemyId::SkeletonArcher}, {}, 1);
    battle.SetClashes(false);
    while (battle.GetEnemies()[0].intent.type != IntentType::Debuff)
    {
        battle.PlayCard(0, -1);
        battle.EndPlayerTurn();
    }
    Intent intent = battle.GetEnemies()[0].intent;
    CHECK(intent.status == StatusType::Burn);
    int hpBefore = player.hp;
    battle.EndPlayerTurn();
    CHECK_EQUAL(player.hp, hpBefore - intent.value);
    CHECK_EQUAL(battle.GetStatuses(playerActor).burn, intent.value / 2);
}

TEST(GhostfireExplodesAndDies)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
    Battle battle(player, {EnemyId::Ghostfire, EnemyId::Imp}, {}, 1);
    battle.SetClashes(false);
    while (battle.GetEnemies()[0].intent.type != IntentType::Explode)
    {
        battle.EndPlayerTurn();
    }
    int hpBefore = player.hp;
    int damage = battle.GetEnemies()[0].intent.value;
    battle.EndPlayerTurn();
    CHECK(player.hp <= hpBefore - damage);
    CHECK(!battle.IsEnemyAlive(0));
    CHECK(battle.IsEnemyAlive(1));
}

TEST(NecromancerSummonsSkeletonsThatWaitOneTurn)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
    Battle battle(player, {EnemyId::Warden}, {}, 1);
    battle.SetClashes(false);
    CHECK_EQUAL(battle.GetEnemySlots(), Battle::maxEnemies);
    CHECK(battle.GetEnemies()[0].intent.type == IntentType::Summon);
    battle.EndPlayerTurn();
    CHECK_EQUAL(static_cast<int>(battle.GetEnemies().size()), 2);
    CHECK(battle.GetEnemies()[1].id == EnemyId::Skeleton);
    CHECK(battle.IsEnemyAlive(1));
    CHECK_EQUAL(player.hp, 80);
}

TEST(SummonNeverGoesPastThreeEnemiesAndReusesDeadSlots)
{
    PlayerState player = MakePlayer(500, Copies(CardId::Execute, 10));
    Battle battle(player, {EnemyId::Warden}, {}, 1);
    battle.SetClashes(false);
    battle.EndPlayerTurn();
    for (int i = 0; i < 10 && battle.IsEnemyAlive(1); i++)
    {
        battle.PlayCard(0, 1);
        battle.EndPlayerTurn();
        CHECK(static_cast<int>(battle.GetEnemies().size()) <= Battle::maxEnemies);
    }
    CHECK(!battle.IsEnemyAlive(1));
    for (int i = 0; i < 40 && battle.GetResult() == BattleResult::InProgress; i++)
    {
        battle.EndPlayerTurn();
        CHECK(static_cast<int>(battle.GetEnemies().size()) <= Battle::maxEnemies);
    }
}

TEST(SkeletonsFallWhenTheNecromancerDies)
{
    PlayerState player = MakePlayer(500, Copies(CardId::Execute, 10));
    Battle battle(player, {EnemyId::Warden}, {}, 1);
    battle.SetClashes(false);
    battle.EndPlayerTurn();
    for (int i = 0; i < 60 && battle.IsEnemyAlive(0); i++)
    {
        while (battle.IsEnemyAlive(0) && battle.PlayCard(0, 0))
        {
        }
        if (battle.IsEnemyAlive(0))
        {
            battle.EndPlayerTurn();
        }
    }
    CHECK(!battle.IsEnemyAlive(0));
    CHECK(battle.GetEnemies().size() > 1);
    CHECK(battle.GetResult() == BattleResult::Won);
}

TEST(FortressKeepsBlockBetweenTurns)
{
    PlayerState player = MakePlayer(80, {CardId::Fortress, CardId::Bulwark, CardId::Fortress, CardId::Bulwark, CardId::Fortress, CardId::Bulwark, CardId::Fortress, CardId::Bulwark, CardId::Fortress, CardId::Bulwark});
    Battle battle(player, {EnemyId::Axeman}, {}, 1);
    battle.SetClashes(false);
    int played = 0;
    for (int i = Battle::handSize - 1; i >= 0 && played == 0; i--)
    {
        if (battle.GetDeck().GetHand()[i].id == CardId::Fortress)
        {
            battle.PlayCard(i, -1);
            played++;
        }
    }
    CHECK_EQUAL(battle.GetStatuses(playerActor).fortress, 1);
    battle.EndPlayerTurn();
    for (int i = 0; i < static_cast<int>(battle.GetDeck().GetHand().size()); i++)
    {
        if (battle.GetDeck().GetHand()[i].id == CardId::Bulwark)
        {
            battle.PlayCard(i, -1);
            break;
        }
    }
    int block = battle.GetPlayerBlock();
    CHECK(block > 0);
    int incoming = battle.ModifyDamage(0, playerActor, battle.GetEnemies()[0].intent.value);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetPlayerBlock(), std::max(0, block - incoming));
}

static int CountEnemyHp(const Battle &battle)
{
    int total = 0;
    for (const Enemy &enemy : battle.GetEnemies())
    {
        total += enemy.hp;
    }
    return total;
}

TEST(RadianceHurtsEveryEnemyWhenTheTurnEndsWithEnoughBlock)
{
    std::vector<CardId> deck = Copies(CardId::HolyRadiance, 1);
    for (CardId card : Copies(CardId::Defend, 4))
    {
        deck.push_back(card);
    }
    PlayerState player = MakePlayer(80, deck);
    Battle battle(player, {EnemyId::Orc, EnemyId::Orc}, {}, 1);
    battle.SetClashes(false);
    for (int i = 0; i < Battle::handSize; i++)
    {
        if (battle.GetDeck().GetHand()[i].id == CardId::HolyRadiance)
        {
            CHECK(battle.PlayCard(i, -1));
            break;
        }
    }
    CHECK(battle.PlayCard(0, -1));
    int before = CountEnemyHp(battle);
    battle.EndPlayerTurn();
    CHECK_EQUAL(CountEnemyHp(battle), before);
    for (int i = 0; i < 2; i++)
    {
        CHECK(battle.PlayCard(0, -1));
    }
    battle.EndPlayerTurn();
    CHECK_EQUAL(CountEnemyHp(battle), before - 6);
}

TEST(RhythmDrawsOnEverySecondAttack)
{
    std::vector<CardId> deck = Copies(CardId::QuickShot, 4);
    deck.push_back(CardId::BattleRhythm);
    PlayerState player = MakePlayer(80, deck);
    Battle battle(player, {EnemyId::Orc}, {}, 1);
    battle.SetClashes(false);
    for (int i = 0; i < Battle::handSize; i++)
    {
        if (battle.GetDeck().GetHand()[i].id == CardId::BattleRhythm)
        {
            CHECK(battle.PlayCard(i, -1));
            break;
        }
    }
    CHECK_EQUAL(battle.GetDeck().GetHand().size(), 6u);
    CHECK(battle.PlayCard(0, 0));
    CHECK_EQUAL(battle.GetDeck().GetHand().size(), 5u);
    CHECK(battle.PlayCard(0, 0));
    CHECK_EQUAL(battle.GetDeck().GetHand().size(), 5u);
}

TEST(CindersHurtAnEnemyForEachExhaustedCard)
{
    std::vector<CardId> deck = Copies(CardId::Surge, 4);
    deck.push_back(CardId::BurningPages);
    PlayerState player = MakePlayer(80, deck);
    Battle battle(player, {EnemyId::Orc, EnemyId::Orc}, {}, 1);
    battle.SetClashes(false);
    for (int i = 0; i < Battle::handSize; i++)
    {
        if (battle.GetDeck().GetHand()[i].id == CardId::BurningPages)
        {
            CHECK(battle.PlayCard(i, -1));
            break;
        }
    }
    int before = CountEnemyHp(battle);
    int damage = GetCard(CardId::BurningPages).effects[0].value;
    CHECK(battle.PlayCard(0, -1));
    CHECK_EQUAL(CountEnemyHp(battle), before - damage);
    CHECK(battle.PlayCard(0, -1));
    CHECK_EQUAL(CountEnemyHp(battle), before - damage * 2);
}

static void PlayFromHand(Battle &battle, CardId id, int target)
{
    const std::vector<DeckCard> &hand = battle.GetDeck().GetHand();
    for (int i = 0; i < static_cast<int>(hand.size()); i++)
    {
        if (hand[i].id == id)
        {
            CHECK(battle.PlayCard(i, target));
            return;
        }
    }
    CHECK(false);
}

TEST(ThornStrikeHitsAgainWithYourThorns)
{
    PlayerState player = MakePlayer(80, {CardId::ThornStrike, CardId::ThornStrike, CardId::SpikedArmor, CardId::Defend, CardId::Defend});
    Battle battle(player, {EnemyId::Orc}, {}, 1);
    battle.SetClashes(false);
    int damage = GetCard(CardId::ThornStrike).effects[0].value;
    int thorns = GetCard(CardId::SpikedArmor).effects[0].value;
    int hp = battle.GetEnemies()[0].hp;
    PlayFromHand(battle, CardId::ThornStrike, 0);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, hp - damage);
    PlayFromHand(battle, CardId::SpikedArmor, -1);
    PlayFromHand(battle, CardId::ThornStrike, 0);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, hp - damage * 2 - thorns);
}

TEST(LastArrowGrowsWithEveryAttackThisTurn)
{
    PlayerState player = MakePlayer(80, {CardId::LastArrow, CardId::QuickShot, CardId::QuickShot, CardId::Dodge, CardId::Dodge});
    Battle battle(player, {EnemyId::Orc}, {}, 1);
    battle.SetClashes(false);
    PlayFromHand(battle, CardId::Dodge, -1);
    PlayFromHand(battle, CardId::QuickShot, 0);
    PlayFromHand(battle, CardId::QuickShot, 0);
    int hp = battle.GetEnemies()[0].hp;
    PlayFromHand(battle, CardId::LastArrow, 0);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, hp - GetCard(CardId::LastArrow).effects[0].value * 3);
}

TEST(VenomBurstIgnoresBlockAndKeepsThePoison)
{
    PlayerState player = MakePlayer(80, {CardId::VenomBurst, CardId::Venom, CardId::Dodge, CardId::Dodge, CardId::Dodge});
    Battle battle(player, {EnemyId::Orc}, {}, 1);
    battle.SetClashes(false);
    int poison = GetCard(CardId::Venom).effects[0].value + GetCard(CardId::VenomBurst).effects[0].value;
    int hp = battle.GetEnemies()[0].hp - GetCard(CardId::Venom).effects[1].value;
    PlayFromHand(battle, CardId::Venom, 0);
    PlayFromHand(battle, CardId::VenomBurst, 0);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, hp - poison);
    CHECK_EQUAL(battle.GetStatuses(0).poison, poison);
}

TEST(ToxicTipsAddPoisonForEveryHit)
{
    PlayerState player = MakePlayer(80, {CardId::ToxicTips, CardId::DoubleShot, CardId::Dodge, CardId::Dodge, CardId::Dodge});
    Battle battle(player, {EnemyId::Orc}, {}, 1);
    battle.SetClashes(false);
    PlayFromHand(battle, CardId::ToxicTips, -1);
    PlayFromHand(battle, CardId::DoubleShot, 0);
    CHECK_EQUAL(battle.GetStatuses(0).poison, 2);
}

TEST(WildfireSpreadsBurnToTheOtherEnemies)
{
    PlayerState player = MakePlayer(80, {CardId::Wildfire, CardId::Ignite, CardId::IceShield, CardId::IceShield, CardId::IceShield});
    Battle battle(player, {EnemyId::Orc, EnemyId::Orc}, {}, 1);
    battle.SetClashes(false);
    int burn = GetCard(CardId::Ignite).effects[0].value + GetCard(CardId::Wildfire).effects[0].value;
    PlayFromHand(battle, CardId::Ignite, 0);
    PlayFromHand(battle, CardId::Wildfire, 0);
    CHECK_EQUAL(battle.GetStatuses(0).burn, burn);
    CHECK_EQUAL(battle.GetStatuses(1).burn, burn);
}

TEST(SmolderBurnsEveryEnemyAtTheStartOfEachTurn)
{
    PlayerState player = MakePlayer(80, {CardId::Smolder, CardId::IceShield, CardId::IceShield, CardId::IceShield, CardId::IceShield});
    Battle battle(player, {EnemyId::Orc, EnemyId::Orc}, {}, 1);
    battle.SetClashes(false);
    PlayFromHand(battle, CardId::Smolder, -1);
    CHECK_EQUAL(battle.GetStatuses(0).burn, 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetStatuses(0).burn, GetCard(CardId::Smolder).effects[0].value);
    CHECK_EQUAL(battle.GetStatuses(1).burn, GetCard(CardId::Smolder).effects[0].value);
}

TEST(BattlePlansCannotDrawEachOtherForever)
{
    PlayerState player = MakePlayer(80, Copies(CardId::BattlePlan, 6));
    Battle battle(player, {EnemyId::Orc}, {}, 1);
    battle.SetClashes(false);
    int played = 0;
    while (played < 20 && battle.PlayCard(0, -1))
    {
        played++;
    }
    CHECK_EQUAL(played, 6);
}

TEST(HardModeMakesEnemiesTougher)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle normal(player, {EnemyId::Orc}, {}, 1, BattleRule::None, true);
    normal.SetClashes(false);
    CHECK_EQUAL(normal.GetEnemies()[0].maxHp, GetEnemyMaxHp(EnemyId::Orc) * Battle::hardEnemyHpPercent / 100);
    CHECK_EQUAL(normal.GetEnemies()[0].hp, normal.GetEnemies()[0].maxHp);
    CHECK_EQUAL(normal.GetEnemies()[0].status.strength, 0);
    Battle boss(player, {EnemyId::Werebear}, {}, 1, BattleRule::None, true);
    boss.SetClashes(false);
    CHECK_EQUAL(boss.GetEnemies()[0].maxHp, GetEnemyMaxHp(EnemyId::Werebear) * Battle::hardBossHpPercent / 100);
    CHECK_EQUAL(boss.GetEnemies()[0].status.strength, 1);
}

TEST(CardsStillDrawWhenTheHandIsFull)
{
    PlayerState player = MakePlayer(80, Copies(CardId::BattlePlan, 30));
    Battle battle(player, {EnemyId::Orc}, {}, 1);
    battle.SetClashes(false);
    while (static_cast<int>(battle.GetDeck().GetHand().size()) < maxHandSize)
    {
        CHECK(battle.PlayCard(0, -1));
    }
    CHECK(battle.PlayCard(0, -1));
    CHECK_EQUAL(static_cast<int>(battle.GetDeck().GetHand().size()), maxHandSize);
}

TEST(DetonateHitsForTheBurnOnTheTarget)
{
    PlayerState player = MakePlayer(80, {CardId::Ignite, CardId::Detonate, CardId::Ignite, CardId::Detonate, CardId::Ignite, CardId::Detonate, CardId::Ignite, CardId::Detonate, CardId::Ignite, CardId::Detonate});
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    battle.SetClashes(false);
    for (int i = 0; i < Battle::handSize; i++)
    {
        if (battle.GetDeck().GetHand()[i].id == CardId::Ignite)
        {
            battle.PlayCard(i, 0);
            break;
        }
    }
    int burn = battle.GetEnemies()[0].status.burn;
    CHECK(burn > 0);
    for (int i = 0; i < static_cast<int>(battle.GetDeck().GetHand().size()); i++)
    {
        if (battle.GetDeck().GetHand()[i].id == CardId::Detonate)
        {
            battle.PlayCard(i, 0);
            break;
        }
    }
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Brute) - burn - GetCard(CardId::Ignite).effects[1].value);
    CHECK_EQUAL(battle.GetEnemies()[0].status.burn, burn);
}

TEST(BattleEventsDescribeWhatHappened)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    battle.TakeEvents();
    battle.PlayCard(0, 0);
    std::vector<BattleEvent> events = battle.TakeEvents();
    CHECK_EQUAL(events.size(), 2u);
    CHECK(events[0].type == BattleEventType::Damage);
    CHECK_EQUAL(events[0].value, 6);
    CHECK_EQUAL(battle.TakeEvents().size(), 0u);
}

static int FindInHand(const Battle &battle, CardId card)
{
    const std::vector<DeckCard> &hand = battle.GetDeck().GetHand();
    for (int i = 0; i < static_cast<int>(hand.size()); i++)
    {
        if (hand[i].id == card)
        {
            return i;
        }
    }
    return -1;
}

TEST(PoisonHurtsOnTheEnemyTurnAndFadesByOne)
{
    PlayerState player = MakePlayer(80, Copies(CardId::PoisonArrow, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    CHECK(battle.PlayCard(0, 0));
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Slime) - 6);
    CHECK_EQUAL(battle.GetEnemies()[0].status.poison, 4);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Slime) - 10);
    CHECK_EQUAL(battle.GetEnemies()[0].status.poison, 3);
}

TEST(BurnHurtsAndIsThenHalved)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Ignite, 10));
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    battle.SetClashes(false);
    CHECK(battle.PlayCard(0, 0));
    CHECK(battle.PlayCard(0, 0));
    CHECK_EQUAL(battle.GetEnemies()[0].status.burn, 14);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Brute) - 14 - 6);
    CHECK_EQUAL(battle.GetEnemies()[0].status.burn, 7);
}

TEST(EnemyKilledByPoisonDoesNotAttack)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Venom, 10));
    Battle battle(player, {EnemyId::Bat}, {}, 1);
    battle.SetClashes(false);
    CHECK(battle.PlayCard(0, 0));
    battle.EndPlayerTurn();
    CHECK(battle.GetResult() == BattleResult::InProgress);
    int hpBefore = player.hp;
    battle.EndPlayerTurn();
    CHECK(battle.GetResult() == BattleResult::Won);
    CHECK_EQUAL(player.hp, hpBefore);
}

TEST(ThornsHurtTheAttacker)
{
    PlayerState player = MakePlayer(80, Copies(CardId::SpikedArmor, 10));
    Battle battle(player, {EnemyId::Bat}, {}, 1);
    battle.SetClashes(false);
    CHECK(battle.PlayCard(0, -1));
    CHECK_EQUAL(battle.GetStatuses(playerActor).thorns, 3);
    int hits = battle.GetEnemies()[0].intent.hits;
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Bat) - 3 * hits);
}

TEST(GuardDieThatWinsBoostsTheNextDie)
{
    int boosted = 0;
    for (std::uint32_t seed = 1; seed <= 60; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::ShieldBash, 10));
        Battle battle(player, {EnemyId::Slime}, {}, seed);
        if (!HasAttackDice(battle.GetEnemies()[0].intent.type) || battle.GetEnemies()[0].intent.hits != 1)
        {
            continue;
        }
        int hpBefore = battle.GetEnemies()[0].hp;
        battle.PlayCard(0, 0, 0);
        battle.TakeEvents();
        battle.EndPlayerTurn();
        bool won = false;
        for (const BattleEvent &event : battle.TakeEvents())
        {
            if (event.type == BattleEventType::Guard && event.hitsLeft == 0)
            {
                won = event.value > event.otherRoll;
            }
        }
        int dealt = hpBefore - battle.GetEnemies()[0].hp;
        DiceRange range = GetDiceRange(won ? 7 : 4);
        CHECK(dealt >= range.low && dealt <= range.high);
        boosted += won && dealt > 6 ? 1 : 0;
    }
    CHECK(boosted > 0);
}

TEST(DeadlyPoisonDoublesPoison)
{
    std::vector<CardId> deck = Copies(CardId::PoisonArrow, 5);
    std::vector<CardId> more = Copies(CardId::DeadlyPoison, 5);
    deck.insert(deck.end(), more.begin(), more.end());
    PlayerState player = MakePlayer(80, deck);
    Battle battle(player, {EnemyId::Guardian}, {}, 3);
    battle.SetClashes(false);
    int arrow = FindInHand(battle, CardId::PoisonArrow);
    CHECK(arrow != -1);
    CHECK(battle.PlayCard(arrow, 0));
    int doubler = FindInHand(battle, CardId::DeadlyPoison);
    CHECK(doubler != -1);
    CHECK(battle.PlayCard(doubler, 0));
    CHECK_EQUAL(battle.GetEnemies()[0].status.poison, 8);
}

TEST(SlimeSplitsIntoTwoSmallSlimesWhenItDies)
{
    PlayerState player = MakePlayer(80, Copies(CardId::RecklessBlow, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    CHECK_EQUAL(battle.GetEnemySlots(), Battle::maxEnemies);
    battle.PlayCard(0, 0);
    if (battle.GetEnemies()[0].id == EnemyId::Slime)
    {
        battle.PlayCard(0, 0);
    }
    CHECK(battle.GetResult() == BattleResult::InProgress);
    CHECK_EQUAL(static_cast<int>(battle.GetEnemies().size()), 2);
    if (battle.GetEnemies().size() < 2)
    {
        return;
    }
    CHECK(battle.GetEnemies()[0].id == EnemyId::SmallSlime);
    CHECK(battle.GetEnemies()[1].id == EnemyId::SmallSlime);
    CHECK(battle.IsEnemyAlive(0) && battle.IsEnemyAlive(1));
}

TEST(SmallSlimesDoNotSplitAgain)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Sweep, 10));
    Battle battle(player, {EnemyId::SmallSlime, EnemyId::SmallSlime}, {}, 1);
    battle.SetClashes(false);
    battle.PlayCard(0, -1);
    CHECK(battle.GetResult() == BattleResult::Won);
}

TEST(SplitChildrenDoNotActOnTheTurnTheyAppear)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Venom, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    battle.PlayCard(0, 0);
    battle.PlayCard(0, 0);
    battle.PlayCard(0, 0);
    while (battle.GetEnemies()[0].id == EnemyId::Slime && battle.GetResult() == BattleResult::InProgress)
    {
        int hpBefore = player.hp;
        battle.EndPlayerTurn();
        if (battle.GetEnemies()[0].id == EnemyId::SmallSlime)
        {
            CHECK_EQUAL(player.hp, hpBefore - battle.GetStatuses(playerActor).poison);
        }
    }
    CHECK(battle.GetEnemies()[0].id == EnemyId::SmallSlime);
    CHECK(battle.GetEnemies()[0].intent.type == IntentType::Attack);
    CHECK_EQUAL(battle.GetEnemies()[0].intent.value, GetEnemyDefinition(EnemyId::SmallSlime).moves[0].value);
}

TEST(TwoSlimesSplitIntoFourSmallSlimes)
{
    PlayerState player = MakePlayer(200, Copies(CardId::RecklessBlow, 10));
    Battle battle(player, {EnemyId::Slime, EnemyId::Slime}, {}, 1);
    battle.SetClashes(false);
    CHECK_EQUAL(battle.GetEnemySlots(), 4);
    for (int i = 0; i < 10 && battle.GetEnemies()[0].id == EnemyId::Slime; i++)
    {
        if (!battle.PlayCard(0, 0))
        {
            battle.EndPlayerTurn();
        }
    }
    for (int i = 0; i < 10 && battle.GetEnemies()[1].id == EnemyId::Slime; i++)
    {
        if (!battle.PlayCard(0, 1))
        {
            battle.EndPlayerTurn();
        }
    }
    CHECK_EQUAL(static_cast<int>(battle.GetEnemies().size()), 4);
    for (const Enemy &enemy : battle.GetEnemies())
    {
        CHECK(enemy.id == EnemyId::SmallSlime);
        CHECK(enemy.hp > 0);
    }
}

TEST(GuardianHealsEveryEnemy)
{
    PlayerState player = MakePlayer(200, Copies(CardId::Cleave, 10));
    Battle battle(player, {EnemyId::Guardian, EnemyId::Skeleton}, {}, 1);
    battle.SetClashes(false);
    while (battle.GetEnemies()[0].intent.type != IntentType::HealAll)
    {
        battle.EndPlayerTurn();
    }
    battle.PlayCard(0, -1);
    int guardian = battle.GetEnemies()[0].hp;
    int skeleton = battle.GetEnemies()[1].hp;
    int heal = battle.GetEnemies()[0].intent.value;
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, std::min(guardian + heal, GetEnemyMaxHp(EnemyId::Guardian)));
    CHECK(battle.GetEnemies()[1].hp > skeleton);
}

TEST(XCostCardRepeatsOnceForEachEnergy)
{
    PlayerState player = MakePlayer(80, Copies(CardId::GroundSlam, 10));
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    battle.SetClashes(false);
    CHECK(battle.PlayCard(0, -1));
    CHECK_EQUAL(battle.GetEnergy(), 0);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Brute) - GetCard(CardId::GroundSlam).effects[0].value * Battle::startingEnergy);
    CHECK(battle.CanPlayCard(0, -1));
}

TEST(RefillQuiverAddsQuickShotsToTheHand)
{
    PlayerState player = MakePlayer(80, Copies(CardId::RefillQuiver, 10));
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    battle.SetClashes(false);
    battle.PlayCard(0, -1);
    const std::vector<DeckCard> &hand = battle.GetDeck().GetHand();
    CHECK_EQUAL(static_cast<int>(hand.size()), Battle::handSize - 1 + 2);
    CHECK(hand.back().id == CardId::QuickShot);
}

TEST(UpgradedCardIsStronger)
{
    const Card &strike = GetCard(DeckCard{CardId::Strike, true});
    CHECK(strike.upgraded);
    CHECK_EQUAL(strike.effects[0].value, GetCard(CardId::Strike).effects[0].value + 2);
    CHECK(GetCardName(strike) == "Strike+");
    CHECK_EQUAL(GetCard(DeckCard{CardId::DeadlyPoison, true}).cost, 0);
    CHECK_EQUAL(GetCard(DeckCard{CardId::Fortress, true}).cost, GetCard(CardId::Fortress).cost - 1);
    CHECK_EQUAL(GetCard(DeckCard{CardId::BattlePlan, true}).effects[0].value, 3);
}

TEST(UpgradedCardsPlayWithTheirNewValues)
{
    PlayerState player = MakePlayer(80, {});
    for (int i = 0; i < 10; i++)
    {
        player.masterDeck.push_back({CardId::Strike, true});
    }
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    battle.SetClashes(false);
    battle.PlayCard(0, 0);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Brute) - 14);
}

TEST(ArenaNoSkillsRuleBlocksSkillCards)
{
    PlayerState defender = MakePlayer(80, Copies(CardId::Defend, 10));
    Battle skills(defender, {EnemyId::Brute}, {}, 1, BattleRule::NoSkills);
    skills.SetClashes(false);
    CHECK(!skills.CanPlayCard(0, 0));
    CHECK(!skills.PlayCard(0, 0));
    CHECK_EQUAL(skills.GetEnergy(), 3);

    PlayerState attacker = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle attacks(attacker, {EnemyId::Brute}, {}, 1, BattleRule::NoSkills);
    attacks.SetClashes(false);
    CHECK(attacks.PlayCard(0, 0));

    Battle normal(defender, {EnemyId::Brute}, {}, 1);
    normal.SetClashes(false);
    CHECK(normal.PlayCard(0, 0));
}

TEST(ArenaStrongEnemiesRuleGivesEveryEnemyStrength)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Bat, EnemyId::Bat}, {}, 1, BattleRule::StrongEnemies);
    battle.SetClashes(false);
    CHECK_EQUAL(battle.GetEnemies()[0].status.strength, Battle::strongEnemyStrength);
    CHECK_EQUAL(battle.GetEnemies()[1].status.strength, Battle::strongEnemyStrength);

    Battle normal(player, {EnemyId::Bat}, {}, 1);
    normal.SetClashes(false);
    CHECK_EQUAL(normal.GetEnemies()[0].status.strength, 0);
}

TEST(CopiesOfAnEnemyOpenWithDifferentMoves)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Bat, EnemyId::Bat, EnemyId::Bat}, {}, 1);
    battle.SetClashes(false);
    const std::vector<Enemy> &bats = battle.GetEnemies();
    CHECK(bats[0].intent.type != bats[1].intent.type);
    CHECK(bats[1].intent.type != bats[2].intent.type);

    Battle axes(player, {EnemyId::Axeman, EnemyId::Axeman}, {}, 1);
    axes.SetClashes(false);
    CHECK(axes.GetEnemies()[0].intent.type == IntentType::Charge);
    CHECK(axes.GetEnemies()[1].intent.type == IntentType::Debuff);
}
