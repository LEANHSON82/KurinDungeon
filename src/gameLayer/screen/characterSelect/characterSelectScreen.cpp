#include <algorithm>
#include <string>
#include <vector>
#include <raylib.h>
#include "characterSelectScreen.h"
#include "gameConfig.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "language/language.h"
#include "relics/relicDatabase.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float panelWidth = 590.0f;
const float panelHeight = 290.0f;
const float panelGap = 36.0f;
const float panelY = 640.0f;
const float portraitY = 160.0f;
const float spriteOffsetX = 220.0f;

static Rectangle GetPanel(int index)
{
    float left = (screenWidth - panelWidth * characterCount - panelGap * (characterCount - 1)) / 2.0f;
    return {left + index * (panelWidth + panelGap), panelY, panelWidth, panelHeight};
}

static Rectangle GetHeroArea(int index)
{
    Rectangle panel = GetPanel(index);
    return {panel.x, portraitY, panel.width, panel.y + panel.height - portraitY};
}

static Rectangle GetConfirmButton()
{
    return CenteredRect(964.0f, 360.0f, buttonHeight);
}

static std::string DescribeDeck(const CharacterDefinition &character)
{
    std::vector<CardId> shown;
    std::string text;
    for (CardId id : character.startingDeck)
    {
        if (std::find(shown.begin(), shown.end(), id) != shown.end())
        {
            continue;
        }
        if (!shown.empty())
        {
            text += ", ";
        }
        text += Tr(GetCard(id).name.c_str());
        shown.push_back(id);
    }
    return text;
}

ScreenAction UpdateCharacterSelectScreen(CharacterSelectState &state)
{
    if (IsKeyPressed(KEY_LEFT))
    {
        state.selected = std::max(0, state.selected - 1);
    }
    if (IsKeyPressed(KEY_RIGHT))
    {
        state.selected = std::min(characterCount - 1, state.selected + 1);
    }
    for (int i = 0; i < characterCount; i++)
    {
        if (IsClicked(GetHeroArea(i)))
        {
            state.selected = i;
        }
    }

    if (IsKeyPressed(KEY_ENTER) || IsClicked(GetConfirmButton()))
    {
        return ScreenAction::CharacterConfirmed;
    }
    return ScreenAction::None;
}

static void DrawCharacterPanel(const Assets &assets, int index, bool selected)
{
    CharacterId id = static_cast<CharacterId>(index);
    const CharacterDefinition &character = GetCharacter(id);
    Rectangle panel = GetPanel(index);
    float centerX = panel.x + panel.width / 2.0f;

    if (selected)
    {
        DrawSelection(assets, panel);
    }
    DrawBoardPanel(assets, panel);

    const SpriteSheet &idle = GetHeroSprites(assets, id).idle;
    float time = selected ? static_cast<float>(GetTime()) : 0.0f;
    DrawSprite(idle, GetLoopFrame(idle, time), {centerX + spriteOffsetX, panel.y + uiScale}, false, WHITE);

    DrawHeading(assets.titleFont, character.name.c_str(), {centerX, panel.y + 66.0f}, headingText, selected ? goldColor : textColor);
    DrawTextCenter(assets.font, TextFormat(Tr("%d HP"), character.maxHp), {centerX, panel.y + 116.0f}, smallText, textColor);
    DrawTextCenter(assets.font, DescribeDeck(character).c_str(), {centerX, panel.y + 158.0f}, smallText, peachColor);
    const Relic &relic = GetRelic(character.starterRelic);
    DrawTextCenter(assets.font, relic.name.c_str(), {centerX, panel.y + 204.0f}, smallText, tealColor);
    DrawTextCenter(assets.font, DescribeRelic(relic).c_str(), {centerX, panel.y + 244.0f}, smallText, tealColor);
}

void DrawCharacterSelectScreen(const CharacterSelectState &state, const Assets &assets)
{
    DrawSceneBackdrop(assets, assets.heroForest, 0, "Choose your hero");
    for (int i = 0; i < characterCount; i++)
    {
        DrawCharacterPanel(assets, i, i == state.selected);
    }
    DrawButton(assets, GetConfirmButton(), "Confirm", true);
}
