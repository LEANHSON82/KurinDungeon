#include "widget.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "gameConfig.h"
#include "image.h"
#include "language/language.h"
#include "text.h"

const float ribbonPadding = 84.0f;
const float speechHeight = 72.0f;
const float speechPadding = 36.0f;
const float intentGap = 12.0f;
const float intentIconScale = 5.0f;
const float speechBobSpeed = 4.0f;
const float speechLettersPerSecond = 45.0f;
const float hoverSpeed = 12.0f;
const float buttonLift = 6.0f;
const float buttonFaceCenter = 42.0f;
const float buttonTextSide = 24.0f;
const float buttonSink = 6.0f;
const float mossHeight = 18.0f;
const float vineInset = 120.0f;
const float vineOverlap = 18.0f;
const float stoneTextRise = 8.0f;
const float cornerIconScale = 5.0f;
const float cornerIconGrow = 0.12f;
const float selectMargin = 30.0f;
const float twigAbove = 36.0f;
const float twigHeight = 54.0f;
const float fireflySize = 9.0f;
const int fireflyFrames = 4;
const float fireflyFrameTime = 0.35f;
const float fireflyDrift = 18.0f;
const Vector2 fireflySpots[]{{60.0f, 600.0f}, {320.0f, 640.0f}, {620.0f, 300.0f}, {930.0f, 450.0f}, {1060.0f, 700.0f}, {1330.0f, 690.0f}, {1600.0f, 330.0f}, {1850.0f, 560.0f}};

struct HoverSpot
{
    Rectangle rect{};
    float amount = 0.0f;
    bool hovered = false;
};

struct Speaker
{
    std::string text;
    double startTime = 0.0;
};

static bool hoverEnabled = true;
static std::vector<HoverSpot> hoverSpots;
static Speaker speakers[2];

Rectangle CenteredRect(float y, float width, float height)
{
    return {screenWidth / 2.0f - width / 2.0f, y, width, height};
}

void SetHoverEnabled(bool enabled)
{
    hoverEnabled = enabled;
}

bool IsHovered(Rectangle rect)
{
    return hoverEnabled && CheckCollisionPointRec(GetMousePosition(), rect);
}

bool IsClicked(Rectangle rect)
{
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && IsHovered(rect);
}

static HoverSpot &FindHoverSpot(Rectangle rect)
{
    for (HoverSpot &spot : hoverSpots)
    {
        if (spot.rect.x == rect.x && spot.rect.y == rect.y && spot.rect.width == rect.width)
        {
            return spot;
        }
    }
    hoverSpots.push_back({rect, 0.0f, false});
    return hoverSpots.back();
}

float UpdateHover(const Assets &assets, Rectangle rect)
{
    HoverSpot &spot = FindHoverSpot(rect);
    bool hovered = IsHovered(rect);
    if (hovered && !spot.hovered)
    {
        PlayGameSound(assets.audio, SoundId::Hover);
    }
    spot.hovered = hovered;
    spot.amount = MoveToward(spot.amount, hovered ? 1.0f : 0.0f, hoverSpeed * GetFrameTime());
    return spot.amount;
}

float MoveToward(float value, float goal, float step)
{
    if (value < goal)
    {
        return std::min(value + step, goal);
    }
    return std::max(value - step, goal);
}

static const BoxImage &GetButtonImage(const Assets &assets, bool hovered, bool held)
{
    if (held)
    {
        return assets.buttonPressed;
    }
    return hovered ? assets.buttonHover : assets.buttonNormal;
}

static Rectangle AddMoss(Rectangle rect)
{
    return {rect.x, rect.y - mossHeight, rect.width, rect.height + mossHeight};
}

void DrawButton(const Assets &assets, Rectangle rect, const char *label, bool main)
{
    bool hovered = IsHovered(rect);
    bool held = hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    float lift = UpdateHover(assets, rect) * buttonLift;
    Rectangle box = rect;
    box.y -= held ? 0.0f : lift;

    DrawBox(GetButtonImage(assets, hovered, held), AddMoss(box), WHITE);
    Vector2 center{box.x + box.width / 2.0f, box.y + buttonFaceCenter + (held ? buttonSink : 0.0f)};
    DrawTextOutlined(assets.font, label, center, FitSize(assets.font, label, bigText, box.width - buttonTextSide * 2.0f), main || hovered ? goldColor : textColor);
}

void DrawCornerIcon(const Assets &assets, Rectangle rect, Texture2D icon, const char *label)
{
    float grow = 1.0f + UpdateHover(assets, rect) * cornerIconGrow;
    Vector2 center{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f};
    DrawIcon(icon, center, cornerIconScale * grow, WHITE);
    DrawTextOutlined(assets.font, label, {center.x + smallText / 2.0f, center.y + smallText}, smallText, IsHovered(rect) ? goldColor : textColor);
}

void DrawStoneButton(const Assets &assets, Rectangle rect, const char *label)
{
    bool hovered = IsHovered(rect);
    float lift = UpdateHover(assets, rect) * buttonLift;
    Vector2 center{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f - lift};
    DrawIcon(hovered ? assets.openStone : assets.roomStone, center, uiScale, WHITE);
    DrawTextOutlined(assets.font, label, {center.x, center.y - stoneTextRise}, bigText, hovered ? goldColor : textColor);
}

void DrawLockedButton(const Assets &assets, Rectangle rect, const char *label)
{
    DrawBox(assets.buttonPressed, AddMoss(rect), unplayableTint);
    DrawTextOutlined(assets.font, label, {rect.x + rect.width / 2.0f, rect.y + buttonFaceCenter + buttonSink}, FitSize(assets.font, label, bigText, rect.width - buttonTextSide * 2.0f), unplayableTint);
}

void DrawSelection(const Assets &assets, Rectangle rect)
{
    DrawBox(assets.selectFrame, {rect.x - selectMargin, rect.y - selectMargin, rect.width + selectMargin * 2, rect.height + selectMargin * 2}, WHITE);
}

void DrawPanel(const Assets &assets, Rectangle rect)
{
    DrawBox(assets.panelBox, rect, WHITE);
}

void DrawTooltipPanel(const Assets &assets, Rectangle rect)
{
    DrawPanel(assets, rect);
    DrawBox(assets.twigBox, {rect.x, rect.y - twigAbove, rect.width, twigHeight}, WHITE);
}

static std::string GetSpokenPart(const char *text, bool onRight)
{
    Speaker &speaker = speakers[onRight ? 1 : 0];
    if (speaker.text != text)
    {
        speaker.text = text;
        speaker.startTime = GetTime();
    }

    int letters = static_cast<int>((GetTime() - speaker.startTime) * speechLettersPerSecond);
    int length = 0;
    while (letters > 0 && text[length] != '\0')
    {
        int letterSize = 0;
        GetCodepointNext(text + length, &letterSize);
        length += letterSize;
        letters--;
    }
    return std::string(text, length);
}

void DrawSpeech(const Assets &assets, const char *english, Vector2 tip, bool onRight)
{
    const char *text = Tr(english);
    float bob = std::sin(static_cast<float>(GetTime()) * speechBobSpeed) > 0.0f ? uiScale : 0.0f;
    float tailWidth = assets.speechTail.width * uiScale;
    float tailHeight = assets.speechTail.height * uiScale;
    float width = MeasureTextEx(assets.font, text, smallText, 0.0f).x + speechPadding * 2;
    float gap = tailWidth - uiScale;
    float left = onRight ? tip.x - gap - width : tip.x + gap;
    Rectangle box{left, tip.y - speechHeight / 2.0f + bob, width, speechHeight};
    Rectangle tail{0.0f, 0.0f, static_cast<float>(onRight ? -assets.speechTail.width : assets.speechTail.width), static_cast<float>(assets.speechTail.height)};

    DrawBox(assets.speechBox, box, WHITE);
    DrawPart(assets.speechTail, tail, {onRight ? tip.x - tailWidth : tip.x, tip.y - tailHeight / 2.0f + bob, tailWidth, tailHeight}, WHITE);
    DrawTextLeft(assets.font, GetSpokenPart(text, onRight).c_str(), {box.x + speechPadding, box.y + (box.height - smallText) / 2.0f}, smallText, textColor);
}

void DrawIntentIcon(const Assets &assets, Texture2D icon, const char *text, Vector2 center)
{
    float iconWidth = icon.width * intentIconScale;
    float textWidth = MeasureTextEx(assets.font, text, bigText, 0.0f).x;
    float inside = textWidth > 0.0f ? iconWidth + intentGap + textWidth : iconWidth;
    Vector2 iconCenter{center.x - inside / 2.0f + iconWidth / 2.0f, center.y};
    DrawIcon(icon, iconCenter, intentIconScale, WHITE);
    DrawTextOutlined(assets.font, text, {iconCenter.x + iconWidth / 2.0f + intentGap + textWidth / 2.0f, center.y}, bigText, textColor);
}

Rectangle GetPageButton(float y, int index)
{
    const float width = 384.0f;
    const float gap = 402.0f;
    float center = screenWidth / 2.0f + (index - 1) * gap;
    return {center - width / 2.0f, y, width, buttonHeight};
}

bool UpdatePageButtons(float y, int &page, int pageCount)
{
    if (page > 0 && (IsKeyPressed(KEY_LEFT) || IsClicked(GetPageButton(y, 0))))
    {
        page--;
    }
    else if (page < pageCount - 1 && (IsKeyPressed(KEY_RIGHT) || IsClicked(GetPageButton(y, 2))))
    {
        page++;
    }
    return IsClicked(GetPageButton(y, 1));
}

void DrawPageButtons(const Assets &assets, float y, int page, int pageCount, const char *backLabel)
{
    if (page > 0)
    {
        DrawButton(assets, GetPageButton(y, 0), "Previous", false);
    }
    DrawButton(assets, GetPageButton(y, 1), backLabel, true);
    if (page < pageCount - 1)
    {
        DrawButton(assets, GetPageButton(y, 2), "Next", false);
    }
}

void DrawRibbon(const Assets &assets, const char *title, Vector2 center)
{
    float width = MeasureTextEx(assets.titleFont, Tr(title), headingText, 0.0f).x + ribbonPadding * 2;
    Rectangle wood{center.x - width / 2.0f, center.y - buttonHeight / 2.0f, width, buttonHeight};
    DrawBox(assets.buttonNormal, AddMoss(wood), WHITE);
    DrawHeading(assets.titleFont, title, center, headingText, goldColor);
}

void DrawBoard(const Assets &assets, Rectangle board, const char *title)
{
    float vineHeight = assets.vine.height * uiScale;
    float vineY = board.y + vineOverlap - vineHeight / 2.0f;
    DrawIcon(assets.vine, {board.x + vineInset, vineY}, uiScale, WHITE);
    DrawIcon(assets.vine, {board.x + board.width - vineInset, vineY}, uiScale, WHITE);
    DrawBox(assets.boardBox, board, WHITE);
    DrawRibbon(assets, title, {board.x + board.width / 2.0f, board.y + boardTitleY});
}

void DrawPlants(Texture2D plants)
{
    DrawIcon(plants, {screenWidth / 2.0f, screenHeight - plants.height * uiScale / 2.0f}, uiScale, WHITE);
}

void DrawFireflies(const Assets &assets)
{
    float time = static_cast<float>(GetTime());
    int index = 0;
    for (Vector2 spot : fireflySpots)
    {
        int frame = static_cast<int>(time / fireflyFrameTime + index) % fireflyFrames;
        float x = spot.x + std::sin(time * 0.5f + index) * fireflyDrift;
        float y = spot.y + std::sin(time * 0.8f + index * 2) * fireflyDrift;
        DrawPart(assets.firefly, {frame * fireflySize, 0.0f, fireflySize, fireflySize}, {x, y, fireflySize * uiScale, fireflySize * uiScale}, WHITE);
        index++;
    }
}

void DrawLogo(const Assets &assets, Vector2 center, float maxWidth, float maxHeight, float alpha)
{
    if (!IsTextureReady(assets.logo))
    {
        DrawTextCenter(assets.titleFont, "KURIN", center, logoText, Fade(goldColor, alpha));
        return;
    }
    float scale = std::floor(std::min(maxWidth / assets.logo.width, maxHeight / assets.logo.height));
    float width = assets.logo.width * scale;
    float height = assets.logo.height * scale;
    Rectangle source{0.0f, 0.0f, static_cast<float>(assets.logo.width), static_cast<float>(assets.logo.height)};
    Rectangle destination{center.x - width / 2.0f, center.y - height / 2.0f, width, height};
    DrawTexturePro(assets.logo, source, destination, {0.0f, 0.0f}, 0.0f, Fade(WHITE, alpha));
}

void DrawScreenShade(unsigned char alpha)
{
    DrawRectangle(0, 0, screenWidth, screenHeight, Color{shadeColor.r, shadeColor.g, shadeColor.b, alpha});
}

void DrawSceneBackdrop(const Assets &assets, const Scene &scene, unsigned char shade, const char *title, float titleY)
{
    DrawScene(scene);
    DrawScreenShade(shade);
    if (title != nullptr)
    {
        DrawRibbon(assets, title, {screenWidth / 2.0f, titleY});
    }
}
