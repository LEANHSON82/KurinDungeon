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
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    CHECK_EQUAL(battle.GetDeck().GetHand().size(), 5u);
    CHECK_EQUAL(battle.GetEnergy(), 3);
    CHECK_EQUAL(battle.GetTurn(), 1);
    CHECK(battle.GetResult() == BattleResult::InProgress);
}

TEST(StrikeCostsEnergyAndDealsDamageWhenTheTurnEnds)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    CHECK(battle.PlayCard(0, 0));
    CHECK_EQUAL(battle.GetEnergy(), 3 - GetCard(CardId::Strike).cost);
    CHECK_EQUAL(battle.GetDeck().GetHand().size(), 4u);
    CHECK_EQUAL(battle.GetPlan().size(), 1u);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Slime));
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Slime) - 10);
    CHECK_EQUAL(battle.GetDeck().GetDiscardPile().size(), 1u);
}

TEST(CardCannotBePlayedWithoutEnergy)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Meteor, 10));
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    CHECK(battle.PlayCard(0, 0));
    CHECK(!battle.CanPlayCard(0, 0));
    CHECK(!battle.PlayCard(0, 0));
    CHECK_EQUAL(battle.GetEnergy(), 3 - GetCard(CardId::Meteor).cost);
}

TEST(AttackNeedsALivingTarget)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    CHECK(!battle.CanPlayCard(0, 5));
    CHECK(!battle.CanPlayCard(0, -1));
}

TEST(DefendStopsBothSkillsAndItsDiceAreGoneNextTurn)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    CHECK(GetShownDamage(battle) > 0);
    CHECK(!battle.CanPlayCard(0, -1));
    CHECK(battle.PlayCard(0, 0));
    battle.EndPlayerTurn();
    CHECK_EQUAL(GetHp(player), 80);
    CHECK_EQUAL(battle.GetHeroBlock(0), 0);
    CHECK(battle.GetHeldDice().empty());
}

TEST(EnemyDealsTheDamageShownInItsSkills)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    CHECK(battle.GetEnemies()[0].intent.type == IntentType::Attack);
    CHECK_EQUAL(CountSkills(battle.GetEnemies()[0]), 2);
    int shown = GetShownDamage(battle);
    CHECK(shown > 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(GetHp(player), 80 - shown);
    CHECK_EQUAL(battle.GetTurn(), 2);
}

TEST(BatHitsTwice)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Bat}, {}, 1);
    CHECK_EQUAL(battle.GetEnemies()[0].intent.hits, 2);
    int shown = GetShownDamage(battle);
    battle.TakeEvents();
    battle.EndPlayerTurn();
    CHECK_EQUAL(GetHp(player), 80 - shown);
    CHECK_EQUAL(CountEvents(battle.TakeEvents(), BattleEventType::Damage), 3);
}

TEST(BattleIsWonWhenEveryEnemyIsDead)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Execute, 10));
    Battle battle(player, {EnemyId::Bat}, {}, 1);
    battle.PlayCard(0, 0);
    CHECK(battle.GetResult() == BattleResult::InProgress);
    battle.EndPlayerTurn();
    CHECK(battle.GetResult() == BattleResult::Won);
    CHECK(!battle.CanPlayCard(0, 0));
}

TEST(BattleIsLostWhenPlayerHpReachesZero)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(3, Copies(CardId::Strike, 10));
    player.heroes.resize(1);
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.EndPlayerTurn();
    CHECK_EQUAL(GetHp(player), 0);
    CHECK(battle.GetResult() == BattleResult::Lost);
}

TEST(CleaveHitsEveryEnemy)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Cleave, 10));
    Battle battle(player, {EnemyId::Slime, EnemyId::Slime}, {}, 1);
    battle.PlayCard(0, -1);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Slime) - 10);
    CHECK_EQUAL(battle.GetEnemies()[1].hp, GetEnemyMaxHp(EnemyId::Slime) - 10);
}

TEST(VulnerableEnemyTakesMoreDamage)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::PiercingArrow, 5));
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    battle.PlayCard(0, 0);
    battle.PlayCard(0, 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Brute) - 2 - 6 - 3);
    CHECK_EQUAL(battle.GetEnemies()[0].status.vulnerable, 2);
}

TEST(WeakEnemyDealsLessDamage)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::IceShield, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    int normal = battle.ModifyDamage(0, playerActor, GetSkill(battle.GetEnemies()[0], 1).value);
    battle.PlayCard(0, 0);
    battle.EndPlayerTurn();
    CHECK(normal * 3 / 4 < normal);
    CHECK_EQUAL(GetHp(player), 80 - normal * 3 / 4);
}

TEST(StrengthAddsOnlyToTheFirstDieOfACard)
{
    UseEvenDice(true);
    std::vector<CardId> deck = {CardId::Focus, CardId::TripleShot, CardId::TripleShot, CardId::TripleShot, CardId::TripleShot};
    PlayerState player = MakeTeam(80, deck, {CharacterId::Knight, CharacterId::Knight, CharacterId::Archer});
    Battle battle(player, {EnemyId::Axeman}, {}, 1);
    CHECK(battle.PlayCard(FindCard(battle, CardId::Focus), -1));
    CHECK(PlayFree(battle, CardId::TripleShot, 0));
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetStatuses(GetHeroActor(2)).strength, 2);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Axeman) - 8 - 6 - 6);
}

TEST(PowerCardIsExhaustedAfterPlay)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Focus, 5));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.PlayCard(0, -1);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetDeck().GetExhaustPile().size(), 1u);
    CHECK_EQUAL(battle.GetDeck().GetDiscardPile().size(), 0u);
    CHECK_EQUAL(battle.GetStatuses(playerActor).strength, 2);
}

TEST(HealNeverGoesAboveMaxHp)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::SecondWind, 5));
    player.heroes[0].hp = 70;
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    int shown = GetShownDamage(battle);
    battle.PlayCard(0, -1);
    battle.PlayCard(0, -1);
    battle.EndPlayerTurn();
    CHECK_EQUAL(GetHp(player), 80 - shown);
}

TEST(DrawAndEnergyCardsWork)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Adrenaline, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.PlayCard(0, -1);
    CHECK_EQUAL(battle.GetEnergy(), 5);
    CHECK_EQUAL(battle.GetDeck().GetHand().size(), 6u);
}

TEST(OakShieldStoresAGuardDieAtBattleStart)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {RelicId::OakShield}, 1);
    CHECK_EQUAL(battle.GetHeldDice().size(), 1u);
    CHECK_EQUAL(battle.GetHeldDice()[0].base, 8);
    CHECK(!battle.GetHeldDice()[0].attack);
    CHECK_EQUAL(battle.GetHeroBlock(0), 0);
}

TEST(WolfFangWeakensEveryEnemyAtBattleStart)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Bat, EnemyId::Bat}, {RelicId::WolfFang}, 1);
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

TEST(WarDrumStoresAGuardDieForEachAttack)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Brute}, {RelicId::WarDrum}, 1);
    battle.PlayCard(0, 0);
    battle.PlayCard(0, 0);
    battle.TakeEvents();
    battle.EndPlayerTurn();
    CHECK_EQUAL(CountEvents(battle.TakeEvents(), BattleEventType::Block), 2);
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
    UseEvenDice(true);
    PlayerState player = MakePlayer(200, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::BloodFiend}, {}, 1);
    while (battle.GetEnemies()[0].id == EnemyId::BloodFiend)
    {
        player.heroes[0].hp = 200;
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

TEST(TemplarChangesItsMovesAfterItsAllyDies)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(200, Copies(CardId::Meteor, 10));
    Battle battle(player, {EnemyId::Templar, EnemyId::Bat}, {}, 1);
    CHECK(battle.GetEnemies()[0].intent.type == IntentType::DefendAll);
    CHECK(battle.PlayCard(0, 1));
    CHECK(battle.IsEnemyAlive(1));
    CHECK(battle.GetEnemies()[0].intent.type == IntentType::DefendAll);
    battle.EndPlayerTurn();
    CHECK(!battle.IsEnemyAlive(1));
    CHECK(battle.GetEnemies()[0].intent.type == IntentType::Pierce);
}

TEST(ChargingEnemyWaitsThenHitsHardAndSlowly)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
    player.heroes.resize(1);
    Battle battle(player, {EnemyId::Axeman}, {}, 1);
    CHECK(battle.GetEnemies()[0].intent.type == IntentType::Charge);
    CHECK_EQUAL(GetShownDamage(battle), 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(GetHp(player), 80);
    Intent big = battle.GetEnemies()[0].intent;
    Intent expose = GetSkill(battle.GetEnemies()[0], 1);
    CHECK(big.type == IntentType::Attack);
    CHECK(big.speed <= 2);
    CHECK(expose.status == StatusType::Vulnerable);
    CHECK(expose.speed > big.speed);
    battle.EndPlayerTurn();
    CHECK_EQUAL(GetHp(player), 80 - expose.die - big.value * 3 / 2);
}

TEST(DrainHealsTheEnemyByTheHpYouLose)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Bat}, {}, 1);
    Intent drain = GetSkill(battle.GetEnemies()[0], 1);
    CHECK(drain.type == IntentType::Drain);
    battle.PlayCard(0, 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(GetHp(player), 80 - drain.value);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Bat) - 10 + drain.value);
}

TEST(DrainHealsNothingWhenItIsEvaded)
{
    UseEvenDice(true);
    std::vector<CardId> deck = Copies(CardId::Dodge, 5);
    deck.insert(deck.end(), 5, CardId::Strike);
    PlayerState player = MakePlayer(80, deck);
    Battle battle(player, {EnemyId::Bat}, {}, 1);
    CHECK(GetSkill(battle.GetEnemies()[0], 1).type == IntentType::Drain);
    bool struck = false;
    bool dodged = false;
    for (int i = Battle::handSize - 1; i >= 0; i--)
    {
        CardId id = battle.GetDeck().GetHand()[i].id;
        if (id == CardId::Strike && !struck)
        {
            struck = battle.PlayCard(i, 0, 0);
        }
        else if (id == CardId::Dodge && !dodged)
        {
            dodged = battle.PlayCard(i, 0, 1);
        }
    }
    CHECK(struck && dodged);
    battle.EndPlayerTurn();
    CHECK_EQUAL(GetHp(player), 80);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Bat) - 10);
}

TEST(GuardianGivesBlockToEveryEnemyUntilTheTurnEnds)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Guardian, EnemyId::Slime}, {}, 1);
    Intent intent = battle.GetEnemies()[0].intent;
    CHECK(intent.type == IntentType::DefendAll);
    battle.TakeEvents();
    battle.EndPlayerTurn();
    int blocks = 0;
    for (const BattleEvent &event : battle.TakeEvents())
    {
        if (event.type == BattleEventType::Block && event.source == 0)
        {
            CHECK_EQUAL(event.blockAfter, intent.value);
            blocks++;
        }
    }
    CHECK_EQUAL(blocks, 2);
    CHECK_EQUAL(battle.GetEnemies()[0].block, 0);
    CHECK_EQUAL(battle.GetEnemies()[1].block, 0);
}

TEST(PierceIgnoresYourHeldGuardDie)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::BlackLancer}, {RelicId::OakShield}, 1);
    Intent thrust = GetSkill(battle.GetEnemies()[0], 0);
    Intent twin = GetSkill(battle.GetEnemies()[0], 1);
    CHECK(thrust.type == IntentType::Pierce);
    CHECK(twin.type == IntentType::Attack);
    CHECK_EQUAL(battle.GetHeldDice().size(), 1u);
    battle.EndPlayerTurn();
    CHECK_EQUAL(GetHp(player), 80 - thrust.value - twin.value * (twin.hits - 1));
}

TEST(AngryEnemyGainsStrengthForEachCardThatHurtsIt)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::DoubleShot, 10));
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    int anger = GetEnemyDefinition(EnemyId::Brute).anger;
    CHECK(anger > 0);
    CHECK(battle.PlayCard(0, 0));
    CHECK(battle.PlayCard(0, 0));
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].status.strength, anger * 2);
}

TEST(PoisonDoesNotMakeAnEnemyAngry)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::PoisonDart, 10));
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    battle.PlayCard(0, 0);
    battle.EndPlayerTurn();
    CHECK(battle.GetEnemies()[0].hp < GetEnemyMaxHp(EnemyId::Brute));
    CHECK_EQUAL(battle.GetEnemies()[0].status.strength, 0);
}

TEST(EnemyWithThornsHurtsYouOnceForEachCardThatHitsIt)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::DoubleShot, 10));
    Battle battle(player, {EnemyId::Mercenary}, {}, 1);
    int thorns = GetEnemyDefinition(EnemyId::Mercenary).thorns;
    int shown = GetShownDamage(battle);
    CHECK(thorns > 0);
    CHECK(PlayFree(battle, CardId::DoubleShot, 0));
    battle.EndPlayerTurn();
    CHECK_EQUAL(GetHp(player), 80 - shown - thorns);
}

TEST(EnemyBurnHurtsYouAtTheStartOfYourTurn)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Bulwark, 10));
    Battle battle(player, {EnemyId::SkeletonArcher}, {}, 1);
    Intent ignite = GetSkill(battle.GetEnemies()[0], 1);
    CHECK(ignite.type == IntentType::Debuff);
    CHECK(ignite.status == StatusType::Burn);
    int shown = GetShownDamage(battle);
    battle.EndPlayerTurn();
    CHECK_EQUAL(GetHp(player), 80 - shown - ignite.value);
    CHECK_EQUAL(battle.GetStatuses(playerActor).burn, ignite.value / 2);
}

TEST(GhostfireExplodesAndDies)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
    Battle battle(player, {EnemyId::Ghostfire, EnemyId::Imp}, {}, 1);
    while (battle.GetEnemies()[0].intent.type != IntentType::Explode)
    {
        battle.EndPlayerTurn();
    }
    int hpBefore = GetHp(player);
    int damage = battle.GetEnemies()[0].intent.value;
    battle.EndPlayerTurn();
    CHECK(GetHp(player) <= hpBefore - damage);
    CHECK(!battle.IsEnemyAlive(0));
    CHECK(battle.IsEnemyAlive(1));
}

TEST(NecromancerSummonsSkeletonsThatWaitOneTurn)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
    Battle battle(player, {EnemyId::Warden}, {}, 1);
    CHECK_EQUAL(battle.GetEnemySlots(), Battle::maxEnemies);
    CHECK(battle.GetEnemies()[0].intent.type == IntentType::Summon);
    int shown = GetShownDamage(battle);
    battle.TakeEvents();
    battle.EndPlayerTurn();
    CHECK_EQUAL(static_cast<int>(battle.GetEnemies().size()), 2);
    CHECK(battle.GetEnemies()[1].id == EnemyId::Skeleton);
    CHECK(battle.IsEnemyAlive(1));
    CHECK_EQUAL(GetHp(player), 80 - shown);
    for (const BattleEvent &event : battle.TakeEvents())
    {
        CHECK(event.type != BattleEventType::Damage || event.source == 0);
    }
}

TEST(SummonNeverGoesPastThreeEnemiesAndReusesDeadSlots)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(500, Copies(CardId::Execute, 10));
    Battle battle(player, {EnemyId::Warden}, {}, 1);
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
    UseEvenDice(true);
    PlayerState player = MakePlayer(500, Copies(CardId::Execute, 10));
    Battle battle(player, {EnemyId::Warden}, {}, 1);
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

static int CountHeldDiceOnTurnTwo(bool fortress)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Fortress, 5));
    Battle battle(player, {EnemyId::Axeman}, {RelicId::IronBuckler}, 1);
    if (fortress)
    {
        CHECK(battle.PlayCard(0, -1));
    }
    battle.EndPlayerTurn();
    return static_cast<int>(battle.GetHeldDice().size());
}

TEST(FortressKeepsHeldDiceBetweenTurns)
{
    UseEvenDice(true);
    CHECK_EQUAL(CountHeldDiceOnTurnTwo(false), 1);
    CHECK_EQUAL(CountHeldDiceOnTurnTwo(true), 2);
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

TEST(RadianceHurtsEveryEnemyWhenAGuardDieWonThisTurn)
{
    UseEvenDice(true);
    std::vector<CardId> deck = {CardId::HolyRadiance};
    deck.insert(deck.end(), 4, CardId::IceShield);
    PlayerState player = MakePlayer(80, deck);
    Battle battle(player, {EnemyId::Slime, EnemyId::Slime}, {}, 1);
    CHECK(battle.PlayCard(FindCard(battle, CardId::HolyRadiance), -1));
    int before = CountEnemyHp(battle);
    battle.EndPlayerTurn();
    CHECK_EQUAL(CountEnemyHp(battle), before);
    CHECK(battle.PlayCard(FindCard(battle, CardId::IceShield), 0));
    battle.EndPlayerTurn();
    CHECK_EQUAL(CountEnemyHp(battle), before - 6);
}

TEST(RhythmDrawsOnEverySecondAttack)
{
    UseEvenDice(true);
    std::vector<CardId> deck = Copies(CardId::Strike, 14);
    deck.push_back(CardId::BattleRhythm);
    bool tried = false;
    for (std::uint32_t seed = 1; seed <= 40 && !tried; seed++)
    {
        PlayerState player = MakePlayer(80, deck);
        Battle battle(player, {EnemyId::Axeman}, {}, seed);
        if (FindCard(battle, CardId::BattleRhythm) == -1)
        {
            continue;
        }
        tried = true;
        CHECK(battle.PlayCard(FindCard(battle, CardId::BattleRhythm), -1));
        CHECK(battle.PlayCard(FindCard(battle, CardId::Strike), 0));
        CHECK(battle.PlayCard(FindCard(battle, CardId::Strike), 0));
        int kept = static_cast<int>(battle.GetDeck().GetHand().size());
        battle.EndPlayerTurn();
        CHECK_EQUAL(static_cast<int>(battle.GetDeck().GetHand().size()), kept + 2 + 1);
    }
    CHECK(tried);
}

TEST(CindersHurtAnEnemyForEachExhaustedCard)
{
    UseEvenDice(true);
    std::vector<CardId> deck = Copies(CardId::Surge, 4);
    deck.push_back(CardId::BurningPages);
    PlayerState player = MakePlayer(80, deck);
    Battle battle(player, {EnemyId::Orc, EnemyId::Orc}, {}, 1);
    CHECK(battle.PlayCard(FindCard(battle, CardId::BurningPages), -1));
    int before = CountEnemyHp(battle);
    int damage = GetCard(CardId::BurningPages).effects[0].value;
    CHECK(battle.PlayCard(FindCard(battle, CardId::Surge), -1));
    CHECK(battle.PlayCard(FindCard(battle, CardId::Surge), -1));
    CHECK_EQUAL(CountEnemyHp(battle), before);
    battle.EndPlayerTurn();
    CHECK_EQUAL(CountEnemyHp(battle), before - damage * 2);
}

static int GetThornStrikeDamage(bool armor)
{
    std::vector<CardId> deck = {CardId::ThornStrike, CardId::ThornStrike, CardId::SpikedArmor, CardId::Defend, CardId::Defend};
    PlayerState player = MakeTeam(80, deck, {CharacterId::Archer, CharacterId::Archer, CharacterId::Knight});
    Battle battle(player, {EnemyId::Axeman}, {}, 1);
    if (armor)
    {
        CHECK(battle.PlayCard(FindCard(battle, CardId::SpikedArmor), -1));
    }
    CHECK(PlayFree(battle, CardId::ThornStrike, 0));
    battle.EndPlayerTurn();
    return GetEnemyMaxHp(EnemyId::Axeman) - battle.GetEnemies()[0].hp;
}

TEST(ThornStrikeHitsAgainWithYourThorns)
{
    UseEvenDice(true);
    int damage = GetCard(CardId::ThornStrike).effects[0].value;
    int thorns = GetCard(CardId::SpikedArmor).effects[0].value;
    CHECK_EQUAL(GetThornStrikeDamage(false), damage);
    CHECK_EQUAL(GetThornStrikeDamage(true), damage + thorns);
}

TEST(LastArrowGrowsWithEveryAttackThisTurn)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, {CardId::LastArrow, CardId::QuickShot, CardId::QuickShot, CardId::Dodge, CardId::Dodge});
    Battle battle(player, {EnemyId::Axeman}, {}, 1);
    CHECK(PlayFree(battle, CardId::LastArrow, 0));
    CHECK(battle.PlayCard(FindCard(battle, CardId::QuickShot), 0, 0, 0));
    CHECK(battle.PlayCard(FindCard(battle, CardId::QuickShot), 0, 0, 1));
    battle.EndPlayerTurn();
    int quick = GetCard(CardId::QuickShot).effects[0].value;
    int last = GetCard(CardId::LastArrow).effects[0].value;
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Axeman) - quick * 2 - last * 3);
}

TEST(VenomBurstTriggersThePoisonAndKeepsIt)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, {CardId::VenomBurst, CardId::Venom, CardId::Dodge, CardId::Dodge, CardId::Dodge});
    Battle battle(player, {EnemyId::Axeman}, {}, 1);
    int venom = GetCard(CardId::Venom).effects[0].value;
    int burst = GetCard(CardId::VenomBurst).effects[0].value;
    CHECK(battle.PlayCard(FindCard(battle, CardId::VenomBurst), 0));
    CHECK(PlayFree(battle, CardId::Venom, 0));
    battle.EndPlayerTurn();
    int hit = GetCard(CardId::Venom).effects[1].value;
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Axeman) - burst - hit - venom - burst);
    CHECK_EQUAL(battle.GetStatuses(0).poison, venom + burst - 1);
}

TEST(ToxicTipsAddPoisonForEveryHit)
{
    UseEvenDice(true);
    std::vector<CardId> deck = {CardId::ToxicTips, CardId::Shoot, CardId::Dodge, CardId::Dodge, CardId::Dodge};
    PlayerState player = MakeTeam(80, deck, {CharacterId::Knight, CharacterId::Knight, CharacterId::Archer});
    Battle battle(player, {EnemyId::Axeman}, {}, 1);
    CHECK(battle.PlayCard(FindCard(battle, CardId::ToxicTips), -1));
    CHECK(PlayFree(battle, CardId::Shoot, 0));
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetStatuses(0).poison, 3 - 1);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Axeman) - 4 - 3 - 3 - 3);
}

TEST(WildfireSpreadsBurnToTheOtherEnemies)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, {CardId::Wildfire, CardId::Ignite, CardId::IceShield, CardId::IceShield, CardId::IceShield});
    Battle battle(player, {EnemyId::Axeman, EnemyId::Axeman}, {}, 1);
    int burn = GetCard(CardId::Ignite).effects[0].value + GetCard(CardId::Wildfire).effects[0].value;
    CHECK(battle.PlayCard(FindCard(battle, CardId::Ignite), 0, 0, 0));
    CHECK(battle.PlayCard(FindCard(battle, CardId::Wildfire), 0, 0, 1));
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[1].hp, GetEnemyMaxHp(EnemyId::Axeman) - burn);
    CHECK_EQUAL(battle.GetStatuses(0).burn, burn / 2);
    CHECK_EQUAL(battle.GetStatuses(1).burn, burn / 2);
}

TEST(SmolderBurnsEveryEnemyAtTheStartOfEachTurn)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, {CardId::Smolder, CardId::IceShield, CardId::IceShield, CardId::IceShield, CardId::IceShield});
    Battle battle(player, {EnemyId::Orc, EnemyId::Orc}, {}, 1);
    CHECK(battle.PlayCard(FindCard(battle, CardId::Smolder), -1));
    CHECK_EQUAL(battle.GetStatuses(0).burn, 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetStatuses(0).burn, GetCard(CardId::Smolder).effects[0].value);
    CHECK_EQUAL(battle.GetStatuses(1).burn, GetCard(CardId::Smolder).effects[0].value);
}

TEST(BattlePlansCannotDrawEachOtherForever)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::BattlePlan, 6));
    Battle battle(player, {EnemyId::Orc}, {}, 1);
    int played = 0;
    while (played < 20 && battle.PlayCard(0, -1))
    {
        played++;
    }
    CHECK_EQUAL(played, 6);
}

TEST(HardModeMakesEnemiesTougher)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle normal(player, {EnemyId::Orc}, {}, 1, BattleRule::None, true);
    CHECK_EQUAL(normal.GetEnemies()[0].maxHp, (GetEnemyMaxHp(EnemyId::Orc) * Battle::hardEnemyHpPercent + 99) / 100);
    CHECK_EQUAL(normal.GetEnemies()[0].hp, normal.GetEnemies()[0].maxHp);
    CHECK_EQUAL(normal.GetEnemies()[0].status.strength, 0);
    Battle boss(player, {EnemyId::Werebear}, {}, 1, BattleRule::None, true);
    CHECK_EQUAL(boss.GetEnemies()[0].maxHp, (GetEnemyMaxHp(EnemyId::Werebear) * Battle::hardBossHpPercent + 99) / 100);
    CHECK_EQUAL(boss.GetEnemies()[0].status.strength, 1);
}

TEST(CardsStillDrawWhenTheHandIsFull)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::BattlePlan, 30));
    Battle battle(player, {EnemyId::Orc}, {}, 1);
    while (static_cast<int>(battle.GetDeck().GetHand().size()) < maxHandSize)
    {
        CHECK(battle.PlayCard(0, -1));
    }
    CHECK(battle.PlayCard(0, -1));
    CHECK_EQUAL(static_cast<int>(battle.GetDeck().GetHand().size()), maxHandSize);
}

TEST(DetonateHitsForTheBurnOnTheTarget)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, {CardId::Ignite, CardId::Detonate, CardId::IceShield, CardId::IceShield, CardId::IceShield});
    Battle battle(player, {EnemyId::Axeman}, {}, 1);
    int burn = GetCard(CardId::Ignite).effects[0].value;
    CHECK(battle.PlayCard(FindCard(battle, CardId::Ignite), 0, 0, 0));
    CHECK(PlayFree(battle, CardId::Detonate, 0));
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Axeman) - burn - burn);
    CHECK_EQUAL(battle.GetEnemies()[0].status.burn, burn / 2);
}

TEST(BattleEventsDescribeWhatHappened)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    battle.TakeEvents();
    battle.PlayCard(0, 0);
    CHECK_EQUAL(battle.TakeEvents().size(), 0u);
    battle.EndPlayerTurn();
    std::vector<BattleEvent> events = battle.TakeEvents();
    CHECK(events.size() >= 3u);
    CHECK(events[0].type == BattleEventType::CardStart);
    CHECK(events[1].type == BattleEventType::Clash);
    CHECK_EQUAL(events[1].value, 6);
    CHECK_EQUAL(events[1].otherRoll, 4);
    CHECK(events[2].type == BattleEventType::Damage);
    CHECK_EQUAL(events[2].value, 6);
    CHECK_EQUAL(battle.TakeEvents().size(), 0u);
}

TEST(PoisonHurtsAtTheEndOfTheTurnAndFadesByOne)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::PoisonArrow, 10));
    Battle battle(player, {EnemyId::Axeman}, {}, 1);
    CHECK(PlayFree(battle, CardId::PoisonArrow, 0));
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Axeman) - 6 - 4);
    CHECK_EQUAL(battle.GetEnemies()[0].status.poison, 3);
}

TEST(BurnHurtsAtTheEndOfTheTurnAndIsThenHalved)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Ignite, 10));
    Battle battle(player, {EnemyId::Axeman}, {}, 1);
    CHECK(PlayFree(battle, CardId::Ignite, 0));
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Axeman) - 3 - 7);
    CHECK_EQUAL(battle.GetEnemies()[0].status.burn, 3);
}

TEST(PoisonKillsAtTheEndOfTheTurnAfterTheEnemyActed)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Venom, 10));
    Battle battle(player, {EnemyId::Bat}, {}, 1);
    CHECK(battle.PlayCard(0, 0));
    CHECK(battle.PlayCard(0, 0));
    CHECK(battle.PlayCard(0, 0));
    CHECK(battle.GetResult() == BattleResult::InProgress);
    battle.EndPlayerTurn();
    CHECK(battle.GetResult() == BattleResult::Won);
    CHECK(GetHp(player) < 80);
}

TEST(ThornsHurtTheAttackerForEveryHit)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(80, Copies(CardId::SpikedArmor, 10), {CharacterId::Knight});
    Battle battle(player, {EnemyId::Orc}, {}, 1);
    CHECK(battle.PlayCard(0, -1));
    CHECK_EQUAL(battle.GetStatuses(playerActor).thorns, 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetStatuses(playerActor).thorns, 3);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Orc) - 3 * 2);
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
                won = event.value >= event.otherRoll;
            }
        }
        int dealt = hpBefore - battle.GetEnemies()[0].hp;
        DiceRange range = GetDiceRange(won ? 7 : 4);
        CHECK(dealt >= range.low && dealt <= range.high);
        boosted += won && dealt > 6 ? 1 : 0;
    }
    CHECK(boosted > 0);
}

TEST(DeadlyPoisonDoublesThePoisonFromEarlierTurns)
{
    UseEvenDice(true);
    std::vector<CardId> deck = Copies(CardId::PoisonArrow, 5);
    std::vector<CardId> more = Copies(CardId::DeadlyPoison, 5);
    deck.insert(deck.end(), more.begin(), more.end());
    PlayerState player = MakePlayer(80, deck);
    Battle battle(player, {EnemyId::Axeman}, {}, 3);
    CHECK(PlayFree(battle, CardId::PoisonArrow, 0));
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].status.poison, 3);
    CHECK(battle.PlayCard(FindCard(battle, CardId::DeadlyPoison), 0));
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].status.poison, 3 * 2 - 1);
}

TEST(SlimeSplitsIntoTwoSmallSlimesWhenItDies)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::RecklessBlow, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    CHECK_EQUAL(battle.GetEnemySlots(), Battle::maxEnemies);
    battle.PlayCard(0, 0);
    battle.PlayCard(0, 0);
    battle.EndPlayerTurn();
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
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Sweep, 10));
    Battle battle(player, {EnemyId::SmallSlime, EnemyId::SmallSlime}, {}, 1);
    battle.PlayCard(0, -1);
    battle.EndPlayerTurn();
    CHECK(battle.GetResult() == BattleResult::Won);
}

TEST(SplitChildrenDoNotActOnTheTurnTheyAppear)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::RecklessBlow, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    int cost = GetCard(CardId::RecklessBlow).effects[0].value * 2;
    battle.PlayCard(0, 0);
    battle.PlayCard(0, 0);
    battle.EndPlayerTurn();
    CHECK(battle.GetEnemies()[0].id == EnemyId::SmallSlime);
    CHECK_EQUAL(GetHp(player), 80 - cost);
    CHECK(GetShownDamage(battle) > 0);
    battle.EndPlayerTurn();
    CHECK(GetHp(player) < 80 - cost);
}

TEST(TwoSlimesSplitIntoFourSmallSlimes)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(200, Copies(CardId::RecklessBlow, 10));
    Battle battle(player, {EnemyId::Slime, EnemyId::Slime}, {}, 1);
    CHECK_EQUAL(battle.GetEnemySlots(), 4);
    CHECK(battle.PlayCard(0, 0));
    CHECK(battle.PlayCard(0, 1));
    battle.EndPlayerTurn();
    CHECK(battle.PlayCard(0, 0));
    CHECK(battle.PlayCard(0, 1));
    battle.EndPlayerTurn();
    CHECK_EQUAL(static_cast<int>(battle.GetEnemies().size()), 4);
    for (const Enemy &enemy : battle.GetEnemies())
    {
        CHECK(enemy.id == EnemyId::SmallSlime);
        CHECK(enemy.hp > 0);
    }
}

static bool HasSkill(const Enemy &enemy, IntentType type)
{
    for (int slot = 0; slot < CountSkills(enemy); slot++)
    {
        if (GetSkill(enemy, slot).type == type)
        {
            return true;
        }
    }
    return false;
}

TEST(GuardianHealsEveryEnemy)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(500, Copies(CardId::Cleave, 10));
    Battle battle(player, {EnemyId::Guardian, EnemyId::Skeleton}, {}, 1);
    for (int i = 0; i < 12 && !HasSkill(battle.GetEnemies()[0], IntentType::HealAll); i++)
    {
        battle.EndPlayerTurn();
    }
    CHECK(HasSkill(battle.GetEnemies()[0], IntentType::HealAll));
    CHECK(battle.PlayCard(0, -1));
    battle.TakeEvents();
    battle.EndPlayerTurn();
    int heals = 0;
    for (const BattleEvent &event : battle.TakeEvents())
    {
        heals += event.type == BattleEventType::Heal && event.source == 0 && event.value > 0 ? 1 : 0;
    }
    CHECK_EQUAL(heals, 2);
}

TEST(XCostCardRepeatsOnceForEachEnergy)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::GroundSlam, 10));
    Battle battle(player, {EnemyId::Axeman}, {}, 1);
    int die = GetCard(CardId::GroundSlam).effects[0].value;
    CHECK(die > battle.GetEnemies()[0].intent.die);
    CHECK(battle.PlayCard(0, -1));
    CHECK_EQUAL(battle.GetEnergy(), 0);
    CHECK_EQUAL(battle.GetPlan()[0].repeats, Battle::startingEnergy);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Axeman) - die * 3);
}

TEST(RefillQuiverAddsQuickShotsToTheHand)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::RefillQuiver, 10));
    Battle battle(player, {EnemyId::Brute}, {}, 1);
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
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, {});
    for (int i = 0; i < 10; i++)
    {
        player.masterDeck.push_back({CardId::Strike, true});
    }
    Battle battle(player, {EnemyId::Axeman}, {}, 1);
    CHECK(PlayFree(battle, CardId::Strike, 0));
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, GetEnemyMaxHp(EnemyId::Axeman) - 14);
}

TEST(ArenaNoSkillsRuleBlocksSkillCardsWithoutGuardDice)
{
    UseEvenDice(true);
    PlayerState healer = MakePlayer(80, Copies(CardId::Bandage, 10));
    Battle skills(healer, {EnemyId::Brute}, {}, 1, BattleRule::NoSkills);
    CHECK(!skills.CanPlayCard(0, -1));
    CHECK(!skills.PlayCard(0, -1));
    CHECK_EQUAL(skills.GetEnergy(), 3);
    PlayerState defender = MakePlayer(80, Copies(CardId::Defend, 10));
    Battle guards(defender, {EnemyId::Brute}, {}, 1, BattleRule::NoSkills);
    CHECK(guards.PlayCard(0, 0));
    PlayerState attacker = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle attacks(attacker, {EnemyId::Brute}, {}, 1, BattleRule::NoSkills);
    CHECK(attacks.PlayCard(0, 0));
    Battle normal(healer, {EnemyId::Brute}, {}, 1);
    CHECK(normal.PlayCard(0, -1));
}

TEST(ArenaStrongEnemiesRuleGivesEveryEnemyStrength)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Bat, EnemyId::Bat}, {}, 1, BattleRule::StrongEnemies);
    CHECK_EQUAL(battle.GetEnemies()[0].status.strength, Battle::strongEnemyStrength);
    CHECK_EQUAL(battle.GetEnemies()[1].status.strength, Battle::strongEnemyStrength);

    Battle normal(player, {EnemyId::Bat}, {}, 1);
    CHECK_EQUAL(normal.GetEnemies()[0].status.strength, 0);
}

TEST(CopiesOfAnEnemyOpenWithDifferentMoves)
{
    UseEvenDice(true);
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Bat, EnemyId::Bat, EnemyId::Bat}, {}, 1);
    const std::vector<Enemy> &bats = battle.GetEnemies();
    CHECK(bats[0].intent.type != bats[1].intent.type);
    CHECK(bats[1].intent.type != bats[2].intent.type);

    Battle axes(player, {EnemyId::Axeman, EnemyId::Axeman}, {}, 1);
    CHECK(axes.GetEnemies()[0].intent.type == IntentType::Charge);
    CHECK(axes.GetEnemies()[1].intent.type == IntentType::Debuff);
}
