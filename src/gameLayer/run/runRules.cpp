#include "runRules.h"
#include <algorithm>
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "events/eventDatabase.h"
#include "relics/relicDatabase.h"

void StartNewRun(RunState &run, CharacterId character, std::uint32_t seed, bool hard)
{
    run = RunState{};
    run.seed = seed;
    run.hard = hard;
    run.rng.seed(seed);

    const CharacterDefinition &definition = GetCharacter(character);
    run.player.character = character;
    run.player.maxHp = definition.maxHp;
    run.player.hp = definition.maxHp;
    run.player.masterDeck = MakeDeck(definition.startingDeck);
    run.relics = {definition.starterRelic};
    run.map = GenerateTowerMap(seed, 0);
    run.currentRoom = run.map.GetStartRoom();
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
    run.player.hp = run.player.maxHp;
}

static void StockShop(RunState &run)
{
    run.shop = ShopStock{};
    run.shop.cards = RollRewards(run.rng, shopCardCount, GetCharacter(run.player.character).cardOwner);
    run.shop.cardSold.assign(run.shop.cards.size(), false);
    run.shop.hasRelic = RollRelic(run.rng, run.relics, run.shop.relic, GetCharacter(run.player.character).cardOwner);
}

void RollRoomContents(RunState &run)
{
    switch (run.map.GetRoom(run.currentRoom).type)
    {
    case RoomType::Shop:
        StockShop(run);
        break;
    case RoomType::Event:
        run.event = RollEvent(run.rng, run.seenEvents);
        break;
    case RoomType::Treasure:
    case RoomType::Shrine:
        run.hasRewardRelic = RollRelic(run.rng, run.relics, run.rewardRelic, GetCharacter(run.player.character).cardOwner);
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
    run.player.hp = std::min(run.player.hp + amount, run.player.maxHp);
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
            HealPlayer(run, relic.effect.value);
        }
        else if (relic.effect.type == EffectType::GainGold)
        {
            run.gold += relic.effect.value;
        }
    }
}

void GiveBattleRewards(RunState &run)
{
    ApplyBattleWonRelics(run);
    RoomType type = run.map.GetRoom(run.currentRoom).type;
    bool elite = type == RoomType::Elite || type == RoomType::Boss || type == RoomType::Arena;
    std::uniform_int_distribution<int> rollGold(elite ? minEliteGold : minCombatGold, elite ? maxEliteGold : maxCombatGold);
    run.rewardGold = rollGold(run.rng);
    if (type == RoomType::Arena)
    {
        run.rewardGold += arenaBonusGold;
    }
    run.gold += run.rewardGold;
    run.hasRewardRelic = elite && RollRelic(run.rng, run.relics, run.rewardRelic, GetCharacter(run.player.character).cardOwner);
    if (run.hasRewardRelic)
    {
        run.relics.push_back(run.rewardRelic);
    }
    run.rewardChoices = RollRewards(run.rng, rewardChoiceCount, GetCharacter(run.player.character).cardOwner);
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
    HealPlayer(run, GetRestHeal(run));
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
    if (RollRelic(run.rng, run.relics, relic, GetCharacter(run.player.character).cardOwner))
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
        run.player.hp = std::max(1, run.player.hp - outcome.value);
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
        for (CardId card : RollRewards(run.rng, 1, GetCharacter(run.player.character).cardOwner))
        {
            run.player.masterDeck.push_back({card, false});
        }
        break;
    case OutcomeType::GainMaxHp:
        run.player.maxHp += outcome.value;
        run.player.hp += outcome.value;
        break;
    }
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
        if (outcome.type == OutcomeType::LoseHp && run.player.hp <= outcome.value)
        {
            return false;
        }
    }
    return true;
}

void ApplyEventChoice(RunState &run, int choiceIndex)
{
    if (!CanChooseEvent(run, choiceIndex))
    {
        return;
    }

    const Event &event = GetEvent(run.event);
    for (const Outcome &outcome : event.choices[choiceIndex].outcomes)
    {
        ApplyOutcome(run, outcome);
    }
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
    return run.player.hp > shrineHpCost;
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
    run.player.hp -= shrineHpCost;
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
