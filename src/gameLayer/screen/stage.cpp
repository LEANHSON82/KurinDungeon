#include "stage.h"
#include <algorithm>
#include <cmath>
#include <string>
#include "characters/characterDatabase.h"
#include "gameConfig.h"
#include "language/language.h"
#include "relicView.h"
#include "ui/healthBar.h"
#include "ui/image.h"
#include "ui/style.h"
#include "ui/text.h"
#include "ui/widget.h"

const float sceneBottom = 876.0f;
const int stageBarFade = 240;
const float backdropDrop = 90.0f;
const unsigned char backdropShade = 60;

const Vector2 propCenter{960.0f, 510.0f};
const float propWidth = 40.0f;
const float propFrameTime = 0.12f;

const float stageTextY = 176.0f;
const float stageTextHeight = 84.0f;
const float stageTextPadding = 60.0f;

const Vector2 statusHeart{56.0f, 60.0f};
const float statusHeartScale = 5.0f;
const Vector2 statusHealth{220.0f, 58.0f};
const float statusHealthWidth = 252.0f;
const float statusHealthHeight = 48.0f;
const Vector2 statusGold{450.0f, 58.0f};

const float faceWindowMargin = -24.0f;
const float faceWindowTop = 656.0f;
const float faceWidth = 105.0f;
const float faceHeight = 106.0f;
const int tiredPercent = 60;
const int panicPercent = 30;

const float answerWidth = 1060.0f;
const float shortAnswerWidth = 576.0f;
const float answerGap = 12.0f;
const float answerCenterY = 938.0f;

const float giftStoneY = 590.0f;
const float namePlateY = 690.0f;
const float speechY = 700.0f;
const float speechGap = -36.0f;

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

void DrawProp(Texture2D prop, float drop)
{
    int frameCount = static_cast<int>(prop.width / propWidth);
    int frame = frameCount > 0 ? static_cast<int>(GetTime() / propFrameTime) % frameCount : 0;
    float width = propWidth * worldScale;
    float height = prop.height * worldScale;
    Rectangle fromImage{frame * propWidth, 0.0f, propWidth, static_cast<float>(prop.height)};
    DrawPart(prop, fromImage, {propCenter.x - width / 2.0f, propCenter.y + drop - height / 2.0f, width, height}, WHITE);
}

void DrawStageText(const Assets &assets, const char *text)
{
    float width = MeasureTextEx(assets.font, Tr(text), smallText, 0.0f).x + stageTextPadding * 2;
    Rectangle box = CenteredRect(stageTextY, width, stageTextHeight);
    DrawPanel(assets, box);
    DrawTextCenter(assets.font, text, {box.x + box.width / 2.0f, box.y + box.height / 2.0f }, smallText, textColor);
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

Rectangle GetShortAnswerButton(int index, int count)
{
    Rectangle answer = GetAnswerButton(index, count);
    return CenteredRect(answer.y, shortAnswerWidth, answer.height);
}

Mood GetMoodFromHp(const PlayerState &player)
{
    if (GetTeamHp(player) * 100 < GetTeamMaxHp(player) * panicPercent)
    {
        return Mood::Panic;
    }
    if (GetTeamHp(player) * 100 < GetTeamMaxHp(player) * tiredPercent)
    {
        return Mood::Tired;
    }
    return Mood::Normal;
}

void DrawFace(Texture2D faces, Mood mood, Rectangle window)
{
    Rectangle fromImage{static_cast<float>(mood) * faceWidth, 0.0f, faceWidth, faceHeight};
    DrawPart(faces, fromImage, window, WHITE);
}

static Mood MoveMouth(Mood mood, float delay)
{
    float time = std::fmod(static_cast<float>(GetTime()) + delay, talkCycle);
    bool open = time < talkLength && static_cast<int>(time * mouthSpeed) % 2 == 0;
    return mood == Mood::Normal && open ? Mood::Talking : mood;
}

std::string DescribeHeroName(const CharacterDefinition &character)
{
    return character.name + " - " + Tr(character.job.c_str());
}

void DrawNamePlate(const Assets &assets, const char *name, float centerX, float y)
{
    DrawTextOutlined(assets.font, name, {centerX, y}, smallText, goldColor);
}

void DrawGiftStone(const Assets &assets)
{
    DrawIcon(assets.openStone, {screenWidth / 2.0f, giftStoneY}, plateScale, WHITE);
}

void DrawTalkAs(const Assets &assets, CharacterId speaker, Mood tiredMood, NpcId npc, const Talk &talk)
{
    Rectangle heroFace = GetHeroFaceWindow();
    Rectangle npcFace = GetNpcFaceWindow();
    Mood heroMood = talk.heroMood == Mood::Normal ? tiredMood : talk.heroMood;

    DrawFace(assets.heroFaces[static_cast<int>(speaker)], MoveMouth(heroMood, talkCycle / 2.0f), heroFace);
    DrawFace(assets.npcFaces[static_cast<int>(npc)], MoveMouth(talk.npcMood, 0.0f), npcFace);
    DrawNamePlate(assets, GetCharacter(speaker).name.c_str(), heroFace.x + heroFace.width / 2.0f, namePlateY);
    DrawNamePlate(assets, GetNpcName(npc), npcFace.x + npcFace.width / 2.0f, namePlateY);
    DrawSpeech(assets, talk.heroLine.c_str(), {heroFace.x + heroFace.width + speechGap, speechY}, false);
    DrawSpeech(assets, talk.npcLine.c_str(), {npcFace.x - speechGap, speechY}, true);
}

void DrawTalk(const Assets &assets, const PlayerState &player, NpcId npc, const Talk &talk)
{
    DrawTalkAs(assets, GetSpeaker(player), GetMoodFromHp(player), npc, talk);
}

void DrawRunStatus(const Assets &assets, const RunState &run)
{
    HealthBar bar;
    ResetHealthBar(bar, GetTeamHp(run.player));
    DrawIcon(assets.heartIcon, statusHeart, statusHeartScale, WHITE);
    DrawHealthBar(assets, bar, statusHealth, statusHealthWidth, statusHealthHeight, GetTeamMaxHp(run.player));
    DrawGoldAmount(assets, TextFormat("%d", run.gold), statusGold);
}
