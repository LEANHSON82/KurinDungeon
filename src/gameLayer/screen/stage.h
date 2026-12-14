#pragma once
#include <raylib.h>
#include "assets/assets.h"
#include "characters/talk.h"
#include "run/player.h"

const float hudTop = 780.0f;
const float faceWindowWidth = 312.0f;
const float faceWindowHeight = 412.0f;

void DrawStageScene(const Scene &scene);
void DrawStageBar(const Assets &assets);
void DrawProp(Texture2D prop);
void DrawStageText(const Assets &assets, const char *text);

Rectangle GetHeroFaceWindow();
Rectangle GetNpcFaceWindow();
Rectangle GetAnswerButton(int index, int count);

Mood GetMoodFromHp(const PlayerState &player);
void DrawFace(const Assets &assets, Texture2D faces, Mood mood, Rectangle window);
void DrawTalk(const Assets &assets, const PlayerState &player, NpcId npc, const Talk &talk);
