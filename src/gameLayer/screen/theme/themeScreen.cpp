#include <string>
#include <raylib.h>
#include "themeScreen.h"
#include "gameConfig.h"
#include "combat/enemies/enemyDatabase.h"
#include "language/language.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float panelWidth = 800.0f;
const float panelHeight = 680.0f;
const float panelGap = 80.0f;
const float panelTop = 210.0f;
const float pictureInset = 24.0f;
const float pictureHeight = 372.0f;
const float pictureScale = 2.0f;
const float nameY = 446.0f;
const float textY = 508.0f;
const float bossY = 566.0f;
const float relicsY = 618.0f;
const float textSide = 36.0f;
const float hintY = 944.0f;
const float edgeWidth = 6.0f;

static Rectangle GetThemePanel(int index, int count)
{
    float total = count * panelWidth + (count - 1) * panelGap;
    return {(screenWidth - total) / 2.0f + index * (panelWidth + panelGap), panelTop, panelWidth, panelHeight};
}

ScreenAction UpdateThemeScreen(const RunState &run, int &chosen)
{
    int count = static_cast<int>(run.themeChoices.size());
    for (int i = 0; i < count; i++)
    {
        if (IsKeyPressed(KEY_ONE + i) || IsClicked(GetThemePanel(i, count)))
        {
            chosen = i;
            return ScreenAction::ThemeChosen;
        }
    }
    return ScreenAction::None;
}

static void DrawLayerPart(Texture2D layer, Rectangle box)
{
    float width = box.width / pictureScale;
    float height = box.height / pictureScale;
    DrawPart(layer, {(layer.width - width) / 2.0f, layer.height - height, width, height}, box, WHITE);
}

static void DrawTheme(const Assets &assets, const Theme &theme, Rectangle panel, bool hovered)
{
    Rectangle picture{panel.x + pictureInset, panel.y + pictureInset, panel.width - pictureInset * 2.0f, pictureHeight};
    DrawTooltipPanel(assets, panel);
    if (hovered)
    {
        DrawRectangleLinesEx({picture.x - edgeWidth, picture.y - edgeWidth, picture.width + edgeWidth * 2.0f, picture.height + edgeWidth * 2.0f}, edgeWidth, goldColor);
    }
    Room room;
    room.type = RoomType::Combat;
    const Scene &scene = GetRoomScene(assets, room, theme.id);
    DrawLayerPart(scene.backdrop, picture);
    DrawLayerPart(scene.ground, picture);

    float middle = panel.x + panel.width / 2.0f;
    float textRoom = panel.width - textSide * 2.0f;
    const char *boss = Tr(GetEnemyDefinition(theme.bossGroups[0][0]).name.c_str());
    DrawTextOutlined(assets.titleFont, theme.name.c_str(), {middle, panel.y + nameY}, headingText, hovered ? goldColor : textColor);
    DrawTextFit(assets.font, theme.text.c_str(), {middle, panel.y + textY}, smallText, textRoom, textColor);
    DrawTextFit(assets.font, TextFormat(Tr("Boss: %s - %d floors"), boss, theme.floors), {middle, panel.y + bossY}, smallText, textRoom, warnColor);
    DrawTextFit(assets.font, TextFormat(Tr("Finds more relics of: %s"), Tr(GetKeywordName(theme.keyword))), {middle, panel.y + relicsY}, smallText, textRoom, tealColor);
}

void DrawThemeScreen(const RunState &run, const Assets &assets)
{
    DrawSceneBackdrop(assets, assets.cave, 130, TextFormat(Tr("Tower %d of %d: choose the way"), run.tower + 1, towerCount));
    DrawPlants(assets.screenPlants);
    DrawFireflies(assets);
    int count = static_cast<int>(run.themeChoices.size());
    for (int i = 0; i < count; i++)
    {
        Rectangle panel = GetThemePanel(i, count);
        DrawTheme(assets, GetTheme(run.themeChoices[i]), panel, IsHovered(panel));
    }
    DrawTextOutlined(assets.font, "Relics with the same keyword make a set of 3", {screenWidth / 2.0f, hintY}, smallText, peachColor);
}
