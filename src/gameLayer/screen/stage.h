#pragma once
#include <raylib.h>
#include "assets/assets.h"
#include "characters/talk.h"
#include "run/player.h"
#include "run/runState.h"

const float hudTop = 780.0f;
const float faceWindowWidth = 420.0f;
const float faceWindowHeight = 424.0f;

void DrawStageScene(const Scene &scene);
void DrawStageBar(Texture2D plants);
void DrawProp(Texture2D prop, float drop = 0.0f);
void DrawStageText(const Assets &assets, const char *text);

Rectangle GetHeroFaceWindow();
Rectangle GetNpcFaceWindow();
Rectangle GetAnswerButton(int index, int count);
Rectangle GetShortAnswerButton(int index, int count);

Mood GetMoodFromHp(const PlayerState &player);
void DrawFace(Texture2D faces, Mood mood, Rectangle window);
void DrawGiftStone(const Assets &assets);
std::string DescribeHeroName(const CharacterDefinition &character);
void DrawNamePlate(const Assets &assets, const char *name, float centerX, float y);
void DrawRunStatus(const Assets &assets, const RunState &run);
void DrawTalkAs(const Assets &assets, CharacterId speaker, Mood tiredMood, NpcId npc, const Talk &talk);
void DrawTalk(const Assets &assets, const PlayerState &player, NpcId npc, const Talk &talk);
