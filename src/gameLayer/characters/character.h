#pragma once
#include <string>
#include <vector>
#include "cards/card.h"
#include "combat/shots/shot.h"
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
    int speedLow = 1;
    int speedHigh = 6;
    std::vector<CardId> startingDeck;
    RelicId starterRelic = RelicId::FieldBandage;
    ShotId shot = ShotId::None;
};
