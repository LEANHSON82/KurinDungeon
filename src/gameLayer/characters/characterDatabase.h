#pragma once
#include <string>
#include "character.h"

void LoadCharacters(const std::string &folder);
const CharacterDefinition &GetCharacter(CharacterId id);
