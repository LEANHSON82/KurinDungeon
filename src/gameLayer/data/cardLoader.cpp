#include "cardLoader.h"
#include "effectLoader.h"
#include "enumNames.h"
#include "jsonReader.h"

const std::string cardIconFolder = "images/cards/icons/";
const std::string cardPictureFolder = "images/cards/pictures/";
const std::set<std::string> cardFields{"id", "name", "art", "kind", "rarity", "cost", "target", "exhaust", "effects"};

static int ReadCost(const Json &data)
{
    if (data.at("cost") == "X")
    {
        return costX;
    }
    int cost = ReadNumber(data, "cost");
    if (cost < 0)
    {
        throw std::runtime_error("cost cannot be negative");
    }
    return cost;
}

static Card ReadCard(const Json &data)
{
    CheckFields(data, cardFields);

    Card card;
    card.id = ReadName(data, "id", cardIdNames);
    card.name = data.at("name").get<std::string>();
    std::string art = data.at("art").get<std::string>();
    card.icon = cardIconFolder + art;
    card.picture = cardPictureFolder + art;
    card.kind = ReadName(data, "kind", cardKindNames);
    card.rarity = ReadName(data, "rarity", cardRarityNames);
    card.cost = ReadCost(data);
    card.target = ReadName(data, "target", targetNames);
    card.exhaust = data.value("exhaust", false);
    for (const Json &effect : data.at("effects"))
    {
        card.effects.push_back(ReadEffect(effect));
    }
    return card;
}

std::vector<Card> ReadCardFile(const std::string &path, CardOwner owner)
{
    std::vector<Card> cards = ReadTable(path, ReadCard);
    for (Card &card : cards)
    {
        card.owner = owner;
    }
    return cards;
}

static void AddCards(std::vector<Card> &cards, const std::vector<Card> &newCards)
{
    cards.insert(cards.end(), newCards.begin(), newCards.end());
}

std::vector<Card> ReadAllCards(const std::string &folder)
{
    std::vector<Card> cards;
    AddCards(cards, ReadCardFile(folder + "knight_cards.json", CardOwner::Knight));
    AddCards(cards, ReadCardFile(folder + "archer_cards.json", CardOwner::Archer));
    AddCards(cards, ReadCardFile(folder + "wizard_cards.json", CardOwner::Wizard));
    AddCards(cards, ReadCardFile(folder + "neutral_cards.json", CardOwner::Neutral));
    return SortById(cards, cardIdNames);
}
