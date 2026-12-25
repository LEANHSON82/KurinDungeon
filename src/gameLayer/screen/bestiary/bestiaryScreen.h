#pragma once
#include "assets/assets.h"
#include "save/progress.h"
#include "screen/screenAction.h"

struct BestiaryScreenState
{
    int enemy = -1;
};

int GetFirstSeen(const Progress &progress);
std::vector<Intent> GetBookMoves(const EnemyDefinition &enemy);

ScreenAction UpdateBestiaryScreen(BestiaryScreenState &state, const Progress &progress);

void DrawBestiaryScreen(const BestiaryScreenState &state, const Progress &progress, const Assets &assets);
