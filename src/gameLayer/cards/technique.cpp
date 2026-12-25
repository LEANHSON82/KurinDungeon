#include "technique.h"
#include <algorithm>
#include "data/techniqueLoader.h"

static std::vector<Technique> techniques;

void LoadTechniques(const std::string &folder)
{
    techniques = ReadTechniques(folder + "techniques.json");
}

const Technique &GetTechnique(TechniqueId id)
{
    return techniques[static_cast<int>(id) - 1];
}

static int CountHits(const Card &card)
{
    int count = 0;
    for (const Effect &effect : card.effects)
    {
        count += effect.type == EffectType::Damage ? 1 : 0;
    }
    return count;
}

bool FitsTechnique(const Card &card, TechniqueId id)
{
    if (id == TechniqueId::None || card.tier > 0 || card.kind != GetTechnique(id).kind)
    {
        return false;
    }
    return !GetTechnique(id).merge || CountHits(card) > 1;
}

static void MergeHits(Card &card)
{
    int left = CountHits(card);
    int total = 0;
    std::vector<Effect> effects;
    for (Effect effect : card.effects)
    {
        if (effect.type == EffectType::Damage)
        {
            left--;
            total += effect.value;
            effect.value = total;
        }
        if (effect.type != EffectType::Damage || left == 0)
        {
            effects.push_back(effect);
        }
    }
    card.effects = effects;
}

Card AddTechnique(Card card, TechniqueId id)
{
    const Technique &technique = GetTechnique(id);
    card.technique = id;
    if (technique.merge)
    {
        MergeHits(card);
    }
    for (Effect &effect : card.effects)
    {
        if (effect.type == EffectType::Damage)
        {
            effect.value = std::max(1, (effect.value * technique.dicePercent + 50) / 100);
        }
    }
    if (technique.wide)
    {
        card.target = Target::AllEnemies;
        card.area = AreaStyle::Sweep;
    }
    card.effects.insert(card.effects.begin(), technique.front.begin(), technique.front.end());
    card.effects.insert(card.effects.end(), technique.back.begin(), technique.back.end());
    return card;
}
