#include <algorithm>
#include <cstdlib>
#include "bot.h"
#include "testing.h"
#include "testHelpers.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "events/eventDatabase.h"
#include "relics/relicDatabase.h"
#include "run/heroCheck.h"
#include "run/roster.h"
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
    StartNewRun(run, 100, {CharacterId::Wizard, CharacterId::Duelist, CharacterId::Alchemist, CharacterId::Bard, CharacterId::Monk}, RelicId::WarDrum);
    CHECK_EQUAL(static_cast<int>(run.player.heroes.size()), maxTeamSize);
    CHECK(run.player.heroes[1].character == CharacterId::Duelist);
    CHECK_EQUAL(static_cast<int>(run.player.heroes[1].skills.size()), baseSkillCount);
    CHECK_EQUAL(run.player.heroes[0].hp, GetCharacter(CharacterId::Wizard).maxHp);
    CHECK_EQUAL(static_cast<int>(run.relics.size()), 1);
    CHECK_EQUAL(static_cast<int>(run.themeChoices.size()), 2);
    CHECK_EQUAL(GetRosterSize(run), characterCount);
    CHECK_EQUAL(CountLivingHeroes(run), characterCount);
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

static std::vector<CharacterId> GetTeamIds(const RunState &run)
{
    std::vector<CharacterId> team;
    for (const HeroState &hero : run.player.heroes)
    {
        team.push_back(hero.character);
    }
    return team;
}

TEST(AFallenHeroStaysDownAndAReserveFillsTheGap)
{
    RunState run;
    CHECK(StartRunInRoom(run, RoomType::Combat));
    run.relics = {RelicId::FieldBandage};
    run.player.heroes[1].hp = 0;
    CharacterId fallen = run.player.heroes[1].character;
    GiveBattleRewards(run);
    BenchFallenHeroes(run);
    RestAtFire(run);
    CHECK_EQUAL(GetRosterHero(run, FindRosterHero(run, fallen)).hp, 0);
    CHECK(!IsInTeam(run, fallen));
    CHECK(run.teamPick == TeamPick::Gap);

    std::vector<CharacterId> team = GetTeamIds(run);
    CHECK_EQUAL(static_cast<int>(team.size()), maxTeamSize - 1);
    CHECK(!CanFieldTeam(run, team));
    team.push_back(fallen);
    CHECK(!CanFieldTeam(run, team));
    team.back() = team[0];
    CHECK(!CanFieldTeam(run, team));
    std::vector<CharacterId> withoutLeader = {CharacterId::Alchemist, CharacterId::Bard, CharacterId::Berserker, CharacterId::Hexer, CharacterId::Monk};
    CHECK(!CanFieldTeam(run, withoutLeader));
    team.back() = CharacterId::Monk;
    CHECK(FieldTeam(run, team));
    CHECK(run.teamPick == TeamPick::None);
    CHECK_EQUAL(GetRosterSize(run), characterCount);
}

TEST(TheTeamGetsSmallerWhenNoReserveIsLeft)
{
    RunState run;
    StartTeamRun(run, 100);
    for (HeroState &hero : run.bench)
    {
        hero.hp = 0;
    }
    run.player.heroes[0].hp = 0;
    BenchFallenHeroes(run);
    CHECK(run.teamPick == TeamPick::None);
    CHECK_EQUAL(static_cast<int>(run.player.heroes.size()), maxTeamSize - 1);
    CHECK_EQUAL(GetWantedTeamSize(run), maxTeamSize - 1);
    run.bench[0].hp = 1;
    BenchFallenHeroes(run);
    CHECK(run.teamPick == TeamPick::Gap);
}

TEST(ReservesKeepTheirHpAndSkillsWhenTheTeamChanges)
{
    RunState run;
    StartTeamRun(run, 100);
    run.player.heroes[0].hp = 17;
    CHECK(UpgradeSkill(run, 0, 1));
    CHECK(FieldTeam(run, {CharacterId::Alchemist, CharacterId::Bard, CharacterId::Berserker, CharacterId::Hexer, CharacterId::Monk}));
    const HeroState &knight = GetRosterHero(run, FindRosterHero(run, CharacterId::Knight));
    CHECK(!IsInTeam(run, CharacterId::Knight));
    CHECK_EQUAL(knight.hp, 17);
    CHECK(knight.skills[1].upgraded);
}

TEST(ANewTowerRevivesEveryoneAndTrainsTheReserves)
{
    RunState run;
    CHECK(StartRunInRoom(run, RoomType::Combat));
    GiveBattleRewards(run);
    run.player.heroes[0].hp = 0;
    run.bench[0].hp = 0;
    BenchFallenHeroes(run);
    EnterNextTower(run);
    CHECK_EQUAL(CountLivingHeroes(run), characterCount);
    CHECK(run.teamPick == TeamPick::Tower);
    CHECK_EQUAL(static_cast<int>(run.themeChoices.size()), 2);
    int trained = 0;
    for (int i = 0; i < characterCount; i++)
    {
        const HeroState &hero = GetRosterHero(run, i);
        CHECK_EQUAL(hero.hp, hero.maxHp);
        CHECK(!hero.fought);
        trained += hero.guard.upgraded ? 1 : 0;
        for (const DeckCard &skill : hero.skills)
        {
            trained += skill.upgraded ? 1 : 0;
        }
    }
    CHECK_EQUAL(trained, characterCount - maxTeamSize);
}

TEST(TheShopHealsAndRevives)
{
    RunState run;
    StartTeamRun(run, 100);
    run.gold = healTiers[0].price + healTiers[2].price + revivePrice;
    CHECK(!BuyHeal(run, 0));
    CHECK(!BuyRevive(run, 0));
    int reserve = maxTeamSize;
    run.player.heroes[0].hp = 1;
    GetRosterHero(run, reserve).hp = 0;
    CHECK(IsAnyoneHurt(run));
    CHECK(IsAnyoneFallen(run));
    CHECK(!BuyHeal(run, healTierCount));
    int maxHp = run.player.heroes[0].maxHp;
    CHECK(BuyHeal(run, 0));
    CHECK_EQUAL(run.player.heroes[0].hp, 1 + (maxHp * healTiers[0].percent + 99) / 100);
    int before = run.player.heroes[0].hp;
    CHECK(BuyHeal(run, 2));
    CHECK_EQUAL(run.player.heroes[0].hp, before + (maxHp * healTiers[2].percent + 99) / 100);
    CHECK_EQUAL(GetRosterHero(run, reserve).hp, 0);
    CHECK(BuyRevive(run, reserve));
    CHECK_EQUAL(GetRosterHero(run, reserve).hp, (GetRosterHero(run, reserve).maxHp * reviveHpPercent + 99) / 100);
    CHECK(!IsAnyoneFallen(run));
    CHECK_EQUAL(run.gold, 0);
    CHECK(!BuyHeal(run, 0));
    CHECK(!BuyRevive(run, 99));
}

TEST(SkillOffersFitTheTeam)
{
    for (std::uint32_t seed = 1; seed <= 100; seed++)
    {
        RunState run;
        StartTeamRun(run, seed);
        std::vector<SkillOffer> offers = RollSkillOffers(run, rewardChoiceCount, 1);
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
        for (const SkillOffer &offer : RollSkillOffers(run, rewardChoiceCount, 2, true))
        {
            CHECK(!offer.upgrade);
            CHECK_EQUAL(GetCard(offer.card).tier, 2);
        }
    }
}

TEST(SpecialSkillsAreAddedInOrderAndEveryHeroStartsWithOne)
{
    RunState run;
    StartTeamRun(run, 100);
    HeroState &knight = run.player.heroes[0];
    CHECK_EQUAL(static_cast<int>(knight.specials.size()), 1);
    CHECK(knight.specials[0].id == CardId::ShieldCharge);
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        CHECK_EQUAL(static_cast<int>(GetRosterHero(run, i).specials.size()), 1);
        CHECK_EQUAL(GetCard(GetRosterHero(run, i).specials[0].id).tier, 1);
    }
    CHECK(TakeOffer(run, {0, CardId::Execute, false}));
    CHECK(TakeOffer(run, {0, CardId::GuardianBlade, false}));
    CHECK(knight.specials[1].id == CardId::GuardianBlade);
    CHECK(knight.specials[2].id == CardId::Execute);
    CHECK(!TakeOffer(run, {0, CardId::Execute, false}));
    CHECK(!TakeOffer(run, {0, CardId::Meteor, false}));
    CHECK(!TakeOffer(run, {0, CardId::Strike, false}));
    CHECK(!TakeOffer(run, {characterCount, CardId::Execute, false}));
    CHECK(!UpgradeSkill(run, 0, baseSkillCount + 3));
    CHECK(!TakeOffer(run, {0, CardId::Execute, true}));
    ForgetSpecial(knight, CardId::GuardianBlade);
    CHECK_EQUAL(static_cast<int>(knight.specials.size()), 2);
    CHECK(TakeOffer(run, {0, CardId::GuardianBlade, false}));
    CHECK_EQUAL(static_cast<int>(knight.skills.size()), baseSkillCount);
}

TEST(OnlyANormalBattleOffersTechniques)
{
    const RoomType rooms[] = {RoomType::Combat, RoomType::Elite, RoomType::Boss};
    for (RoomType room : rooms)
    {
        RunState run;
        CHECK(StartRunInRoom(run, room));
        int skills = CountTeamSkills(run.player);
        GiveBattleRewards(run);
        CHECK_EQUAL(static_cast<int>(run.rewardChoices.size()), room == RoomType::Combat ? rewardChoiceCount : 0);
        for (const SkillOffer &offer : run.rewardChoices)
        {
            CHECK(offer.technique != TechniqueId::None);
            CHECK(CanTakeOffer(run, offer));
        }
        CHECK(run.rewardGold > 0);
        CHECK_EQUAL(run.hasRewardRelic, room != RoomType::Combat);
        CHECK_EQUAL(CountTeamSkills(run.player), skills);
        CHECK_EQUAL(CountUpgraded(run), 0);
    }
}

TEST(SkillsAndTheGuardCanBeUpgradedOnlyOnce)
{
    RunState run;
    StartTeamRun(run, 100);
    CHECK(UpgradeSkill(run, 0, 0));
    CHECK(!UpgradeSkill(run, 0, 0));
    CHECK(UpgradeSkill(run, 0, baseSkillCount));
    CHECK(run.player.heroes[0].guard.upgraded);
    CHECK(!UpgradeSkill(run, 0, baseSkillCount + 2));
    CHECK(!UpgradeSkill(run, 0, -1));
    CHECK_EQUAL(CountUpgraded(run), 2);
    for (int hero = 0; hero < maxTeamSize; hero++)
    {
        for (int skill = 0; skill <= baseSkillCount + 1; skill++)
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

TEST(BattleRewardsGiveGoldAndHealing)
{
    RunState run;
    CHECK(StartRunInRoom(run, RoomType::Combat));
    run.relics = {RelicId::FieldBandage};
    run.player.heroes[0].hp = 30;
    run.player.heroes[1].hp = 0;
    GiveBattleRewards(run);
    CHECK(run.rewardGold >= minCombatGold && run.rewardGold <= maxCombatGold);
    CHECK_EQUAL(run.gold, startingGold + run.rewardGold);
    CHECK(!run.hasRewardRelic);
    CHECK_EQUAL(run.player.heroes[0].hp, 30 + GetRelicPower(RelicId::FieldBandage, CountStyle(run.player, Keyword::Healing)));
    CHECK_EQUAL(run.player.heroes[1].hp, 0);
    CHECK(run.player.heroes[1].fought);
    CHECK_EQUAL(static_cast<int>(run.rewardChoices.size()), rewardChoiceCount);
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
    CHECK_EQUAL(static_cast<int>(run.shop.skills.size()), shopUpgradeCount + shopSpecialCount);
    for (int i = 0; i < shopUpgradeCount + shopSpecialCount; i++)
    {
        CHECK_EQUAL(run.shop.skills[i].upgrade, i < shopUpgradeCount);
    }
    CHECK_EQUAL(static_cast<int>(run.shop.relics.size()), shopRelicCount);
    CHECK(run.shop.relics[0] != run.shop.relics[1]);
    run.gold = relicPrice - 1;
    CHECK(!BuyRelic(run, 0));
    run.gold = relicPrice;
    CHECK(BuyRelic(run, 0));
    CHECK_EQUAL(run.gold, 0);
    CHECK(run.relics.back() == run.shop.relics[0]);
    run.shop.skills[0] = {0, CardId::GuardianBlade, false};
    CHECK(!BuySkill(run, 0));
    run.gold = 1000;
    CHECK(!BuyRelic(run, 0));
    CHECK(BuySkill(run, 0));
    CHECK_EQUAL(run.gold, 1000 - GetCardPrice(CardId::GuardianBlade));
    CHECK(KnowsSkill(run.player.heroes[0], CardId::GuardianBlade));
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

static int FindCheck(EventId event)
{
    const std::vector<EventChoice> &choices = GetEvent(event).choices;
    for (int i = 0; i < static_cast<int>(choices.size()); i++)
    {
        if (choices[i].target > 0)
        {
            return i;
        }
    }
    return -1;
}

static EventResult TryUntil(RunState &run, const RunState &start, int choice, int hero, bool won)
{
    EventResult result;
    for (int seed = 1; seed <= 500; seed++)
    {
        run = start;
        run.rng.seed(static_cast<unsigned>(seed));
        result = ApplyEventChoice(run, choice, hero);
        if (result.done && result.won == won)
        {
            return result;
        }
    }
    CHECK(false);
    return result;
}

TEST(EveryEventHasACheckAndASafeChoice)
{
    for (int i = 0; i < eventCount; i++)
    {
        EventId id = static_cast<EventId>(i);
        CHECK(FindCheck(id) != -1);
        bool safe = false;
        for (const EventChoice &choice : GetEvent(id).choices)
        {
            bool free = choice.target == 0 && !choice.outcomes.empty();
            for (const Outcome &outcome : choice.outcomes)
            {
                free = free && (outcome.type == OutcomeType::Heal || outcome.type == OutcomeType::GainGold);
            }
            safe = safe || free;
        }
        CHECK(safe);
    }
}

TEST(AWonCheckRewardsAndALostOneHurtsTheChosenHero)
{
    RunState start;
    StartTeamRun(start, 100);
    start.event = EventId::OldShrine;
    int choice = FindCheck(EventId::OldShrine);
    int fielded = 1;
    CharacterId id = start.player.heroes[fielded].character;
    int hp = GetRosterHero(start, fielded).hp;
    RunState run;
    EventResult result = TryUntil(run, start, choice, fielded, true);
    CHECK(result.done && result.checked);
    CHECK(result.total >= result.target);
    CHECK(result.hero == id);
    CHECK_EQUAL(static_cast<int>(run.relics.size()), 2);
    CHECK_EQUAL(GetRosterHero(run, fielded).hp, hp);

    result = TryUntil(run, start, choice, fielded, false);
    CHECK(result.total < result.target);
    CHECK_EQUAL(static_cast<int>(run.relics.size()), 1);
    CHECK_EQUAL(GetRosterHero(run, fielded).hp, hp - GetEvent(run.event).choices[choice].loseOutcomes[0].value);
}

TEST(AMatchingHeartLowersTheTarget)
{
    RunState run;
    StartTeamRun(run, 100);
    EventChoice choice;
    choice.target = 15;
    choice.heart = Heart::Fury;
    HeroState wizard = MakeHero(CharacterId::Wizard);
    HeroState knight = MakeHero(CharacterId::Knight);
    CHECK_EQUAL(GetCheckTarget(run, choice, knight), 15);
    CHECK_EQUAL(GetCheckTarget(run, choice, wizard), 15 - heartHelp);
    run.tower = 2;
    CHECK_EQUAL(GetCheckTarget(run, choice, knight), 15 + 2 * targetPerTower);
}

TEST(TheShownChanceIsTheRealChance)
{
    RunState run;
    StartTeamRun(run, 100);
    run.event = EventId::Crossroads;
    int choice = FindCheck(EventId::Crossroads);
    const int tries = 2000;
    for (int hero = 0; hero < maxTeamSize; hero++)
    {
        int wins = 0;
        for (int i = 0; i < tries; i++)
        {
            run.gold = 100;
            wins += ApplyEventChoice(run, choice, hero).won ? 1 : 0;
        }
        int shown = GetCheckChance(run, GetEvent(run.event).choices[choice], GetRosterHero(run, hero));
        CHECK(std::abs(wins * 100 / tries - shown) <= 5);
    }
}

TEST(ReservesCanStillUpgradeTheirSkills)
{
    RunState run;
    StartTeamRun(run, 100);
    CHECK(CanUpgradeSkill(run, maxTeamSize, 0));
}

TEST(TiredFallenOrReserveHeroesCannotTryACheck)
{
    RunState run;
    StartTeamRun(run, 100);
    run.event = EventId::OldShrine;
    int choice = FindCheck(run.event);
    int cost = GetEvent(run.event).choices[choice].loseOutcomes[0].value;
    CHECK(!ApplyEventChoice(run, choice).done);
    run.player.heroes[0].hp = cost;
    CHECK(!CanTryCheck(run, choice, 0));
    run.player.heroes[0].hp = cost + 1;
    CHECK(CanTryCheck(run, choice, 0));
    CHECK(run.bench[0].hp > cost);
    CHECK(!CanTryCheck(run, choice, maxTeamSize));
    CHECK(!ApplyEventChoice(run, choice, maxTeamSize).done);
    for (int i = 0; i < characterCount; i++)
    {
        GetRosterHero(run, i).hp = 1;
    }
    CHECK(std::string(GetEventBlock(run, choice)) == "not enough HP");
    CHECK(!CanChooseEvent(run, choice));
}

TEST(EventsThatCostTooMuchCannotBeChosen)
{
    RunState run;
    StartTeamRun(run, 100);
    run.event = EventId::WanderingSmith;
    run.gold = 49;
    CHECK(!CanChooseEvent(run, 1));
    CHECK(!ApplyEventChoice(run, 1).done);
    run.gold = 50;
    CHECK(ApplyEventChoice(run, 1).done);
    CHECK_EQUAL(run.gold, 0);
    CHECK_EQUAL(CountUpgraded(run), 1);

    run.event = EventId::DemonContract;
    run.player.heroes[1].maxHp = minMaxHpLeft + 6;
    CHECK(!CanChooseEvent(run, 1));
    run.player.heroes[1].maxHp = minMaxHpLeft + 7;
    CHECK(CanChooseEvent(run, 1));
}

TEST(OnlyAFieldedFriendCanUseTheSureChoice)
{
    for (int i = 0; i < eventCount; i++)
    {
        RunState start;
        StartTeamRun(start, 100);
        start.event = static_cast<EventId>(i);
        const std::vector<EventChoice> &choices = GetEvent(start.event).choices;
        int choice = static_cast<int>(choices.size()) - 1;
        CHECK(choices[choice].hasFriend);
        int place = FindRosterHero(start, choices[choice].friendId);
        if (place >= maxTeamSize)
        {
            CHECK(!CanChooseEvent(start, choice));
            CHECK(!ApplyEventChoice(start, choice).done);
            std::swap(start.player.heroes[0], start.bench[place - maxTeamSize]);
            place = 0;
        }
        CHECK(CanChooseEvent(start, choice));
        RunState run = start;
        EventResult result = ApplyEventChoice(run, choice);
        CHECK(result.done && result.won && !result.checked);
        run = start;
        run.player.heroes[place].hp = 0;
        CHECK(!CanChooseEvent(run, choice));
    }
}

TEST(ALessonIsForTheHeroWhoWonTheCheck)
{
    RunState start;
    StartTeamRun(start, 100);
    start.event = EventId::LostScroll;
    int choice = FindCheck(start.event);
    int fielded = 1;
    CardOwner owner = GetCharacter(start.player.heroes[fielded].character).cardOwner;
    RunState run;
    TryUntil(run, start, choice, fielded, true);
    CHECK_EQUAL(static_cast<int>(run.rewardChoices.size()), 1);
    for (const SkillOffer &offer : run.rewardChoices)
    {
        CHECK(!offer.upgrade);
        CHECK_EQUAL(offer.hero, fielded);
        CHECK(GetCard(offer.card).owner == owner);
    }
    CHECK(TakeReward(run, 0));
}

TEST(TheFerryBringsBackAFallenHero)
{
    RunState run;
    StartTeamRun(run, 100);
    run.event = EventId::GhostFerry;
    run.gold = 100;
    CHECK(std::string(GetEventBlock(run, 1)) == "nobody has fallen");
    HeroState &hero = GetRosterHero(run, 1);
    hero.hp = 0;
    CHECK(ApplyEventChoice(run, 1).done);
    CHECK_EQUAL(hero.hp, hero.maxHp * reviveHpPercent / 100);
    CHECK_EQUAL(run.gold, 60);
}

TEST(TheMagpieTakesARelicForGold)
{
    RunState run;
    StartTeamRun(run, 100);
    run.event = EventId::MagpieNest;
    int gold = run.gold;
    int relics = static_cast<int>(run.relics.size());
    CHECK(relics > 0);
    CHECK(ApplyEventChoice(run, 2).done);
    CHECK_EQUAL(static_cast<int>(run.relics.size()), relics - 1);
    CHECK_EQUAL(run.gold, gold + 130);
    run.relics.clear();
    CHECK(std::string(GetEventBlock(run, 2)) == "no relic to give");
}

TEST(AmbushStartsAFightWithAnEliteReward)
{
    RunState run;
    StartTeamRun(run, 100);
    run.event = EventId::Ambush;
    ApplyEventChoice(run, 1);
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
    int met = 0;
    for (int i = 0; i < eventCount; i++)
    {
        met += CanMeetEvent(static_cast<EventId>(i), 0) ? 1 : 0;
    }
    for (int i = 0; i < met; i++)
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
        CHECK_EQUAL(GetRosterSize(run), characterCount);
        CHECK(static_cast<int>(run.player.heroes.size()) <= maxTeamSize);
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

TEST(HeroWithNothingToLearnCannotTryALessonCheck)
{
    RunState run;
    StartTeamRun(run, 100);
    run.tower = 2;
    run.event = EventId::ForgettingPool;
    int choice = FindCheck(run.event);
    CHECK(CanTryCheck(run, choice, 0));
    for (int card = 0; card < cardCount; card++)
    {
        TakeOffer(run, {0, static_cast<CardId>(card), false});
        TakeOffer(run, {0, static_cast<CardId>(card), true});
    }
    CHECK(!CanTryCheck(run, choice, 0));
    CHECK(std::string(GetTryBlock(run, choice, 0)) == "Nothing to learn");
    CHECK(CanTryCheck(run, choice, 1));
}
