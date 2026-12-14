#pragma once
#include <string>
#include <vector>
#include "cards/card.h"
#include "relics/relic.h"

enum class CharacterId
{
    Knight,
    Archer,
    Wizard,
    Count,
};

const int characterCount = static_cast<int>(CharacterId::Count);

struct CharacterDefinition
{
    CharacterId id = CharacterId::Knight;
    std::string name;
    CardOwner cardOwner = CardOwner::Knight;
    int maxHp = 0;
    std::vector<CardId> startingDeck;
    RelicId starterRelic = RelicId::FieldBandage;
};
