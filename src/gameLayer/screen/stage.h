#pragma once
#include <raylib.h>
#include "assets/assets.h"
#include "characters/talk.h"
#include "run/player.h"
#include "run/runState.h"

const float faceWindowWidth = 420.0f;
const float faceWindowHeight = 424.0f;

void DrawStageScene(const Scene &scene);
void DrawStageBar();
void DrawPropAt(Texture2D prop, Vector2 center);
Mood MoveMouth(Mood mood, float delay);

void DrawFace(Texture2D faces, Mood mood, Rectangle window);
std::string DescribeHeroName(const CharacterDefinition &character);
std::string DescribeWeakness(const CharacterDefinition &character);
