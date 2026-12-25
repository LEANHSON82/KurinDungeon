#include <string>
#include <vector>
#include <raylib.h>
#include "teamScreen.h"
#include "gameConfig.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "combat/energy.h"
#include "language/language.h"
#include "run/roster.h"
#include "screen/cardView.h"
#include "screen/emblemView.h"
#include "screen/hallView.h"
#include "screen/relicView.h"
#include "screen/rosterView.h"
#include "screen/stage.h"
#include "screen/ui/healthBar.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const Rectangle teamButton{1540.0f, 8.0f, 92.0f, 100.0f};
const float titleY = 74.0f;
const float hintY = 878.0f;
const float closeY = 948.0f;
const float closeWidth = 270.0f;
const float relicTitleY = 48.0f;
const float relicTop = 124.0f;
const float relicPitch = 87.0f;
const int relicColumns = 4;
const float relicScale = 4.0f;
const float relicTipGap = 12.0f;
const Rectangle facePanel{40.0f, 140.0f, 500.0f, 780.0f};
const float faceDown = 36.0f;
const float emblemWindow = 416.0f;
const float nameDown = 492.0f;
const float roleDown = 548.0f;
const float barDown = 610.0f;
const float barWidth = 400.0f;
const float barHeight = 48.0f;
const float speedDown = 672.0f;
const float placeDown = 726.0f;
const float faceRoom = 450.0f;
const Rectangle skillPanel{564.0f, 140.0f, 1316.0f, 780.0f};
const float panelSide = 36.0f;
const float passiveDown = 24.0f;
const float weakDown = 104.0f;
const float weakLines = 32.0f;
const float rowsDown = 154.0f;
const float rowPitch = 86.0f;
const float rowPicture = 34.0f;
const float rowText = 84.0f;
const float rowNameText = 34.0f;
const float rowEffectText = 30.0f;
const float rowEffectDown = 36.0f;

bool IsTeamRequested()
{
    return IsKeyPressed(KEY_T) || IsClicked(teamButton);
}

void DrawTeamButton(const Assets &assets, int heroesStanding)
{
    DrawCornerIcon(assets, teamButton, assets.teamIcon, TextFormat("%d", heroesStanding));
}

static Rectangle GetCloseButton()
{
    return CenteredRect(closeY, closeWidth, buttonHeight);
}

ScreenAction UpdateTeamScreen(TeamScreenState &state)
{
    bool leaves = IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_T);
    if (state.reading)
    {
        if (UpdatePageButtons(closeY, state.hero, characterCount) || leaves)
        {
            state.reading = false;
        }
        return ScreenAction::None;
    }
    CharacterId id = CharacterId::Knight;
    if (GetClickedHero(id))
    {
        state.reading = true;
        state.hero = static_cast<int>(id);
        return ScreenAction::None;
    }
    return leaves || IsClicked(GetCloseButton()) ? ScreenAction::BackPressed : ScreenAction::None;
}

static int GetPlace(const RunState &run, CharacterId id)
{
    for (int i = 0; i < static_cast<int>(run.player.heroes.size()); i++)
    {
        if (run.player.heroes[i].character == id)
        {
            return i + 1;
        }
    }
    return 0;
}

static RosterCell DescribePlace(const RunState &run, const HeroState &hero)
{
    RosterCell cell;
    cell.number = GetPlace(run, hero.character);
    cell.note = Tr(cell.number > 0 ? "In the team" : "Reserve");
    cell.noteColor = cell.number > 0 ? goldColor : peachColor;
    if (hero.hp <= 0)
    {
        cell.note = Tr("Fallen");
        cell.noteColor = redColor;
    }
    return cell;
}

static Vector2 GetRelicCenter(int index)
{
    float left = rosterPanel.x + rosterPanel.width / 2.0f - relicColumns * relicPitch / 2.0f;
    return {left + (index % relicColumns + 0.5f) * relicPitch, rosterPanel.y + relicTop + (index / relicColumns) * relicPitch};
}

static void DrawRelics(const RunState &run, const Assets &assets)
{
    float middle = rosterPanel.x + rosterPanel.width / 2.0f;
    int hovered = -1;
    DrawPanel(assets, rosterPanel);
    DrawTextOutlined(assets.font, "Relics", {middle, rosterPanel.y + relicTitleY}, bigText, goldColor);
    for (int i = 0; i < static_cast<int>(run.relics.size()); i++)
    {
        Vector2 center = GetRelicCenter(i);
        DrawIcon(assets.relicArt[static_cast<int>(run.relics[i])], center, relicScale, WHITE);
        bool pointed = IsHovered({center.x - relicPitch / 2.0f, center.y - relicPitch / 2.0f, relicPitch, relicPitch});
        hovered = pointed ? i : hovered;
    }
    if (hovered != -1)
    {
        Vector2 center = GetRelicCenter(hovered);
        DrawRelicTooltip(assets, run, run.relics[hovered], {rosterPanel.x, center.y + relicPitch / 2.0f + relicTipGap});
    }
}

static void DrawList(const RunState &run, const Assets &assets)
{
    DrawRibbon(assets, "Your team", {screenWidth / 2.0f, titleY});
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        const HeroState &hero = GetRosterHero(run, i);
        DrawRosterHero(assets, hero, DescribePlace(run, hero));
    }
    DrawTextOutlined(assets.font, "Click a hero to see their skills. Hover over a relic to read it.", {screenWidth / 2.0f, hintY}, smallText, peachColor);
    DrawButton(assets, GetCloseButton(), "Close", true);
    DrawRelics(run, assets);
}

static void DrawFacePanel(const RunState &run, const HeroState &hero, const Assets &assets)
{
    const CharacterDefinition &character = GetCharacter(hero.character);
    RosterCell place = DescribePlace(run, hero);
    float middle = facePanel.x + facePanel.width / 2.0f;
    HealthBar bar;
    ResetHealthBar(bar, hero.hp);
    DrawPanel(assets, facePanel);
    DrawFramedEmblem(assets, hero.character, {middle - emblemWindow / 2.0f, facePanel.y + faceDown, emblemWindow, emblemWindow}, WHITE, edgeColor);
    DrawTextFit(assets.font, DescribeHeroName(character).c_str(), {middle, facePanel.y + nameDown}, bigText, faceRoom, goldColor);
    DrawTextFit(assets.font, character.role.c_str(), {middle, facePanel.y + roleDown}, smallText, faceRoom, peachColor);
    DrawHealthBar(assets, bar, {middle, facePanel.y + barDown}, barWidth, barHeight, hero.maxHp);
    DrawTextFit(assets.font, TextFormat(Tr("Speed %d-%d"), character.speedLow, character.speedHigh), {middle, facePanel.y + speedDown}, smallText, faceRoom, textColor);
    DrawTextFit(assets.font, place.note.c_str(), {middle, facePanel.y + placeDown}, smallText, faceRoom, place.noteColor);
}

static void DrawSkillRow(const Assets &assets, DeckCard id, float y)
{
    const Card &card = GetCard(id);
    float left = skillPanel.x + panelSide;
    float room = skillPanel.width - panelSide * 2.0f - rowText;
    std::string name = GetCardTitle(card) + " (" + DescribeTypes(card) + ")";
    std::string effects = DescribeEffects(card);
    if (card.tier > 0)
    {
        effects = DescribeCost(card) + ". " + effects;
    }
    DrawSkillTile(assets, id, {left + rowPicture, y + rowPitch / 2.0f - tileInk}, WHITE);
    DrawTextLeftFit(assets.font, name.c_str(), {left + rowText, y}, rowNameText, room, card.tier > 0 ? goldColor : textColor);
    DrawTextLeftFit(assets.font, effects.c_str(), {left + rowText, y + rowEffectDown}, rowEffectText, room, peachColor);
}

static void DrawHeroPage(const TeamScreenState &state, const RunState &run, const Assets &assets)
{
    const HeroState &hero = GetRosterHero(run, FindRosterHero(run, static_cast<CharacterId>(state.hero)));
    const CharacterDefinition &character = GetCharacter(hero.character);
    float left = skillPanel.x + panelSide;
    float room = skillPanel.width - panelSide * 2.0f;
    std::string passive = std::string(Tr(character.passiveName.c_str())) + ": " + Tr(character.passiveText.c_str());
    DrawRibbon(assets, character.name.c_str(), {screenWidth / 2.0f, titleY});
    DrawFacePanel(run, hero, assets);
    DrawPanel(assets, skillPanel);
    DrawTextLinesLeft(assets.font, passive.c_str(), {left, skillPanel.y + passiveDown}, rowNameText, room, rowEffectDown, tealColor);
    DrawTextLeftFit(assets.font, DescribeWeakness(character).c_str(), {left, skillPanel.y + weakDown}, weakLines, room, textColor);
    std::vector<DeckCard> skills = GetAllSkills(hero);
    for (int i = 0; i < static_cast<int>(skills.size()); i++)
    {
        DrawSkillRow(assets, skills[i], skillPanel.y + rowsDown + i * rowPitch);
    }
    DrawPageButtons(assets, closeY, state.hero, characterCount, "Back");
}

void DrawTeamScreen(const TeamScreenState &state, const RunState &run, const Assets &assets)
{
    DrawHallBack(assets);
    if (state.reading)
    {
        DrawHeroPage(state, run, assets);
        return;
    }
    DrawList(run, assets);
}
