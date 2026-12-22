#include "characterLoader.h"
#include "enumNames.h"
#include "jsonReader.h"

const std::set<std::string> characterFields{"id", "name", "cardOwner", "maxHp", "speedLow", "speedHigh", "starterRelic", "startingDeck", "shot"};

static CharacterDefinition ReadCharacter(const Json &data)
{
    CheckFields(data, characterFields);

    CharacterDefinition character;
    character.id = ReadName(data, "id", characterIdNames);
    character.name = data.at("name").get<std::string>();
    character.cardOwner = ReadName(data, "cardOwner", cardOwnerNames);
    character.maxHp = ReadPositiveNumber(data, "maxHp");
    character.speedLow = ReadPositiveNumber(data, "speedLow");
    character.speedHigh = ReadPositiveNumber(data, "speedHigh");
    character.starterRelic = ReadName(data, "starterRelic", relicIdNames);
    character.startingDeck = ReadNameList(data.at("startingDeck"), "card", cardIdNames);
    if (data.contains("shot"))
    {
        character.shot = ReadName(data, "shot", shotIdNames);
    }
    return character;
}

std::vector<CharacterDefinition> ReadCharacters(const std::string &path)
{
    return SortById(ReadTable(path, ReadCharacter), characterIdNames);
}
