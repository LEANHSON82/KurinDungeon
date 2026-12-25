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
const float specialScale = 4.0f;
const float specialWidth = 112.0f;
const float specialHeight = 168.0f;
const float specialsTop = 718.0f;
const float lockedShade = 0.65f;
const float buttonsY = 972.0f;
const float tooltipGap = 8.0f;
const float closeWidth = 270.0f;
const float closeLeft = 635.0f;
const float reservesWidth = 340.0f;
const float buttonGap = 40.0f;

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

static float GetColumnCenter(int hero, int heroCount)
{
    return screenWidth / 2.0f + (hero - (heroCount - 1) / 2.0f) * columnPitch;
}

static bool IsSpecial(int skill)
{
    return skill > baseSkillCount;
}

static Rectangle GetTile(const HeroState &hero, float center, int skill)
{
    if (IsSpecial(skill))
    {
        int place = skill - baseSkillCount - 1;
        float pitch = specialWidth + cardGap;
        float left = center - (static_cast<int>(hero.specials.size()) * pitch - cardGap) / 2.0f;
        return {left + place * pitch, specialsTop, specialWidth, specialHeight};
    }
    float left = center - cardGap / 2.0f - cardWidth;
    return {left + (skill % 2) * (cardWidth + cardGap), cardsTop + (skill / 2) * (cardHeight + cardGap), cardWidth, cardHeight};
}

static std::vector<DeckCard> GetShownSkills(const HeroState &hero, bool upgrading)
{
    return upgrading ? GetBasicSkills(hero) : GetAllSkills(hero);
}

static bool GetSkillUnderMouse(const PlayerState &player, bool upgrading, int &hero, int &skill)
{
    int count = static_cast<int>(player.heroes.size());
    for (int i = 0; i < count; i++)
    {
        for (int tile = 0; tile < static_cast<int>(GetShownSkills(player.heroes[i], upgrading).size()); tile++)
        {
            if (IsHovered(GetTile(player.heroes[i], GetColumnCenter(i, count), tile)))
            {
                hero = i;
                skill = tile;
                return true;
            }
        }
    }
    return false;
}

static void DrawTile(const Assets &assets, DeckCard id, Rectangle tile, bool special, bool hovered, bool locked)
{
    if (hovered)
    {
        DrawSelection(assets, tile);
    }
    DrawSmallCard(assets, id, {tile.x + tile.width / 2.0f, tile.y + tile.height / 2.0f}, special ? specialScale : basicScale, !special);
    if (locked)
    {
        DrawRectangleRec(tile, Fade(inkColor, lockedShade));
    }
}

static void DrawBoardOfSkills(const PlayerState &player, const char *title, const char *backLabel, bool upgrading, Rectangle back, const Assets &assets)
{
    int count = static_cast<int>(player.heroes.size());
    int hoveredHero = -1;
    int hoveredSkill = -1;
    GetSkillUnderMouse(player, upgrading, hoveredHero, hoveredSkill);

    DrawHallBack(assets);
    DrawRibbon(assets, title, {screenWidth / 2.0f, titleY});
    for (int i = 0; i < count; i++)
    {
        const HeroState &hero = player.heroes[i];
        float center = GetColumnCenter(i, count);
        std::vector<DeckCard> skills = GetShownSkills(hero, upgrading);
        DrawTextFit(assets.font, GetCharacter(hero.character).name.c_str(), {center, nameY}, smallText, nameRoom, GetHeroColor(hero.character));
        for (int tile = 0; tile < static_cast<int>(skills.size()); tile++)
        {
            DeckCard id = skills[tile];
            bool locked = upgrading && id.upgraded;
            DrawTile(assets, id, GetTile(hero, center, tile), IsSpecial(tile), !locked && i == hoveredHero && tile == hoveredSkill, locked);
        }
    }
    DrawButton(assets, back, backLabel, true);

    if (hoveredHero != -1)
    {
        Rectangle tile = GetTile(player.heroes[hoveredHero], GetColumnCenter(hoveredHero, count), hoveredSkill);
        DeckCard shown = GetAllSkills(player.heroes[hoveredHero])[hoveredSkill];
        shown.upgraded = shown.upgraded || upgrading;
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
}

static Rectangle GetTeamCloseButton()
{
    return {closeLeft, buttonsY, closeWidth, buttonHeight};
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

ScreenAction UpdateDeckScreen(int &page, const RunState &run)
{
    if (IsKeyPressed(KEY_TAB) || IsClicked(GetReservesButton()))
    {
        page = (page + 1) % GetPageCount(run);
    }
    bool closes = IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_D) || IsClicked(GetTeamCloseButton());
    return closes ? ScreenAction::BackPressed : ScreenAction::None;
}

void DrawDeckScreen(const RunState &run, int page, const Assets &assets)
{
    PlayerState shown;
    if (page == 0)
    {
        shown = run.player;
    }
    int bench = static_cast<int>(run.bench.size());
    for (int i = (page - 1) * maxTeamSize; page > 0 && i < std::min(bench, page * maxTeamSize); i++)
    {
        shown.heroes.push_back(run.bench[i]);
    }
    DrawBoardOfSkills(shown, page == 0 ? "Team cards" : "Reserve cards", "Close", false, GetTeamCloseButton(), assets);
    DrawButton(assets, GetReservesButton(), page < GetPageCount(run) - 1 ? "Show reserves" : "Show the team", false);
}

ScreenAction UpdateSkillPickScreen(const PlayerState &player, int &hero, int &skill)
{
    if (IsClicked(GetCloseButton()))
    {
        return ScreenAction::BackPressed;
    }
    bool pointed = GetSkillUnderMouse(player, true, hero, skill);
    if (pointed && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !GetBasicSkills(player.heroes[hero])[skill].upgraded)
    {
        return ScreenAction::SkillPicked;
    }
    return ScreenAction::None;
}

void DrawSkillPickScreen(const PlayerState &player, const char *title, const Assets &assets)
{
    DrawBoardOfSkills(player, title, "Back", true, GetCloseButton(), assets);
}
