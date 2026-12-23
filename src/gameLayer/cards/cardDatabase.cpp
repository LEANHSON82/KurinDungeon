#include "cardDatabase.h"
#include <algorithm>
#include "data/cardLoader.h"

const int dicePerUpgrade = 4;
const int statusUpgrade = 1;
const int healUpgrade = 3;
const int tierPrices[highestTier + 1] = {50, 60, 95, 150};

static std::vector<Card> cards;
static std::vector<Card> upgradedCards;

static Card UpgradeCard(Card card)
{
    int dice = 0;
    for (const Effect &effect : card.effects)
    {
        dice += IsDie(effect.type) ? 1 : 0;
    }
    int dieUpgrade = dice > 0 ? (dicePerUpgrade + dice - 1) / dice : 0;
    for (Effect &effect : card.effects)
    {
        switch (effect.type)
        {
        case EffectType::Damage:
        case EffectType::Block:
        case EffectType::Evade:
        case EffectType::Counter:
            effect.value += dieUpgrade;
            break;
        case EffectType::HealAlly:
        case EffectType::HealTeam:
        case EffectType::TeamBlock:
            effect.value += healUpgrade;
            break;
        case EffectType::ApplyStatus:
            effect.value += statusUpgrade;
            break;
        default:
            break;
        }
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

const Card &GetCard(CardId id)
{
    return cards[static_cast<int>(id)];
}

const Card &GetCard(DeckCard card)
{
    return card.upgraded ? upgradedCards[static_cast<int>(card.id)] : GetCard(card.id);
}

static bool IsLowerTier(CardId a, CardId b)
{
    return GetCard(a).tier < GetCard(b).tier;
}

std::vector<CardId> GetSpecialSkills(CardOwner owner)
{
    std::vector<CardId> found;
    for (const Card &card : cards)
    {
        if (card.owner == owner && card.tier > 0)
        {
            found.push_back(card.id);
        }
    }
    std::sort(found.begin(), found.end(), IsLowerTier);
    return found;
}

int GetCardPrice(CardId id)
{
    return tierPrices[GetCard(id).tier];
}
