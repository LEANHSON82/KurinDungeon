#include "characterLoader.h"
#include "cards/skillBag.h"
#include "enumNames.h"
#include "jsonReader.h"

const std::set<std::string> characterFields{"id", "name", "job", "folder", "cardOwner", "maxHp", "speedLow", "speedHigh", "skills", "guard", "passiveName", "passiveText", "role", "styles", "heart", "shot", "weakHit", "resistHit"};

static CharacterDefinition ReadCharacter(const Json &data)
{
    CheckFields(data, characterFields);

    CharacterDefinition character;
    character.id = ReadName(data, "id", characterIdNames);
    character.name = data.at("name").get<std::string>();
    character.job = data.at("job").get<std::string>();
    character.folder = data.at("folder").get<std::string>();
    character.cardOwner = ReadName(data, "cardOwner", cardOwnerNames);
    character.maxHp = ReadPositiveNumber(data, "maxHp");
    character.speedLow = ReadPositiveNumber(data, "speedLow");
    character.speedHigh = ReadPositiveNumber(data, "speedHigh");
    if (character.speedLow > character.speedHigh)
    {
        throw std::runtime_error("speedLow cannot be above speedHigh");
    }
    character.skills = ReadNameList(data.at("skills"), "skill", cardIdNames);
    character.guard = ReadName(data, "guard", cardIdNames);
    character.passiveName = data.at("passiveName").get<std::string>();
    character.passiveText = data.at("passiveText").get<std::string>();
    character.role = data.at("role").get<std::string>();
    character.heart = ReadName(data, "heart", heartNames);
    if (static_cast<int>(character.skills.size()) != baseSkillCount)
    {
        throw std::runtime_error("skills must list " + std::to_string(baseSkillCount) + " skills");
    }
    character.styles = ReadNameList(data.at("styles"), "style", keywordNames);
    character.weakHit = ReadName(data, "weakHit", hitTypeNames);
    character.resistHit = ReadName(data, "resistHit", hitTypeNames);
    if (character.weakHit == character.resistHit)
    {
        throw std::runtime_error("a hero cannot resist the hit it is weak to");
    }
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
