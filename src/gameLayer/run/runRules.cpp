#include "runRules.h"
#include <algorithm>
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "events/eventDatabase.h"
#include "relics/relicDatabase.h"

static void AddHeroToTeam(RunState &run, CharacterId id)
{
    const CharacterDefinition &definition = GetCharacter(id);
    run.player.heroes.push_back({definition.id, definition.maxHp, definition.maxHp});
    for (DeckCard card : MakeDeck(definition.startingDeck))
    {
        run.player.masterDeck.push_back(card);
    }
    run.relics.push_back(definition.starterRelic);
}

void StartNewRun(RunState &run, std::uint32_t seed, bool hard, CharacterId starter)
{
    run = RunState{};
    run.seed = seed;
    run.hard = hard;
    run.rng.seed(seed);
    AddHeroToTeam(run, starter);
    run.map = GenerateTowerMap(seed, 0);
    run.currentRoom = run.map.GetStartRoom();
}

static bool IsInTeam(const RunState &run, CharacterId id)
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
    for (int i = 0; i < characterCount && static_cast<int>(run.player.heroes.size()) < maxTeamSize; i++)
    {
        CharacterId id = static_cast<CharacterId>(i);
        if (!IsInTeam(run, id))
        {
            run.joinChoices.push_back(id);
        }
    }
}

bool RecruitHero(RunState &run, int choiceIndex)
{
    if (choiceIndex < 0 || choiceIndex >= static_cast<int>(run.joinChoices.size()))
    {
        return false;
    }
    AddHeroToTeam(run, run.joinChoices[choiceIndex]);
    run.joinChoices.clear();
    return true;
}

static CardOwner PickTeamOwner(RunState &run)
{
    std::uniform_int_distribution<int> pick(0, static_cast<int>(run.player.heroes.size()) - 1);
    return GetCharacter(run.player.heroes[pick(run.rng)].character).cardOwner;
}

static std::vector<CardId> RollTeamCards(RunState &run, int count)
{
    std::vector<CardId> cards;
    int heroCount = static_cast<int>(run.player.heroes.size());
    for (int tries = 0; tries < count * 4 && static_cast<int>(cards.size()) < count; tries++)
    {
        int hero = static_cast<int>(cards.size()) % heroCount;
        CardOwner owner = GetCharacter(run.player.heroes[hero].character).cardOwner;
        for (CardId card : RollRewards(run.rng, 1, owner))
        {
            if (std::find(cards.begin(), cards.end(), card) == cards.end())
            {
                cards.push_back(card);
            }
        }
    }
    return cards;
}

DungeonMap GenerateTowerMap(std::uint32_t seed, int tower)
{
    return DungeonMap::Generate(seed + towerSeedStep * static_cast<std::uint32_t>(tower), tower);
}

bool IsLastTower(const RunState &run)
{
    return run.tower >= towerCount - 1;
}

void EnterNextTower(RunState &run)
{
    run.tower++;
    run.map = GenerateTowerMap(run.seed, run.tower);
    run.currentRoom = run.map.GetStartRoom();
    for (HeroState &hero : run.player.heroes)
    {
        hero.hp = hero.maxHp;
    }
    OfferRecruits(run);
}

static void StockShop(RunState &run)
{
    run.shop = ShopStock{};
    run.shop.cards = RollTeamCards(run, shopCardCount);
    run.shop.cardSold.assign(run.shop.cards.size(), false);
    run.shop.hasRelic = RollRelic(run.rng, run.relics, run.shop.relic, PickTeamOwner(run));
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
        run.hasRewardRelic = RollRelic(run.rng, run.relics, run.rewardRelic, PickTeamOwner(run));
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

static void HealPlayer(RunState &run, int amount)
{
    int hero = GetHurtHero(run.player);
    if (hero != -1)
    {
        HealHero(run.player.heroes[hero], amount);
    }
}

static void ApplyBattleWonRelics(RunState &run)
{
    for (RelicId id : run.relics)
    {
        const Relic &relic = GetRelic(id);
        if (relic.trigger != RelicTrigger::BattleWon)
        {
            continue;
        }

        if (relic.effect.type == EffectType::Heal)
        {
            for (HeroState &hero : run.player.heroes)
            {
                HealHero(hero, relic.effect.value);
            }
        }
        else if (relic.effect.type == EffectType::GainGold)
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
    std::uniform_int_distribution<int> rollGold(elite ? minEliteGold : minCombatGold, elite ? maxEliteGold : maxCombatGold);
    run.rewardGold = rollGold(run.rng);
    if (type == RoomType::Arena)
    {
        run.rewardGold += arenaBonusGold;
    }
    run.gold += run.rewardGold;
    run.hasRewardRelic = elite && RollRelic(run.rng, run.relics, run.rewardRelic, PickTeamOwner(run));
    if (run.hasRewardRelic)
    {
        run.relics.push_back(run.rewardRelic);
    }
    run.rewardChoices = RollTeamCards(run, rewardChoiceCount);
}

void AddRewardCard(RunState &run, int choiceIndex)
{
    if (choiceIndex < 0 || choiceIndex >= static_cast<int>(run.rewardChoices.size()))
    {
        return;
    }

    run.player.masterDeck.push_back({run.rewardChoices[choiceIndex], false});
    run.rewardChoices.clear();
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

void BuyItem(RunState &run, int item)
{
    ShopStock &shop = run.shop;
    int cardCountInShop = static_cast<int>(shop.cards.size());
    if (item >= 0 && item < cardCountInShop && !shop.cardSold[item] && run.gold >= GetCardPrice(shop.cards[item]))
    {
        run.gold -= GetCardPrice(shop.cards[item]);
        run.player.masterDeck.push_back({shop.cards[item], false});
        shop.cardSold[item] = true;
        return;
    }
    if (item == cardCountInShop && shop.hasRelic && !shop.relicSold && run.gold >= relicPrice)
    {
        run.gold -= relicPrice;
        run.relics.push_back(shop.relic);
        shop.relicSold = true;
    }
}

static void GainRandomRelic(RunState &run)
{
    RelicId relic = RelicId::OakShield;
    if (RollRelic(run.rng, run.relics, relic, PickTeamOwner(run)))
    {
        run.relics.push_back(relic);
        return;
    }
    run.gold += noRelicGold;
}

static std::vector<int> FindDeckCards(const RunState &run, bool starterOnly)
{
    std::vector<int> found;
    for (int i = 0; i < static_cast<int>(run.player.masterDeck.size()); i++)
    {
        const DeckCard &card = run.player.masterDeck[i];
        bool wanted = starterOnly ? GetCard(card.id).rarity == CardRarity::Starter : !card.upgraded;
        if (wanted)
        {
            found.push_back(i);
        }
    }
    return found;
}

static int PickRandom(RunState &run, const std::vector<int> &list)
{
    std::uniform_int_distribution<int> pick(0, static_cast<int>(list.size()) - 1);
    return list[pick(run.rng)];
}

static void UpgradeRandomCards(RunState &run, int count)
{
    for (int i = 0; i < count; i++)
    {
        std::vector<int> cards = FindDeckCards(run, false);
        if (cards.empty())
        {
            return;
        }
        run.player.masterDeck[PickRandom(run, cards)].upgraded = true;
    }
}

static void RemoveStarterCards(RunState &run, int count)
{
    for (int i = 0; i < count; i++)
    {
        std::vector<int> cards = FindDeckCards(run, true);
        if (cards.empty() || !CanRemoveDeckCard(run))
        {
            return;
        }
        run.player.masterDeck.erase(run.player.masterDeck.begin() + PickRandom(run, cards));
    }
}

static void ApplyOutcome(RunState &run, const Outcome &outcome)
{
    switch (outcome.type)
    {
    case OutcomeType::LoseHp:
        HurtTeam(run.player, outcome.value);
        break;
    case OutcomeType::Heal:
        HealPlayer(run, outcome.value);
        break;
    case OutcomeType::GainGold:
        run.gold += outcome.value;
        break;
    case OutcomeType::GainRelic:
        GainRandomRelic(run);
        break;
    case OutcomeType::GainCard:
        for (CardId card : RollTeamCards(run, 1))
        {
            run.player.masterDeck.push_back({card, false});
        }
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
    case OutcomeType::UpgradeCard:
        UpgradeRandomCards(run, outcome.value);
        break;
    case OutcomeType::RemoveCard:
        RemoveStarterCards(run, outcome.value);
        break;
    case OutcomeType::GainRareCard:
        run.player.masterDeck.push_back({RollRareCard(run.rng, PickTeamOwner(run)), false});
        break;
    case OutcomeType::ChooseCard:
        run.rewardChoices = RollTeamCards(run, rewardChoiceCount);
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
    case OutcomeType::UpgradeCard:
        return !FindDeckCards(run, false).empty();
    case OutcomeType::RemoveCard:
        return !FindDeckCards(run, true).empty() && CanRemoveDeckCard(run);
    case OutcomeType::Heal:
    case OutcomeType::GainGold:
    case OutcomeType::GainRelic:
    case OutcomeType::GainCard:
    case OutcomeType::GainMaxHp:
    case OutcomeType::GainRareCard:
    case OutcomeType::ChooseCard:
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
        case OutcomeType::UpgradeCard:
            return "no card to upgrade";
        default:
            return "no card to give";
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

    std::uniform_int_distribution<int> roll(1, 100);
    bool lucky = roll(run.rng) <= choice.chance;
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

bool CanUpgradeDeckCard(const RunState &run, int deckIndex)
{
    int deckSize = static_cast<int>(run.player.masterDeck.size());
    return deckIndex >= 0 && deckIndex < deckSize && !run.player.masterDeck[deckIndex].upgraded;
}

bool UpgradeDeckCard(RunState &run, int deckIndex)
{
    if (!CanUpgradeDeckCard(run, deckIndex))
    {
        return false;
    }
    run.player.masterDeck[deckIndex].upgraded = true;
    return true;
}

bool CanRemoveDeckCard(const RunState &run)
{
    return static_cast<int>(run.player.masterDeck.size()) > minDeckSize;
}

bool CanOfferBlood(const RunState &run)
{
    return run.player.heroes[GetHealthyHero(run.player)].hp > shrineHpCost;
}

static void TakeShrineGift(RunState &run)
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

void OfferBlood(RunState &run)
{
    if (!CanOfferBlood(run))
    {
        return;
    }
    HurtTeam(run.player, shrineHpCost);
    TakeShrineGift(run);
}

static bool RemoveDeckCard(RunState &run, int deckIndex)
{
    int deckSize = static_cast<int>(run.player.masterDeck.size());
    if (!CanRemoveDeckCard(run) || deckIndex < 0 || deckIndex >= deckSize)
    {
        return false;
    }
    run.player.masterDeck.erase(run.player.masterDeck.begin() + deckIndex);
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
    run.shop.cards = RollTeamCards(run, shopCardCount);
    run.shop.cardSold.assign(run.shop.cards.size(), false);
}

bool CanBuyRemoval(const RunState &run)
{
    return !run.shop.cardRemoved && run.gold >= removePrice && CanRemoveDeckCard(run);
}

bool BuyRemoval(RunState &run, int deckIndex)
{
    if (!CanBuyRemoval(run) || !RemoveDeckCard(run, deckIndex))
    {
        return false;
    }
    run.gold -= removePrice;
    run.shop.cardRemoved = true;
    return true;
}

bool OfferCard(RunState &run, int deckIndex)
{
    if (!RemoveDeckCard(run, deckIndex))
    {
        return false;
    }
    TakeShrineGift(run);
    return true;
}
