#include "cardDatabase.h"
#include <algorithm>
#include "data/cardLoader.h"

const int commonWeight = 60;
const int uncommonWeight = 30;
const int rareWeight = 10;
const int valueUpgrade = 3;
const int statusUpgrade = 1;
const int statusUpgradeBig = 2;
const int perAttackUpgrade = 2;
const int rewardChoiceGroups = 3;

static std::vector<Card> cards;
static std::vector<Card> upgradedCards;

const Card &GetCard(CardId id)
{
    return cards[static_cast<int>(id)];
}

static int GetStatusUpgrade(StatusType status)
{
    if (status == StatusType::Poison || status == StatusType::Burn || status == StatusType::Radiance || status == StatusType::Cinders)
    {
        return statusUpgradeBig;
    }
    if (status == StatusType::Fortress || status == StatusType::Rhythm || status == StatusType::ToxicTips)
    {
        return 0;
    }
    return statusUpgrade;
}

static Card UpgradeCard(Card card)
{
    bool improved = false;
    int dice = 0;
    for (const Effect &effect : card.effects)
    {
        dice += effect.type == EffectType::Damage || effect.type == EffectType::Block ? 1 : 0;
    }
    int dieUpgrade = dice > 0 ? (valueUpgrade + dice - 1) / dice : 0;
    for (Effect &effect : card.effects)
    {
        if (effect.type == EffectType::Damage || effect.type == EffectType::Block)
        {
            effect.value += dieUpgrade;
            improved = true;
        }
        else if (effect.type == EffectType::Heal)
        {
            effect.value += valueUpgrade;
            improved = true;
        }
        else if (effect.type == EffectType::ApplyStatus && GetStatusUpgrade(effect.status) > 0)
        {
            effect.value += GetStatusUpgrade(effect.status);
            improved = true;
        }
        else if (effect.type == EffectType::DamagePerAttack)
        {
            effect.value += perAttackUpgrade;
            improved = true;
        }
    }
    for (Effect &effect : card.effects)
    {
        if (!improved && (effect.type == EffectType::DrawCards || effect.type == EffectType::GainEnergy))
        {
            effect.value++;
            improved = true;
        }
    }
    if (!improved && card.cost > 0)
    {
        card.cost--;
    }
    card.upgraded = true;
    return card;
}

void LoadCards(const std::string &folder)
{
    cards = ReadAllCards(folder);
    upgradedCards.clear();
    for (const Card &card : cards)
    {
        upgradedCards.push_back(UpgradeCard(card));
    }
}

const Card &GetCard(DeckCard card)
{
    if (card.upgraded)
    {
        return upgradedCards[static_cast<int>(card.id)];
    }
    return GetCard(card.id);
}

std::vector<DeckCard> MakeDeck(const std::vector<CardId> &ids)
{
    std::vector<DeckCard> deck;
    for (CardId id : ids)
    {
        deck.push_back({id, false});
    }
    return deck;
}

static CardRarity RollRarity(std::mt19937 &rng)
{
    std::uniform_int_distribution<int> roll(1, commonWeight + uncommonWeight + rareWeight);
    int value = roll(rng);
    if (value <= commonWeight)
    {
        return CardRarity::Common;
    }
    if (value <= commonWeight + uncommonWeight)
    {
        return CardRarity::Uncommon;
    }
    return CardRarity::Rare;
}

static bool IsWantedKind(const Card &card, int choiceIndex, int count)
{
    if (count < rewardChoiceGroups)
    {
        return true;
    }
    if (choiceIndex == 0)
    {
        return card.kind == CardKind::Attack;
    }
    if (choiceIndex == 1)
    {
        return card.kind != CardKind::Attack;
    }
    return true;
}

static std::vector<CardId> GetCardsOfRarity(CardRarity rarity, CardOwner owner, const std::vector<CardId> &taken, int choiceIndex, int count)
{
    std::vector<CardId> pool;
    for (int i = 0; i < cardCount; i++)
    {
        CardId id = static_cast<CardId>(i);
        const Card &card = GetCard(id);
        bool alreadyTaken = std::find(taken.begin(), taken.end(), id) != taken.end();
        bool usable = card.owner == owner || card.owner == CardOwner::Neutral;
        if (card.rarity == rarity && usable && !alreadyTaken && IsWantedKind(card, choiceIndex, count))
        {
            pool.push_back(id);
        }
    }
    return pool;
}

std::vector<CardId> RollRewards(std::mt19937 &rng, int count, CardOwner owner)
{
    std::vector<CardId> choices;
    for (int i = 0; i < count; i++)
    {
        std::vector<CardId> pool = GetCardsOfRarity(RollRarity(rng), owner, choices, i, count);
        if (pool.empty())
        {
            pool = GetCardsOfRarity(CardRarity::Common, owner, choices, i, count);
        }
        if (pool.empty())
        {
            pool = GetCardsOfRarity(CardRarity::Common, owner, choices, i, 1);
        }
        if (pool.empty())
        {
            break;
        }

        std::uniform_int_distribution<int> pick(0, static_cast<int>(pool.size()) - 1);
        choices.push_back(pool[pick(rng)]);
    }

    return choices;
}

CardId RollRareCard(std::mt19937 &rng, CardOwner owner)
{
    std::vector<CardId> pool = GetCardsOfRarity(CardRarity::Rare, owner, {}, 0, 1);
    std::uniform_int_distribution<int> pick(0, static_cast<int>(pool.size()) - 1);
    return pool[pick(rng)];
}

int GetCardPrice(CardId id)
{
    switch (GetCard(id).rarity)
    {
    case CardRarity::Starter:
    case CardRarity::Common:
        return 50;
    case CardRarity::Uncommon:
        return 75;
    case CardRarity::Rare:
        return 140;
    }
    return 50;
}
