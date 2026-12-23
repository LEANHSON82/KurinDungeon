#include "hallView.h"
#include <algorithm>
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "combat/energy.h"
#include "gameConfig.h"
#include "language/language.h"
#include "relics/relicDatabase.h"
#include "run/roster.h"
#include "cardView.h"
#include "relicView.h"
#include "stage.h"
#include "typeMark.h"
#include "ui/image.h"
#include "ui/text.h"
#include "ui/widget.h"

const float hallScale = 3.0f;
const float hallMargin = 9.0f;
const Rectangle storyPanel{39.0f, 18.0f, 1098.0f, 759.0f};
const Rectangle sideHeader{1170.0f, 18.0f, 352.0f, 84.0f};
const Rectangle heroPanel{39.0f, 810.0f, 1452.0f, 246.0f};
const Rectangle scenePart{57.0f, 36.0f, 1062.0f, 447.0f};
const float sceneLeft = 90.0f;
const float sceneEdge = 3.0f;
const float sceneRim = 6.0f;
const Vector2 scenePropCenter{560.0f, 370.0f};
const Vector2 npcFaceSpot{765.0f, 165.0f};
const Vector2 npcFaceSize{315.0f, 318.0f};
const float sceneTitleX = 84.0f;
const float sceneTitleY = 72.0f;
const float sceneTitleText = 48.0f;
const float headerTextX = 1206.0f;
const float headerText = 42.0f;
const float headerRoom = 145.0f;
const float buttonLabelSize = 62.0f;
const float buttonLabelRoom = 290.0f;
const float buttonLabelSink = 3.0f;

const float choiceSide = 36.0f;
const float choiceNameDown = 25.0f;
const float choiceNameText = 42.0f;
const float choiceNameRoom = 400.0f;
const float choiceInfoDown = 80.0f;
const float choiceInfoText = 34.0f;
const float choiceInfoLine = 36.0f;
const float choiceNoteText = 30.0f;
const float infoTitleText = 44.0f;
const float infoTypeText = 33.0f;
const float infoTypeGap = 50.0f;
const float giftSide = 42.0f;
const float giftRise = 78.0f;
const float giftRelicScale = 6.0f;
const float giftNameDown = 26.0f;
const float giftTextDown = 72.0f;
const float giftText = 32.0f;
const float giftLine = 36.0f;
const float giftGoldText = 90.0f;
const float slotMarkIn = 18.0f;
const float slotLeft = 66.0f;
const float slotTop = 840.0f;
const float slotPitch = 171.0f;
const Vector2 slotSize{150.0f, 126.0f};
const Rectangle slotFace{28.0f, 36.0f, 50.0f, 42.0f};
const float benchLeft = 948.0f;
const float benchTop = 876.0f;
const float benchPitch = 105.0f;
const int benchRoom = 5;
const Vector2 benchSize{90.0f, 96.0f};
const Rectangle benchFace{37.0f, 42.0f, 30.0f, 32.0f};
const float benchLineX = 921.0f;
const float benchTitleX = 1206.0f;
const float benchTitleY = 850.0f;
const float slotRim = 6.0f;
const float slotEdge = 3.0f;
const float slotNameDown = 22.0f;
const float slotNameText = 29.0f;
const float slotBarDown = 45.0f;
const float slotBarHeight = 18.0f;
const float benchNameText = 25.0f;
const float slotNoteRoom = 160.0f;
const float benchNoteRoom = 100.0f;
const Color slotBack{78, 64, 73, 255};
const Color slotClosed{118, 108, 116, 255};
const Color slotFallen{78, 78, 80, 255};
const Color metalColor{172, 126, 72, 255};
const Color metalLight{188, 158, 120, 255};
const Color barColor{206, 84, 72, 255};
const Color barLight{240, 150, 124, 255};

static Rectangle GrowRect(Rectangle rect, float size)
{
    return {rect.x - size, rect.y - size, rect.width + size * 2.0f, rect.height + size * 2.0f};
}

static void DrawLeftOutlined(const Assets &assets, const char *text, Vector2 leftCenter, float size, Color color)
{
    float width = MeasureTextEx(assets.font, Tr(text), size, 0.0f).x;
    DrawTextOutlined(assets.font, text, {leftCenter.x + width / 2.0f, leftCenter.y}, size, color);
}

void DrawHallPanel(const Assets &assets, Rectangle rect)
{
    DrawBox(assets.hallPanel, GrowRect(rect, hallMargin), WHITE);
}

void DrawHallBack(const Assets &assets)
{
    DrawIcon(assets.hallBack, {screenWidth / 2.0f, screenHeight / 2.0f}, hallScale, WHITE);
}

void DrawHall(const Assets &assets, const char *sideTitle)
{
    DrawHallBack(assets);
    DrawHallPanel(assets, storyPanel);
    DrawHallPanel(assets, heroPanel);
    DrawBox(assets.hallTitle, GrowRect(sideHeader, hallMargin), WHITE);
    float size = FitSize(assets.font, sideTitle, headerText, headerRoom);
    DrawLeftOutlined(assets, sideTitle, {headerTextX, sideHeader.y + sideHeader.height / 2.0f}, size, goldColor);
}

void DrawHallScene(const Assets &assets, const Scene &scene, Texture2D prop, Texture2D face, Mood mood, const char *title, float rise)
{
    float width = scenePart.width / worldScale;
    float height = scenePart.height / worldScale;
    DrawPart(scene.backdrop, {sceneLeft, scene.backdrop.height - rise - height, width, height}, scenePart, WHITE);
    DrawPart(scene.ground, {sceneLeft, scene.ground.height - rise - height, width, height}, scenePart, WHITE);
    if (prop.id != 0)
    {
        DrawPropAt(prop, scenePropCenter);
    }
    DrawFace(face, MoveMouth(mood, 0.0f), {npcFaceSpot.x, npcFaceSpot.y, npcFaceSize.x, npcFaceSize.y});
    float bottom = scenePart.y + scenePart.height;
    DrawRectangleRec({scenePart.x, bottom, scenePart.width, sceneRim + sceneEdge * 2.0f}, inkColor);
    DrawRectangleRec({scenePart.x, bottom + sceneEdge, scenePart.width, sceneRim}, metalColor);
    DrawRectangleRec({scenePart.x, bottom + sceneEdge, scenePart.width, sceneEdge}, metalLight);
    DrawIcon(assets.hallClasp, {storyPanel.x + storyPanel.width / 2.0f, storyPanel.y + hallMargin}, hallScale, WHITE);
    DrawLeftOutlined(assets, title, {sceneTitleX, sceneTitleY}, sceneTitleText, goldColor);
}

void DrawHallTile(const Assets &assets, Rectangle rect, bool lit, Color tint)
{
    DrawBox(lit ? assets.hallTileLit : assets.hallTile, rect, tint);
}

void DrawHallButton(const Assets &assets, const char *label, bool open)
{
    bool hovered = open && IsHovered(hallButton);
    bool held = hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    if (open)
    {
        UpdateHover(assets, hallButton);
    }
    const BoxImage &image = held || !open ? assets.hallButtonPressed : (hovered ? assets.hallButtonHover : assets.hallButtonNormal);
    DrawBox(image, GrowRect(hallButton, hallMargin), WHITE);
    Vector2 center{hallButton.x + hallButton.width / 2.0f, hallButton.y + hallButton.height / 2.0f + (held ? buttonLabelSink : 0.0f)};
    Color color = open ? (hovered ? goldColor : textColor) : unplayableTint;
    DrawTextOutlined(assets.font, label, center, FitSize(assets.font, label, buttonLabelSize, buttonLabelRoom), color);
}

float DrawHallTalk(const Assets &assets, const char *name, const char *line, float y, Color color)
{
    std::string text = std::string(Tr(name)) + ": \"" + Tr(line) + "\"";
    return DrawTextLinesLeft(assets.font, text.c_str(), {hallTextLeft, y}, hallText, hallTextWidth, hallLine, color);
}

Rectangle GetHallChoice(int index)
{
    return {hallSide.x, hallSide.y + index * hallChoicePitch, hallSide.width, hallChoiceHeight};
}

bool UpdateHallChoices(const std::vector<HallChoice> &choices, int &selected)
{
    int count = static_cast<int>(choices.size());
    for (int i = 0; i < count; i++)
    {
        if (choices[i].open && (IsKeyPressed(KEY_ONE + i) || IsClicked(GetHallChoice(i))))
        {
            selected = i;
        }
    }
    bool open = selected >= 0 && selected < count && choices[selected].open;
    return open && (IsKeyPressed(KEY_ENTER) || IsClicked(hallButton));
}

void DrawHallChoices(const Assets &assets, const std::vector<HallChoice> &choices, int selected)
{
    for (int i = 0; i < static_cast<int>(choices.size()); i++)
    {
        const HallChoice &choice = choices[i];
        Rectangle tile = GetHallChoice(i);
        bool lit = choice.open && i == selected;
        if (choice.open)
        {
            UpdateHover(assets, tile);
        }
        DrawHallTile(assets, tile, lit || (choice.open && IsHovered(tile)), WHITE);
        float left = tile.x + choiceSide;
        float right = tile.x + tile.width - choiceSide;
        float noteWidth = MeasureTextEx(assets.font, choice.note.c_str(), choiceNoteText, 0.0f).x;
        DrawTextLeftFit(assets.font, TextFormat("%d. %s", i + 1, choice.name.c_str()), {left, tile.y + choiceNameDown}, choiceNameText, choiceNameRoom, lit ? goldColor : (choice.open ? textColor : unplayableTint));
        DrawTextCenter(assets.font, choice.note.c_str(), {right - noteWidth / 2.0f, tile.y + choiceNameDown + choiceNameText / 2.0f}, choiceNoteText, choice.open ? peachColor : warnColor);
        DrawTextLinesLeft(assets.font, choice.info.c_str(), {left, tile.y + choiceInfoDown}, choiceInfoText, right - left, choiceInfoLine, choice.open ? textColor : unplayableTint);
    }
}

float DrawHallRelic(const Assets &assets, const std::vector<RelicId> &owned, RelicId id)
{
    const Relic &relic = GetRelic(id);
    DrawTextLeftFit(assets.font, GetRelicTitle(relic).c_str(), {hallTextLeft, hallTitleY - infoTitleText / 2.0f}, infoTitleText, hallTextWidth, goldColor);
    float y = DrawTextLinesLeft(assets.font, DescribeRelic(relic).c_str(), {hallTextLeft, hallTextTop}, hallText, hallTextWidth, hallLine, textColor);
    if (relic.keyword != Keyword::None)
    {
        y = DrawTextLinesLeft(assets.font, DescribeSet(relic.keyword, owned).c_str(), {hallTextLeft, y}, hallText, hallTextWidth, hallLine, peachColor);
    }
    return y;
}

void DrawHallSkill(const Assets &assets, const RunState &run, const SkillOffer &offer)
{
    DeckCard id{offer.card, offer.upgrade};
    const Card &card = GetCard(id);
    std::string types = DescribeTypes(card);
    if (!offer.upgrade)
    {
        types += ". " + DescribeCost(card);
    }
    const char *name = GetCharacter(GetRosterHero(run, offer.hero).character).name.c_str();
    const char *owner = TextFormat(Tr(offer.upgrade ? "Upgrades this skill for %s." : "A new skill for %s."), name);
    DrawTextLeftFit(assets.font, GetCardName(card).c_str(), {hallTextLeft, hallTitleY - infoTitleText / 2.0f}, infoTitleText, hallTextWidth, goldColor);
    DrawTextLeftFit(assets.font, types.c_str(), {hallTextLeft, hallTextTop}, infoTypeText, hallTextWidth, peachColor);
    float y = DrawTextLinesLeft(assets.font, DescribeEffects(card).c_str(), {hallTextLeft, hallTextTop + infoTypeGap}, hallText, hallTextWidth, hallLine, textColor);
    DrawTextLinesLeft(assets.font, owner, {hallTextLeft, y}, hallText, hallTextWidth, hallLine, goldColor);
}

void DrawHallGift(const Assets &assets, const RunState &run, bool hasRelic, RelicId id, int gold, Rectangle rect)
{
    Vector2 middle{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f};
    float width = rect.width - giftSide * 2.0f;
    DrawHallPanel(assets, rect);
    if (!hasRelic)
    {
        DrawTextCenter(assets.font, TextFormat(Tr("+%d gold"), gold), middle, giftGoldText, goldColor);
        return;
    }
    const Relic &relic = GetRelic(id);
    DrawIcon(assets.relicArt[static_cast<int>(id)], {middle.x, middle.y - giftRise}, giftRelicScale, WHITE);
    DrawTextFit(assets.font, GetRelicTitle(relic).c_str(), {middle.x, middle.y + giftNameDown}, infoTitleText, width, goldColor);
    DrawTextFit(assets.font, DescribeRelic(relic).c_str(), {middle.x, middle.y + giftTextDown}, giftText, width, textColor);
    if (relic.keyword != Keyword::None)
    {
        DrawTextFit(assets.font, DescribeSet(relic.keyword, run.relics).c_str(), {middle.x, middle.y + giftTextDown + giftLine}, giftText, width, peachColor);
    }
}

static int GetTeamCount(const RunState &run)
{
    return static_cast<int>(run.player.heroes.size());
}

static float GetBenchShift(const RunState &run)
{
    int extra = static_cast<int>(run.bench.size()) - benchRoom;
    return std::max(0, extra) * benchPitch;
}

Rectangle GetHallSlot(const RunState &run, int hero)
{
    int bench = hero - GetTeamCount(run);
    if (bench < 0)
    {
        return {slotLeft + hero * slotPitch, slotTop, slotSize.x, slotSize.y};
    }
    return {benchLeft - GetBenchShift(run) + bench * benchPitch, benchTop, benchSize.x, benchSize.y};
}

int GetClickedSlot(const RunState &run)
{
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        if (IsClicked(GetHallSlot(run, i)))
        {
            return i;
        }
    }
    return -1;
}

static void DrawSlotBar(const HeroState &hero, Rectangle slot)
{
    Rectangle back{slot.x, slot.y + slot.height + slotBarDown - slotBarHeight / 2.0f, slot.width, slotBarHeight};
    float room = back.width - slotEdge * 2.0f;
    float width = hero.maxHp > 0 ? room * hero.hp / hero.maxHp : 0.0f;
    DrawRectangleRec(back, inkColor);
    DrawRectangleRec({back.x + slotEdge, back.y + slotEdge, width, back.height - slotEdge * 2.0f}, barColor);
    DrawRectangleRec({back.x + slotEdge, back.y + slotEdge, width, slotEdge}, barLight);
}

void DrawHallHeroes(const Assets &assets, const RunState &run, const std::vector<HeroNote> &notes, int picked)
{
    int team = GetTeamCount(run);
    if (GetRosterSize(run) > team)
    {
        DrawRectangleRec({benchLineX - GetBenchShift(run), slotTop + slotRim, slotEdge * 2.0f, heroPanel.height - slotRim * 12.0f}, metalColor);
        DrawTextCenter(assets.font, "Reserves", {benchTitleX - GetBenchShift(run) / 2.0f, benchTitleY}, benchNameText, peachColor);
    }
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        const HeroState &hero = GetRosterHero(run, i);
        Rectangle slot = GetHallSlot(run, i);
        bool small = i >= team;
        bool noted = !notes.empty();
        bool open = !noted || notes[i].open;
        bool lit = i == picked || (noted && open && IsHovered(slot));
        DrawRectangleRec(GrowRect(slot, slotRim), lit ? goldColor : inkColor);
        DrawRectangleRec(GrowRect(slot, slotEdge), lit ? goldColor : metalColor);
        DrawRectangleRec(slot, slotBack);
        DrawPart(assets.heroFaces[static_cast<int>(hero.character)], small ? benchFace : slotFace, slot, hero.hp <= 0 ? slotFallen : (open ? WHITE : slotClosed));
        DrawHeartMark(GetCharacter(hero.character).heart, {slot.x + slotMarkIn, slot.y + slotMarkIn}, inkColor, hero.hp <= 0 || !open ? unplayableTint : WHITE);
        const char *text = noted ? notes[i].text.c_str() : GetCharacter(hero.character).name.c_str();
        Color color = noted ? notes[i].color : (hero.hp <= 0 ? unplayableTint : textColor);
        DrawTextFit(assets.font, text, {slot.x + slot.width / 2.0f, slot.y + slot.height + slotNameDown}, small ? benchNameText : slotNameText, small ? benchNoteRoom : slotNoteRoom, color);
        DrawSlotBar(hero, slot);
    }
}
