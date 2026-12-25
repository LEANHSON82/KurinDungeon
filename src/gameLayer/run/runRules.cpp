#include "runRules.h"
#include <algorithm>
#include "cards/cardDatabase.h"
#include "cards/technique.h"
#include "characters/characterDatabase.h"
#include "events/eventDatabase.h"
#include "relics/relicDatabase.h"
#include "heroCheck.h"
#include "roster.h"

const int learnPercent = 75;
const int lessonTier = 2;
const int eliteTier = 2;
const int shopTierWeights[highestTier] = {5, 3, 1};

static int RollNumber(RunState &run, int low, int high)
{
    std::uniform_int_distribution<int> roll(low, high);
    return roll(run.rng);
}

static int GetTeamSize(const RunState &run)
{
    return static_cast<int>(run.player.heroes.size());
}

DungeonMap GenerateTowerMap(std::uint32_t seed, int tower, ThemeId theme)
{
    return DungeonMap::Generate(seed + towerSeedStep * static_cast<std::uint32_t>(tower), theme);
}

static void OfferThemes(RunState &run)
{
    run.themeChoices = GetTowerThemes(run.tower);
    run.theme = run.themeChoices[0];
    run.map = GenerateTowerMap(run.seed, run.tower, run.theme);
    run.currentRoom = run.map.GetStartRoom();
}

void StartNewRun(RunState &run, std::uint32_t seed, const std::vector<CharacterId> &team, RelicId relic, bool hard)
{
    run = RunState{};
    run.seed = seed;
    run.hard = hard;
    run.rng.seed(seed);
    FillRoster(run, team);
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        HeroState &hero = GetRosterHero(run, i);
        LearnSpecial(hero, GetSpecialSkills(GetCharacter(hero.character).cardOwner)[0]);
    }
    run.relics.push_back(relic);
    OfferThemes(run);
}

bool ChooseTheme(RunState &run, int choiceIndex)
{
    if (choiceIndex < 0 || choiceIndex >= static_cast<int>(run.themeChoices.size()))
    {
        return false;
    }
    run.theme = run.themeChoices[choiceIndex];
    run.themeChoices.clear();
    run.map = GenerateTowerMap(run.seed, run.tower, run.theme);
    run.currentRoom = run.map.GetStartRoom();
    return true;
}

static std::vector<SkillOffer> GetLearnOffers(const RunState &run, int hero)
{
    std::vector<SkillOffer> offers;
    const HeroState &state = GetRosterHero(run, hero);
    for (CardId id : GetSpecialSkills(GetCharacter(state.character).cardOwner))
    {
        if (!KnowsSkill(state, id))
        {
            offers.push_back({hero, id, false});
        }
    }
    return offers;
}

static std::vector<SkillOffer> GetUpgradeOffers(const RunState &run, int hero)
{
    std::vector<SkillOffer> offers;
    const HeroState &state = GetRosterHero(run, hero);
    for (const DeckCard &skill : GetBasicSkills(state))
    {
        if (!skill.upgraded)
        {
            offers.push_back({hero, skill.id, true});
        }
    }
    return offers;
}

static std::vector<SkillOffer> GetTechniqueOffers(const RunState &run, int hero)
{
    std::vector<SkillOffer> offers;
    for (const DeckCard &skill : GetBasicSkills(GetRosterHero(run, hero)))
    {
        for (int i = 1; skill.technique == TechniqueId::None && i < techniqueCount; i++)
        {
            TechniqueId id = static_cast<TechniqueId>(i);
            if (FitsTechnique(GetCard(skill), id))
            {
                offers.push_back({hero, skill.id, false, id});
            }
        }
    }
    return offers;
}

static int RollShopTier(RunState &run)
{
    int total = 0;
    for (int weight : shopTierWeights)
    {
        total += weight;
    }
    int roll = RollNumber(run, 1, total);
    int tier = 1;
    while (tier < highestTier && roll > shopTierWeights[tier - 1])
    {
        roll -= shopTierWeights[tier - 1];
        tier++;
    }
    return tier;
}

static bool FindLesson(const RunState &run, int hero, int topTier, SkillOffer &lesson)
{
    bool found = false;
    for (const SkillOffer &offer : GetLearnOffers(run, hero))
    {
        if (GetCard(offer.card).tier <= topTier)
        {
            lesson = offer;
            found = true;
        }
    }
    return found;
}

static bool RollHeroOffer(RunState &run, int hero, int topTier, bool learnOnly, SkillOffer &offer)
{
    SkillOffer lesson;
    bool canLearn = FindLesson(run, hero, topTier == anyTier ? RollShopTier(run) : topTier, lesson);
    std::vector<SkillOffer> upgrades = GetUpgradeOffers(run, hero);
    if (!canLearn && (learnOnly || upgrades.empty()))
    {
        return false;
    }
    bool mustLearn = learnOnly || upgrades.empty() || topTier >= eliteTier;
    if (canLearn && (mustLearn || RollNumber(run, 1, 100) <= learnPercent))
    {
        offer = lesson;
        return true;
    }
    offer = upgrades[RollNumber(run, 0, static_cast<int>(upgrades.size()) - 1)];
    return true;
}

static bool HasOffer(const std::vector<SkillOffer> &offers, const SkillOffer &wanted)
{
    for (const SkillOffer &offer : offers)
    {
        if (offer.hero == wanted.hero && offer.card == wanted.card && offer.technique == wanted.technique)
        {
            return true;
        }
    }
    return false;
}

static std::vector<SkillOffer> RollOffersFor(RunState &run, const std::vector<int> &heroes, int count, int topTier, bool learnOnly)
{
    std::vector<SkillOffer> offers;
    for (int tries = 0; !heroes.empty() && tries < count * 6 && static_cast<int>(offers.size()) < count; tries++)
    {
        SkillOffer offer;
        int hero = heroes[tries % static_cast<int>(heroes.size())];
        if (RollHeroOffer(run, hero, topTier, learnOnly, offer) && !HasOffer(offers, offer))
        {
            offers.push_back(offer);
        }
    }
    return offers;
}

std::vector<SkillOffer> RollSkillOffers(RunState &run, int count, int topTier, bool learnOnly)
{
    std::vector<int> heroes;
    for (int i = 0; i < GetTeamSize(run); i++)
    {
        if (run.player.heroes[i].hp > 0)
        {
            heroes.push_back(i);
        }
    }
    std::shuffle(heroes.begin(), heroes.end(), run.rng);
    return RollOffersFor(run, heroes, count, topTier, learnOnly);
}

static bool HasTechnique(const std::vector<SkillOffer> &offers, TechniqueId id)
{
    for (const SkillOffer &offer : offers)
    {
        if (offer.technique == id)
        {
            return true;
        }
    }
    return false;
}

static std::vector<SkillOffer> RollTechniqueOffers(RunState &run, int count)
{
    std::vector<SkillOffer> offers;
    std::vector<int> heroes;
    for (int i = 0; i < GetTeamSize(run); i++)
    {
        heroes.push_back(i);
    }
    std::shuffle(heroes.begin(), heroes.end(), run.rng);
    for (int hero : heroes)
    {
        std::vector<SkillOffer> open = GetTechniqueOffers(run, hero);
        if (run.player.heroes[hero].hp <= 0 || open.empty() || static_cast<int>(offers.size()) == count)
        {
            continue;
        }
        SkillOffer offer = open[RollNumber(run, 0, static_cast<int>(open.size()) - 1)];
        if (!HasTechnique(offers, offer.technique))
        {
            offers.push_back(offer);
        }
    }
    return offers;
}

DeckCard GetKnownCard(const RunState &run, const SkillOffer &offer)
{
    HeroState hero = GetRosterHero(run, offer.hero);
    DeckCard *known = FindSkill(hero, offer.card);
    return known != nullptr ? *known : DeckCard{offer.card, false};
}

DeckCard GetOfferCard(const RunState &run, const SkillOffer &offer)
{
    DeckCard card = GetKnownCard(run, offer);
    card.upgraded = card.upgraded || offer.upgrade;
    card.technique = offer.technique != TechniqueId::None ? offer.technique : card.technique;
    return card;
}

static std::vector<SkillOffer> GetOpenOffers(const RunState &run, const SkillOffer &offer)
{
    if (offer.technique != TechniqueId::None)
    {
        return GetTechniqueOffers(run, offer.hero);
    }
    return offer.upgrade ? GetUpgradeOffers(run, offer.hero) : GetLearnOffers(run, offer.hero);
}

bool CanTakeOffer(const RunState &run, const SkillOffer &offer)
{
    if (offer.hero < 0 || offer.hero >= GetRosterSize(run))
    {
        return false;
    }
    return HasOffer(GetOpenOffers(run, offer), offer);
}

bool TakeOffer(RunState &run, const SkillOffer &offer)
{
    if (!CanTakeOffer(run, offer))
    {
        return false;
    }
    HeroState &hero = GetRosterHero(run, offer.hero);
    if (offer.upgrade || offer.technique != TechniqueId::None)
    {
        *FindSkill(hero, offer.card) = GetOfferCard(run, offer);
    }
    else
    {
        LearnSpecial(hero, offer.card);
    }
    return true;
}

bool CanUpgradeSkill(const RunState &run, int hero, int skill)
{
    if (hero < 0 || hero >= GetRosterSize(run))
    {
        return false;
    }
    std::vector<DeckCard> skills = GetBasicSkills(GetRosterHero(run, hero));
    return skill >= 0 && skill < static_cast<int>(skills.size()) && !skills[skill].upgraded;
}

bool UpgradeSkill(RunState &run, int hero, int skill)
{
    return CanUpgradeSkill(run, hero, skill) && TakeOffer(run, {hero, GetBasicSkills(GetRosterHero(run, hero))[skill].id, true});
}

bool CanUpgradeAnySkill(const RunState &run)
{
    for (int i = 0; i < GetTeamSize(run); i++)
    {
        if (!GetUpgradeOffers(run, i).empty())
        {
            return true;
        }
    }
    return false;
}

static bool CanLearnAnySkill(const RunState &run)
{
    for (int i = 0; i < GetTeamSize(run); i++)
    {
        if (!GetLearnOffers(run, i).empty())
        {
            return true;
        }
    }
    return false;
}

static void UpgradeRandomSkills(RunState &run, int count)
{
    for (int i = 0; i < count; i++)
    {
        std::vector<SkillOffer> all;
        for (int hero = 0; hero < GetTeamSize(run); hero++)
        {
            for (const SkillOffer &offer : GetUpgradeOffers(run, hero))
            {
                all.push_back(offer);
            }
        }
        if (all.empty())
        {
            return;
        }
        TakeOffer(run, all[RollNumber(run, 0, static_cast<int>(all.size()) - 1)]);
    }
}

static void UpgradeRandomSkillsOf(RunState &run, int hero, int count)
{
    for (int i = 0; i < count; i++)
    {
        std::vector<SkillOffer> open = GetUpgradeOffers(run, hero);
        if (open.empty())
        {
            run.gold += noRelicGold;
            return;
        }
        TakeOffer(run, open[RollNumber(run, 0, static_cast<int>(open.size()) - 1)]);
    }
}

bool IsLastTower(const RunState &run)
{
    return run.tower >= towerCount - 1;
}

void EnterNextTower(RunState &run)
{
    run.tower++;
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        if (!GetRosterHero(run, i).fought && !GetUpgradeOffers(run, i).empty())
        {
            UpgradeRandomSkillsOf(run, i, 1);
        }
        HeroState &hero = GetRosterHero(run, i);
        hero.hp = hero.maxHp;
        hero.fought = false;
    }
    run.teamPick = TeamPick::Tower;
    OfferThemes(run);
}

static Keyword RollFavourite(RunState &run)
{
    if (RollNumber(run, 1, 2) == 1)
    {
        return GetTheme(run.theme).keyword;
    }
    int hero = RollNumber(run, 0, static_cast<int>(run.player.heroes.size()) - 1);
    const std::vector<Keyword> &styles = GetCharacter(run.player.heroes[hero].character).styles;
    return styles[RollNumber(run, 0, static_cast<int>(styles.size()) - 1)];
}

static bool RollRunRelic(RunState &run, RelicId &relic)
{
    return RollRelic(run.rng, run.relics, relic, RollFavourite(run));
}

static std::vector<SkillOffer> RollUpgradeOffers(RunState &run, int count)
{
    std::vector<SkillOffer> offers;
    for (int i = 0; i < GetTeamSize(run); i++)
    {
        if (run.player.heroes[i].hp <= 0)
        {
            continue;
        }
        std::vector<SkillOffer> open = GetUpgradeOffers(run, i);
        if (!open.empty())
        {
            offers.push_back(open[RollNumber(run, 0, static_cast<int>(open.size()) - 1)]);
        }
    }
    std::shuffle(offers.begin(), offers.end(), run.rng);
    if (static_cast<int>(offers.size()) > count)
    {
        offers.resize(count);
    }
    return offers;
}

static void StockSkills(RunState &run)
{
    run.shop.skills = RollUpgradeOffers(run, shopUpgradeCount);
    for (const SkillOffer &offer : RollSkillOffers(run, shopSpecialCount, anyTier, true))
    {
        run.shop.skills.push_back(offer);
    }
    run.shop.skillSold.assign(run.shop.skills.size(), false);
}

static void StockShop(RunState &run)
{
    run.shop = ShopStock{};
    StockSkills(run);
    std::vector<RelicId> taken = run.relics;
    for (int i = 0; i < shopRelicCount; i++)
    {
        RelicId relic = RelicId::OakShield;
        if (RollRelic(run.rng, taken, relic, RollFavourite(run)))
        {
            run.shop.relics.push_back(relic);
            taken.push_back(relic);
        }
    }
    run.shop.relicSold.assign(run.shop.relics.size(), false);
}

void RollRoomContents(RunState &run)
{
    switch (run.map.GetRoom(run.currentRoom).type)
    {
    case RoomType::Shop:
        StockShop(run);
        break;
    case RoomType::Event:
        run.event = RollEvent(run.rng, run.seenEvents, run.tower);
        break;
    case RoomType::Treasure:
    case RoomType::Shrine:
        run.hasRewardRelic = RollRunRelic(run, run.rewardRelic);
        break;
    case RoomType::Forge:
    case RoomType::Arena:
    case RoomType::Start:
    case RoomType::Combat:
    case RoomType::Elite:
    case RoomType::Rest:
    case RoomType::Boss:
        break;
    }
}

static void HealEveryone(RunState &run, int amount)
{
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        HealHero(GetRosterHero(run, i), amount);
    }
}

static int GetShare(int maxHp, int percent)
{
    return (maxHp * percent + 99) / 100;
}

static void HealEveryonePercent(RunState &run, int percent)
{
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        HeroState &hero = GetRosterHero(run, i);
        HealHero(hero, GetShare(hero.maxHp, percent));
    }
}

static void ApplyBattleWonRelics(RunState &run)
{
    for (RelicId id : run.relics)
    {
        const Relic &relic = GetRelic(id);
        if (relic.trigger == RelicTrigger::BattleWon && relic.effect.type == EffectType::HealTeam)
        {
            for (HeroState &hero : run.player.heroes)
            {
                HealHero(hero, relic.effect.value + relic.grow * CountStyle(run.player, relic.keyword));
            }
        }
        if (relic.trigger == RelicTrigger::BattleWon && relic.effect.type == EffectType::GainGold)
        {
            run.gold += relic.effect.value;
        }
    }
}

void GiveBattleRewards(RunState &run)
{
    for (HeroState &hero : run.player.heroes)
    {
        hero.fought = true;
    }
    ApplyBattleWonRelics(run);
    RoomType type = run.map.GetRoom(run.currentRoom).type;
    bool elite = type == RoomType::Elite || type == RoomType::Boss || type == RoomType::Arena || !run.eventEnemies.empty();
    run.eventEnemies.clear();
    run.rewardGold = elite ? RollNumber(run, minEliteGold, maxEliteGold) : RollNumber(run, minCombatGold, maxCombatGold);
    if (type == RoomType::Arena)
    {
        run.rewardGold += arenaBonusGold;
    }
    run.gold += run.rewardGold;
    run.hasRewardRelic = elite && RollRunRelic(run, run.rewardRelic);
    if (run.hasRewardRelic)
    {
        run.relics.push_back(run.rewardRelic);
    }
    run.rewardChoices.clear();
    if (!elite)
    {
        run.rewardChoices = RollTechniqueOffers(run, rewardChoiceCount);
    }
}

bool TakeReward(RunState &run, int choiceIndex)
{
    if (choiceIndex < 0 || choiceIndex >= static_cast<int>(run.rewardChoices.size()))
    {
        return false;
    }
    TakeOffer(run, run.rewardChoices[choiceIndex]);
    run.rewardChoices.clear();
    return true;
}

int GetRestHeal(const RunState &run)
{
    return run.hard ? hardRestHeal : restHeal;
}

void RestAtFire(RunState &run)
{
    HealEveryonePercent(run, GetRestHeal(run));
}

bool CanReviveHero(const RunState &run, int hero)
{
    return hero >= 0 && hero < GetRosterSize(run) && GetRosterHero(run, hero).hp <= 0 && run.gold >= revivePrice;
}

static void ReviveHero(HeroState &hero)
{
    hero.hp = GetShare(hero.maxHp, reviveHpPercent);
}

bool BuyRevive(RunState &run, int hero)
{
    if (!CanReviveHero(run, hero))
    {
        return false;
    }
    run.gold -= revivePrice;
    ReviveHero(GetRosterHero(run, hero));
    return true;
}

bool IsAnyoneHurt(const RunState &run)
{
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        const HeroState &hero = GetRosterHero(run, i);
        if (hero.hp > 0 && hero.hp < hero.maxHp)
        {
            return true;
        }
    }
    return false;
}

bool IsAnyoneFallen(const RunState &run)
{
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        if (GetRosterHero(run, i).hp <= 0)
        {
            return true;
        }
    }
    return false;
}

bool CanBuyHeal(const RunState &run, int tier)
{
    return tier >= 0 && tier < healTierCount && run.gold >= healTiers[tier].price && IsAnyoneHurt(run);
}

bool BuyHeal(RunState &run, int tier)
{
    if (!CanBuyHeal(run, tier))
    {
        return false;
    }
    run.gold -= healTiers[tier].price;
    HealEveryonePercent(run, healTiers[tier].percent);
    return true;
}

int GetOfferPrice(const SkillOffer &offer)
{
    return offer.upgrade ? upgradePrice : GetCardPrice(offer.card);
}

bool CanBuySkill(const RunState &run, int item)
{
    const ShopStock &shop = run.shop;
    bool inStock = item >= 0 && item < static_cast<int>(shop.skills.size()) && !shop.skillSold[item];
    return inStock && run.gold >= GetOfferPrice(shop.skills[item]) && CanTakeOffer(run, shop.skills[item]);
}

bool CanBuyRelic(const RunState &run, int item)
{
    const ShopStock &shop = run.shop;
    return item >= 0 && item < static_cast<int>(shop.relics.size()) && !shop.relicSold[item] && run.gold >= relicPrice;
}

bool BuySkill(RunState &run, int item)
{
    if (!CanBuySkill(run, item))
    {
        return false;
    }
    run.gold -= GetOfferPrice(run.shop.skills[item]);
    run.shop.skillSold[item] = true;
    return TakeOffer(run, run.shop.skills[item]);
}

bool BuyRelic(RunState &run, int item)
{
    if (!CanBuyRelic(run, item))
    {
        return false;
    }
    run.gold -= relicPrice;
    run.shop.relicSold[item] = true;
    run.relics.push_back(run.shop.relics[item]);
    return true;
}

int GetRerollPrice(const RunState &run)
{
    return rerollPrice + run.shop.rerolls * rerollPriceStep;
}

bool CanRerollShop(const RunState &run)
{
    return run.gold >= GetRerollPrice(run) && (CanLearnAnySkill(run) || CanUpgradeAnySkill(run));
}

void RerollShop(RunState &run)
{
    if (!CanRerollShop(run))
    {
        return;
    }
    run.gold -= GetRerollPrice(run);
    run.shop.rerolls++;
    StockSkills(run);
}

static int FindPlainRelic(const RunState &run, Keyword keyword, int after)
{
    for (int i = after + 1; i < static_cast<int>(run.relics.size()); i++)
    {
        const Relic &relic = GetRelic(run.relics[i]);
        if (relic.keyword == keyword && !relic.fused)
        {
            return i;
        }
    }
    return -1;
}

std::vector<Keyword> GetFuseChoices(const RunState &run)
{
    std::vector<Keyword> choices;
    for (int i = 1; i < keywordCount; i++)
    {
        Keyword keyword = static_cast<Keyword>(i);
        int first = FindPlainRelic(run, keyword, -1);
        int second = first == -1 ? -1 : FindPlainRelic(run, keyword, first);
        if (CanFuse(run.relics, first, second))
        {
            choices.push_back(keyword);
        }
    }
    return choices;
}

std::vector<RelicId> GetFuseParts(const RunState &run, Keyword keyword)
{
    int first = FindPlainRelic(run, keyword, -1);
    int second = first == -1 ? -1 : FindPlainRelic(run, keyword, first);
    if (second == -1)
    {
        return {};
    }
    return {run.relics[first], run.relics[second]};
}

bool FuseRelics(RunState &run, Keyword keyword)
{
    int first = FindPlainRelic(run, keyword, -1);
    int second = first == -1 ? -1 : FindPlainRelic(run, keyword, first);
    if (run.gold < fusePrice || !CanFuse(run.relics, first, second))
    {
        return false;
    }
    run.gold -= fusePrice;
    run.relics.erase(run.relics.begin() + second);
    run.relics[first] = GetFusedRelic(keyword);
    return true;
}

static void GainRandomRelic(RunState &run)
{
    RelicId relic = RelicId::OakShield;
    if (RollRunRelic(run, relic))
    {
        run.relics.push_back(relic);
        return;
    }
    run.gold += noRelicGold;
}

static void LoseRandomRelic(RunState &run)
{
    if (!run.relics.empty())
    {
        int index = RollNumber(run, 0, static_cast<int>(run.relics.size()) - 1);
        run.relics.erase(run.relics.begin() + index);
    }
}

static int FindFallenHero(const RunState &run)
{
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        if (GetRosterHero(run, i).hp <= 0)
        {
            return i;
        }
    }
    return -1;
}

static void ChangeEveryMaxHp(RunState &run, int amount)
{
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        ChangeMaxHp(GetRosterHero(run, i), amount);
    }
}

static int GetLessonTier(const RunState &run)
{
    return std::min(highestTier, lessonTier + run.tower);
}

static bool CanGetLesson(const RunState &run, int hero)
{
    SkillOffer lesson;
    return FindLesson(run, hero, GetLessonTier(run), lesson) || !GetUpgradeOffers(run, hero).empty();
}

static void OfferLessons(RunState &run, int hero)
{
    int topTier = GetLessonTier(run);
    run.rewardChoices = hero == -1 ? RollSkillOffers(run, rewardChoiceCount, topTier, true) : RollOffersFor(run, {hero}, rewardChoiceCount, topTier, true);
    if (run.rewardChoices.empty())
    {
        run.rewardChoices = hero == -1 ? RollSkillOffers(run, rewardChoiceCount, topTier) : RollOffersFor(run, {hero}, rewardChoiceCount, topTier, false);
    }
    run.rewardGold = 0;
    run.hasRewardRelic = false;
}

static void ApplyOutcome(RunState &run, const Outcome &outcome, int hero)
{
    switch (outcome.type)
    {
    case OutcomeType::LoseHp:
        if (hero == -1)
        {
            HurtTeam(run.player, outcome.value);
        }
        else
        {
            HurtHero(GetRosterHero(run, hero), outcome.value);
        }
        break;
    case OutcomeType::Heal:
        HealEveryone(run, outcome.value);
        break;
    case OutcomeType::GainGold:
        run.gold += outcome.value;
        break;
    case OutcomeType::GainRelic:
        GainRandomRelic(run);
        break;
    case OutcomeType::GainMaxHp:
        ChangeEveryMaxHp(run, outcome.value);
        break;
    case OutcomeType::LoseGold:
        run.gold = std::max(0, run.gold - outcome.value);
        break;
    case OutcomeType::LoseMaxHp:
        ChangeEveryMaxHp(run, -outcome.value);
        break;
    case OutcomeType::UpgradeSkill:
        if (hero == -1)
        {
            UpgradeRandomSkills(run, outcome.value);
        }
        else
        {
            UpgradeRandomSkillsOf(run, hero, outcome.value);
        }
        break;
    case OutcomeType::LearnSkill:
        OfferLessons(run, hero);
        break;
    case OutcomeType::Fight:
        run.eventEnemies = GetEvent(run.event).enemies[run.tower];
        break;
    case OutcomeType::Revive:
        if (FindFallenHero(run) != -1)
        {
            ReviveHero(GetRosterHero(run, FindFallenHero(run)));
        }
        break;
    case OutcomeType::LoseRelic:
        LoseRandomRelic(run);
        break;
    }
}

static int GetLowestMaxHp(const RunState &run)
{
    int lowest = GetRosterHero(run, 0).maxHp;
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        lowest = std::min(lowest, GetRosterHero(run, i).maxHp);
    }
    return lowest;
}

static const char *GetOutcomeBlock(const RunState &run, const Outcome &outcome, int hero)
{
    switch (outcome.type)
    {
    case OutcomeType::LoseHp:
        return run.player.heroes[GetHealthyHero(run.player)].hp > outcome.value ? "" : "not enough HP";
    case OutcomeType::LoseGold:
        return run.gold >= outcome.value ? "" : "not enough gold";
    case OutcomeType::LoseMaxHp:
        return GetLowestMaxHp(run) > outcome.value + minMaxHpLeft ? "" : "not enough HP";
    case OutcomeType::UpgradeSkill:
    {
        bool open = hero == -1 ? CanUpgradeAnySkill(run) : !GetUpgradeOffers(run, hero).empty();
        return open ? "" : "no skill to upgrade";
    }
    case OutcomeType::LearnSkill:
    {
        bool open = hero == -1 ? CanLearnAnySkill(run) : CanGetLesson(run, hero);
        return open ? "" : "no skill to learn";
    }
    case OutcomeType::Revive:
        return FindFallenHero(run) != -1 ? "" : "nobody has fallen";
    case OutcomeType::LoseRelic:
        return run.relics.empty() ? "no relic to give" : "";
    case OutcomeType::Heal:
    case OutcomeType::GainGold:
    case OutcomeType::GainRelic:
    case OutcomeType::GainMaxHp:
    case OutcomeType::Fight:
        break;
    }
    return "";
}

const char *GetTryBlock(const RunState &run, int choiceIndex, int hero)
{
    const EventChoice &choice = GetEvent(run.event).choices[choiceIndex];
    int hp = GetRosterHero(run, hero).hp;
    if (hp <= 0)
    {
        return "Fallen";
    }
    for (const Outcome &outcome : choice.loseOutcomes)
    {
        if (outcome.type == OutcomeType::LoseHp && hp <= outcome.value)
        {
            return "Too hurt";
        }
    }
    for (const Outcome &outcome : choice.winOutcomes)
    {
        if (outcome.type == OutcomeType::LearnSkill && !CanGetLesson(run, hero))
        {
            return "Nothing to learn";
        }
    }
    return "";
}

bool CanTryCheck(const RunState &run, int choiceIndex, int hero)
{
    return hero >= 0 && hero < GetTeamSize(run) && GetTryBlock(run, choiceIndex, hero)[0] == '\0';
}

static bool CanAnyoneTry(const RunState &run, int choiceIndex)
{
    for (int i = 0; i < GetTeamSize(run); i++)
    {
        if (CanTryCheck(run, choiceIndex, i))
        {
            return true;
        }
    }
    return false;
}

static int GetFriend(const RunState &run, const EventChoice &choice)
{
    int hero = choice.hasFriend ? FindRosterHero(run, choice.friendId) : -1;
    bool ready = hero != -1 && hero < GetTeamSize(run) && GetRosterHero(run, hero).hp > 0;
    return ready ? hero : -1;
}

bool IsFriendReady(const RunState &run, int choiceIndex)
{
    return GetFriend(run, GetEvent(run.event).choices[choiceIndex]) != -1;
}

const char *GetEventBlock(const RunState &run, int choiceIndex)
{
    const EventChoice &choice = GetEvent(run.event).choices[choiceIndex];
    if (choice.hasFriend && GetFriend(run, choice) == -1)
    {
        return "not in the team";
    }
    for (const Outcome &outcome : choice.outcomes)
    {
        const char *block = GetOutcomeBlock(run, outcome, GetFriend(run, choice));
        if (block[0] != '\0')
        {
            return block;
        }
    }
    return choice.target > 0 && !CanAnyoneTry(run, choiceIndex) ? "not enough HP" : "";
}

bool CanChooseEvent(const RunState &run, int choiceIndex)
{
    int count = static_cast<int>(GetEvent(run.event).choices.size());
    return choiceIndex >= 0 && choiceIndex < count && GetEventBlock(run, choiceIndex)[0] == '\0';
}

static void ApplyOutcomes(RunState &run, const std::vector<Outcome> &outcomes, int hero)
{
    for (const Outcome &outcome : outcomes)
    {
        ApplyOutcome(run, outcome, hero);
    }
}

EventResult ApplyEventChoice(RunState &run, int choiceIndex, int hero)
{
    EventResult result;
    if (!CanChooseEvent(run, choiceIndex))
    {
        return result;
    }
    const EventChoice &choice = GetEvent(run.event).choices[choiceIndex];
    if (choice.target == 0)
    {
        ApplyOutcomes(run, choice.outcomes, GetFriend(run, choice));
        result.done = true;
        return result;
    }
    if (!CanTryCheck(run, choiceIndex, hero))
    {
        return result;
    }

    const HeroState &roller = GetRosterHero(run, hero);
    result.done = true;
    result.checked = true;
    result.hero = roller.character;
    result.target = GetCheckTarget(run, choice, roller);
    for (const DiceRange &die : GetCheckDice(roller))
    {
        result.total += RollNumber(run, die.low, die.high);
    }
    result.won = result.total >= result.target;
    ApplyOutcomes(run, choice.outcomes, -1);
    ApplyOutcomes(run, result.won ? choice.winOutcomes : choice.loseOutcomes, hero);
    return result;
}

void OpenTreasure(RunState &run)
{
    if (run.hasRewardRelic)
    {
        run.relics.push_back(run.rewardRelic);
    }
    else
    {
        run.gold += noRelicGold;
    }
    run.hasRewardRelic = false;
}

bool CanOfferBlood(const RunState &run)
{
    return run.player.heroes[GetHealthyHero(run.player)].hp > shrineHpCost;
}

void OfferBlood(RunState &run)
{
    if (!CanOfferBlood(run))
    {
        return;
    }
    HurtTeam(run.player, shrineHpCost);
    OpenTreasure(run);
}
