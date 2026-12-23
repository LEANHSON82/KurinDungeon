#include <algorithm>
#include <string>
#include <raylib.h>
#include "deckScreen.h"
#include "gameConfig.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "combat/energy.h"
#include "language/language.h"
#include "run/roster.h"
#include "screen/cardView.h"
#include "screen/stage.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const Rectangle teamButton{1814.0f, 8.0f, 100.0f, 100.0f};
const float titleY = 72.0f;
const float rowsCenterY = 548.0f;
const float rowPitch = 158.0f;
const float rowHeight = 148.0f;
const float rowLeft = 24.0f;
const float rowWidth = 1872.0f;
const float nameLeft = 48.0f;
const float nameWidth = 330.0f;
const float nameTop = 14.0f;
const float hpTop = 60.0f;
const float passiveTop = 98.0f;
const float passiveText = 30.0f;
const float tilesLeft = 400.0f;
const float tilePitch = 208.0f;
const float tileWidth = 202.0f;
const float specialGap = 24.0f;
const int firstSpecial = 4;
const int tileCount = firstSpecial + highestTier;
const float pictureScale = 3.0f;
const float pictureX = 50.0f;
const float pictureY = 94.0f;
const float diceX = 144.0f;
const float costX = 86.0f;
const float costY = 60.0f;
const float textRoom = 190.0f;
const float skillNameY = 28.0f;
const float skillNameText = 30.0f;
const float diceTop = 44.0f;
const float buttonsY = 972.0f;
const float tooltipGap = 8.0f;
const float closeWidth = 360.0f;
const float closeLeft = 540.0f;
const float reservesWidth = 440.0f;
const float buttonGap = 40.0f;
const unsigned char boardShade = 246;
const float rowShade = 0.5f;
const float edgeWidth = 6.0f;

bool IsTeamRequested()
{
    return IsKeyPressed(KEY_D) || IsClicked(teamButton);
}

void DrawTeamButton(const Assets &assets, int heroesStanding)
{
    DrawCornerIcon(assets, teamButton, assets.deckIcon, TextFormat("%d", heroesStanding));
}

static Rectangle GetCloseButton()
{
    return CenteredRect(buttonsY, closeWidth, buttonHeight);
}

static Rectangle GetRow(int hero, int heroCount)
{
    float top = rowsCenterY - heroCount * rowPitch / 2.0f;
    return {rowLeft, top + hero * rowPitch, rowWidth, rowHeight};
}

static Rectangle GetTile(int hero, int heroCount, int skill)
{
    Rectangle row = GetRow(hero, heroCount);
    float gap = skill >= firstSpecial ? specialGap : 0.0f;
    return {tilesLeft + skill * tilePitch + gap, row.y, tileWidth, row.height};
}

static bool GetSkillUnderMouse(const PlayerState &player, int &hero, int &skill)
{
    int count = static_cast<int>(player.heroes.size());
    for (int i = 0; i < count; i++)
    {
        for (int tile = 0; tile < static_cast<int>(GetAllSkills(player.heroes[i]).size()); tile++)
        {
            if (IsHovered(GetTile(i, count, tile)))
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
    const Card &card = GetCard(id);
    Color tint = locked ? unplayableTint : WHITE;
    if (hovered)
    {
        DrawRectangleLinesEx(tile, edgeWidth, goldColor);
    }
    DrawSkillPicture(assets, id, {tile.x + pictureX, tile.y + pictureY}, pictureScale, tint);
    Vector2 name{tile.x + tile.width / 2.0f, tile.y + skillNameY};
    DrawTextFit(assets.font, GetCardName(card).c_str(), name, skillNameText, textRoom, id.upgraded ? goldColor : textColor);
    DrawSkillDice(assets, GetCardChips(card), {tile.x + diceX, tile.y + diceTop}, locked ? unplayableTint : textColor);
    if (card.tier > 0)
    {
        DrawTextOutlined(assets.font, TextFormat("%d", GetEnergyCost(card)), {tile.x + costX, tile.y + costY}, smallText, locked ? unplayableTint : goldColor);
    }
}

static void DrawHero(const Assets &assets, const HeroState &hero, Rectangle row)
{
    const CharacterDefinition &character = GetCharacter(hero.character);
    DrawRectangleRec(row, Fade(inkColor, rowShade));
    DrawTextLeftFit(assets.font, DescribeHeroName(character).c_str(), {nameLeft, row.y + nameTop}, smallText, nameWidth, hero.hp > 0 ? goldColor : redColor);
    DrawTextLeftFit(assets.font, TextFormat(Tr("HP %d/%d   Speed %d-%d"), hero.hp, hero.maxHp, character.speedLow, character.speedHigh), {nameLeft, row.y + hpTop}, passiveText, nameWidth, textColor);
    DrawTextLeftFit(assets.font, character.role.c_str(), {nameLeft, row.y + passiveTop}, passiveText, nameWidth, peachColor);
}

static void DrawBoardOfSkills(const PlayerState &player, const char *title, const char *backLabel, bool upgrading, Rectangle back, const Assets &assets)
{
    int count = static_cast<int>(player.heroes.size());
    int hoveredHero = -1;
    int hoveredSkill = -1;
    GetSkillUnderMouse(player, hoveredHero, hoveredSkill);

    DrawScreenShade(boardShade);
    DrawFloorShade();
    DrawFireflies(assets);
    DrawRibbon(assets, title, {screenWidth / 2.0f, titleY});
    for (int i = 0; i < count; i++)
    {
        const HeroState &hero = player.heroes[i];
        std::vector<DeckCard> skills = GetAllSkills(hero);
        DrawHero(assets, hero, GetRow(i, count));
        for (int tile = static_cast<int>(skills.size()); tile < tileCount; tile++)
        {
            DrawRectangleRec(GetTile(i, count, tile), Fade(inkColor, rowShade));
        }
        for (int tile = 0; tile < static_cast<int>(skills.size()); tile++)
        {
            DeckCard id = skills[tile];
            bool locked = upgrading && id.upgraded;
            DrawTile(assets, id, GetTile(i, count, tile), !locked && i == hoveredHero && tile == hoveredSkill, locked);
        }
    }
    DrawButton(assets, back, backLabel, true);

    if (hoveredHero != -1)
    {
        Rectangle tile = GetTile(hoveredHero, count, hoveredSkill);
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

ScreenAction UpdateTeamScreen(int &page)
{
    if (IsKeyPressed(KEY_TAB) || IsClicked(GetReservesButton()))
    {
        page = 1 - page;
    }
    bool closes = IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_D) || IsClicked(GetTeamCloseButton());
    return closes ? ScreenAction::BackPressed : ScreenAction::None;
}

void DrawTeamScreen(const RunState &run, int page, const Assets &assets)
{
    PlayerState shown;
    for (int i = page * maxTeamSize; i < std::min(GetRosterSize(run), (page + 1) * maxTeamSize); i++)
    {
        shown.heroes.push_back(GetRosterHero(run, i));
    }
    DrawBoardOfSkills(shown, page == 0 ? "Your team" : "Reserves", "Close", false, GetTeamCloseButton(), assets);
    DrawButton(assets, GetReservesButton(), page == 0 ? "Show reserves" : "Show the team", false);
}

ScreenAction UpdateSkillPickScreen(const PlayerState &player, int &hero, int &skill)
{
    if (IsClicked(GetCloseButton()))
    {
        return ScreenAction::BackPressed;
    }
    bool pointed = GetSkillUnderMouse(player, hero, skill);
    if (pointed && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !GetAllSkills(player.heroes[hero])[skill].upgraded)
    {
        return ScreenAction::SkillPicked;
    }
    return ScreenAction::None;
}

void DrawSkillPickScreen(const PlayerState &player, const char *title, const Assets &assets)
{
    DrawBoardOfSkills(player, title, "Back", true, GetCloseButton(), assets);
}
