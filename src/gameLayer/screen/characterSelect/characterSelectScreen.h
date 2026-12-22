#pragma once
#include "assets/assets.h"
#include "characters/character.h"
#include "save/progress.h"
#include "screen/screenAction.h"

struct CharacterSelectState
{
    bool askingToReplace = false;
    bool hard = false;
    Progress progress;
};

ScreenAction UpdateCharacterSelectScreen(CharacterSelectState &state, bool hasSave);

void DrawCharacterSelectScreen(const CharacterSelectState &state, const Assets &assets);
