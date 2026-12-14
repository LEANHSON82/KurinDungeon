#include "characterDatabase.h"
#include "data/characterLoader.h"

static std::vector<CharacterDefinition> characters;

void LoadCharacters(const std::string &folder)
{
    characters = ReadCharacters(folder + "characters.json");
}

const CharacterDefinition &GetCharacter(CharacterId id)
{
    return characters[static_cast<int>(id)];
}
