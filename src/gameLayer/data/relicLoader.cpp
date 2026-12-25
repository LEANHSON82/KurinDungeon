#include "relicLoader.h"
#include "effectLoader.h"
#include "enumNames.h"
#include "jsonReader.h"

const std::string relicArtFolder = "images/ui/kurin/";
const std::set<std::string> relicFields{"id", "name", "art", "keyword", "fused", "trigger", "every", "target", "effect", "grow", "own", "cursed", "text"};

static Relic ReadRelic(const Json &data)
{
    CheckFields(data, relicFields);

    Relic relic;
    relic.id = ReadName(data, "id", relicIdNames);
    relic.name = data.at("name").get<std::string>();
    relic.art = relicArtFolder + data.at("art").get<std::string>();
    relic.keyword = ReadName(data, "keyword", keywordNames);
    relic.fused = data.value("fused", false);
    relic.trigger = ReadName(data, "trigger", relicTriggerNames);
    relic.target = ReadName(data, "target", targetNames);
    if (relic.trigger == RelicTrigger::Passive)
    {
        relic.text = data.at("text").get<std::string>();
    }
    else
    {
        relic.effect = ReadEffect(data.at("effect"));
    }
    relic.own = data.value("own", false);
    relic.cursed = data.value("cursed", false);
    if (data.contains("grow"))
    {
        relic.grow = ReadPositiveNumber(data, "grow");
    }
    if (data.contains("every"))
    {
        relic.every = ReadPositiveNumber(data, "every");
    }
    return relic;
}

std::vector<Relic> ReadRelics(const std::string &path)
{
    return SortById(ReadTable(path, ReadRelic), relicIdNames);
}
