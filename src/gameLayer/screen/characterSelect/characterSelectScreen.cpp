#include <algorithm>
#include <string>
#include <vector>
#include <raylib.h>
#include "characterSelectScreen.h"
#include "gameConfig.h"
#include "cards/cardDatabase.h"
#include "cards/skillBag.h"
#include "characters/characterDatabase.h"
#include "language/language.h"
#include "relics/relicDatabase.h"
#include "run/runState.h"
#include "screen/cardView.h"
#include "screen/relicView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float titleY = 70.0f;
const float heroPitch = 310.0f;
const float heroTop = 130.0f;
const float heroHeight = 350.0f;
const float stoneY = 350.0f;
const float nameY = 420.0f;
const float nameText = 48.0f;
const float healthY = 462.0f;
const float healthText = 32.0f;
const float pickY = 150.0f;
const Rectangle infoRect{40.0f, 506.0f, 1840.0f, 260.0f};
const float infoLeft = 80.0f;
const float infoWidth = 640.0f;
const float roleY = 562.0f;
const float passiveY = 620.0f;
const float passiveTextY = 650.0f;
const float passiveLine = 40.0f;
const float passiveText = 34.0f;
const float skillsLeft = 850.0f;
const float skillPitch = 256.0f;
const float skillY = 618.0f;
const float skillScale = 4.0f;
const float skillNameX = 132.0f;
const float skillNameTop = 562.0f;
const float skillNameText = 32.0f;
const float skillNameWidth = 140.0f;
const float skillDiceTop = 582.0f;
const float skillKindY = 712.0f;
const float relicY = 828.0f;
const float relicPitch = 116.0f;
const float relicFirst = 670.0f;
const float relicScale = 4.0f;
const float relicLabelX = 380.0f;
const float relicTextY = 906.0f;
const float confirmY = 968.0f;
const Rectangle backButton{60.0f, confirmY, 280.0f, buttonHeight};
const Rectangle hardButton{1420.0f, confirmY, 440.0f, buttonHeight};
const float hintWidth = 1100.0f;
const float hintHeight = 84.0f;
const float hintTop = 866.0f;
const float hintPadding = 60.0f;
const float boardY = 310.0f;
const float boardWidth = 960.0f;
const float boardHeight = 420.0f;
const float warningY = 470.0f;
const float answerY = 570.0f;
const float answerWidth = 360.0f;
const float answerGap = 40.0f;
const unsigned char warningShade = 170;

static Rectangle GetHeroArea(int index)
{
    float left = (screenWidth - heroPitch * characterCount) / 2.0f;
    return {left + index * heroPitch, heroTop, heroPitch, heroHeight};
}

static Rectangle GetRelicArea(int index)
{
    return {relicFirst + index * relicPitch - relicPitch / 2.0f, relicY - relicPitch / 2.0f, relicPitch, relicPitch};
}

static Rectangle GetSkillArea(int index)
{
    return {skillsLeft + index * skillPitch - skillPitch / 4.0f, infoRect.y, skillPitch, infoRect.height};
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
    return static_cast<int>(state.team.size()) == startTeamSize;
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

static void UpdateChoices(CharacterSelectState &state)
{
    if (IsKeyPressed(KEY_LEFT))
    {
        state.focused = std::max(0, state.focused - 1);
    }
    if (IsKeyPressed(KEY_RIGHT))
    {
        state.focused = std::min(characterCount - 1, state.focused + 1);
    }
    if (IsKeyPressed(KEY_SPACE))
    {
        TogglePick(state, state.focused);
    }
    for (int i = 0; i < characterCount; i++)
    {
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

static std::string DescribeHealth(const CharacterDefinition &character, int wins, int hardWins)
{
    std::string text = TextFormat(Tr("%d HP   Speed %d-%d"), character.maxHp, character.speedLow, character.speedHigh);
    if (wins + hardWins > 0)
    {
        text += TextFormat(Tr("   Wins %d"), wins + hardWins);
    }
    return text;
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
        DrawTooltipPanel(assets, hint);
        DrawTextFit(assets.font, "Hard: more enemy HP, stronger bosses, campfires heal 22% HP", {hint.x + hint.width / 2.0f, hint.y + hint.height / 2.0f}, smallText, hint.width - hintPadding, textColor);
    }
}

static void DrawHero(const CharacterSelectState &state, const Assets &assets, int index)
{
    CharacterId id = static_cast<CharacterId>(index);
    bool picked = IsPicked(state, id);
    bool focused = index == state.focused;
    const CharacterDefinition &character = GetCharacter(id);
    Rectangle area = GetHeroArea(index);
    Vector2 stone{area.x + area.width / 2.0f, stoneY};

    if (picked)
    {
        DrawIcon(assets.giftGlow, stone, uiScale, WHITE);
    }
    DrawIcon(picked ? assets.openStone : assets.roomStone, stone, uiScale, WHITE);
    const SpriteSheet &idle = GetHeroSprites(assets, id).idle;
    float time = picked || focused ? static_cast<float>(GetTime()) : 0.0f;
    DrawSprite(idle, GetLoopFrame(idle, time), stone, false, WHITE);
    if (picked)
    {
        int place = static_cast<int>(std::find(state.team.begin(), state.team.end(), id) - state.team.begin());
        DrawTextOutlined(assets.font, TextFormat("%d", place + 1), {stone.x, pickY}, bigText, goldColor);
    }
    DrawTextOutlined(assets.titleFont, character.name.c_str(), {stone.x, nameY}, nameText, picked ? goldColor : (focused ? textColor : peachColor));
    DrawTextFit(assets.font, DescribeHealth(character, state.progress.wins[index], state.progress.hardWins[index]).c_str(), {stone.x, healthY}, healthText, area.width, textColor);
}

static void DrawHeroInfo(const CharacterSelectState &state, const Assets &assets)
{
    const CharacterDefinition &character = GetCharacter(static_cast<CharacterId>(state.focused));
    DrawTooltipPanel(assets, infoRect);
    DrawTextFit(assets.font, TextFormat("%s: %s", Tr(character.name.c_str()), Tr(character.role.c_str())), {infoLeft + infoWidth / 2.0f, roleY}, smallText, infoWidth, goldColor);
    DrawTextFit(assets.font, character.passiveName.c_str(), {infoLeft + infoWidth / 2.0f, passiveY}, smallText, infoWidth, tealColor);
    DrawTextLines(assets.font, character.passiveText.c_str(), {infoLeft + infoWidth / 2.0f, passiveTextY + passiveLine / 2.0f}, passiveText, infoWidth, passiveLine, textColor);

    std::vector<CardId> skills = character.skills;
    skills.push_back(character.guard);
    int hovered = -1;
    for (int i = 0; i < static_cast<int>(skills.size()); i++)
    {
        DeckCard id{skills[i], false};
        float x = skillsLeft + i * skillPitch;
        bool guard = i == static_cast<int>(skills.size()) - 1;
        DrawSkillPicture(assets, id, {x, skillY}, skillScale, WHITE);
        DrawTextFit(assets.font, GetCard(id).name.c_str(), {x + skillNameX, skillNameTop}, skillNameText, skillNameWidth, textColor);
        DrawSkillDice(assets, GetCardChips(GetCard(id)), {x + skillNameX, skillDiceTop}, textColor);
        DrawTextFit(assets.font, guard ? "Always ready" : TextFormat(Tr("%d in the bag of %d"), GetSkillCopies(i, baseSkillCount), bagSize), {x + skillPitch / 4.0f, skillKindY}, passiveText, skillPitch - hintPadding / 2.0f, peachColor);
        hovered = IsHovered(GetSkillArea(i)) ? i : hovered;
    }
    if (hovered != -1)
    {
        DeckCard id{skills[hovered], false};
        DrawCardTooltip(assets, id, {skillsLeft + hovered * skillPitch, infoRect.y}, DescribeEffects(GetCard(id)));
    }
}

static void DrawRelicChoice(const CharacterSelectState &state, const Assets &assets)
{
    std::vector<RelicId> relics = GetStartingRelics();
    DrawTextOutlined(assets.font, "Starting relic:", {relicLabelX, relicY}, smallText, peachColor);
    for (int i = 0; i < static_cast<int>(relics.size()); i++)
    {
        Rectangle area = GetRelicArea(i);
        Vector2 center{area.x + area.width / 2.0f, area.y + area.height / 2.0f};
        if (i == state.relic)
        {
            DrawSelection(assets, {area.x + 14.0f, area.y + 14.0f, area.width - 28.0f, area.height - 28.0f});
        }
        DrawIcon(assets.relicArt[static_cast<int>(relics[i])], center, relicScale, i == state.relic || IsHovered(area) ? WHITE : unplayableTint);
    }
    const Relic &relic = GetRelic(relics[state.relic]);
    DrawTextOutlined(assets.font, (GetRelicTitle(relic) + ": " + DescribeRelic(relic)).c_str(), {screenWidth / 2.0f, relicTextY}, smallText, textColor);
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
    DrawSceneBackdrop(assets, assets.forest, 70, TextFormat(Tr("Choose %d heroes (%d/%d)"), startTeamSize, static_cast<int>(state.team.size()), startTeamSize), titleY);
    DrawPlants(assets.tallPlants);
    for (int i = 0; i < characterCount; i++)
    {
        DrawHero(state, assets, i);
    }
    DrawRelicChoice(state, assets);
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
    DrawHeroInfo(state, assets);
    SetHoverEnabled(true);
    if (state.askingToReplace)
    {
        DrawWarning(assets);
    }
}
