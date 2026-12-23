#include "cardLoader.h"
#include "effectLoader.h"
#include "enumNames.h"
#include "jsonReader.h"

const std::string cardPictureFolder = "images/cards/pictures/";
const std::string specialPictureFolder = "images/cards/specials/";
const std::set<std::string> cardFields{"id", "name", "art", "kind", "hit", "heart", "tier", "target", "area", "strike", "effects"};

static Card ReadCard(const Json &data)
{
    CheckFields(data, cardFields);

    Card card;
    card.id = ReadName(data, "id", cardIdNames);
    card.name = data.at("name").get<std::string>();
    card.kind = ReadName(data, "kind", cardKindNames);
    if (card.kind == CardKind::Attack)
    {
        card.hit = ReadName(data, "hit", hitTypeNames);
        card.heart = ReadName(data, "heart", heartNames);
    }
    card.tier = ReadNumber(data, "tier");
    if (card.tier < 0 || card.tier > highestTier)
    {
        throw std::runtime_error("tier must be from 0 to " + std::to_string(highestTier));
    }
    card.picture = (card.tier > 0 ? specialPictureFolder : cardPictureFolder) + data.at("art").get<std::string>();
    card.target = ReadName(data, "target", targetNames);
    if (card.target == Target::AllEnemies)
    {
        card.area = ReadName(data, "area", areaStyleNames);
    }
    if (data.contains("strike"))
    {
        card.strike = ReadName(data, "strike", strikeStyleNames);
    }
    for (const Json &effect : data.at("effects"))
    {
        card.effects.push_back(ReadEffect(effect));
    }
    if (card.target == Target::Self)
    {
        throw std::runtime_error("a skill must be used against an enemy skill");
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
    AddCards(cards, ReadCardFile(folder + "knight_skills.json", CardOwner::Knight));
    AddCards(cards, ReadCardFile(folder + "archer_skills.json", CardOwner::Archer));
    AddCards(cards, ReadCardFile(folder + "wizard_skills.json", CardOwner::Wizard));
    AddCards(cards, ReadCardFile(folder + "duelist_skills.json", CardOwner::Duelist));
    AddCards(cards, ReadCardFile(folder + "assassin_skills.json", CardOwner::Assassin));
    AddCards(cards, ReadCardFile(folder + "alchemist_skills.json", CardOwner::Alchemist));
    AddCards(cards, ReadCardFile(folder + "bard_skills.json", CardOwner::Bard));
    AddCards(cards, ReadCardFile(folder + "berserker_skills.json", CardOwner::Berserker));
    AddCards(cards, ReadCardFile(folder + "hexer_skills.json", CardOwner::Hexer));
    AddCards(cards, ReadCardFile(folder + "monk_skills.json", CardOwner::Monk));
    return SortById(cards, cardIdNames);
}
