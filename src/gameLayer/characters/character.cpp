#include "character.h"
#include <algorithm>

bool HasStyle(const CharacterDefinition &character, Keyword keyword)
{
    return std::find(character.styles.begin(), character.styles.end(), keyword) != character.styles.end();
}
