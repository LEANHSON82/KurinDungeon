#include "stage.h"
#include <algorithm>
#include <cmath>
#include <string>
#include "characters/characterDatabase.h"
#include "gameConfig.h"
#include "language/language.h"
#include "ui/image.h"
#include "ui/style.h"
#include "ui/widget.h"

const float sceneBottom = 876.0f;
const int stageBarFade = 240;
const float backdropDrop = 90.0f;
const unsigned char backdropShade = 60;

const float propWidth = 40.0f;
const float propFrameTime = 0.12f;

const float faceWidth = 105.0f;
const float faceHeight = 106.0f;

const float talkCycle = 6.0f;
const float talkLength = 1.8f;
const float mouthSpeed = 7.0f;

void DrawStageScene(const Scene &scene)
{
    DrawLayer(scene.backdrop, std::min(sceneBottom + backdropDrop + scene.drop, scene.backdrop.height * worldScale));
    DrawScreenShade(backdropShade);
    DrawLayer(scene.ground, std::min(sceneBottom + scene.drop, scene.ground.height * worldScale));
}

void DrawStageBar()
{
    int bottom = static_cast<int>(sceneBottom);
    DrawRectangleGradientV(0, bottom - stageBarFade, screenWidth, stageBarFade, Fade(inkColor, 0.0f), inkColor);
    DrawRectangle(0, bottom, screenWidth, screenHeight - bottom, inkColor);
}

void DrawPropAt(Texture2D prop, Vector2 center)
{
    int frameCount = static_cast<int>(prop.width / propWidth);
    int frame = frameCount > 0 ? static_cast<int>(GetTime() / propFrameTime) % frameCount : 0;
    float width = propWidth * worldScale;
    float height = prop.height * worldScale;
    Rectangle fromImage{frame * propWidth, 0.0f, propWidth, static_cast<float>(prop.height)};
    DrawPart(prop, fromImage, {center.x - width / 2.0f, center.y - height / 2.0f, width, height}, WHITE);
}

void DrawFace(Texture2D faces, Mood mood, Rectangle window)
{
    Rectangle fromImage{static_cast<float>(mood) * faceWidth, 0.0f, faceWidth, faceHeight};
    DrawPart(faces, fromImage, window, WHITE);
}

Mood MoveMouth(Mood mood, float delay)
{
    float time = std::fmod(static_cast<float>(GetTime()) + delay, talkCycle);
    bool open = time < talkLength && static_cast<int>(time * mouthSpeed) % 2 == 0;
    return mood == Mood::Normal && open ? Mood::Talking : mood;
}

std::string DescribeHeroName(const CharacterDefinition &character)
{
    return character.name + " - " + Tr(character.job.c_str());
}

std::string DescribeWeakness(const CharacterDefinition &character)
{
    std::string text = TextFormat(Tr("Heart: %s. "), Tr(GetHeartName(character.heart)));
    text += TextFormat(Tr("Weak to %s, %s. "), Tr(GetHitName(character.weakHit)), Tr(GetHeartName(GetFearedHeart(character.heart))));
    return text + TextFormat(Tr("Resists %s, %s"), Tr(GetHitName(character.resistHit)), Tr(GetHeartName(GetBeatenHeart(character.heart))));
}
