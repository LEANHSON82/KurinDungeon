#include <algorithm>
#include <string>
#include <vector>
#include <raylib.h>
#include "characterSelectScreen.h"
#include "heroPanel.h"
#include "gameConfig.h"
#include "characters/characterDatabase.h"
#include "language/language.h"
#include "relics/relicDatabase.h"
#include "screen/hallView.h"
#include "screen/emblemView.h"
#include "screen/relicView.h"
#include "screen/typeMark.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float titleY = 70.0f;
const int heroColumns = 5;
const float heroLeft = 40.0f;
const float heroPitch = 250.0f;
const float heroTop = 122.0f;
const float heroHeight = 186.0f;
const float faceSize = 116.0f;
const float faceDown = 12.0f;
const float cardNameDown = 160.0f;
const float cardNameText = 34.0f;
const float markOut = 34.0f;
const float markIn = 22.0f;
const float tileStyleScale = 2.0f;
const float tileStyleOut = 34.0f;
const float tileStylePitch = 44.0f;
const Rectangle teamPanel{40.0f, 506.0f, 1250.0f, 176.0f};
const float teamLabelX = 172.0f;
const float teamLabelY = 570.0f;
const float teamCountY = 622.0f;
const float slotLeft = 372.0f;
const float slotTop = 540.0f;
const float slotPitch = 172.0f;
const float slotSize = 108.0f;
const float slotRim = 3.0f;
const Rectangle relicPanel{40.0f, 694.0f, 1250.0f, 264.0f};
const float relicMiddle = 665.0f;
const float relicTitleY = 724.0f;
const float relicY = 814.0f;
const float relicPitch = 150.0f;
const float relicSize = 96.0f;
const float relicScale = 4.0f;
const float relicTextY = 929.0f;
const float relicTextRoom = 1170.0f;
const float confirmY = 984.0f;
const Rectangle backButton{60.0f, confirmY, 210.0f, buttonHeight};
const Rectangle hardButton{1530.0f, confirmY, 330.0f, buttonHeight};
const float hintWidth = 1100.0f;
const float hintHeight = 84.0f;
const float hintTop = 866.0f;
const float hintPadding = 60.0f;
const float boardY = 310.0f;
const float boardWidth = 960.0f;
const float boardHeight = 420.0f;
const float warningY = 470.0f;
const float answerY = 570.0f;
const float answerWidth = 270.0f;
const float answerGap = 40.0f;
const unsigned char warningShade = 170;

static Rectangle GetHeroArea(int index)
{
    return {heroLeft + (index % heroColumns) * heroPitch, heroTop + (index / heroColumns) * heroHeight, heroPitch, heroHeight};
}

static Rectangle GetTeamSlot(int index)
{
    return {slotLeft + index * slotPitch, slotTop, slotSize, slotSize};
}

static Rectangle GetRelicArea(int index)
{
    float first = relicMiddle - (static_cast<int>(GetStartingRelics().size()) - 1) * relicPitch / 2.0f;
    return {first + index * relicPitch - relicSize / 2.0f, relicY - relicSize / 2.0f, relicSize, relicSize};
}

static Rectangle GetConfirmButton()
{
    return CenteredRect(confirmY, 270.0f, buttonHeight);
}

static Rectangle GetWarningButton(int index)
{
    float left = (screenWidth - answerWidth * 2.0f - answerGap) / 2.0f;
    return {left + index * (answerWidth + answerGap), answerY, answerWidth, buttonHeight};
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

static bool IsPicked(const CharacterSelectState &state, CharacterId id)
{
    return std::find(state.team.begin(), state.team.end(), id) != state.team.end();
}

static bool IsTeamReady(const CharacterSelectState &state)
{
    return static_cast<int>(state.team.size()) == maxTeamSize;
}

static void TogglePick(CharacterSelectState &state, int index)
{
    CharacterId id = static_cast<CharacterId>(index);
    state.focused = index;
    if (IsPicked(state, id))
    {
        state.team.erase(std::find(state.team.begin(), state.team.end(), id));
    }
    else if (!IsTeamReady(state))
    {
        state.team.push_back(id);
    }
}

static bool IsMouseMoving()
{
    Vector2 move = GetMouseDelta();
    return move.x != 0.0f || move.y != 0.0f;
}

static void UpdateTeamSlots(CharacterSelectState &state)
{
    for (int i = 0; i < static_cast<int>(state.team.size()); i++)
    {
        if (IsClicked(GetTeamSlot(i)))
        {
            state.team.erase(state.team.begin() + i);
            return;
        }
        if (IsMouseMoving() && IsHovered(GetTeamSlot(i)))
        {
            state.focused = static_cast<int>(state.team[i]);
        }
    }
}

static void MoveFocus(CharacterSelectState &state)
{
    if (IsKeyPressed(KEY_LEFT))
    {
        state.focused = std::max(0, state.focused - 1);
    }
    if (IsKeyPressed(KEY_RIGHT))
    {
        state.focused = std::min(characterCount - 1, state.focused + 1);
    }
    if (IsKeyPressed(KEY_UP) && state.focused >= heroColumns)
    {
        state.focused -= heroColumns;
    }
    if (IsKeyPressed(KEY_DOWN) && state.focused + heroColumns < characterCount)
    {
        state.focused += heroColumns;
    }
}

static void UpdateChoices(CharacterSelectState &state)
{
    MoveFocus(state);
    UpdateTeamSlots(state);
    if (IsKeyPressed(KEY_SPACE))
    {
        TogglePick(state, state.focused);
    }
    for (int i = 0; i < characterCount; i++)
    {
        if (IsMouseMoving() && IsHovered(GetHeroArea(i)))
        {
            state.focused = i;
        }
        if (IsClicked(GetHeroArea(i)))
        {
            TogglePick(state, i);
        }
    }
    for (int i = 0; i < static_cast<int>(GetStartingRelics().size()); i++)
    {
        if (IsClicked(GetRelicArea(i)))
        {
            state.relic = i;
        }
    }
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
    if (IsHardUnlocked(state.progress) && (IsKeyPressed(KEY_H) || IsClicked(hardButton)))
    {
        state.hard = !state.hard;
    }
    UpdateChoices(state);
    if (IsTeamReady(state) && (IsKeyPressed(KEY_ENTER) || IsClicked(GetConfirmButton())))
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
        DrawTextFit(assets.font, "Hard: more enemy HP, stronger bosses, campfires heal 22% HP", {hint.x + hint.width / 2.0f, hint.y + hint.height / 2.0f}, smallText, hint.width - hintPadding, textColor);
    }
}

static void DrawHero(const CharacterSelectState &state, const Assets &assets, int index)
{
    CharacterId id = static_cast<CharacterId>(index);
    const CharacterDefinition &character = GetCharacter(id);
    bool picked = IsPicked(state, id);
    bool focused = index == state.focused;
    Rectangle area = GetHeroArea(index);
    float middle = area.x + area.width / 2.0f;
    Rectangle face{middle - faceSize / 2.0f, area.y + faceDown, faceSize, faceSize};
    if (picked)
    {
        DrawSelection(assets, face);
    }
    DrawFramedEmblem(assets, id, face, WHITE, picked ? goldColor : (focused ? textColor : edgeColor));
    DrawHeartMark(character.heart, {face.x - markOut, face.y + markIn}, edgeColor, WHITE);
    for (int i = 0; i < static_cast<int>(character.styles.size()); i++)
    {
        Vector2 spot{face.x + face.width + tileStyleOut, face.y + markIn + i * tileStylePitch};
        DrawIcon(GetKeywordIcon(assets, character.styles[i]), spot, tileStyleScale, WHITE);
    }
    DrawTextFit(assets.font, character.name.c_str(), {middle, area.y + cardNameDown}, cardNameText, area.width, picked ? goldColor : (focused ? textColor : peachColor));
}

static void DrawEmptySlot(const Assets &assets, Rectangle slot)
{
    DrawRectangleRec(slot, edgeColor);
    DrawRectangleRec({slot.x + slotRim, slot.y + slotRim, slot.width - slotRim * 2.0f, slot.height - slotRim * 2.0f}, inkColor);
    DrawTextCenter(assets.font, "+", {slot.x + slot.width / 2.0f, slot.y + slot.height / 2.0f}, bigText, unplayableTint);
}

static void DrawTeam(const CharacterSelectState &state, const Assets &assets)
{
    int count = static_cast<int>(state.team.size());
    DrawPanel(assets, teamPanel);
    DrawTextCenter(assets.font, "Your team", {teamLabelX, teamLabelY}, smallText, peachColor);
    DrawTextCenter(assets.font, TextFormat("%d/%d", count, maxTeamSize), {teamLabelX, teamCountY}, bigText, IsTeamReady(state) ? goldColor : textColor);
    for (int i = 0; i < maxTeamSize; i++)
    {
        Rectangle slot = GetTeamSlot(i);
        if (i < count)
        {
            DrawFramedEmblem(assets, state.team[i], slot, WHITE, IsHovered(slot) ? textColor : goldColor);
        }
        else
        {
            DrawEmptySlot(assets, slot);
        }
    }
}

static void DrawRelicChoice(const CharacterSelectState &state, const Assets &assets)
{
    std::vector<RelicId> relics = GetStartingRelics();
    DrawPanel(assets, relicPanel);
    DrawTextCenter(assets.font, "Starting relic", {relicMiddle, relicTitleY}, smallText, peachColor);
    for (int i = 0; i < static_cast<int>(relics.size()); i++)
    {
        Rectangle area = GetRelicArea(i);
        Vector2 center{area.x + area.width / 2.0f, area.y + area.height / 2.0f};
        if (i == state.relic)
        {
            DrawSelection(assets, area);
        }
        DrawIcon(assets.relicArt[static_cast<int>(relics[i])], center, relicScale, i == state.relic || IsHovered(area) ? WHITE : unplayableTint);
    }
    const Relic &relic = GetRelic(relics[state.relic]);
    DrawTextFit(assets.font, (GetRelicTitle(relic) + ": " + DescribeRelic(relic)).c_str(), {relicMiddle, relicTextY}, smallText, relicTextRoom, textColor);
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
    CharacterId focused = static_cast<CharacterId>(state.focused);
    int wins = state.progress.wins[state.focused] + state.progress.hardWins[state.focused];
    DrawHallBack(assets);
    DrawRibbon(assets, TextFormat(Tr("Choose %d heroes"), maxTeamSize), {screenWidth / 2.0f, titleY});
    for (int i = 0; i < characterCount; i++)
    {
        DrawHero(state, assets, i);
    }
    DrawTeam(state, assets);
    DrawRelicChoice(state, assets);
    DrawHeroPanel(assets, focused, wins, IsPicked(state, focused));
    DrawButton(assets, backButton, "Back", false);
    if (IsTeamReady(state))
    {
        DrawButton(assets, GetConfirmButton(), "Confirm", true);
    }
    else
    {
        DrawLockedButton(assets, GetConfirmButton(), "Confirm");
    }
    DrawHardButton(state, assets);
    DrawHeroPanelHints(assets, focused);
    SetHoverEnabled(true);
    if (state.askingToReplace)
    {
        DrawWarning(assets);
    }
}
