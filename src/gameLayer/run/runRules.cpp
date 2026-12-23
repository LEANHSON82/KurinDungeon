#include "runRules.h"
#include <algorithm>
#include "cards/cardDatabase.h"
#include "cards/skillBag.h"
#include "characters/characterDatabase.h"
#include "events/eventDatabase.h"
#include "relics/relicDatabase.h"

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
    for (CharacterId id : team)
    {
        run.player.heroes.push_back(MakeHero(id));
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

bool IsInTeam(const RunState &run, CharacterId id)
{
    for (const HeroState &hero : run.player.heroes)
    {
        if (hero.character == id)
        {
            return true;
        }
    }
    return false;
}

void OfferRecruits(RunState &run)
{
    run.joinChoices.clear();
    for (int i = 0; i < characterCount && GetTeamSize(run) < maxTeamSize; i++)
    {
        CharacterId id = static_cast<CharacterId>(i);
        if (!IsInTeam(run, id))
        {
            run.joinChoices.push_back(id);
        }
    }
    std::shuffle(run.joinChoices.begin(), run.joinChoices.end(), run.rng);
    if (static_cast<int>(run.joinChoices.size()) > recruitChoiceCount)
    {
        run.joinChoices.resize(recruitChoiceCount);
    }
}

static std::vector<SkillOffer> GetLearnOffers(const RunState &run, int hero)
{
    std::vector<SkillOffer> offers;
    const HeroState &state = run.player.heroes[hero];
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
    const HeroState &state = run.player.heroes[hero];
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

std::vector<SkillOffer> RollSkillOffers(RunState &run, int count, bool learnOnly)
{
    std::vector<int> heroes;
    for (int i = 0; i < GetTeamSize(run); i++)
    {
        heroes.push_back(i);
    }
    std::shuffle(heroes.begin(), heroes.end(), run.rng);

    std::vector<SkillOffer> offers;
    for (int tries = 0; tries < count * 6 && static_cast<int>(offers.size()) < count; tries++)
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
    return GetHeroSkill(run.player.heroes[offer.hero], GetSkillSlot(offer.card));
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
    if (offer.hero < 0 || offer.hero >= GetTeamSize(run))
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
    HeroState &hero = run.player.heroes[offer.hero];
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
    if (hero < 0 || hero >= GetTeamSize(run) || skill < 0)
    {
        return false;
    }
    const HeroState &state = run.player.heroes[hero];
    return skill <= static_cast<int>(state.skills.size()) && !GetHeroSkill(state, skill).upgraded;
}

bool UpgradeSkill(RunState &run, int hero, int skill)
{
    return CanUpgradeSkill(run, hero, skill) && TakeOffer(run, {hero, GetHeroSkill(run.player.heroes[hero], skill).id, true});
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

bool RecruitHero(RunState &run, int choiceIndex)
{
    if (choiceIndex < 0 || choiceIndex >= static_cast<int>(run.joinChoices.size()))
    {
        return false;
    }
    run.player.heroes.push_back(MakeHero(run.joinChoices[choiceIndex]));
    run.joinChoices.clear();
    int hero = GetTeamSize(run) - 1;
    for (int i = 0; i < run.tower; i++)
    {
        SkillOffer learned;
        if (RollHeroOffer(run, hero, true, learned))
        {
            TakeOffer(run, learned);
        }
        SkillOffer better = PickOffer(run, GetUpgradeOffers(run, hero));
        TakeOffer(run, better);
    }
    return true;
}

bool IsLastTower(const RunState &run)
{
    return run.tower >= towerCount - 1;
}

void EnterNextTower(RunState &run)
{
    run.tower++;
    for (HeroState &hero : run.player.heroes)
    {
        hero.hp = hero.maxHp;
    }
    OfferThemes(run);
    OfferRecruits(run);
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
    for (HeroState &hero : run.player.heroes)
    {
        HealHero(hero, amount);
    }
}

static void ApplyBattleWonRelics(RunState &run)
{
    for (RelicId id : run.relics)
    {
        const Relic &relic = GetRelic(id);
        if (relic.trigger == RelicTrigger::BattleWon && relic.effect.type == EffectType::HealTeam)
        {
            HealEveryone(run, relic.effect.value);
        }
        if (relic.trigger == RelicTrigger::BattleWon && relic.effect.type == EffectType::GainGold)
        {
            run.gold += relic.effect.value;
        }
    }
}

void GiveBattleRewards(RunState &run)
{
    ReviveTeam(run.player);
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
    for (HeroState &hero : run.player.heroes)
    {
        HealHero(hero, (hero.maxHp * GetRestHeal(run) + 99) / 100);
    }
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

static void ApplyOutcome(RunState &run, const Outcome &outcome)
{
    switch (outcome.type)
    {
    case OutcomeType::LoseHp:
        HurtTeam(run.player, outcome.value);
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
        ChangeTeamMaxHp(run.player, outcome.value);
        break;
    case OutcomeType::LoseGold:
        run.gold = std::max(0, run.gold - outcome.value);
        break;
    case OutcomeType::LoseMaxHp:
        ChangeTeamMaxHp(run.player, -outcome.value);
        break;
    case OutcomeType::UpgradeSkill:
        UpgradeRandomSkills(run, outcome.value);
        break;
    case OutcomeType::LearnSkill:
        run.rewardChoices = RollSkillOffers(run, rewardChoiceCount, true);
        run.rewardGold = 0;
        run.hasRewardRelic = false;
        break;
    case OutcomeType::Fight:
        run.eventEnemies = GetEvent(run.event).enemies[run.tower];
        break;
    }
}

static int GetLowestMaxHp(const RunState &run)
{
    int lowest = run.player.heroes[0].maxHp;
    for (const HeroState &hero : run.player.heroes)
    {
        lowest = std::min(lowest, hero.maxHp);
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

static bool CanTakeOutcome(const RunState &run, const Outcome &outcome)
{
    switch (outcome.type)
    {
    case OutcomeType::LoseHp:
        return run.player.heroes[GetHealthyHero(run.player)].hp > outcome.value;
    case OutcomeType::LoseGold:
        return run.gold >= outcome.value;
    case OutcomeType::LoseMaxHp:
        return GetLowestMaxHp(run) > outcome.value + minMaxHpLeft;
    case OutcomeType::UpgradeSkill:
        return CanUpgradeAnySkill(run);
    case OutcomeType::LearnSkill:
        return CanLearnAnySkill(run);
    case OutcomeType::Heal:
    case OutcomeType::GainGold:
    case OutcomeType::GainRelic:
    case OutcomeType::GainMaxHp:
    case OutcomeType::Fight:
        break;
    }
    return true;
}

bool CanChooseEvent(const RunState &run, int choiceIndex)
{
    const Event &event = GetEvent(run.event);
    if (choiceIndex < 0 || choiceIndex >= static_cast<int>(event.choices.size()))
    {
        return false;
    }

    for (const Outcome &outcome : event.choices[choiceIndex].outcomes)
    {
        if (!CanTakeOutcome(run, outcome))
        {
            return false;
        }
    }
    return true;
}

const char *GetEventBlock(const RunState &run, int choiceIndex)
{
    for (const Outcome &outcome : GetEvent(run.event).choices[choiceIndex].outcomes)
    {
        if (CanTakeOutcome(run, outcome))
        {
            continue;
        }
        switch (outcome.type)
        {
        case OutcomeType::LoseHp:
        case OutcomeType::LoseMaxHp:
            return "not enough HP";
        case OutcomeType::LoseGold:
            return "not enough gold";
        case OutcomeType::UpgradeSkill:
            return "no skill to upgrade";
        default:
            return "no skill to learn";
        }
    }
    return "";
}

bool ApplyEventChoice(RunState &run, int choiceIndex)
{
    if (!CanChooseEvent(run, choiceIndex))
    {
        return false;
    }

    const EventChoice &choice = GetEvent(run.event).choices[choiceIndex];
    for (const Outcome &outcome : choice.outcomes)
    {
        ApplyOutcome(run, outcome);
    }
    if (choice.chance == 0)
    {
        return true;
    }

    bool lucky = RollNumber(run, 1, 100) <= choice.chance;
    if (lucky)
    {
        for (const Outcome &outcome : choice.winOutcomes)
        {
            ApplyOutcome(run, outcome);
        }
    }
    return lucky;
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
