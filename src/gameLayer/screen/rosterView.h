#pragma once
#include <string>
#include <raylib.h>
#include "assets/assets.h"
#include "run/player.h"
#include "screen/ui/style.h"

struct RosterCell
{
    int number = 0;
    bool open = true;
    std::string note;
    Color noteColor = textColor;
};

const Rectangle rosterPanel{1484.0f, 170.0f, 396.0f, 640.0f};

Rectangle GetRosterCell(CharacterId id);
bool GetClickedHero(CharacterId &id);
void DrawRosterHero(const Assets &assets, const HeroState &hero, const RosterCell &cell);
