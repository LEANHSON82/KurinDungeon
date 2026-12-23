#include "emotionLoader.h"
#include "effectLoader.h"
#include "enumNames.h"
#include "jsonReader.h"

const std::set<std::string> emotionFields{"name", "owner", "effect"};

static EmotionPage ReadEmotion(const Json &data)
{
    CheckFields(data, emotionFields);

    EmotionPage page;
    page.name = data.at("name").get<std::string>();
    page.effect = ReadEffect(data.at("effect"));
    if (data.contains("owner"))
    {
        page.owner = ReadName(data, "owner", cardOwnerNames);
    }
    return page;
}

std::vector<EmotionPage> ReadEmotions(const std::string &path)
{
    return ReadTable(path, ReadEmotion);
}
