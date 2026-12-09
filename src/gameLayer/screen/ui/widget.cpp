#include "widget.h"
#include <algorithm>
#include <string>
#include "gameConfig.h"
#include "image.h"
#include "text.h"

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

static void DrawShadowedBox(const BoxImage &box, Rectangle rect, Color tint)
{
    DrawBox(box, {rect.x, rect.y + uiScale, rect.width, rect.height}, Fade(shadeColor, 0.6f));
    DrawBox(box, rect, tint);
}

void DrawPanel(const Assets &assets, Rectangle rect)
{
    DrawShadowedBox(assets.windowBox, rect, panelTint);
}

void DrawTooltipPanel(const Assets &assets, Rectangle rect)
{
    DrawShadowedBox(assets.tooltipBox, rect, tooltipTint);
}

void DrawRowPanel(const Assets &assets, Rectangle rect)
{
    DrawShadowedBox(assets.rowBox, rect, rowTint);
}

void DrawBoardPanel(const Assets &assets, Rectangle rect)
{
    DrawShadowedBox(assets.boardBox, rect, boardTint);
}

void DrawHealthBar(const Assets &assets, Vector2 center, float width, int hp, int maxHp)
{
    const float height = 56.0f;
    Rectangle frame{center.x - width / 2.0f, center.y - height / 2.0f, width, height};
    DrawBox(assets.healthFrame, frame, WHITE);

    const float border = 3 * uiScale;
    const float bottomBorder = 4 * uiScale;
    Rectangle channel{frame.x + border, frame.y + border, frame.width - border * 2, frame.height - border - bottomBorder};
    float filled = maxHp > 0 ? channel.width * std::clamp(hp, 0, maxHp) / maxHp : 0.0f;

    const Rectangle lightRow{5, 7, 38, 1};
    const Rectangle plainRow{5, 8, 38, 1};
    DrawPart(assets.healthFill, lightRow, {channel.x, channel.y, filled, uiScale}, WHITE);
    DrawPart(assets.healthFill, plainRow, {channel.x, channel.y + uiScale, filled, channel.height - uiScale}, WHITE);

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

void DrawBoard(const Assets &assets, Rectangle board, const char *title)
{
    float centerX = board.x + board.width / 2.0f;
    DrawBoardPanel(assets, board);
    DrawHeading(assets.titleFont, title, {centerX, board.y + boardTitleY}, headingText, goldColor);
    DrawDivider(assets, {centerX, board.y + boardTitleY + titleDividerGap});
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
    float scale = std::min(maxWidth / assets.logo.width, maxHeight / assets.logo.height);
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
        DrawHeading(assets.titleFont, title, {screenWidth / 2.0f, titleY}, headingText, goldColor);
        DrawDivider(assets, {screenWidth / 2.0f, titleY + titleDividerGap});
    }
}
