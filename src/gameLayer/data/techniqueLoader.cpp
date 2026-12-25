#include "techniqueLoader.h"
#include "effectLoader.h"
#include "enumNames.h"
#include "jsonReader.h"

const std::set<std::string> techniqueFields{"id", "name", "text", "kind", "front", "back", "dicePercent", "merge", "wide"};

static std::vector<Effect> ReadEffects(const Json &data, const char *field)
{
    std::vector<Effect> effects;
    if (data.contains(field))
    {
        for (const Json &effect : data.at(field))
        {
            effects.push_back(ReadEffect(effect));
        }
    }
    return effects;
}

static Technique ReadTechnique(const Json &data)
{
    CheckFields(data, techniqueFields);

    Technique technique;
    technique.id = ReadName(data, "id", techniqueIdNames);
    technique.name = data.at("name").get<std::string>();
    technique.text = data.at("text").get<std::string>();
    technique.kind = ReadName(data, "kind", cardKindNames);
    technique.front = ReadEffects(data, "front");
    technique.back = ReadEffects(data, "back");
    if (data.contains("dicePercent"))
    {
        technique.dicePercent = ReadPositiveNumber(data, "dicePercent");
    }
    technique.merge = data.value("merge", false);
    technique.wide = data.value("wide", false);
    if (technique.front.empty() && technique.back.empty() && !technique.merge && !technique.wide)
    {
        throw std::runtime_error("a technique must change the skill");
    }
    return technique;
}

std::vector<Technique> ReadTechniques(const std::string &path)
{
    std::vector<Technique> techniques(techniqueCount - 1);
    std::set<TechniqueId> added;
    for (const Technique &technique : ReadTable(path, ReadTechnique))
    {
        if (!added.insert(technique.id).second)
        {
            throw std::runtime_error("\"" + technique.name + "\" uses an id that is already taken");
        }
        techniques[static_cast<int>(technique.id) - 1] = technique;
    }
    if (added.size() != techniques.size())
    {
        throw std::runtime_error("techniques.json does not list every technique");
    }
    return techniques;
}
