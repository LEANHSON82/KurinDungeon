#include "stage.h"
#include <cmath>
#include <string>
#include "characters/characterDatabase.h"
#include "gameConfig.h"
#include "language/language.h"
#include "ui/image.h"
#include "ui/style.h"
#include "ui/text.h"
#include "ui/widget.h"

const float backdropDrop = 90.0f;
const unsigned char backdropShade = 60;
const Rectangle stageBar{-40.0f, hudTop, screenWidth + 80.0f, screenHeight - hudTop + 40.0f};
const Color stageBarTint{150, 140, 160, 255};

const Vector2 propCenter{960.0f, 510.0f};
const float propWidth = 40.0f;
const float propFrameTime = 0.12f;

const float stageTextY = 176.0f;
const float stageTextHeight = 80.0f;
const float stageTextPadding = 40.0f;

const float faceWindowMargin = 20.0f;
const float faceWindowTop = 653.0f;
const float faceWidth = 69.0f;
const float faceHeight = 94.0f;
const float faceBorder = 18.0f;
const int tiredPercent = 60;
const int panicPercent = 30;

const float answerWidth = 1060.0f;
const float answerGap = 10.0f;
const float answerCenterY = 924.0f;

const float namePlateHeight = 66.0f;
const float namePlateOverlap = 6.0f;
const float namePadding = 24.0f;
const float speechY = 700.0f;
const float speechGap = 8.0f;

const float talkCycle = 6.0f;
const float talkLength = 1.8f;
const float mouthSpeed = 7.0f;

void DrawStageScene(const Scene &scene)
{
    DrawLayer(scene.backdrop, hudTop + backdropDrop);
    DrawScreenShade(backdropShade);
    DrawLayer(scene.ground, hudTop);
}

void DrawStageBar(const Assets &assets)
{
    DrawBox(assets.tooltipBox, stageBar, stageBarTint);
}

void DrawProp(Texture2D prop)
{
    int frameCount = static_cast<int>(prop.width / propWidth);
    int frame = frameCount > 0 ? static_cast<int>(GetTime() / propFrameTime) % frameCount : 0;
    float width = propWidth * worldScale;
    float height = prop.height * worldScale;
    Rectangle fromImage{frame * propWidth, 0.0f, propWidth, static_cast<float>(prop.height)};
    DrawPart(prop, fromImage, {propCenter.x - width / 2.0f, propCenter.y - height / 2.0f, width, height}, WHITE);
}

void DrawStageText(const Assets &assets, const char *text)
{
    float width = MeasureTextEx(assets.font, Tr(text), smallText, 0.0f).x + stageTextPadding * 2;
    Rectangle box = CenteredRect(stageTextY, width, stageTextHeight);
    DrawTooltipPanel(assets, box);
    DrawTextCenter(assets.font, text, {box.x + box.width / 2.0f, box.y + box.height / 2.0f}, smallText, textColor);
}

Rectangle GetHeroFaceWindow()
{
    return {faceWindowMargin, faceWindowTop, faceWindowWidth, faceWindowHeight};
}

Rectangle GetNpcFaceWindow()
{
    return {screenWidth - faceWindowMargin - faceWindowWidth, faceWindowTop, faceWindowWidth, faceWindowHeight};
}

Rectangle GetAnswerButton(int index, int count)
{
    float total = count * buttonHeight + (count - 1) * answerGap;
    return CenteredRect(answerCenterY - total / 2.0f + index * (buttonHeight + answerGap), answerWidth, buttonHeight);
}

Mood GetMoodFromHp(const PlayerState &player)
{
    if (player.hp * 100 < player.maxHp * panicPercent)
    {
        return Mood::Panic;
    }
    if (player.hp * 100 < player.maxHp * tiredPercent)
    {
        return Mood::Tired;
    }
    return Mood::Normal;
}

void DrawFace(const Assets &assets, Texture2D faces, Mood mood, Rectangle window)
{
    Rectangle fromImage{static_cast<float>(mood) * faceWidth, 0.0f, faceWidth, faceHeight};
    Rectangle toScreen{window.x + faceBorder, window.y + faceBorder, window.width - faceBorder * 2, window.height - faceBorder * 2};
    DrawTooltipPanel(assets, window);
    DrawPart(faces, fromImage, toScreen, WHITE);
}

static Mood MoveMouth(Mood mood, float delay)
{
    float time = std::fmod(static_cast<float>(GetTime()) + delay, talkCycle);
    bool open = time < talkLength && static_cast<int>(time * mouthSpeed) % 2 == 0;
    return mood == Mood::Normal && open ? Mood::Talking : mood;
}

static void DrawNamePlate(const Assets &assets, const char *name, Rectangle face)
{
    Rectangle plate{face.x, face.y - namePlateHeight + namePlateOverlap, face.width, namePlateHeight};
    DrawTooltipPanel(assets, plate);
    DrawTextFit(assets.font, name, {plate.x + plate.width / 2.0f, plate.y + plate.height / 2.0f}, bigText, plate.width - namePadding * 2, goldColor);
}

void DrawTalk(const Assets &assets, const PlayerState &player, NpcId npc, const Talk &talk)
{
    Rectangle heroFace = GetHeroFaceWindow();
    Rectangle npcFace = GetNpcFaceWindow();
    Mood heroMood = talk.heroMood == Mood::Normal ? GetMoodFromHp(player) : talk.heroMood;

    DrawNamePlate(assets, GetCharacter(player.character).name.c_str(), heroFace);
    DrawNamePlate(assets, GetNpcName(npc), npcFace);
    DrawFace(assets, assets.heroFaces[static_cast<int>(player.character)], MoveMouth(heroMood, talkCycle / 2.0f), heroFace);
    DrawFace(assets, assets.npcFaces[static_cast<int>(npc)], MoveMouth(talk.npcMood, 0.0f), npcFace);
    DrawSpeech(assets, talk.heroLine.c_str(), {heroFace.x + heroFace.width + speechGap, speechY}, false);
    DrawSpeech(assets, talk.npcLine.c_str(), {npcFace.x - speechGap, speechY}, true);
}
