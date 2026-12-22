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
const Rectangle backButton{60.0f, confirmY, 280.0f, buttonHeight};
const Rectangle hardButton{1420.0f, confirmY, 440.0f, buttonHeight};
const float hintWidth = 880.0f;
const float hintHeight = 84.0f;
const float hintTop = 140.0f;
const float boardY = 310.0f;
const float boardWidth = 960.0f;
const float boardHeight = 420.0f;
const float warningY = 470.0f;
const float answerY = 570.0f;
const float answerWidth = 360.0f;
const float answerGap = 40.0f;
const unsigned char warningShade = 170;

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

static Rectangle GetWarningButton(int index)
{
    float left = (screenWidth - answerWidth * 2.0f - answerGap) / 2.0f;
    return {left + index * (answerWidth + answerGap), answerY, answerWidth, buttonHeight};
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

static ScreenAction UpdateWarning(CharacterSelectState &state)
{
    if (IsClicked(GetWarningButton(1)))
    {
        return ScreenAction::CharacterConfirmed;
    }
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER) || IsClicked(GetWarningButton(0)))
    {
        state.askingToReplace = false;
    }
    return ScreenAction::None;
}

ScreenAction UpdateCharacterSelectScreen(CharacterSelectState &state, bool hasSave)
{
    if (state.askingToReplace)
    {
        return UpdateWarning(state);
    }
    if (IsKeyPressed(KEY_ESCAPE) || IsClicked(backButton))
    {
        return ScreenAction::BackPressed;
    }
    if (IsKeyPressed(KEY_LEFT))
    {
        state.selected = std::max(0, state.selected - 1);
    }
    if (IsKeyPressed(KEY_RIGHT))
    {
        state.selected = std::min(characterCount - 1, state.selected + 1);
    }
    if (IsHardUnlocked(state.progress) && (IsKeyPressed(KEY_H) || IsClicked(hardButton)))
    {
        state.hard = !state.hard;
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
        if (hasSave)
        {
            state.askingToReplace = true;
            return ScreenAction::None;
        }
        return ScreenAction::CharacterConfirmed;
    }
    return ScreenAction::None;
}

static std::string DescribeHealth(const CharacterDefinition &character, int wins, int hardWins)
{
    std::string text = TextFormat(Tr("%d HP"), character.maxHp);
    if (wins > 0)
    {
        text += TextFormat(Tr("   Wins %d"), wins);
    }
    if (hardWins > 0)
    {
        text += TextFormat(Tr("   Hard wins %d"), hardWins);
    }
    return text;
}

const float hintPadding = 60.0f;

static void DrawHardButton(const CharacterSelectState &state, const Assets &assets)
{
    if (!IsHardUnlocked(state.progress))
    {
        DrawLockedButton(assets, hardButton, "Win once to unlock Hard");
        return;
    }
    DrawButton(assets, hardButton, state.hard ? "Difficulty: Hard" : "Difficulty: Normal", state.hard);
    if (IsHovered(hardButton))
    {
        Rectangle hint{(screenWidth - hintWidth) / 2.0f, hintTop, hintWidth, hintHeight};
        DrawTooltipPanel(assets, hint);
        DrawTooltipPanel(assets, hint);
        DrawTextFit(assets.font, "Hard: more enemy HP, stronger bosses, campfires heal 22 HP", {hint.x + hint.width / 2.0f, hint.y + hint.height / 2.0f}, smallText, hint.width - hintPadding, textColor);
    }
}

static void DrawCharacterPanel(const CharacterSelectState &state, const Assets &assets, int index)
{
    bool selected = index == state.selected;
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
    DrawTextOutlined(assets.font, DescribeHealth(character, state.progress.wins[index], state.progress.hardWins[index]).c_str(), {stone.x, healthY}, smallText, textColor);
    DrawTextOutlined(assets.font, DescribeDeck(character).c_str(), {stone.x, deckY}, smallText, peachColor);
    DrawTextOutlined(assets.font, relic.name.c_str(), {stone.x, relicY}, smallText, titleColor);
    DrawTextOutlined(assets.font, DescribeRelic(relic).c_str(), {stone.x, relicTextY}, smallText, textColor);
}

static void DrawWarning(const Assets &assets)
{
    Rectangle board = CenteredRect(boardY, boardWidth, boardHeight);
    DrawScreenShade(warningShade);
    DrawBoard(assets, board, "Start over?");
    DrawTextCenter(assets.font, "Your saved run will be lost.", {screenWidth / 2.0f, warningY}, smallText, textColor);
    DrawButton(assets, GetWarningButton(0), "Back", true);
    DrawButton(assets, GetWarningButton(1), "New game", false);
}

void DrawCharacterSelectScreen(const CharacterSelectState &state, const Assets &assets)
{
    SetHoverEnabled(!state.askingToReplace);
    DrawSceneBackdrop(assets, assets.heroForest, 0, "Choose your hero");
    DrawPlants(assets.tallPlants);
    for (int i = 0; i < characterCount; i++)
    {
        DrawCharacterPanel(state, assets, i);
    }
    DrawButton(assets, backButton, "Back", false);
    DrawButton(assets, GetConfirmButton(), "Confirm", true);
    DrawHardButton(state, assets);
    SetHoverEnabled(true);
    if (state.askingToReplace)
    {
        DrawWarning(assets);
    }
}
