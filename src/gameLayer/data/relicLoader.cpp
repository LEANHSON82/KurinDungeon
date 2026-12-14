#include "relicLoader.h"
#include "effectLoader.h"
#include "enumNames.h"
#include "jsonReader.h"

const std::string relicArtFolder = "images/icons/base/";
const std::set<std::string> relicFields{"id", "name", "art", "owner", "starter", "trigger", "target", "effect"};

static Relic ReadRelic(const Json &data)
{
    CheckFields(data, relicFields);

    Relic relic;
    relic.id = ReadName(data, "id", relicIdNames);
    relic.name = data.at("name").get<std::string>();
    relic.art = relicArtFolder + data.at("art").get<std::string>();
    relic.trigger = ReadName(data, "trigger", relicTriggerNames);
    relic.target = ReadName(data, "target", targetNames);
    relic.effect = ReadEffect(data.at("effect"));
    relic.starter = data.value("starter", false);
    if (data.contains("owner"))
    {
        relic.owner = ReadName(data, "owner", cardOwnerNames);
    }
    return relic;
}

std::vector<Relic> ReadRelics(const std::string &path)
{
    return SortById(ReadTable(path, ReadRelic), relicIdNames);
}
