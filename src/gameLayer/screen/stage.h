#pragma once
#include <raylib.h>
#include "assets/assets.h"
#include "characters/talk.h"
#include "run/player.h"
#include "run/runState.h"

const float propWidth = 40.0f;

void DrawStageScene(const Scene &scene);
void DrawStageBar();
void DrawPropAt(Texture2D prop, Vector2 center);
std::string DescribeHeroName(const CharacterDefinition &character);
std::string DescribeWeakness(const CharacterDefinition &character);
