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
const float panelHeight = 350.0f;
const float panelGap = 36.0f;
const float panelY = 610.0f;
const float portraitY = 160.0f;
const float stoneY = 712.0f;
const float nameY = 792.0f;
const float healthY = 836.0f;
const float deckY = 872.0f;
const float relicY = 910.0f;
const float relicTextY = 946.0f;
const float confirmY = 988.0f;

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
    return CenteredRect(confirmY, 360.0f, buttonHeight);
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
    Vector2 stone{panel.x + panel.width / 2.0f, stoneY};

    if (selected)
    {
        DrawIcon(assets.giftGlow, stone, uiScale, WHITE);
    }
    DrawIcon(selected ? assets.openStone : assets.roomStone, stone, uiScale, WHITE);
    const SpriteSheet &idle = GetHeroSprites(assets, id).idle;
    float time = selected ? static_cast<float>(GetTime()) : 0.0f;
    DrawSprite(idle, GetLoopFrame(idle, time), stone, false, WHITE);

    const Relic &relic = GetRelic(character.starterRelic);
    Color titleColor = selected ? goldColor : peachColor;
    DrawTextOutlined(assets.titleFont, character.name.c_str(), {stone.x, nameY}, headingText, titleColor);
    DrawTextOutlined(assets.font, TextFormat(Tr("%d HP"), character.maxHp), {stone.x, healthY}, smallText, textColor);
    DrawTextOutlined(assets.font, DescribeDeck(character).c_str(), {stone.x, deckY}, smallText, peachColor);
    DrawTextOutlined(assets.font, relic.name.c_str(), {stone.x, relicY}, smallText, titleColor);
    DrawTextOutlined(assets.font, DescribeRelic(relic).c_str(), {stone.x, relicTextY}, smallText, textColor);
}

void DrawCharacterSelectScreen(const CharacterSelectState &state, const Assets &assets)
{
    DrawSceneBackdrop(assets, assets.heroForest, 0, "Choose your hero");
    DrawPlants(assets.tallPlants);
    for (int i = 0; i < characterCount; i++)
    {
        DrawCharacterPanel(assets, i, i == state.selected);
    }
    DrawButton(assets, GetConfirmButton(), "Confirm", true);
}
