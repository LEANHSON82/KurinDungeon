#include <raylib.h>
#include "lineupScreen.h"
#include "gameConfig.h"
#include "characters/characterDatabase.h"
#include "combat/battle.h"
#include "combat/enemies/enemyDatabase.h"
#include "language/language.h"
#include "run/roster.h"
#include "screen/hallView.h"
#include "screen/rosterView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float titleY = 74.0f;
const float hintY = 878.0f;
const float confirmY = 948.0f;
const float panelSide = 24.0f;
const float bossTitleY = 48.0f;
const float bossNameY = 100.0f;
const float bossLeft = 10.0f;
const float bossScale = 5.0f;
const float bossFeetY = 486.0f;
const float bossHeartY = 142.0f;
const float bossHpY = 526.0f;
const float bossSkillsY = 566.0f;
const float bossSpeedY = 604.0f;

void OpenLineup(LineupScreenState &state, const RunState &run)
{
    state = LineupScreenState{};
    for (const HeroState &hero : run.player.heroes)
    {
        if (hero.hp > 0)
        {
            state.team.push_back(hero.character);
        }
    }
}

static Rectangle GetConfirmButton()
{
    return CenteredRect(confirmY, 270.0f, buttonHeight);
}

static int GetPlace(const LineupScreenState &state, CharacterId id)
{
    for (int i = 0; i < static_cast<int>(state.team.size()); i++)
    {
        if (state.team[i] == id)
        {
            return i + 1;
        }
    }
    return 0;
}

static bool IsLocked(const RunState &run, CharacterId id)
{
    return run.teamPick == TeamPick::Gap && IsInTeam(run, id);
}

static bool IsTeamFull(const LineupScreenState &state, const RunState &run)
{
    return static_cast<int>(state.team.size()) >= GetWantedTeamSize(run);
}

static bool CanToggle(const LineupScreenState &state, const RunState &run, CharacterId id)
{
    bool alive = GetRosterHero(run, FindRosterHero(run, id)).hp > 0;
    return alive && !IsLocked(run, id) && (GetPlace(state, id) > 0 || !IsTeamFull(state, run));
}

ScreenAction UpdateLineupScreen(LineupScreenState &state, const RunState &run)
{
    CharacterId id = CharacterId::Knight;
    if (GetClickedHero(id) && CanToggle(state, run, id))
    {
        int place = GetPlace(state, id);
        if (place > 0)
        {
            state.team.erase(state.team.begin() + place - 1);
        }
        else
        {
            state.team.push_back(id);
        }
    }
    bool confirmed = IsKeyPressed(KEY_ENTER) || IsClicked(GetConfirmButton());
    return confirmed && CanFieldTeam(run, state.team) ? ScreenAction::TeamConfirmed : ScreenAction::None;
}

static const char *GetHint(const RunState &run)
{
    switch (run.teamPick)
    {
    case TeamPick::Gap:
        return "A hero has fallen. Choose a reserve to take the empty place.";
    case TeamPick::Tower:
        return "A new tower: everyone is healed. Heroes who fall stay down until the next tower.";
    default:
        return "The boss is next. This is the last chance to change the team.";
    }
}

static void DrawBossPanel(const RunState &run, const Assets &assets)
{
    const EnemyDefinition &boss = GetEnemyDefinition(run.map.GetBoss());
    float middle = rosterPanel.x + rosterPanel.width / 2.0f;
    float width = rosterPanel.width - panelSide * 2.0f;
    int hp = run.hard ? (boss.maxHp * Battle::hardBossHpPercent + 99) / 100 : boss.maxHp;
    DrawTooltipPanel(assets, rosterPanel);
    DrawTextFit(assets.font, "Boss of this tower", {middle, rosterPanel.y + bossTitleY}, smallText, width, peachColor);
    DrawTextFit(assets.font, boss.name.c_str(), {middle, rosterPanel.y + bossNameY}, bigText, width, goldColor);
    DrawTextFit(assets.font, TextFormat(Tr("Heart: %s, weak to %s"), Tr(GetHeartName(boss.heart)), Tr(GetHeartName(GetFearedHeart(boss.heart)))), {middle, rosterPanel.y + bossHeartY}, smallText, width, textColor);
    SpriteSheet idle = GetEnemySprites(assets, boss.id).idle;
    idle.scale = bossScale;
    DrawSprite(idle, GetLoopFrame(idle, static_cast<float>(GetTime())), {middle - bossLeft, rosterPanel.y + bossFeetY}, true, WHITE);
    DrawTextFit(assets.font, TextFormat(Tr("%d HP"), hp), {middle, rosterPanel.y + bossHpY}, smallText, width, textColor);
    DrawTextFit(assets.font, TextFormat(Tr("Up to %d skills a turn"), boss.skills), {middle, rosterPanel.y + bossSkillsY}, smallText, width, textColor);
    DrawTextFit(assets.font, TextFormat(Tr("Speed %d-%d"), boss.speedLow, boss.speedHigh), {middle, rosterPanel.y + bossSpeedY}, smallText, width, textColor);
}

void DrawLineupScreen(const LineupScreenState &state, const RunState &run, const Assets &assets)
{
    int wanted = GetWantedTeamSize(run);
    DrawHallBack(assets);
    DrawRibbon(assets, TextFormat(Tr(run.teamPick == TeamPick::Gap ? "Replace the fallen (%d/%d)" : "Choose the team (%d/%d)"), static_cast<int>(state.team.size()), wanted), {screenWidth / 2.0f, titleY});
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        const HeroState &hero = GetRosterHero(run, i);
        const CharacterDefinition &character = GetCharacter(hero.character);
        RosterCell cell;
        cell.number = GetPlace(state, hero.character);
        cell.open = CanToggle(state, run, hero.character);
        cell.note = TextFormat(Tr("Speed %d-%d"), character.speedLow, character.speedHigh);
        cell.noteColor = peachColor;
        if (hero.hp <= 0)
        {
            cell.note = Tr("Fallen");
            cell.noteColor = redColor;
        }
        else if (IsLocked(run, hero.character))
        {
            cell.note = Tr("Still standing");
            cell.noteColor = tealColor;
        }
        DrawRosterHero(assets, hero, cell);
    }
    DrawBossPanel(run, assets);
    DrawTextFit(assets.font, GetHint(run), {screenWidth / 2.0f, hintY}, smallText, screenWidth - panelSide * 4.0f, textColor);
    if (CanFieldTeam(run, state.team))
    {
        DrawButton(assets, GetConfirmButton(), "Confirm", true);
    }
    else
    {
        DrawLockedButton(assets, GetConfirmButton(), "Confirm");
    }
}
