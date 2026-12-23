#include <algorithm>
#include "testing.h"
#include "testHelpers.h"
#include "bot.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "events/eventDatabase.h"
#include "run/runRules.h"

static void MoveToRoomOfType(RunState &run, RoomType type)
{
    for (int id = 0; id < run.map.GetRoomCount(); id++)
    {
        if (run.map.GetRoom(id).type == type)
        {
            run.currentRoom = id;
            return;
        }
    }
}

static void WeakenFriends(RunState &run)
{
    for (int i = 1; i < static_cast<int>(run.player.heroes.size()); i++)
    {
        run.player.heroes[i].hp = 1;
    }
}

TEST(NewRunStartsWithTheWholeTeam)
{
    RunState run;
    StartTeamRun(run, 100);
    CHECK_EQUAL(static_cast<int>(run.player.heroes.size()), characterCount);
    std::size_t deckSize = 0;
    for (int i = 0; i < characterCount; i++)
    {
        const CharacterDefinition &character = GetCharacter(static_cast<CharacterId>(i));
        CHECK(run.player.heroes[i].character == character.id);
        CHECK_EQUAL(run.player.heroes[i].hp, character.maxHp);
        CHECK_EQUAL(run.player.heroes[i].maxHp, character.maxHp);
        CHECK(run.relics[i] == character.starterRelic);
        deckSize += character.startingDeck.size();
    }
    CHECK_EQUAL(run.player.masterDeck.size(), deckSize);
    CHECK_EQUAL(run.relics.size(), static_cast<std::size_t>(characterCount));
    CHECK_EQUAL(run.gold, startingGold);
    CHECK_EQUAL(run.currentRoom, run.map.GetStartRoom());
}

TEST(RestHealsButNotAboveMaxHp)
{
    RunState run;
    StartTeamRun(run, 100);
    run.player.heroes[0].hp = 10;
    RestAtFire(run);
    CHECK_EQUAL(run.player.heroes[0].hp, 10 + (run.player.heroes[0].maxHp * restHeal + 99) / 100);
    run.player.heroes[0].hp = run.player.heroes[0].maxHp - 3;
    RestAtFire(run);
    CHECK_EQUAL(run.player.heroes[0].hp, run.player.heroes[0].maxHp);
}

TEST(BattleRewardsGiveGoldAndThreeCards)
{
    RunState run;
    StartTeamRun(run, 100);
    MoveToRoomOfType(run, RoomType::Combat);
    GiveBattleRewards(run);
    CHECK(run.rewardGold >= minCombatGold && run.rewardGold <= maxCombatGold);
    CHECK_EQUAL(run.gold, startingGold + run.rewardGold);
    CHECK_EQUAL(run.rewardChoices.size(), static_cast<size_t>(rewardChoiceCount));
    CHECK(!run.hasRewardRelic);
}

TEST(HealingFlaskHealsAfterAWonBattle)
{
    RunState run;
    StartTeamRun(run, 100);
    MoveToRoomOfType(run, RoomType::Combat);
    run.player.heroes[0].hp = 30;
    run.player.heroes[1].hp = 0;
    GiveBattleRewards(run);
    CHECK_EQUAL(run.player.heroes[0].hp, 33);
    CHECK_EQUAL(run.player.heroes[1].hp, 4);
}

TEST(TakingARewardAddsOneCardToTheDeck)
{
    RunState run;
    StartTeamRun(run, 100);
    std::size_t before = run.player.masterDeck.size();
    run.rewardChoices = {CardId::ArcaneBolt, CardId::Snipe, CardId::Bulwark};
    AddRewardCard(run, 1);
    CHECK_EQUAL(run.player.masterDeck.size(), before + 1);
    CHECK(run.player.masterDeck.back().id == CardId::Snipe);
    CHECK(run.rewardChoices.empty());
    AddRewardCard(run, 0);
    CHECK_EQUAL(run.player.masterDeck.size(), before + 1);
}

TEST(ShopSellsEachItemOnceAndOnlyForEnoughGold)
{
    RunState run;
    StartTeamRun(run, 100);
    MoveToRoomOfType(run, RoomType::Shop);
    run.shop.cards = {CardId::ArcaneBolt, CardId::Execute};
    run.shop.cardSold = {false, false};
    run.shop.hasRelic = true;
    run.shop.relic = RelicId::OakShield;
    run.gold = 60;
    std::size_t deck = run.player.masterDeck.size();
    std::size_t relics = run.relics.size();

    BuyItem(run, 1);
    CHECK_EQUAL(run.gold, 60);
    BuyItem(run, 2);
    CHECK_EQUAL(run.relics.size(), relics);
    BuyItem(run, 0);
    CHECK_EQUAL(run.gold, 60 - GetCardPrice(CardId::ArcaneBolt));
    CHECK(run.shop.cardSold[0]);
    BuyItem(run, 0);
    CHECK_EQUAL(run.player.masterDeck.size(), deck + 1);

    run.gold = relicPrice;
    BuyItem(run, 2);
    CHECK_EQUAL(run.gold, 0);
    CHECK_EQUAL(run.relics.size(), relics + 1);
}

TEST(EventChoicesChangeTheRun)
{
    RunState run;
    StartTeamRun(run, 100);
    run.event = EventId::AbandonedCamp;
    ApplyEventChoice(run, 1);
    CHECK_EQUAL(run.gold, startingGold + 40);

    WeakenFriends(run);
    int startHp = run.player.heroes[0].maxHp;
    run.event = EventId::HiddenSpring;
    ApplyEventChoice(run, 1);
    CHECK_EQUAL(run.player.heroes[0].maxHp, startHp + 5);
    CHECK_EQUAL(run.player.heroes[0].hp, startHp + 5);

    run.event = EventId::OldShrine;
    ApplyEventChoice(run, 0);
    CHECK_EQUAL(run.player.heroes[0].hp, startHp - 7);
    CHECK_EQUAL(run.relics.size(), static_cast<std::size_t>(characterCount + 1));
}

TEST(EventsThatCostTooMuchHpCannotBeChosen)
{
    RunState run;
    StartTeamRun(run, 100);
    for (HeroState &hero : run.player.heroes)
    {
        hero.hp = 10;
    }
    run.event = EventId::CursedChest;
    CHECK(!CanChooseEvent(run, 0));
    CHECK(CanChooseEvent(run, 1));
    ApplyEventChoice(run, 0);
    CHECK_EQUAL(run.player.heroes[0].hp, 10);
    CHECK_EQUAL(run.gold, startingGold);

    run.player.heroes[0].hp = 11;
    CHECK(CanChooseEvent(run, 0));
    ApplyEventChoice(run, 0);
    CHECK_EQUAL(run.player.heroes[0].hp, 1);
    CHECK_EQUAL(run.gold, startingGold + 60);
}

TEST(TreasureGivesARelicOrGold)
{
    RunState run;
    StartTeamRun(run, 100);
    run.hasRewardRelic = true;
    run.rewardRelic = RelicId::Satchel;
    OpenTreasure(run);
    CHECK(run.relics.back() == RelicId::Satchel);

    run.hasRewardRelic = false;
    OpenTreasure(run);
    CHECK_EQUAL(run.gold, startingGold + noRelicGold);
}

static bool StartRunWithRoom(RunState &run, RoomType type)
{
    for (std::uint32_t seed = 1; seed <= 200; seed++)
    {
        StartTeamRun(run, seed);
        MoveToRoomOfType(run, type);
        if (run.map.GetRoom(run.currentRoom).type == type)
        {
            return true;
        }
    }
    return false;
}

TEST(DeckCardCanBeUpgradedOnlyOnce)
{
    RunState run;
    StartTeamRun(run, 100);
    CHECK(CanUpgradeDeckCard(run, 0));
    CHECK(UpgradeDeckCard(run, 0));
    CHECK(run.player.masterDeck[0].upgraded);
    CHECK(!CanUpgradeDeckCard(run, 0));
    CHECK(!UpgradeDeckCard(run, 0));
    CHECK(!UpgradeDeckCard(run, -1));
    CHECK(!UpgradeDeckCard(run, static_cast<int>(run.player.masterDeck.size())));
    CHECK(!run.player.masterDeck[1].upgraded);
}

TEST(ShrineBloodOfferCostsHpAndGivesARelic)
{
    RunState run;
    CHECK(StartRunWithRoom(run, RoomType::Shrine));
    RollRoomContents(run);
    CHECK(run.hasRewardRelic);
    WeakenFriends(run);
    int relicsBefore = static_cast<int>(run.relics.size());
    int hpBefore = run.player.heroes[0].hp;
    OfferBlood(run);
    CHECK_EQUAL(run.player.heroes[0].hp, hpBefore - shrineHpCost);
    CHECK_EQUAL(static_cast<int>(run.relics.size()), relicsBefore + 1);
    CHECK(!run.hasRewardRelic);
}

TEST(ShrineBloodOfferNeedsEnoughHp)
{
    RunState run;
    CHECK(StartRunWithRoom(run, RoomType::Shrine));
    RollRoomContents(run);
    for (HeroState &hero : run.player.heroes)
    {
        hero.hp = shrineHpCost;
    }
    int relicsBefore = static_cast<int>(run.relics.size());
    CHECK(!CanOfferBlood(run));
    OfferBlood(run);
    CHECK_EQUAL(run.player.heroes[0].hp, shrineHpCost);
    CHECK_EQUAL(static_cast<int>(run.relics.size()), relicsBefore);
}

TEST(ShrineCardOfferRemovesTheCardButKeepsAMinimumDeck)
{
    RunState run;
    CHECK(StartRunWithRoom(run, RoomType::Shrine));
    RollRoomContents(run);
    int deckBefore = static_cast<int>(run.player.masterDeck.size());
    int relicsBefore = static_cast<int>(run.relics.size());
    CHECK(OfferCard(run, 0));
    CHECK_EQUAL(static_cast<int>(run.player.masterDeck.size()), deckBefore - 1);
    CHECK_EQUAL(static_cast<int>(run.relics.size()), relicsBefore + 1);

    run.player.masterDeck.resize(minDeckSize);
    CHECK(!CanRemoveDeckCard(run));
    CHECK(!OfferCard(run, 0));
    CHECK_EQUAL(static_cast<int>(run.player.masterDeck.size()), minDeckSize);
}

TEST(ArenaGivesEliteRewardsAndBonusGold)
{
    RunState run;
    CHECK(StartRunWithRoom(run, RoomType::Arena));
    int relicsBefore = static_cast<int>(run.relics.size());
    GiveBattleRewards(run);
    CHECK(run.rewardGold >= minEliteGold + arenaBonusGold && run.rewardGold <= maxEliteGold + arenaBonusGold);
    CHECK_EQUAL(static_cast<int>(run.relics.size()), relicsBefore + 1);
}

TEST(BotRunsPassThroughEveryRoomType)
{
    std::vector<RoomType> wanted = {RoomType::Combat, RoomType::Elite, RoomType::Rest, RoomType::Shop, RoomType::Event,
                                    RoomType::Treasure, RoomType::Forge, RoomType::Shrine, RoomType::Arena, RoomType::Boss};
    std::vector<RoomType> seen;
    for (std::uint32_t seed = 1; seed <= 60; seed++)
    {
        RunReport report = PlayRun(seed);
        seen.insert(seen.end(), report.roomsVisited.begin(), report.roomsVisited.end());
    }
    for (RoomType type : wanted)
    {
        CHECK(std::find(seen.begin(), seen.end(), type) != seen.end());
    }
}

TEST(FullRunsAlwaysEndInVictoryOrDefeat)
{
    int wins = 0;
    int runs = 0;
    for (int character = 0; character < characterCount; character++)
    {
        for (std::uint32_t seed = 1; seed <= 100; seed++)
        {
            RunState run;
            RunReport report = PlayRun(seed, run);
            runs++;
            wins += report.won ? 1 : 0;
            CHECK(report.won == (GetTeamHp(run.player) > 0));
            CHECK(GetTeamHp(run.player) <= GetTeamMaxHp(run.player));
            CHECK(run.gold >= 0);
            CHECK(report.won == (run.map.GetRoom(run.currentRoom).type == RoomType::Boss && run.map.GetRoom(run.currentRoom).cleared));
            CHECK(!report.won || run.tower == towerCount - 1);
        }
    }
    CHECK(wins > runs * 30 / 100);
    CHECK(wins < runs * 90 / 100);
}

TEST(SameSeedGivesTheSameRun)
{
    RunState first;
    RunState second;
    RunReport a = PlayRun(4242, first);
    RunReport b = PlayRun(4242, second);
    CHECK(a.won == b.won);
    CHECK(a.hpAfterFloor == b.hpAfterFloor);
    CHECK(first.player.masterDeck == second.player.masterDeck);
    CHECK_EQUAL(first.gold, second.gold);
}

TEST(BeatingTheFirstBossOpensTheSecondTower)
{
    RunState run;
    StartTeamRun(run, 42);
    run.player.heroes[0].hp = 10;
    CHECK(!IsLastTower(run));
    EnterNextTower(run);
    CHECK_EQUAL(run.tower, 1);
    CHECK(!IsLastTower(run));
    CHECK_EQUAL(run.player.heroes[0].hp, run.player.heroes[0].maxHp);
    EnterNextTower(run);
    CHECK_EQUAL(run.tower, 2);
    CHECK(IsLastTower(run));
    CHECK_EQUAL(run.currentRoom, run.map.GetStartRoom());
    CHECK(run.map.Validate());
}

TEST(ShopRemovesOneCardPerVisit)
{
    RunState run;
    StartTeamRun(run, 100);
    MoveToRoomOfType(run, RoomType::Shop);
    run.shop = ShopStock{};
    std::size_t deck = run.player.masterDeck.size();
    run.gold = removePrice - 1;
    CHECK(!BuyRemoval(run, 0));
    run.gold = removePrice * 2;
    CHECK(BuyRemoval(run, 0));
    CHECK_EQUAL(run.gold, removePrice);
    CHECK_EQUAL(run.player.masterDeck.size(), deck - 1);
    CHECK(!BuyRemoval(run, 0));
    CHECK_EQUAL(run.player.masterDeck.size(), deck - 1);
}

TEST(EventsDoNotRepeatUntilAllWereSeen)
{
    std::mt19937 rng(3);
    std::vector<EventId> seen;
    std::vector<EventId> rolled;
    for (int i = 0; i < eventCount - 1; i++)
    {
        EventId event = RollEvent(rng, seen, 0);
        CHECK(std::find(rolled.begin(), rolled.end(), event) == rolled.end());
        CHECK(event != EventId::DemonContract);
        rolled.push_back(event);
    }
    RollEvent(rng, seen, 0);
    CHECK_EQUAL(seen.size(), 1u);
}

TEST(SomeEventsOnlyShowInSomeTowers)
{
    CHECK(CanMeetEvent(EventId::OldShrine, 0));
    CHECK(CanMeetEvent(EventId::Ambush, 0));
    CHECK(!CanMeetEvent(EventId::Ambush, 2));
    CHECK(!CanMeetEvent(EventId::DemonContract, 0));
    CHECK(CanMeetEvent(EventId::DemonContract, 2));
    std::mt19937 rng(5);
    std::vector<EventId> seen;
    for (int i = 0; i < 100; i++)
    {
        CHECK(RollEvent(rng, seen, 2) != EventId::Ambush);
    }
}

static int CountUpgraded(const RunState &run)
{
    int count = 0;
    for (const DeckCard &card : run.player.masterDeck)
    {
        count += card.upgraded ? 1 : 0;
    }
    return count;
}

TEST(NewEventOutcomesChangeTheRun)
{
    RunState run;
    StartTeamRun(run, 100);
    WeakenFriends(run);
    int startHp = run.player.heroes[0].hp;
    run.event = EventId::WanderingSmith;
    CHECK(ApplyEventChoice(run, 0));
    CHECK_EQUAL(run.gold, startingGold - 50);
    CHECK_EQUAL(CountUpgraded(run), 2);
    ApplyEventChoice(run, 1);
    CHECK_EQUAL(run.player.heroes[0].hp, startHp - 6);
    CHECK_EQUAL(CountUpgraded(run), 3);

    size_t deckSize = run.player.masterDeck.size();
    run.event = EventId::ForgettingPool;
    ApplyEventChoice(run, 0);
    CHECK_EQUAL(run.player.masterDeck.size(), deckSize - 1);
    CHECK_EQUAL(run.player.heroes[0].hp, startHp - 11);

    int maxHp = run.player.heroes[0].maxHp;
    run.event = EventId::DemonContract;
    ApplyEventChoice(run, 0);
    CHECK_EQUAL(run.player.heroes[0].maxHp, maxHp - 6);
    CHECK_EQUAL(run.player.masterDeck.size(), deckSize);
    CHECK(GetCard(run.player.masterDeck.back()).rarity == CardRarity::Rare);

    int gold = run.gold;
    run.event = EventId::RuinedLibrary;
    ApplyEventChoice(run, 0);
    CHECK_EQUAL(run.rewardChoices.size(), 3u);
    CHECK_EQUAL(run.gold, gold);
    AddRewardCard(run, 0);
    CHECK_EQUAL(run.player.masterDeck.size(), deckSize + 1);
}

TEST(NewEventCostsCanLockAChoice)
{
    RunState run;
    StartTeamRun(run, 100);
    run.event = EventId::WanderingSmith;
    run.gold = 49;
    CHECK(!CanChooseEvent(run, 0));
    run.gold = 50;
    CHECK(CanChooseEvent(run, 0));

    run.event = EventId::DemonContract;
    run.player.heroes[0].maxHp = minMaxHpLeft + 6;
    CHECK(!CanChooseEvent(run, 0));
    CHECK(CanChooseEvent(run, 2));
    run.player.heroes[0].maxHp = minMaxHpLeft + 7;
    CHECK(CanChooseEvent(run, 0));
}

TEST(GamblesSometimesWin)
{
    RunState run;
    StartTeamRun(run, 100);
    run.event = EventId::Crossroads;
    int wins = 0;
    for (int i = 0; i < 200; i++)
    {
        run.gold = 30;
        bool lucky = ApplyEventChoice(run, 0);
        CHECK_EQUAL(run.gold, lucky ? 80 : 0);
        wins += lucky ? 1 : 0;
    }
    CHECK(wins > 60 && wins < 140);
}

TEST(AmbushStartsAFightWithAnEliteReward)
{
    RunState run;
    StartTeamRun(run, 100);
    run.event = EventId::Ambush;
    run.tower = 1;
    ApplyEventChoice(run, 0);
    CHECK_EQUAL(run.eventEnemies.size(), 2u);
    CHECK(run.eventEnemies[0] == EnemyId::Deserter);
    int gold = run.gold;
    GiveBattleRewards(run);
    CHECK(run.eventEnemies.empty());
    CHECK(run.gold - gold >= minEliteGold);
}

TEST(ShopRerollCostsMoreEachTime)
{
    RunState run;
    StartTeamRun(run, 100);
    run.shop.cards = {CardId::ArcaneBolt};
    run.shop.cardSold = {true};
    run.gold = rerollPrice + rerollPrice + rerollPriceStep;
    CHECK_EQUAL(GetRerollPrice(run), rerollPrice);
    RerollShop(run);
    CHECK_EQUAL(run.gold, rerollPrice + rerollPriceStep);
    CHECK_EQUAL(static_cast<int>(run.shop.cards.size()), shopCardCount);
    CHECK(!run.shop.cardSold[0]);
    CHECK_EQUAL(GetRerollPrice(run), rerollPrice + rerollPriceStep);
    RerollShop(run);
    CHECK_EQUAL(run.gold, 0);
    CHECK(!CanRerollShop(run));
    RerollShop(run);
    CHECK_EQUAL(run.shop.rerolls, 2);
}

TEST(NewRunStartsWithOneChosenHero)
{
    RunState run;
    StartNewRun(run, 100, false, CharacterId::Wizard);
    const CharacterDefinition &wizard = GetCharacter(CharacterId::Wizard);
    CHECK_EQUAL(static_cast<int>(run.player.heroes.size()), 1);
    CHECK(run.player.heroes[0].character == CharacterId::Wizard);
    CHECK_EQUAL(run.player.heroes[0].hp, wizard.maxHp);
    CHECK_EQUAL(run.player.masterDeck.size(), wizard.startingDeck.size());
    CHECK_EQUAL(static_cast<int>(run.relics.size()), 1);
    CHECK(run.relics[0] == wizard.starterRelic);
    CHECK(run.joinChoices.empty());
}

TEST(AFriendOffersToJoinAfterEachBossUntilTheTeamIsFull)
{
    RunState run;
    StartNewRun(run, 100, false, CharacterId::Archer);
    EnterNextTower(run);
    CHECK_EQUAL(static_cast<int>(run.joinChoices.size()), characterCount - 1);
    for (CharacterId id : run.joinChoices)
    {
        CHECK(id != CharacterId::Archer);
    }
    CharacterId chosen = run.joinChoices[1];
    std::size_t deckBefore = run.player.masterDeck.size();
    CHECK(RecruitHero(run, 1));
    CHECK(run.joinChoices.empty());
    CHECK_EQUAL(static_cast<int>(run.player.heroes.size()), 2);
    CHECK(run.player.heroes[1].character == chosen);
    CHECK_EQUAL(run.player.heroes[1].hp, GetCharacter(chosen).maxHp);
    CHECK_EQUAL(run.player.masterDeck.size(), deckBefore + GetCharacter(chosen).startingDeck.size());
    CHECK(run.relics.back() == GetCharacter(chosen).starterRelic);
    CHECK(!RecruitHero(run, 0));
    EnterNextTower(run);
    CHECK_EQUAL(static_cast<int>(run.joinChoices.size()), 1);
    CHECK(RecruitHero(run, 0));
    CHECK_EQUAL(static_cast<int>(run.player.heroes.size()), maxTeamSize);
    OfferRecruits(run);
    CHECK(run.joinChoices.empty());
}

TEST(RewardsOnlyComeFromTheTeamsClasses)
{
    RunState run;
    StartNewRun(run, 100, false, CharacterId::Knight);
    for (int i = 0; i < 40; i++)
    {
        MoveToRoomOfType(run, RoomType::Combat);
        GiveBattleRewards(run);
        for (CardId card : run.rewardChoices)
        {
            CardOwner owner = GetCard(card).owner;
            CHECK(owner == CardOwner::Neutral || owner == GetCharacter(CharacterId::Knight).cardOwner);
        }
    }
}
