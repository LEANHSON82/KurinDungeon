#pragma once
#include <vector>
#include "assets/assets.h"
#include "characters/character.h"
#include "save/progress.h"
#include "screen/screenAction.h"

struct CharacterSelectState
{
    int focused = 0;
    std::vector<CharacterId> team;
    int relic = 0;
    bool askingToReplace = false;
    bool hard = false;
    Progress progress;
};

ScreenAction UpdateCharacterSelectScreen(CharacterSelectState &state, bool hasSave);

void DrawCharacterSelectScreen(const CharacterSelectState &state, const Assets &assets);
