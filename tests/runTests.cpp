#include <algorithm>
#include "testing.h"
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

TEST(NewRunUsesTheCharacterData)
{
    RunState run;
    StartNewRun(run, CharacterId::Archer, 100);
    const CharacterDefinition &character = GetCharacter(CharacterId::Archer);
    CHECK_EQUAL(run.player.hp, character.maxHp);
    CHECK_EQUAL(run.player.maxHp, character.maxHp);
    CHECK(run.player.masterDeck == MakeDeck(character.startingDeck));
    CHECK_EQUAL(run.relics.size(), 1u);
    CHECK(run.relics[0] == character.starterRelic);
    CHECK_EQUAL(run.gold, startingGold);
    CHECK_EQUAL(run.currentRoom, run.map.GetStartRoom());
}

TEST(RestHealsButNotAboveMaxHp)
{
    RunState run;
    StartNewRun(run, CharacterId::Knight, 100);
    run.player.hp = 30;
    RestAtFire(run);
    CHECK_EQUAL(run.player.hp, 30 + restHeal);
    run.player.hp = run.player.maxHp - 3;
    RestAtFire(run);
    CHECK_EQUAL(run.player.hp, run.player.maxHp);
}

TEST(BattleRewardsGiveGoldAndThreeCards)
{
    RunState run;
    StartNewRun(run, CharacterId::Archer, 100);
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
    StartNewRun(run, CharacterId::Knight, 100);
    MoveToRoomOfType(run, RoomType::Combat);
    run.player.hp = 40;
    GiveBattleRewards(run);
    CHECK_EQUAL(run.player.hp, 43);
}

TEST(TakingARewardAddsOneCardToTheDeck)
{
    RunState run;
    StartNewRun(run, CharacterId::Knight, 100);
    run.rewardChoices = {CardId::ArcaneBolt, CardId::Snipe, CardId::Bulwark};
    AddRewardCard(run, 1);
    CHECK_EQUAL(run.player.masterDeck.size(), 11u);
    CHECK(run.player.masterDeck.back().id == CardId::Snipe);
    CHECK(run.rewardChoices.empty());
    AddRewardCard(run, 0);
    CHECK_EQUAL(run.player.masterDeck.size(), 11u);
}

TEST(ShopSellsEachItemOnceAndOnlyForEnoughGold)
{
    RunState run;
    StartNewRun(run, CharacterId::Knight, 100);
    MoveToRoomOfType(run, RoomType::Shop);
    run.shop.cards = {CardId::ArcaneBolt, CardId::Execute};
    run.shop.cardSold = {false, false};
    run.shop.hasRelic = true;
    run.shop.relic = RelicId::OakShield;
    run.gold = 60;

    BuyItem(run, 1);
    CHECK_EQUAL(run.gold, 60);
    BuyItem(run, 2);
    CHECK_EQUAL(run.relics.size(), 1u);
    BuyItem(run, 0);
    CHECK_EQUAL(run.gold, 60 - GetCardPrice(CardId::ArcaneBolt));
    CHECK(run.shop.cardSold[0]);
    BuyItem(run, 0);
    CHECK_EQUAL(run.player.masterDeck.size(), 11u);

    run.gold = relicPrice;
    BuyItem(run, 2);
    CHECK_EQUAL(run.gold, 0);
    CHECK_EQUAL(run.relics.size(), 2u);
}

TEST(EventChoicesChangeTheRun)
{
    RunState run;
    StartNewRun(run, CharacterId::Knight, 100);
    run.event = EventId::AbandonedCamp;
    ApplyEventChoice(run, 1);
    CHECK_EQUAL(run.gold, startingGold + 40);

    int startHp = run.player.maxHp;
    run.event = EventId::HiddenSpring;
    ApplyEventChoice(run, 1);
    CHECK_EQUAL(run.player.maxHp, startHp + 5);
    CHECK_EQUAL(run.player.hp, startHp + 5);

    run.event = EventId::OldShrine;
    ApplyEventChoice(run, 0);
    CHECK_EQUAL(run.player.hp, startHp - 3);
    CHECK_EQUAL(run.relics.size(), 2u);
}

TEST(EventsThatCostTooMuchHpCannotBeChosen)
{
    RunState run;
    StartNewRun(run, CharacterId::Knight, 100);
    run.player.hp = 10;
    run.event = EventId::CursedChest;
    CHECK(!CanChooseEvent(run, 0));
    CHECK(CanChooseEvent(run, 1));
    ApplyEventChoice(run, 0);
    CHECK_EQUAL(run.player.hp, 10);
    CHECK_EQUAL(run.gold, startingGold);

    run.player.hp = 11;
    CHECK(CanChooseEvent(run, 0));
    ApplyEventChoice(run, 0);
    CHECK_EQUAL(run.player.hp, 1);
    CHECK_EQUAL(run.gold, startingGold + 60);
}

TEST(TreasureGivesARelicOrGold)
{
    RunState run;
    StartNewRun(run, CharacterId::Knight, 100);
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
        StartNewRun(run, CharacterId::Knight, seed);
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
    StartNewRun(run, CharacterId::Knight, 100);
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
    int relicsBefore = static_cast<int>(run.relics.size());
    int hpBefore = run.player.hp;
    OfferBlood(run);
    CHECK_EQUAL(run.player.hp, hpBefore - shrineHpCost);
    CHECK_EQUAL(static_cast<int>(run.relics.size()), relicsBefore + 1);
    CHECK(!run.hasRewardRelic);
}

TEST(ShrineBloodOfferNeedsEnoughHp)
{
    RunState run;
    CHECK(StartRunWithRoom(run, RoomType::Shrine));
    RollRoomContents(run);
    run.player.hp = shrineHpCost;
    int relicsBefore = static_cast<int>(run.relics.size());
    CHECK(!CanOfferBlood(run));
    OfferBlood(run);
    CHECK_EQUAL(run.player.hp, shrineHpCost);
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
        RunReport report = PlayRun(static_cast<CharacterId>(seed % characterCount), seed);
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
            RunReport report = PlayRun(static_cast<CharacterId>(character), seed, run);
            runs++;
            wins += report.won ? 1 : 0;
            CHECK(report.won == (run.player.hp > 0));
            CHECK(run.player.hp <= run.player.maxHp);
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
    RunReport a = PlayRun(CharacterId::Knight, 4242, first);
    RunReport b = PlayRun(CharacterId::Knight, 4242, second);
    CHECK(a.won == b.won);
    CHECK(a.hpAfterFloor == b.hpAfterFloor);
    CHECK(first.player.masterDeck == second.player.masterDeck);
    CHECK_EQUAL(first.gold, second.gold);
}

TEST(BeatingTheFirstBossOpensTheSecondTower)
{
    RunState run;
    StartNewRun(run, CharacterId::Knight, 42);
    run.player.hp = 10;
    CHECK(!IsLastTower(run));
    EnterNextTower(run);
    CHECK_EQUAL(run.tower, 1);
    CHECK(!IsLastTower(run));
    CHECK_EQUAL(run.player.hp, run.player.maxHp);
    EnterNextTower(run);
    CHECK_EQUAL(run.tower, 2);
    CHECK(IsLastTower(run));
    CHECK_EQUAL(run.currentRoom, run.map.GetStartRoom());
    CHECK(run.map.Validate());
}

TEST(ShopRemovesOneCardPerVisit)
{
    RunState run;
    StartNewRun(run, CharacterId::Knight, 100);
    MoveToRoomOfType(run, RoomType::Shop);
    run.shop = ShopStock{};
    run.gold = removePrice - 1;
    CHECK(!BuyRemoval(run, 0));
    run.gold = removePrice * 2;
    CHECK(BuyRemoval(run, 0));
    CHECK_EQUAL(run.gold, removePrice);
    CHECK_EQUAL(run.player.masterDeck.size(), 9u);
    CHECK(!BuyRemoval(run, 0));
    CHECK_EQUAL(run.player.masterDeck.size(), 9u);
}

TEST(EventsDoNotRepeatUntilAllWereSeen)
{
    std::mt19937 rng(3);
    std::vector<EventId> seen;
    std::vector<EventId> rolled;
    for (int i = 0; i < eventCount; i++)
    {
        EventId event = RollEvent(rng, seen);
        CHECK(std::find(rolled.begin(), rolled.end(), event) == rolled.end());
        rolled.push_back(event);
    }
    RollEvent(rng, seen);
    CHECK_EQUAL(seen.size(), 1u);
}
