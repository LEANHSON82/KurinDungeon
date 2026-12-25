#pragma once
#include <string>
#include <vector>
#include "card.h"

struct Technique
{
    TechniqueId id = TechniqueId::None;
    std::string name;
    std::string text;
    CardKind kind = CardKind::Attack;
    std::vector<Effect> front;
    std::vector<Effect> back;
    int dicePercent = 100;
    bool merge = false;
    bool wide = false;
};

void LoadTechniques(const std::string &folder);
const Technique &GetTechnique(TechniqueId id);
bool FitsTechnique(const Card &card, TechniqueId id);
Card AddTechnique(Card card, TechniqueId id);
