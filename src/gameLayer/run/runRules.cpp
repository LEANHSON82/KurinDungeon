#include "runRules.h"
#include <algorithm>
#include "cards/cardDatabase.h"
#include "cards/skillBag.h"
#include "characters/characterDatabase.h"
#include "events/eventDatabase.h"
#include "relics/relicDatabase.h"
#include "heroCheck.h"
#include "roster.h"

const int learnPercent = 60;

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
    for (CardId id : GetLearnableSkills(GetCharacter(state.character).cardOwner))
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
    for (const DeckCard &skill : state.skills)
    {
        if (!skill.upgraded)
        {
            offers.push_back({hero, skill.id, true});
        }
    }
    if (!state.guard.upgraded)
    {
        offers.push_back({hero, state.guard.id, true});
    }
    return offers;
}

static int GetOfferWeight(const SkillOffer &offer)
{
    if (offer.upgrade)
    {
        return 1;
    }
    switch (GetCard(offer.card).rarity)
    {
    case CardRarity::Rare:
        return 1;
    case CardRarity::Uncommon:
        return 3;
    case CardRarity::Starter:
    case CardRarity::Common:
        break;
    }
    return 5;
}

static SkillOffer PickOffer(RunState &run, const std::vector<SkillOffer> &offers)
{
    int total = 0;
    for (const SkillOffer &offer : offers)
    {
        total += GetOfferWeight(offer);
    }
    int roll = RollNumber(run, 1, total);
    for (const SkillOffer &offer : offers)
    {
        roll -= GetOfferWeight(offer);
        if (roll <= 0)
        {
            return offer;
        }
    }
    return offers.back();
}

static bool RollHeroOffer(RunState &run, int hero, bool learnOnly, SkillOffer &offer)
{
    std::vector<SkillOffer> learn = GetLearnOffers(run, hero);
    std::vector<SkillOffer> upgrade;
    if (!learnOnly)
    {
        upgrade = GetUpgradeOffers(run, hero);
    }
    if (learn.empty() && upgrade.empty())
    {
        return false;
    }
    bool learns = !learn.empty() && (upgrade.empty() || RollNumber(run, 1, 100) <= learnPercent);
    offer = PickOffer(run, learns ? learn : upgrade);
    return true;
}

static bool HasOffer(const std::vector<SkillOffer> &offers, const SkillOffer &wanted)
{
    for (const SkillOffer &offer : offers)
    {
        if (offer.hero == wanted.hero && offer.card == wanted.card)
        {
            return true;
        }
    }
    return false;
}

static std::vector<SkillOffer> RollOffersFor(RunState &run, const std::vector<int> &heroes, int count, bool learnOnly)
{
    std::vector<SkillOffer> offers;
    for (int tries = 0; !heroes.empty() && tries < count * 6 && static_cast<int>(offers.size()) < count; tries++)
    {
        SkillOffer offer;
        int hero = heroes[tries % static_cast<int>(heroes.size())];
        if (RollHeroOffer(run, hero, learnOnly, offer) && !HasOffer(offers, offer))
        {
            offers.push_back(offer);
        }
    }
    return offers;
}

std::vector<SkillOffer> RollSkillOffers(RunState &run, int count, bool learnOnly)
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
    return RollOffersFor(run, heroes, count, learnOnly);
}

static const DeckCard &GetHeroSkill(const HeroState &hero, int skill)
{
    return skill < static_cast<int>(hero.skills.size()) ? hero.skills[skill] : hero.guard;
}

static DeckCard &GetHeroSkill(HeroState &hero, int skill)
{
    return skill < static_cast<int>(hero.skills.size()) ? hero.skills[skill] : hero.guard;
}

DeckCard GetReplacedSkill(const RunState &run, const SkillOffer &offer)
{
    return GetHeroSkill(GetRosterHero(run, offer.hero), GetSkillSlot(offer.card));
}

static DeckCard *FindSkill(HeroState &hero, CardId id)
{
    for (DeckCard &skill : hero.skills)
    {
        if (skill.id == id)
        {
            return &skill;
        }
    }
    return hero.guard.id == id ? &hero.guard : nullptr;
}

bool CanTakeOffer(const RunState &run, const SkillOffer &offer)
{
    if (offer.hero < 0 || offer.hero >= GetRosterSize(run))
    {
        return false;
    }
    std::vector<SkillOffer> open = offer.upgrade ? GetUpgradeOffers(run, offer.hero) : GetLearnOffers(run, offer.hero);
    return HasOffer(open, offer);
}

bool TakeOffer(RunState &run, const SkillOffer &offer)
{
    if (!CanTakeOffer(run, offer))
    {
        return false;
    }
    HeroState &hero = GetRosterHero(run, offer.hero);
    if (offer.upgrade)
    {
        FindSkill(hero, offer.card)->upgraded = true;
    }
    else
    {
        GetHeroSkill(hero, GetSkillSlot(offer.card)).id = offer.card;
    }
    return true;
}

bool CanUpgradeSkill(const RunState &run, int hero, int skill)
{
    if (hero < 0 || hero >= GetRosterSize(run) || skill < 0)
    {
        return false;
    }
    const HeroState &state = GetRosterHero(run, hero);
    return skill <= static_cast<int>(state.skills.size()) && !GetHeroSkill(state, skill).upgraded;
}

bool UpgradeSkill(RunState &run, int hero, int skill)
{
    return CanUpgradeSkill(run, hero, skill) && TakeOffer(run, {hero, GetHeroSkill(GetRosterHero(run, hero), skill).id, true});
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

static bool RollRunRelic(RunState &run, RelicId &relic)
{
    return RollRelic(run.rng, run.relics, relic, GetTheme(run.theme).keyword);
}

static void StockSkills(RunState &run)
{
    run.shop.skills = RollSkillOffers(run, shopSkillCount);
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
        if (RollRelic(run.rng, taken, relic, GetTheme(run.theme).keyword))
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
                HealHero(hero, relic.effect.value);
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
    run.rewardChoices = RollSkillOffers(run, rewardChoiceCount);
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

bool CanHealHero(const RunState &run, int hero)
{
    if (hero < 0 || hero >= GetRosterSize(run))
    {
        return false;
    }
    const HeroState &state = GetRosterHero(run, hero);
    return state.hp > 0 && state.hp < state.maxHp && run.gold >= healHeroPrice;
}

bool BuyHeal(RunState &run, int hero)
{
    if (!CanHealHero(run, hero))
    {
        return false;
    }
    run.gold -= healHeroPrice;
    HeroState &state = GetRosterHero(run, hero);
    HealHero(state, GetShare(state.maxHp, healHeroPercent));
    return true;
}

bool CanReviveHero(const RunState &run, int hero)
{
    return hero >= 0 && hero < GetRosterSize(run) && GetRosterHero(run, hero).hp <= 0 && run.gold >= revivePrice;
}

bool BuyRevive(RunState &run, int hero)
{
    if (!CanReviveHero(run, hero))
    {
        return false;
    }
    run.gold -= revivePrice;
    HeroState &state = GetRosterHero(run, hero);
    state.hp = GetShare(state.maxHp, reviveHpPercent);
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

bool CanHealAll(const RunState &run)
{
    return run.gold >= healAllPrice && IsAnyoneHurt(run);
}

bool BuyHealAll(RunState &run)
{
    if (!CanHealAll(run))
    {
        return false;
    }
    run.gold -= healAllPrice;
    HealEveryonePercent(run, healAllPercent);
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
    return run.gold >= GetRerollPrice(run);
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

static void ChangeEveryMaxHp(RunState &run, int amount)
{
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        ChangeMaxHp(GetRosterHero(run, i), amount);
    }
}

static void OfferLessons(RunState &run, int hero)
{
    run.rewardChoices = hero == -1 ? RollSkillOffers(run, rewardChoiceCount, true) : RollOffersFor(run, {hero}, rewardChoiceCount, true);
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

static const char *GetOutcomeBlock(const RunState &run, const Outcome &outcome)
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
        return CanUpgradeAnySkill(run) ? "" : "no skill to upgrade";
    case OutcomeType::LearnSkill:
        return CanLearnAnySkill(run) ? "" : "no skill to learn";
    case OutcomeType::Heal:
    case OutcomeType::GainGold:
    case OutcomeType::GainRelic:
    case OutcomeType::GainMaxHp:
    case OutcomeType::Fight:
        break;
    }
    return "";
}

bool CanTryCheck(const RunState &run, int choiceIndex, int hero)
{
    if (hero < 0 || hero >= GetRosterSize(run))
    {
        return false;
    }
    int hp = GetRosterHero(run, hero).hp;
    for (const Outcome &outcome : GetEvent(run.event).choices[choiceIndex].loseOutcomes)
    {
        if (outcome.type == OutcomeType::LoseHp && hp <= outcome.value)
        {
            return false;
        }
    }
    return hp > 0;
}

static bool CanAnyoneTry(const RunState &run, int choiceIndex)
{
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        if (CanTryCheck(run, choiceIndex, i))
        {
            return true;
        }
    }
    return false;
}

const char *GetEventBlock(const RunState &run, int choiceIndex)
{
    const EventChoice &choice = GetEvent(run.event).choices[choiceIndex];
    for (const Outcome &outcome : choice.outcomes)
    {
        const char *block = GetOutcomeBlock(run, outcome);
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
        ApplyOutcomes(run, choice.outcomes, -1);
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
