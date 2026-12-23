#include <algorithm>
#include "bot.h"
#include "testing.h"
#include "testHelpers.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "events/eventDatabase.h"
#include "relics/relicDatabase.h"
#include "run/runRules.h"

static bool StartRunInRoom(RunState &run, RoomType type)
{
    for (std::uint32_t seed = 1; seed <= 200; seed++)
    {
        StartTeamRun(run, seed);
        for (int id = 0; id < run.map.GetRoomCount(); id++)
        {
            if (run.map.GetRoom(id).type == type)
            {
                run.currentRoom = id;
                return true;
            }
        }
    }
    return false;
}

static void WeakenFriends(RunState &run)
{
    for (std::size_t i = 1; i < run.player.heroes.size(); i++)
    {
        run.player.heroes[i].hp = 1;
    }
}

static int CountUpgraded(const RunState &run)
{
    int count = 0;
    for (const HeroState &hero : run.player.heroes)
    {
        count += hero.guard.upgraded ? 1 : 0;
        for (const DeckCard &skill : hero.skills)
        {
            count += skill.upgraded ? 1 : 0;
        }
    }
    return count;
}

TEST(NewRunStartsWithTheChosenTeamRelicAndTwoThemes)
{
    RunState run;
    StartNewRun(run, 100, {CharacterId::Wizard, CharacterId::Duelist, CharacterId::Alchemist}, RelicId::WarDrum);
    CHECK_EQUAL(static_cast<int>(run.player.heroes.size()), startTeamSize);
    CHECK(run.player.heroes[1].character == CharacterId::Duelist);
    CHECK_EQUAL(static_cast<int>(run.player.heroes[1].skills.size()), baseSkillCount);
    CHECK_EQUAL(run.player.heroes[0].hp, GetCharacter(CharacterId::Wizard).maxHp);
    CHECK_EQUAL(static_cast<int>(run.relics.size()), 1);
    CHECK_EQUAL(static_cast<int>(run.themeChoices.size()), 2);
    CHECK(run.joinChoices.empty());
}

TEST(ChoosingAThemeBuildsItsMap)
{
    RunState run;
    StartNewRun(run, 100, {CharacterId::Knight}, RelicId::WarDrum);
    ThemeId wanted = run.themeChoices[1];
    CHECK(!ChooseTheme(run, 2));
    CHECK(ChooseTheme(run, 1));
    CHECK(run.theme == wanted);
    CHECK(run.themeChoices.empty());
    CHECK(run.map.GetBoss() == GetTheme(wanted).bossGroups[0][0]);
    CHECK(!ChooseTheme(run, 0));
}

TEST(AHeroJoinsAfterEachBossUntilTheTeamHasFive)
{
    RunState run;
    StartTeamRun(run, 100);
    run.player.heroes[0].hp = 10;
    for (int size = startTeamSize; size < maxTeamSize; size++)
    {
        EnterNextTower(run);
        CHECK_EQUAL(run.player.heroes[0].hp, run.player.heroes[0].maxHp);
        CHECK_EQUAL(static_cast<int>(run.joinChoices.size()), recruitChoiceCount);
        for (CharacterId id : run.joinChoices)
        {
            CHECK(!IsInTeam(run, id));
        }
        CharacterId chosen = run.joinChoices[0];
        CHECK(!RecruitHero(run, 9));
        CHECK(RecruitHero(run, 0));
        CHECK(!RecruitHero(run, 0));
        CHECK(IsInTeam(run, chosen));
        CHECK_EQUAL(static_cast<int>(run.player.heroes.size()), size + 1);
        CHECK_EQUAL(static_cast<int>(run.player.heroes.back().skills.size()), baseSkillCount);
        CHECK(CountUpgraded(run) > 0);
        CHECK(ChooseTheme(run, 0));
        CHECK_EQUAL(GetTheme(run.theme).tower, run.tower);
    }
    CHECK(IsLastTower(run));
    OfferRecruits(run);
    CHECK(run.joinChoices.empty());
}

TEST(SkillOffersFitTheTeam)
{
    for (std::uint32_t seed = 1; seed <= 100; seed++)
    {
        RunState run;
        StartTeamRun(run, seed);
        std::vector<SkillOffer> offers = RollSkillOffers(run, rewardChoiceCount);
        CHECK_EQUAL(static_cast<int>(offers.size()), rewardChoiceCount);
        for (std::size_t i = 0; i < offers.size(); i++)
        {
            CHECK(CanTakeOffer(run, offers[i]));
            CHECK(GetCard(offers[i].card).owner == GetCharacter(run.player.heroes[offers[i].hero].character).cardOwner);
            for (std::size_t other = 0; other < i; other++)
            {
                CHECK(offers[i].hero != offers[other].hero || offers[i].card != offers[other].card);
            }
        }
        for (const SkillOffer &offer : RollSkillOffers(run, rewardChoiceCount, true))
        {
            CHECK(!offer.upgrade);
        }
    }
}

TEST(ALearnedSkillReplacesTheOneInItsSlot)
{
    RunState run;
    StartTeamRun(run, 100);
    HeroState &knight = run.player.heroes[0];
    CHECK(UpgradeSkill(run, 0, 2));
    CHECK(GetReplacedSkill(run, {0, CardId::Execute, false}).id == CardId::ShieldCharge);
    CHECK(TakeOffer(run, {0, CardId::Execute, false}));
    CHECK(knight.skills[2].id == CardId::Execute);
    CHECK(knight.skills[2].upgraded);
    CHECK(TakeOffer(run, {0, CardId::ThornStrike, false}));
    CHECK(knight.skills[0].id == CardId::ThornStrike);
    CHECK(TakeOffer(run, {0, CardId::Taunt, false}));
    CHECK(knight.guard.id == CardId::Taunt);
    CHECK(!TakeOffer(run, {0, CardId::Taunt, false}));
    CHECK(!TakeOffer(run, {0, CardId::Meteor, false}));
    CHECK(!TakeOffer(run, {9, CardId::IronWall, false}));
    CHECK_EQUAL(static_cast<int>(knight.skills.size()), baseSkillCount);
}

TEST(SkillsAndTheGuardCanBeUpgradedOnlyOnce)
{
    RunState run;
    StartTeamRun(run, 100);
    CHECK(UpgradeSkill(run, 0, 0));
    CHECK(!UpgradeSkill(run, 0, 0));
    CHECK(UpgradeSkill(run, 0, baseSkillCount));
    CHECK(run.player.heroes[0].guard.upgraded);
    CHECK(!UpgradeSkill(run, 0, baseSkillCount + 1));
    CHECK(!UpgradeSkill(run, 0, -1));
    CHECK_EQUAL(CountUpgraded(run), 2);
    for (int hero = 0; hero < startTeamSize; hero++)
    {
        for (int skill = 0; skill <= baseSkillCount; skill++)
        {
            UpgradeSkill(run, hero, skill);
        }
    }
    CHECK(!CanUpgradeAnySkill(run));
}

TEST(RestHealsButNotAboveMaxHp)
{
    RunState run;
    StartTeamRun(run, 100);
    int maxHp = run.player.heroes[0].maxHp;
    run.player.heroes[0].hp = 10;
    RestAtFire(run);
    CHECK_EQUAL(run.player.heroes[0].hp, 10 + (maxHp * restHeal + 99) / 100);
    CHECK_EQUAL(run.player.heroes[1].hp, run.player.heroes[1].maxHp);
}

TEST(BattleRewardsGiveGoldSkillsAndReviveTheTeam)
{
    RunState run;
    CHECK(StartRunInRoom(run, RoomType::Combat));
    run.relics = {RelicId::FieldBandage};
    run.player.heroes[0].hp = 30;
    run.player.heroes[1].hp = 0;
    GiveBattleRewards(run);
    CHECK(run.rewardGold >= minCombatGold && run.rewardGold <= maxCombatGold);
    CHECK_EQUAL(run.gold, startingGold + run.rewardGold);
    CHECK_EQUAL(static_cast<int>(run.rewardChoices.size()), rewardChoiceCount);
    CHECK(!run.hasRewardRelic);
    CHECK_EQUAL(run.player.heroes[0].hp, 34);
    CHECK_EQUAL(run.player.heroes[1].hp, 5);
    CHECK(!TakeReward(run, 5));
    CHECK(TakeReward(run, 0));
    CHECK(!TakeReward(run, 0));
}

TEST(ArenaGivesARelicAndBonusGold)
{
    RunState run;
    CHECK(StartRunInRoom(run, RoomType::Arena));
    GiveBattleRewards(run);
    CHECK(run.rewardGold >= minEliteGold + arenaBonusGold && run.rewardGold <= maxEliteGold + arenaBonusGold);
    CHECK_EQUAL(static_cast<int>(run.relics.size()), 2);
}

TEST(ShopSellsEachItemOnceAndOnlyForEnoughGold)
{
    RunState run;
    CHECK(StartRunInRoom(run, RoomType::Shop));
    RollRoomContents(run);
    CHECK_EQUAL(static_cast<int>(run.shop.skills.size()), shopSkillCount);
    CHECK_EQUAL(static_cast<int>(run.shop.relics.size()), shopRelicCount);
    CHECK(run.shop.relics[0] != run.shop.relics[1]);
    run.gold = relicPrice - 1;
    CHECK(!BuyRelic(run, 0));
    run.gold = relicPrice;
    CHECK(BuyRelic(run, 0));
    CHECK_EQUAL(run.gold, 0);
    CHECK(run.relics.back() == run.shop.relics[0]);
    run.shop.skills[0] = {0, CardId::Taunt, false};
    CHECK(!BuySkill(run, 0));
    run.gold = 1000;
    CHECK(!BuyRelic(run, 0));
    CHECK(BuySkill(run, 0));
    CHECK_EQUAL(run.gold, 1000 - GetCardPrice(CardId::Taunt));
    CHECK(KnowsSkill(run.player.heroes[0], CardId::Taunt));
    CHECK(!BuySkill(run, 0));
}

TEST(ShopRerollCostsMoreEachTime)
{
    RunState run;
    CHECK(StartRunInRoom(run, RoomType::Shop));
    RollRoomContents(run);
    run.gold = rerollPrice * 2 + rerollPriceStep;
    run.shop.skillSold[0] = true;
    RerollShop(run);
    CHECK_EQUAL(run.gold, rerollPrice + rerollPriceStep);
    CHECK(!run.shop.skillSold[0]);
    RerollShop(run);
    CHECK_EQUAL(run.gold, 0);
    RerollShop(run);
    CHECK_EQUAL(run.shop.rerolls, 2);
}

TEST(EventChoicesChangeTheRun)
{
    RunState run;
    StartTeamRun(run, 100);
    run.event = EventId::AbandonedCamp;
    ApplyEventChoice(run, 1);
    CHECK_EQUAL(run.gold, startingGold + 40);

    int startHp = run.player.heroes[0].maxHp;
    run.event = EventId::HiddenSpring;
    ApplyEventChoice(run, 1);
    CHECK_EQUAL(run.player.heroes[0].maxHp, startHp + 5);
    CHECK_EQUAL(run.player.heroes[0].hp, startHp + 5);

    WeakenFriends(run);
    run.event = EventId::OldShrine;
    ApplyEventChoice(run, 0);
    CHECK_EQUAL(run.player.heroes[0].hp, startHp + 5 - 12);
    CHECK_EQUAL(static_cast<int>(run.relics.size()), 2);

    run.event = EventId::WanderingSmith;
    CHECK(ApplyEventChoice(run, 0));
    CHECK_EQUAL(run.gold, startingGold + 40 - 50);
    CHECK_EQUAL(CountUpgraded(run), 2);

    run.event = EventId::RuinedLibrary;
    ApplyEventChoice(run, 0);
    CHECK_EQUAL(static_cast<int>(run.rewardChoices.size()), rewardChoiceCount);
}

TEST(EventsThatCostTooMuchCannotBeChosen)
{
    RunState run;
    StartTeamRun(run, 100);
    WeakenFriends(run);
    run.player.heroes[0].hp = 10;
    run.event = EventId::CursedChest;
    CHECK(!CanChooseEvent(run, 0));
    CHECK(std::string(GetEventBlock(run, 0)) == "not enough HP");
    CHECK(CanChooseEvent(run, 1));
    CHECK(!ApplyEventChoice(run, 0));
    CHECK_EQUAL(run.gold, startingGold);
    run.player.heroes[0].hp = 11;
    CHECK(ApplyEventChoice(run, 0));
    CHECK_EQUAL(run.player.heroes[0].hp, 1);

    run.event = EventId::WanderingSmith;
    run.gold = 49;
    CHECK(!CanChooseEvent(run, 0));
    run.gold = 50;
    CHECK(CanChooseEvent(run, 0));

    run.event = EventId::DemonContract;
    run.player.heroes[1].maxHp = minMaxHpLeft + 6;
    CHECK(!CanChooseEvent(run, 0));
    run.player.heroes[1].maxHp = minMaxHpLeft + 7;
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
    ApplyEventChoice(run, 0);
    CHECK(!run.eventEnemies.empty());
    int gold = run.gold;
    GiveBattleRewards(run);
    CHECK(run.eventEnemies.empty());
    CHECK(run.gold - gold >= minEliteGold);
}

TEST(EventsDoNotRepeatAndSomeNeedTheirTower)
{
    CHECK(CanMeetEvent(EventId::Ambush, 0));
    CHECK(!CanMeetEvent(EventId::Ambush, 2));
    CHECK(!CanMeetEvent(EventId::DemonContract, 0));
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
    CHECK_EQUAL(static_cast<int>(seen.size()), 1);
}

TEST(TreasureGivesARelicOrGold)
{
    RunState run;
    StartTeamRun(run, 100);
    run.hasRewardRelic = true;
    run.rewardRelic = RelicId::Satchel;
    OpenTreasure(run);
    CHECK(run.relics.back() == RelicId::Satchel);
    OpenTreasure(run);
    CHECK_EQUAL(run.gold, startingGold + noRelicGold);
}

TEST(ShrineTakesBloodOnlyWhenSomeoneHasEnough)
{
    RunState run;
    CHECK(StartRunInRoom(run, RoomType::Shrine));
    RollRoomContents(run);
    WeakenFriends(run);
    run.player.heroes[0].hp = shrineHpCost;
    CHECK(!CanOfferBlood(run));
    OfferBlood(run);
    CHECK_EQUAL(run.player.heroes[0].hp, shrineHpCost);
    run.player.heroes[0].hp = shrineHpCost + 1;
    OfferBlood(run);
    CHECK_EQUAL(run.player.heroes[0].hp, 1);
    CHECK_EQUAL(static_cast<int>(run.relics.size()), 2);
}

TEST(BotRunsPassThroughEveryRoomTypeAndAlwaysEnd)
{
    const std::vector<RoomType> wanted{RoomType::Combat, RoomType::Elite, RoomType::Rest, RoomType::Shop, RoomType::Event,
                                       RoomType::Treasure, RoomType::Forge, RoomType::Shrine, RoomType::Arena, RoomType::Boss};
    std::vector<RoomType> seen;
    int wins = 0;
    const int runs = 300;
    for (std::uint32_t seed = 1; seed <= runs; seed++)
    {
        RunState run;
        RunReport report = PlayRun(seed, run);
        seen.insert(seen.end(), report.roomsVisited.begin(), report.roomsVisited.end());
        wins += report.won ? 1 : 0;
        CHECK(report.won == (GetTeamHp(run.player) > 0));
        CHECK(GetTeamHp(run.player) <= GetTeamMaxHp(run.player));
        CHECK(run.gold >= 0);
        CHECK(!report.won || run.tower == towerCount - 1);
        CHECK(!report.won || static_cast<int>(run.player.heroes.size()) == maxTeamSize);
    }
    for (RoomType type : wanted)
    {
        CHECK(std::find(seen.begin(), seen.end(), type) != seen.end());
    }
    CHECK(wins > runs * 30 / 100);
    CHECK(wins < runs * 80 / 100);
}

TEST(EveryHeroCanLeadAWinningRun)
{
    for (int i = 0; i < characterCount; i++)
    {
        bool won = false;
        for (std::uint32_t seed = 1; seed <= 60 && !won; seed++)
        {
            RunState run;
            BotOptions options;
            options.team = RollTeam(seed, static_cast<CharacterId>(i));
            won = PlayRun(seed, run, options).won;
        }
        CHECK(won);
    }
}

TEST(SameSeedGivesTheSameRun)
{
    RunState first;
    RunState second;
    RunReport a = PlayRun(4242, first);
    RunReport b = PlayRun(4242, second);
    CHECK(a.won == b.won);
    CHECK(a.hpAfterFloor == b.hpAfterFloor);
    CHECK_EQUAL(first.gold, second.gold);
}
