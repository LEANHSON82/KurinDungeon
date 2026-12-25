#pragma once
#include <string>
#include <vector>
#include "cards/card.h"
#include "combat/shots/shot.h"
#include "relics/keyword.h"

enum class CharacterId
{
    Knight,
    Archer,
    Wizard,
    Duelist,
    Assassin,
    Alchemist,
    Bard,
    Berserker,
    Hexer,
    Monk,
    Count,
};

const int characterCount = static_cast<int>(CharacterId::Count);

struct CharacterDefinition
{
    CharacterId id = CharacterId::Knight;
    std::string name;
    std::string job;
    std::string folder;
    CardOwner cardOwner = CardOwner::Knight;
    int maxHp = 0;
    int speedLow = 1;
    int speedHigh = 6;
    std::vector<CardId> skills;
    CardId guard = CardId::Defend;
    std::string passiveName;
    std::string passiveText;
    std::string role;
    std::vector<Keyword> styles;
    Heart heart = Heart::Valor;
    ShotId shot = ShotId::None;
    HitType weakHit = HitType::Slash;
    HitType resistHit = HitType::Blunt;
};

bool HasStyle(const CharacterDefinition &character, Keyword keyword);
