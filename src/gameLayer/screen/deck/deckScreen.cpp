#include <algorithm>
#include <string>
#include <raylib.h>
#include "deckScreen.h"
#include "gameConfig.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "cards/skillBag.h"
#include "combat/energy.h"
#include "screen/cardView.h"
#include "screen/emblemView.h"
#include "screen/hallView.h"
#include "screen/heroColor.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const Rectangle deckButton{1822.0f, 8.0f, 92.0f, 100.0f};
const float titleY = 72.0f;
const float columnPitch = 372.0f;
const float nameY = 146.0f;
const float nameRoom = 350.0f;
const float cardsTop = 178.0f;
const float cardGap = 12.0f;
const float basicScale = 6.0f;
const float lockedShade = 0.65f;
const float buttonsY = 972.0f;
const float tooltipGap = 8.0f;
const float closeWidth = 270.0f;
const float closeLeft = 635.0f;
const float reservesWidth = 340.0f;
const float buttonGap = 40.0f;
const float rowsTop = 136.0f;
const float rowPitch = 166.0f;
const float rowTile = 120.0f;
const float rowEmblemLeft = 335.0f;
const float rowSkillsLeft = 515.0f;
const float rowSpecialsLeft = 1165.0f;
const float rowSkillPitch = 150.0f;
const float rowLineY = 141.0f;
const float rowLineWidth = 760.0f;
const float rowLineHeight = 4.0f;
const Color rowLineColor{122, 92, 66, 255};

bool IsDeckRequested()
{
    return IsKeyPressed(KEY_D) || IsClicked(deckButton);
}

void DrawDeckButton(const Assets &assets)
{
    DrawCornerIcon(assets, deckButton, assets.deckIcon, "");
}

static Rectangle GetCloseButton()
{
    return CenteredRect(buttonsY, closeWidth, buttonHeight);
}

static Rectangle GetTeamCloseButton()
{
    return {closeLeft, buttonsY, closeWidth, buttonHeight};
}

static float GetColumnCenter(int hero, int heroCount)
{
    return screenWidth / 2.0f + (hero - (heroCount - 1) / 2.0f) * columnPitch;
}

static bool IsSpecial(int skill)
{
    return skill > baseSkillCount;
}

static Rectangle GetTile(float center, int skill)
{
    float left = center - cardGap / 2.0f - cardWidth;
    return {left + (skill % 2) * (cardWidth + cardGap), cardsTop + (skill / 2) * (cardHeight + cardGap), cardWidth, cardHeight};
}

static bool GetSkillUnderMouse(const PlayerState &player, int &hero, int &skill)
{
    int count = static_cast<int>(player.heroes.size());
    for (int i = 0; i < count; i++)
    {
        for (int tile = 0; tile < static_cast<int>(GetBasicSkills(player.heroes[i]).size()); tile++)
        {
            if (IsHovered(GetTile(GetColumnCenter(i, count), tile)))
            {
                hero = i;
                skill = tile;
                return true;
            }
        }
    }
    return false;
}

static void DrawTile(const Assets &assets, DeckCard id, Rectangle tile, bool hovered, bool locked)
{
    if (hovered)
    {
        DrawSelection(assets, tile);
    }
    DrawSmallCard(assets, id, {tile.x + tile.width / 2.0f, tile.y + tile.height / 2.0f}, basicScale);
    if (locked)
    {
        DrawRectangleRec(tile, Fade(inkColor, lockedShade));
    }
}

static void DrawSkillTooltip(const Assets &assets, DeckCard shown, Rectangle tile)
{
    std::string effects = DescribeEffects(GetCard(shown));
    if (GetCard(shown).tier > 0)
    {
        effects = DescribeCost(GetCard(shown)) + ", " + effects;
    }
    float height = GetCardTooltipHeight(assets, effects);
    float bottom = tile.y - tooltipGap;
    if (bottom < height)
    {
        bottom = tile.y + tile.height + tooltipGap + height;
    }
    DrawCardTooltip(assets, shown, {tile.x + tile.width / 2.0f, bottom}, effects);
}

void DrawSkillPickScreen(const PlayerState &player, const char *title, const Assets &assets)
{
    int count = static_cast<int>(player.heroes.size());
    int hoveredHero = -1;
    int hoveredSkill = -1;
    GetSkillUnderMouse(player, hoveredHero, hoveredSkill);

    DrawHallBack(assets);
    DrawRibbon(assets, title, {screenWidth / 2.0f, titleY});
    for (int i = 0; i < count; i++)
    {
        const HeroState &hero = player.heroes[i];
        float center = GetColumnCenter(i, count);
        std::vector<DeckCard> skills = GetBasicSkills(hero);
        DrawTextFit(assets.font, GetCharacter(hero.character).name.c_str(), {center, nameY}, smallText, nameRoom, GetHeroColor(hero.character));
        for (int tile = 0; tile < static_cast<int>(skills.size()); tile++)
        {
            DeckCard id = skills[tile];
            bool locked = id.upgraded;
            DrawTile(assets, id, GetTile(center, tile), !locked && i == hoveredHero && tile == hoveredSkill, locked);
        }
    }
    DrawButton(assets, GetCloseButton(), "Back", true);

    if (hoveredHero != -1)
    {
        Rectangle tile = GetTile(GetColumnCenter(hoveredHero, count), hoveredSkill);
        DeckCard shown = GetBasicSkills(player.heroes[hoveredHero])[hoveredSkill];
        shown.upgraded = true;
        DrawSkillTooltip(assets, shown, tile);
    }
}

static Rectangle GetRowTile(int hero, int skill)
{
    float y = rowsTop + hero * rowPitch;
    if (IsSpecial(skill))
    {
        return {rowSpecialsLeft + (skill - baseSkillCount - 1) * rowSkillPitch, y, rowTile, rowTile};
    }
    return {rowSkillsLeft + skill * rowSkillPitch, y, rowTile, rowTile};
}

static bool GetRowSkillUnderMouse(const PlayerState &player, int &hero, int &skill)
{
    for (int i = 0; i < static_cast<int>(player.heroes.size()); i++)
    {
        for (int tile = 0; tile < static_cast<int>(GetAllSkills(player.heroes[i]).size()); tile++)
        {
            if (IsHovered(GetRowTile(i, tile)))
            {
                hero = i;
                skill = tile;
                return true;
            }
        }
    }
    return false;
}

static void DrawTeamRows(const PlayerState &player, const DeckScreenState &state, const Assets &assets)
{
    int count = static_cast<int>(player.heroes.size());
    for (int i = 0; i < count; i++)
    {
        CharacterId hero = player.heroes[i].character;
        float top = rowsTop + i * rowPitch;
        DrawEmblemBadge(assets, hero, {rowEmblemLeft, top, rowTile, rowTile}, GetHeroColor(hero));
        if (i < count - 1)
        {
            DrawRectangleRec(CenteredRect(top + rowLineY, rowLineWidth, rowLineHeight), rowLineColor);
        }
        std::vector<DeckCard> skills = GetAllSkills(player.heroes[i]);
        for (int skill = 0; skill < static_cast<int>(skills.size()); skill++)
        {
            Rectangle tile = GetRowTile(i, skill);
            bool opened = i == state.hero && skill == state.skill;
            if (opened || IsHovered(tile))
            {
                DrawSelection(assets, tile);
            }
            DrawSquareSkill(assets, skills[skill], tile, WHITE);
        }
    }
}

static Rectangle GetReservesButton()
{
    return {closeLeft + closeWidth + buttonGap, buttonsY, reservesWidth, buttonHeight};
}

static int GetPageCount(const RunState &run)
{
    int bench = static_cast<int>(run.bench.size());
    return 1 + std::max(1, (bench + maxTeamSize - 1) / maxTeamSize);
}

static PlayerState GetShownTeam(const RunState &run, int page)
{
    if (page == 0)
    {
        return run.player;
    }
    PlayerState shown;
    int bench = static_cast<int>(run.bench.size());
    for (int i = (page - 1) * maxTeamSize; i < std::min(bench, page * maxTeamSize); i++)
    {
        shown.heroes.push_back(run.bench[i]);
    }
    return shown;
}

static void ClickSkill(DeckScreenState &state, const PlayerState &shown)
{
    int hero = -1;
    int skill = -1;
    GetRowSkillUnderMouse(shown, hero, skill);
    bool same = hero == state.hero && skill == state.skill;
    state.hero = same ? -1 : hero;
    state.skill = same ? -1 : skill;
}

ScreenAction UpdateDeckScreen(DeckScreenState &state, const RunState &run)
{
    if (IsKeyPressed(KEY_TAB) || IsClicked(GetReservesButton()))
    {
        int nextPage = (state.page + 1) % GetPageCount(run);
        state = DeckScreenState{};
        state.page = nextPage;
        return ScreenAction::None;
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        ClickSkill(state, GetShownTeam(run, state.page));
    }
    bool closes = IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_D) || IsClicked(GetTeamCloseButton());
    return closes ? ScreenAction::BackPressed : ScreenAction::None;
}

void DrawDeckScreen(const RunState &run, const DeckScreenState &state, const Assets &assets)
{
    PlayerState shown = GetShownTeam(run, state.page);
    DrawHallBack(assets);
    DrawRibbon(assets, state.page == 0 ? "Team cards" : "Reserve cards", {screenWidth / 2.0f, titleY});
    DrawTeamRows(shown, state, assets);
    DrawButton(assets, GetTeamCloseButton(), "Close", true);
    DrawButton(assets, GetReservesButton(), state.page < GetPageCount(run) - 1 ? "Show reserves" : "Show the team", false);
    if (state.hero != -1)
    {
        DrawSkillTooltip(assets, GetAllSkills(shown.heroes[state.hero])[state.skill], GetRowTile(state.hero, state.skill));
    }
}

ScreenAction UpdateSkillPickScreen(const PlayerState &player, int &hero, int &skill)
{
    if (IsClicked(GetCloseButton()))
    {
        return ScreenAction::BackPressed;
    }
    bool pointed = GetSkillUnderMouse(player, hero, skill);
    if (pointed && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !GetBasicSkills(player.heroes[hero])[skill].upgraded)
    {
        return ScreenAction::SkillPicked;
    }
    return ScreenAction::None;
}
