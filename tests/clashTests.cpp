#include <algorithm>
#include "testing.h"
#include "testHelpers.h"
#include "characters/characterDatabase.h"
#include "cards/cardDatabase.h"
#include "combat/clash.h"
#include "combat/enemies/enemyDatabase.h"

static bool FindClash(const std::vector<BattleEvent> &events, BattleEvent &found)
{
    for (const BattleEvent &event : events)
    {
        if (event.type == BattleEventType::Clash)
        {
            found = event;
            return true;
        }
    }
    return false;
}

static int GetHpAfterCards(const std::vector<BattleEvent> &events, int hp)
{
    bool started = false;
    int lost = 0;
    for (const BattleEvent &event : events)
    {
        started = started || event.type == BattleEventType::CardStart;
        if (started && event.type == BattleEventType::SkillStart)
        {
            break;
        }
        if (event.type == BattleEventType::Damage && IsHero(event.target))
        {
            lost += started ? event.value : 0;
        }
    }
    return hp - lost;
}

TEST(DiceRollFromHalfToOneAndAHalfOfTheDamage)
{
    DiceRange six = GetDiceRange(6);
    CHECK_EQUAL(six.low, 3);
    CHECK_EQUAL(six.high, 9);
    DiceRange one = GetDiceRange(1);
    CHECK_EQUAL(one.low, 1);
    CHECK_EQUAL(one.high, 2);
    CHECK_EQUAL(GetDiceRange(0).high, 0);
}

TEST(WinPercentCountsOnlyHigherRolls)
{
    CHECK_EQUAL(GetWinPercent({5, 5}, {1, 4}), 100);
    CHECK_EQUAL(GetWinPercent({1, 4}, {5, 5}), 0);
    CHECK_EQUAL(GetWinPercent({3, 3}, {3, 3}), 0);
    CHECK_EQUAL(GetWinPercent({1, 2}, {1, 2}), 25);
}

TEST(DiceCardsWaitInThePlanAndCanBeTakenBack)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    int hpBefore = battle.GetEnemies()[0].hp;
    CHECK(PlayAny(battle, 0));
    CHECK_EQUAL(battle.GetPlan().size(), 1u);
    CHECK_EQUAL(battle.GetEnergy(), Battle::startingEnergy - GetCard(CardId::Strike).cost);
    CHECK_EQUAL(static_cast<int>(battle.GetDeck().GetHand().size()), Battle::handSize - 1);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, hpBefore);
    CHECK(battle.TakeBack(0));
    CHECK(battle.GetPlan().empty());
    CHECK_EQUAL(battle.GetEnergy(), Battle::startingEnergy);
    CHECK_EQUAL(static_cast<int>(battle.GetDeck().GetHand().size()), Battle::handSize);
    CHECK(!battle.TakeBack(0));
}

TEST(ClashWinnerDealsItsRollToTheLoser)
{
    int wins = 0;
    int losses = 0;
    for (std::uint32_t seed = 1; seed <= 80; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::QuickShot, 10));
        Battle battle(player, {EnemyId::Slime}, {}, seed);
        if (!battle.Meets(battle.PickHeroSlot(GetCard(battle.GetDeck().GetHand()[0]), 0, 0), 0, 0) || battle.GetEnemies()[0].intent.hits != 1)
        {
            continue;
        }
        int hpBefore = battle.GetEnemies()[0].hp;
        PlayAny(battle, 0);
        CHECK_EQUAL(battle.GetOpposedDice(0), 1);
        battle.TakeEvents();
        battle.EndPlayerTurn();
        std::vector<BattleEvent> events = battle.TakeEvents();
        int hpAfter = GetHpAfterCards(events, 80);
        BattleEvent clash;
        CHECK(FindClash(events, clash));
        CHECK_EQUAL(clash.hitsLeft, 0);
        if (clash.value > clash.otherRoll)
        {
            wins++;
            CHECK_EQUAL(battle.GetEnemies()[0].hp, hpBefore - clash.value);
            CHECK_EQUAL(hpAfter, 80);
        }
        else if (clash.value < clash.otherRoll)
        {
            losses++;
            CHECK_EQUAL(battle.GetEnemies()[0].hp, hpBefore);
            CHECK_EQUAL(hpAfter, 80 - clash.otherRoll);
        }
        else
        {
            CHECK_EQUAL(battle.GetEnemies()[0].hp, hpBefore);
            CHECK_EQUAL(hpAfter, 80);
        }
    }
    CHECK(wins > 0);
    CHECK(losses > 0);
}

TEST(EveryCardWaitsForTheEndOfTheTurn)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Ignite, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    CHECK(PlayAny(battle, 0));
    CHECK_EQUAL(battle.GetPlan().size(), 1u);
    CHECK_EQUAL(battle.GetEnemies()[0].status.burn, 0);
    CHECK_EQUAL(battle.GetPlannedStatus(0, StatusType::Burn), 7);
    battle.EndPlayerTurn();
    CHECK(battle.GetPlan().empty());
}

TEST(GuardDieOnAnAttackTakesItsRollOffTheHit)
{
    int guarded = 0;
    for (std::uint32_t seed = 1; seed <= 40; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
        Battle battle(player, {EnemyId::Slime}, {}, seed);
        if (!battle.CanClash(0) || battle.GetEnemies()[0].intent.hits != 1)
        {
            continue;
        }
        PlayAny(battle, 0);
        battle.TakeEvents();
        battle.EndPlayerTurn();
        std::vector<BattleEvent> events = battle.TakeEvents();
        int hpAfter = GetHpAfterCards(events, 80);
        for (const BattleEvent &event : events)
        {
            if (event.type == BattleEventType::Guard && event.slot == 0 && event.hitsLeft == 0)
            {
                guarded++;
                CHECK_EQUAL(80 - hpAfter, std::max(0, event.otherRoll - event.value));
            }
        }
    }
    CHECK(guarded > 0);
}

TEST(GuardDieOnAGuardingSkillIsWasted)
{
    for (std::uint32_t seed = 1; seed <= 20; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::Defend, 10));
        Battle battle(player, {EnemyId::Skeleton}, {}, seed);
        CHECK(HasGuardDie(battle.GetEnemies()[0].intent.type));
        PlayAny(battle, 0, 0);
        battle.TakeEvents();
        battle.EndPlayerTurn();
        for (const BattleEvent &event : battle.TakeEvents())
        {
            CHECK(event.type != BattleEventType::Guard || event.slot != 0);
        }
        CHECK(battle.GetHeldDice().empty());
        CHECK_EQUAL(battle.GetHeroBlock(0), 0);
    }
}

TEST(EvadeDieThatWinsStaysForTheNextHit)
{
    int stayed = 0;
    for (std::uint32_t seed = 1; seed <= 60; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::Dodge, 10));
        Battle battle(player, {EnemyId::Hellhound}, {}, seed);
        if (!battle.Meets(battle.PickHeroSlot(GetCard(battle.GetDeck().GetHand()[0]), 0, 0), 0, 0) || !HasAttackDice(battle.GetEnemies()[0].intent.type) || battle.GetEnemies()[0].intent.hits < 2)
        {
            continue;
        }
        PlayAny(battle, 0, 0);
        battle.TakeEvents();
        battle.EndPlayerTurn();
        int rolls = 0;
        bool firstWon = false;
        for (const BattleEvent &event : battle.TakeEvents())
        {
            if (event.type == BattleEventType::Guard && event.evade)
            {
                firstWon = rolls == 0 ? event.value > event.otherRoll : firstWon;
                rolls++;
            }
        }
        CHECK(rolls >= 1);
        CHECK_EQUAL(rolls > 1, firstWon);
        stayed += rolls > 1 ? 1 : 0;
    }
    CHECK(stayed > 0);
}

TEST(CounterDieFacesSkillsLeftAlone)
{
    int countered = 0;
    for (std::uint32_t seed = 1; seed <= 40; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::IronWall, 10));
        Battle battle(player, {EnemyId::Brute}, {}, seed);
        if (!CanPlayAny(battle, 0, 0))
        {
            continue;
        }
        PlayAny(battle, 0, 0);
        battle.TakeEvents();
        battle.EndPlayerTurn();
        for (const BattleEvent &event : battle.TakeEvents())
        {
            countered += event.type == BattleEventType::Clash && event.counter ? 1 : 0;
        }
        CHECK(battle.GetHeldDice().empty());
    }
    CHECK(countered > 0);
}

TEST(StoredGuardDieTakesItsRollOffAHitLeftAlone)
{
    int guarded = 0;
    for (std::uint32_t seed = 1; seed <= 20; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
        Battle battle(player, {EnemyId::Brute}, {RelicId::OakShield}, seed);
        battle.TakeEvents();
        battle.EndPlayerTurn();
        int hpBefore = 80;
        for (const BattleEvent &event : battle.TakeEvents())
        {
            if (event.type == BattleEventType::Guard && event.hitsLeft == -1)
            {
                guarded++;
            }
            if (event.type == BattleEventType::Damage && event.target == playerActor)
            {
                hpBefore = event.hpAfter;
            }
        }
        CHECK(hpBefore <= 80);
    }
    CHECK(guarded > 0);
}

TEST(EnemyHitsDealTheirRoll)
{
    bool varied = false;
    for (std::uint32_t seed = 1; seed <= 40; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::Ignite, 10));
        Battle battle(player, {EnemyId::Slime, EnemyId::Slime, EnemyId::Slime}, {}, seed);
        int low = 0;
        int high = 0;
        for (int i = 0; i < 3; i++)
        {
            CHECK_EQUAL(CountSkills(battle.GetEnemies()[i]), 1);
            DiceRange range = battle.GetEnemyDice(i);
            low += range.low;
            high += range.high;
        }
        battle.EndPlayerTurn();
        int lost = 80 - GetHp(battle.GetPlayer());
        CHECK(lost >= low);
        CHECK(lost <= high);
        varied = varied || lost != (low + high) / 2;
    }
    CHECK(varied);
}

static int CountClashes(const std::vector<BattleEvent> &events)
{
    int count = 0;
    for (const BattleEvent &event : events)
    {
        count += event.type == BattleEventType::Clash ? 1 : 0;
    }
    return count;
}

TEST(OnlyOneCardClashesWithASkill)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    CHECK_EQUAL(CountSkills(battle.GetEnemies()[0]), 2);
    int aim = battle.GetEnemies()[0].intent.aim;
    CHECK(!battle.HasDuel(0, 0));
    CHECK(PlayAny(battle, 0, 0, aim));
    CHECK(battle.HasDuel(0, 0));
    CHECK(!battle.HasDuel(0, 1));
    CHECK_EQUAL(battle.GetPlan()[0].heroSlot, aim);
    CHECK_EQUAL(battle.GetClasher(0, 0), 0);
    CHECK(!CanPlayAny(battle, 0, 2));
    CHECK(PlayAny(battle, 0, 0));
    CHECK_EQUAL(battle.GetPlan().size(), 2u);
    int clasher = battle.GetClasher(0, 0);
    CHECK(clasher != -1);
    int hero = clasher != -1 ? battle.GetPlan()[clasher].heroSlot : aim;
    CHECK(battle.TakeBack(clasher));
    CHECK(PlayAny(battle, 0, 0, hero));
    battle.TakeEvents();
    battle.EndPlayerTurn();
    CHECK(CountClashes(battle.TakeEvents()) >= 1);
}

TEST(BossUsesThreeSkillsAndACrowdUsesOneEach)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle boss(player, {EnemyId::Werebear}, {}, 1);
    CHECK_EQUAL(CountSkills(boss.GetEnemies()[0]), 3);
    Battle crowd(player, {EnemyId::Bat, EnemyId::Bat, EnemyId::Bat}, {}, 1);
    for (const Enemy &enemy : crowd.GetEnemies())
    {
        CHECK_EQUAL(CountSkills(enemy), 1);
    }
    Battle pair(player, {EnemyId::Bat, EnemyId::Bat}, {}, 1);
    CHECK_EQUAL(CountSkills(pair.GetEnemies()[0]) + CountSkills(pair.GetEnemies()[1]), Battle::skillsPerTurn);
}

TEST(EveryEnemySkillActsInTheEnemyTurn)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
    Battle battle(player, {EnemyId::Werebear}, {}, 1);
    battle.EndPlayerTurn();
    int started = 0;
    for (const BattleEvent &event : battle.TakeEvents())
    {
        started += event.type == BattleEventType::SkillStart ? 1 : 0;
    }
    CHECK_EQUAL(started, 3);
}

TEST(EveryCardNeedsASkill)
{
    PlayerState player = MakePlayer(80, {CardId::Strike, CardId::Cleave, CardId::Defend, CardId::Defend, CardId::BattleCry});
    Battle battle(player, {EnemyId::Slime, EnemyId::Slime}, {}, 1);
    CHECK(battle.CanPlayCard(FindCard(battle, CardId::Cleave), -1));
    CHECK(!battle.CanPlayCard(FindCard(battle, CardId::Defend), -1));
    CHECK(battle.PlayCard(FindCard(battle, CardId::Strike), 1, 0));
    CHECK(battle.CanPlayCard(FindCard(battle, CardId::Defend), 1, 0));
    CHECK(battle.PlayCard(FindCard(battle, CardId::Defend), 1, 1));
    CHECK(battle.CanPlayCard(FindCard(battle, CardId::Cleave), -1));
    CHECK(!battle.CanPlayCard(FindCard(battle, CardId::BattleCry), -1));
    CHECK(battle.PlayCard(FindCard(battle, CardId::BattleCry), 0, 0));
    CHECK(battle.HasDuel(0, 0));
}

TEST(ArenaNoSkillsRuleStillAllowsAttackCards)
{
    PlayerState player = MakePlayer(80, {CardId::Strike, CardId::Defend, CardId::Defend, CardId::Bandage, CardId::Bandage});
    Battle battle(player, {EnemyId::Brute}, {}, 1, BattleRule::NoSkills);
    CHECK(!battle.CanPlayCard(FindCard(battle, CardId::Defend), 0, 0));
    CHECK(!battle.CanPlayCard(FindCard(battle, CardId::Bandage), 0, 0));
    CHECK(battle.PlayCard(FindCard(battle, CardId::Strike), 0, 0));
}

TEST(EnemyGuardDieStopsTheHitUnlessYourDieIsHigher)
{
    for (std::uint32_t seed = 1; seed <= 20; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::Spark, 10));
        Battle battle(player, {EnemyId::Skeleton}, {}, seed);
        CHECK(HasGuardDie(battle.GetEnemies()[0].intent.type));
        if (!battle.Meets(battle.PickHeroSlot(GetCard(battle.GetDeck().GetHand()[0]), 0, 0), 0, 0))
        {
            continue;
        }
        int hpBefore = battle.GetEnemies()[0].hp;
        PlayAny(battle, 0);
        battle.TakeEvents();
        battle.EndPlayerTurn();
        BattleEvent clash;
        CHECK(FindClash(battle.TakeEvents(), clash));
        CHECK(clash.guarded);
        CHECK_EQUAL(hpBefore - battle.GetEnemies()[0].hp, clash.value > clash.otherRoll ? clash.value : 0);
    }
}

TEST(EveryEnemySkillHasADie)
{
    for (int i = 0; i < enemyTypeCount; i++)
    {
        for (const Intent &move : GetEnemyDefinition(static_cast<EnemyId>(i)).moves)
        {
            CHECK(move.type == IntentType::Explode || GetDieBase(move) > 0);
            CHECK(move.type == IntentType::Explode || HasAttackDice(move.type) || HasGuardDie(move.type));
        }
    }
}

TEST(HandIsKeptAndOneCardIsDrawnEachTurn)
{
    PlayerState player = MakePlayer(200, Copies(CardId::Spark, 30));
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    CHECK_EQUAL(static_cast<int>(battle.GetDeck(0).GetHand().size()), Battle::handSize);
    CHECK(PlayAny(battle, 0, 0, 0));
    battle.EndPlayerTurn();
    CHECK_EQUAL(static_cast<int>(battle.GetDeck(0).GetHand().size()), Battle::handSize - 1 + Battle::drawPerTurn);
    for (int turn = 0; turn < Battle::maxHand; turn++)
    {
        battle.EndPlayerTurn();
    }
    CHECK_EQUAL(static_cast<int>(battle.GetDeck(0).GetHand().size()), Battle::maxHand);
}

TEST(EnergyComesBackOnePerTurnUpToTheMax)
{
    PlayerState player = MakePlayer(200, Copies(CardId::Volley, 20));
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    CHECK_EQUAL(battle.GetEnergy(0), Battle::startingEnergy);
    CHECK(PlayAny(battle, 0, 0, 0));
    CHECK_EQUAL(battle.GetEnergy(0), 0);
    for (int turn = 1; turn <= Battle::startingEnergy + 1; turn++)
    {
        battle.EndPlayerTurn();
        CHECK_EQUAL(battle.GetEnergy(0), std::min(turn * Battle::lightRegen, Battle::startingEnergy));
    }
}

TEST(HeroSpeedsStayInTheirCharacterRange)
{
    for (std::uint32_t seed = 1; seed <= 40; seed++)
    {
        PlayerState player = MakePlayer(80, {CardId::Strike, CardId::Shoot, CardId::Spark});
        Battle battle(player, {EnemyId::Orc}, {}, seed);
        for (int i = 0; i < battle.GetHeroCount(); i++)
        {
            const CharacterDefinition &hero = GetCharacter(player.heroes[i].character);
            CHECK(battle.GetHeroSpeeds()[i] >= hero.speedLow && battle.GetHeroSpeeds()[i] <= hero.speedHigh);
        }
        CHECK(battle.GetEnemies()[0].intent.speed <= Battle::enemySpeedHigh);
    }
}

TEST(SlotClashesWhenAimedAtOrFaster)
{
    int oneSided = 0;
    int aimed = 0;
    int stolen = 0;
    for (std::uint32_t seed = 1; seed <= 80; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::Spark, 10));
        Battle battle(player, {EnemyId::Orc}, {}, seed);
        CHECK_EQUAL(battle.GetHeroSpeeds().size(), static_cast<std::size_t>(Battle::speedSlots));
        const Intent skill = battle.GetEnemies()[0].intent;
        CHECK(skill.aim >= 0 && skill.aim < Battle::speedSlots);
        int slot = static_cast<int>(seed % Battle::speedSlots);
        bool faster = battle.GetHeroSpeeds()[slot] > skill.speed;
        bool meets = slot == skill.aim || faster;
        CHECK_EQUAL(battle.Meets(slot, 0, 0), meets);
        int hpBefore = battle.GetEnemies()[0].hp;
        CHECK(PlayAny(battle, 0, 0, slot));
        CHECK(!battle.IsHeroSlotFree(slot));
        CHECK_EQUAL(battle.WillClash(0, 0), meets);
        battle.TakeEvents();
        battle.EndPlayerTurn();
        int clashes = 0;
        for (const BattleEvent &event : battle.TakeEvents())
        {
            clashes += event.type == BattleEventType::Clash && event.slot == 0 && event.hitsLeft >= 0 ? 1 : 0;
        }
        CHECK_EQUAL(clashes > 0, meets);
        if (!meets)
        {
            CHECK(battle.GetEnemies()[0].hp < hpBefore);
            oneSided++;
        }
        aimed += slot == skill.aim && !faster ? 1 : 0;
        stolen += slot != skill.aim && faster ? 1 : 0;
    }
    CHECK(oneSided > 0);
    CHECK(aimed > 0);
    CHECK(stolen > 0);
}

static int GetSlotByRank(const Battle &battle, int rank)
{
    std::vector<int> order;
    for (int i = 0; i < battle.GetHeroCount(); i++)
    {
        order.push_back(i);
    }
    const std::vector<int> &speeds = battle.GetHeroSpeeds();
    std::sort(order.begin(), order.end(), [&speeds](int a, int b) { return speeds[a] > speeds[b]; });
    bool tied = speeds[order[0]] == speeds[order[1]] || speeds[order[1]] == speeds[order[2]];
    return tied ? -1 : order[rank];
}

static int GetBestHit(CardId card, int rank)
{
    int best = 0;
    for (std::uint32_t seed = 1; seed <= 80; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(card, 10));
        Battle battle(player, {EnemyId::Orc}, {}, seed);
        int slot = GetSlotByRank(battle, rank);
        if (slot == -1)
        {
            continue;
        }
        int hpBefore = battle.GetEnemies()[0].hp;
        PlayAny(battle, 0, 0, slot);
        battle.EndPlayerTurn();
        best = std::max(best, hpBefore - battle.GetEnemies()[0].hp);
    }
    return best;
}

TEST(SlotBoostsNeedTheRightSlot)
{
    int last = Battle::speedSlots - 1;
    CHECK(GetBestHit(CardId::ArcaneBolt, 0) > GetBestHit(CardId::ArcaneBolt, last));
    CHECK(GetBestHit(CardId::Fireball, last) > GetBestHit(CardId::Fireball, 0));
    CHECK_EQUAL(GetBestHit(CardId::ArcaneBolt, 1), GetBestHit(CardId::ArcaneBolt, last));
}

TEST(TurnRunsFromTheFastestToTheSlowest)
{
    int enemyFirst = 0;
    int heroFirst = 0;
    for (std::uint32_t seed = 1; seed <= 60; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::Spark, 10));
        Battle battle(player, {EnemyId::Orc}, {}, seed);
        const Intent skill = GetSkill(battle.GetEnemies()[0], 1);
        int slot = Battle::speedSlots - 1;
        if (battle.Meets(slot, 0, 0) || !HasAttackDice(skill.type))
        {
            continue;
        }
        int mine = battle.GetHeroSpeeds()[slot];
        CHECK(PlayAny(battle, 0, 0, slot));
        battle.TakeEvents();
        battle.EndPlayerTurn();
        int cardAt = -1;
        int skillAt = -1;
        std::vector<BattleEvent> events = battle.TakeEvents();
        for (int i = 0; i < static_cast<int>(events.size()); i++)
        {
            if (events[i].type == BattleEventType::CardStart && events[i].value == 0 && cardAt == -1)
            {
                cardAt = i;
            }
            if (events[i].type == BattleEventType::SkillStart && events[i].value == 1 && skillAt == -1)
            {
                skillAt = i;
            }
        }
        if (cardAt == -1 || skillAt == -1)
        {
            continue;
        }
        CHECK_EQUAL(skillAt < cardAt, skill.speed > mine);
        enemyFirst += skillAt < cardAt ? 1 : 0;
        heroFirst += skillAt > cardAt ? 1 : 0;
    }
    CHECK(enemyFirst > 0);
    CHECK(heroFirst > 0);
}

TEST(EmotionLevelRaisesMaxEnergyAndRefillsIt)
{
    PlayerState player = MakePlayer(500, Copies(CardId::Strike, 40));
    Battle battle(player, {EnemyId::ArmoredSkeleton}, {}, 3);
    CHECK_EQUAL(battle.GetEmotion(), 0);
    CHECK_EQUAL(battle.GetMaxEnergy(), 3);
    for (int turn = 0; turn < 12 && battle.GetEmotion() == 0 && !battle.IsOver(); turn++)
    {
        PlayAny(battle, 0, 0);
        PlayAny(battle, 0, 1);
        battle.EndPlayerTurn();
    }
    CHECK(battle.GetEmotion() >= 1);
    CHECK_EQUAL(battle.GetMaxEnergy(), 3 + battle.GetEmotion());
    CHECK_EQUAL(battle.GetEnergy(), battle.GetMaxEnergy());
}

TEST(XCardsRepeatAtMostThreeTimes)
{
    PlayerState player = MakeTeam(80, {CardId::Surge, CardId::Volley, CardId::Volley, CardId::Volley, CardId::Volley}, {CharacterId::Archer});
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    int full = battle.GetEnergy() + 2;
    CHECK(battle.PlayCard(FindCard(battle, CardId::Surge), 0, 0));
    CHECK_EQUAL(battle.GetEnergy(), full);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnergy(), full);
    CHECK(battle.PlayCard(FindCard(battle, CardId::Volley), 0, 0));
    CHECK_EQUAL(battle.GetEnergy(), full - Battle::maxRepeats);
    CHECK_EQUAL(battle.GetPlan().back().repeats, Battle::maxRepeats);
}

TEST(AngryEnemyGainsStrengthOncePerCard)
{
    for (std::uint32_t seed = 1; seed <= 10; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::Execute, 10));
        Battle battle(player, {EnemyId::Brute}, {}, seed);
        int anger = GetEnemyDefinition(EnemyId::Brute).anger;
        int buff = 0;
        for (int slot = 0; slot < CountSkills(battle.GetEnemies()[0]); slot++)
        {
            const Intent &skill = GetSkill(battle.GetEnemies()[0], slot);
            buff += skill.type == IntentType::Buff ? skill.value : 0;
        }
        CHECK(PlayAny(battle, 0, 0));
        battle.EndPlayerTurn();
        CHECK(battle.GetEnemies()[0].status.strength <= anger + buff);
    }
}

TEST(StrengthOnlyRaisesTheFirstDieOfACard)
{
    Statuses strong;
    strong.strength = 4;
    CHECK(DescribeEffects(GetCard(CardId::Execute), strong, Statuses{}).find("x2") != std::string::npos);
    CHECK(DescribeEffects(GetCard(CardId::Execute)).find("x3") != std::string::npos);
}

TEST(ExtraCardOnASkillHitsTheEnemyFreely)
{
    PlayerState player = MakePlayer(80, Copies(CardId::Spark, 10));
    Battle battle(player, {EnemyId::Orc}, {}, 1);
    CHECK_EQUAL(CountSkills(battle.GetEnemies()[0]), 2);
    CHECK(PlayAny(battle, 0, 0));
    CHECK(PlayAny(battle, 0, 0));
    CHECK(PlayAny(battle, 0, 0));
    CHECK_EQUAL(battle.GetPlan().size(), 3u);
    CHECK(!CanPlayAny(battle, 0, 0));
    int hpBefore = battle.GetEnemies()[0].hp;
    battle.TakeEvents();
    battle.EndPlayerTurn();
    int starts = 0;
    for (const BattleEvent &event : battle.TakeEvents())
    {
        starts += event.type == BattleEventType::CardStart && event.value < 3 ? 1 : 0;
    }
    CHECK_EQUAL(starts, 3);
    CHECK(battle.GetEnemies()[0].hp <= hpBefore - GetDiceRange(9).low);
}

TEST(OneEnemyNeverAimsTwoSkillsAtTheSameSlot)
{
    for (std::uint32_t seed = 1; seed <= 60; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
        Battle battle(player, {EnemyId::Warden}, {}, seed);
        const Enemy &enemy = battle.GetEnemies()[0];
        for (int slot = 0; slot < CountSkills(enemy); slot++)
        {
            for (int other = 0; other < slot; other++)
            {
                CHECK(GetSkill(enemy, slot).aim != GetSkill(enemy, other).aim);
            }
        }
    }
}

TEST(EnemySpeedStaysInsideItsOwnRange)
{
    for (std::uint32_t seed = 1; seed <= 40; seed++)
    {
        PlayerState player = MakePlayer(80, Copies(CardId::Strike, 10));
        Battle battle(player, {EnemyId::Bat, EnemyId::Slime}, {}, seed);
        for (int i = 0; i < 2; i++)
        {
            const EnemyDefinition &definition = GetEnemyDefinition(battle.GetEnemies()[i].id);
            for (int slot = 0; slot < CountSkills(battle.GetEnemies()[i]); slot++)
            {
                int speed = GetSkill(battle.GetEnemies()[i], slot).speed;
                CHECK(speed >= definition.speedLow && speed <= definition.speedHigh);
            }
        }
        CHECK(GetEnemyDefinition(EnemyId::Bat).speedLow > GetEnemyDefinition(EnemyId::Slime).speedLow);
    }
}
