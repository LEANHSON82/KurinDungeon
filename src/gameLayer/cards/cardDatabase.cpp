#include "cardDatabase.h"
#include "cards/skillBag.h"
#include "data/cardLoader.h"

const int dicePerUpgrade = 4;
const int statusUpgrade = 1;
const int healUpgrade = 3;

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

std::vector<CardId> GetLearnableSkills(CardOwner owner)
{
    std::vector<CardId> found;
    for (const Card &card : cards)
    {
        if (card.owner == owner && card.rarity != CardRarity::Starter)
        {
            found.push_back(card.id);
        }
    }
    return found;
}

int GetSkillSlot(CardId id)
{
    const Card &card = GetCard(id);
    if (card.kind == CardKind::Guard)
    {
        return baseSkillCount;
    }
    switch (card.rarity)
    {
    case CardRarity::Uncommon:
        return 1;
    case CardRarity::Rare:
        return 2;
    case CardRarity::Starter:
    case CardRarity::Common:
        break;
    }
    return 0;
}

int GetCardPrice(CardId id)
{
    switch (GetCard(id).rarity)
    {
    case CardRarity::Starter:
        return 50;
    case CardRarity::Common:
        return 60;
    case CardRarity::Uncommon:
        return 85;
    case CardRarity::Rare:
        return 130;
    }
    return 60;
}
