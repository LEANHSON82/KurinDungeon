#include "widget.h"
#include <algorithm>
#include <cmath>
#include <string>
#include "gameConfig.h"
#include "image.h"
#include "language/language.h"
#include "text.h"

const float ribbonPadding = 100.0f;
const float ribbonTop = 42.0f;
const float ribbonHeight = 96.0f;
const float speechHeight = 72.0f;
const float speechPadding = 36.0f;
const float speechBobSpeed = 4.0f;

Rectangle CenteredRect(float y, float width, float height)
{
    return {screenWidth / 2.0f - width / 2.0f, y, width, height};
}

bool IsHovered(Rectangle rect)
{
    return CheckCollisionPointRec(GetMousePosition(), rect);
}

bool IsClicked(Rectangle rect)
{
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && IsHovered(rect);
}

void DrawButton(const Assets &assets, Rectangle rect, const char *label, bool main)
{
    const BoxImage *image = main ? &assets.mainButtonNormal : &assets.buttonNormal;
    if (IsHovered(rect))
    {
        bool held = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
        if (main)
        {
            image = held ? &assets.mainButtonPressed : &assets.mainButtonHover;
        }
        else
        {
            image = held ? &assets.buttonPressed : &assets.buttonHover;
        }
    }

    DrawBox(*image, rect, WHITE);
    Vector2 center{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f};
    DrawTextOutlined(assets.font, label, center, bigText, main ? goldColor : peachColor);
}

void DrawSelection(const Assets &assets, Rectangle rect)
{
    Rectangle frame{rect.x - uiScale, rect.y - uiScale, rect.width + uiScale * 2, rect.height + uiScale * 2};
    DrawBox(assets.selectFrame, frame, WHITE);
}

static void DrawShadowedBox(const BoxImage &box, Rectangle rect)
{
    DrawBox(box, {rect.x, rect.y + uiScale, rect.width, rect.height}, Fade(shadeColor, 0.6f));
    DrawBox(box, rect, WHITE);
}

void DrawPanel(const Assets &assets, Rectangle rect)
{
    DrawShadowedBox(assets.windowBox, rect);
}

void DrawTooltipPanel(const Assets &assets, Rectangle rect)
{
    DrawShadowedBox(assets.tooltipBox, rect);
}

void DrawRowPanel(const Assets &assets, Rectangle rect)
{
    DrawShadowedBox(assets.rowBox, rect);
}

void DrawBoardPanel(const Assets &assets, Rectangle rect)
{
    DrawShadowedBox(assets.boardBox, rect);
}

void DrawSpeech(const Assets &assets, const char *text, Vector2 tip, bool onRight)
{
    float bob = std::sin(static_cast<float>(GetTime()) * speechBobSpeed) > 0.0f ? uiScale : 0.0f;
    float tailWidth = assets.speechTail.width * uiScale;
    float tailHeight = assets.speechTail.height * uiScale;
    float width = MeasureTextEx(assets.font, Tr(text), smallText, 0.0f).x + speechPadding * 2;
    float gap = tailWidth - uiScale;
    float left = onRight ? tip.x - gap - width : tip.x + gap;
    Rectangle box{left, tip.y - speechHeight / 2.0f + bob, width, speechHeight};
    Rectangle tail{0.0f, 0.0f, static_cast<float>(onRight ? -assets.speechTail.width : assets.speechTail.width), static_cast<float>(assets.speechTail.height)};

    DrawBox(assets.speechBox, box, WHITE);
    DrawPart(assets.speechTail, tail, {onRight ? tip.x - tailWidth : tip.x, tip.y - tailHeight / 2.0f + bob, tailWidth, tailHeight}, WHITE);
    DrawTextCenter(assets.font, text, {box.x + box.width / 2.0f, box.y + box.height / 2.0f}, smallText, inkColor);
}

void DrawHealthBar(const Assets &assets, Vector2 center, float width, int hp, int maxHp)
{
    const float height = 54.0f;
    Rectangle frame{center.x - width / 2.0f, center.y - height / 2.0f, width, height};
    DrawBox(assets.healthFrame, frame, WHITE);

    const float border = 2 * uiScale;
    Rectangle channel{frame.x + border, frame.y + border, frame.width - border * 2, frame.height - border * 2};
    float filled = maxHp > 0 ? channel.width * std::clamp(hp, 0, maxHp) / maxHp : 0.0f;
    DrawBox(assets.healthFill, {channel.x, channel.y, filled, channel.height}, WHITE);

    Vector2 textCenter{center.x, channel.y + channel.height / 2.0f};
    DrawTextOutlined(assets.font, TextFormat("%d/%d", hp, maxHp), textCenter, smallText, textColor);
}

Rectangle GetPageButton(float y, int index)
{
    const float width = 300.0f;
    const float gap = 330.0f;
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
    DrawBox(assets.ribbonBox, {center.x - width / 2.0f, center.y - ribbonTop, width, ribbonHeight}, WHITE);
    DrawHeading(assets.titleFont, title, center, headingText, goldColor);
}

void DrawBoard(const Assets &assets, Rectangle board, const char *title)
{
    float centerX = board.x + board.width / 2.0f;
    DrawBoardPanel(assets, board);
    DrawRibbon(assets, title, {centerX, board.y + boardTitleY});
    DrawDivider(assets, {centerX, board.y + boardDividerY});
}

void DrawDivider(const Assets &assets, Vector2 center)
{
    DrawIcon(assets.divider, center, dividerScale, WHITE);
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

void DrawOrb(const Assets &assets, Vector2 center, Texture2D fill, bool frameOnRight, float full, const char *label)
{
    const float artSize = 48.0f;
    const float liquidTop = 5.0f;
    const float liquidHeight = 38.0f;
    const float frameShift = 16.0f;
    const float size = artSize * detailScale;

    float top = liquidTop + liquidHeight * (1.0f - std::clamp(full, 0.0f, 1.0f));
    DrawIcon(assets.orbEmpty, center, detailScale, WHITE);
    Rectangle fromImage{0.0f, top, artSize, artSize - top};
    Rectangle toScreen{center.x - size / 2.0f, center.y - size / 2.0f + top * detailScale, size, (artSize - top) * detailScale};
    DrawPart(fill, fromImage, toScreen, WHITE);

    float frameOffset = (frameOnRight ? frameShift : -frameShift) * detailScale;
    DrawIcon(frameOnRight ? assets.rightOrbFrame : assets.leftOrbFrame, {center.x + frameOffset, center.y}, detailScale, WHITE);
    DrawTextOutlined(assets.font, label, center, bigText, textColor);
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
