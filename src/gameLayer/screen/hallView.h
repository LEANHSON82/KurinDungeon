#pragma once
#include <string>
#include <vector>
#include <raylib.h>
#include "assets/assets.h"
#include "run/runState.h"
#include "screen/ui/style.h"

struct HeroNote
{
    std::string text;
    Color color = textColor;
    bool open = true;
};

const Rectangle hallSide{1170.0f, 123.0f, 714.0f, 654.0f};
const Rectangle hallButton{1560.0f, 897.0f, 285.0f, buttonHeight};
const Vector2 hallTeamFeet{588.0f, 440.0f};
const float sceneRise = 52.0f;
const float hallTextLeft = 84.0f;
const float hallTextWidth = 1008.0f;
const float hallTitleY = 536.0f;
const float hallTextTop = 580.0f;
const float hallText = 37.0f;
const float hallLine = 46.0f;

struct HallChoice
{
    std::string name;
    std::string info;
    std::string note;
    bool open = true;
};

const float hallChoicePitch = 165.0f;
const float hallChoiceHeight = 153.0f;

void DrawHallBack(const Assets &assets);
void DrawHall(const Assets &assets, const char *sideTitle);
void DrawHallScene(const Assets &assets, const Scene &scene, Texture2D prop, const char *title, float rise = sceneRise);
void DrawHallPanel(const Assets &assets, Rectangle rect);
void DrawHallTile(const Assets &assets, Rectangle rect, bool lit, Color tint);
void DrawHallButton(const Assets &assets, const char *label, bool open);
bool UpdateHallChoices(const std::vector<HallChoice> &choices, int &selected);
void DrawHallChoices(const Assets &assets, const std::vector<HallChoice> &choices, int selected);
Rectangle GetHallChoice(int index);
void DrawHallChange(const Assets &assets, const RunState &run, const SkillOffer &offer, float y);
void DrawHallSkill(const Assets &assets, const RunState &run, const SkillOffer &offer);
float DrawHallRelic(const Assets &assets, const RunState &run, RelicId id);
void DrawHallGift(const Assets &assets, const RunState &run, bool hasRelic, RelicId id, int gold, Rectangle rect);
float DrawHallTalk(const Assets &assets, const char *name, const char *line, float y, Color color);

Rectangle GetHallSlot(const RunState &run, int hero);
int GetClickedSlot(const RunState &run);
void DrawHallHeroes(const Assets &assets, const RunState &run, const std::vector<HeroNote> &notes, int picked);
