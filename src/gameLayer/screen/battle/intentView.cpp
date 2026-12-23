#include "intentView.h"
#include <algorithm>
#include <cmath>
#include <string>
#include "assets/toneImage.h"
#include "battleLayout.h"
#include "battleMotion.h"
#include "clashView.h"
#include "battlePlayback.h"
#include "combat/autoPlan.h"
#include "combat/clash.h"
#include "gameConfig.h"
#include "language/language.h"
#include "screen/cardView.h"
#include "screen/heroColor.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float tilesAboveFeet = 114.0f;
const float highestTile = 306.0f;
const float tileSize = 66.0f;
const float tilePitch = 87.0f;
const float tabHeight = 9.0f;
const float tabUp = 15.0f;
const float tabInk = 3.0f;
const float nameText = 40.0f;
const float nameUp = 20.0f;
const float chargeScale = 2.0f;
const float checkScale = 3.0f;
const float offerText = 34.0f;
const float offerDown = 6.0f;
const float cornerDieScale = 3.0f;
const float cornerNumber = 40.0f;
const float cornerOut = 12.0f;
const float cornerUp = 2.0f;
const float pipUp = 6.0f;
const float hotEdge = 6.0f;
const float openInk = 3.0f;
const float openEdge = 9.0f;
const float openGlow = 15.0f;
const float openSpeed = 3.0f;
const float openFaint = 0.15f;
const float openStrong = 0.55f;
const float plateEdge = 6.0f;
const float plateShade = 0.92f;
const Color openColor{236, 30, 30, 255};
const Color brokenTint{96, 96, 102, 255};

static bool HasDice(const Intent &intent)
{
    return intent.type != IntentType::Explode;
}

void DrawIntentPicture(Texture2D picture, Vector2 center, float scale, SkillTone tone, Color tint)
{
    DrawToneTile(picture, center, {basicPicture.x * scale, basicPicture.y * scale}, GetToneColor(tone), tint);
}

int CountShownSkills(const BattleScreenState &state, int enemy)
{
    if (enemy < 0 || enemy >= static_cast<int>(state.enemies.size()) || state.enemies[enemy].dead)
    {
        return 0;
    }
    return static_cast<int>(state.enemies[enemy].skills.size());
}

Rectangle GetSkillTileRect(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot)
{
    int count = std::max(1, CountShownSkills(state, enemy));
    Vector2 feet = GetActorSpot(state, battle, enemy);
    float bottom = std::max(feet.y - tilesAboveFeet - GetActorSprites(battle, assets, enemy).headLift, highestTile + tileSize);
    float half = count * tilePitch / 2.0f;
    float middle = std::clamp(feet.x, half, screenWidth - half);
    return {middle - half + slot * tilePitch + (tilePitch - tileSize) / 2.0f, bottom - tileSize, tileSize, tileSize};
}

static Rectangle GetRowRect(Rectangle tile)
{
    float gap = (tilePitch - tileSize) / 2.0f;
    return {tile.x - gap, tile.y - tabUp, tilePitch, tile.height + tabUp + gap};
}

bool GetSkillUnderMouse(const BattleScreenState &state, const Battle &battle, const Assets &assets, int &enemy, int &slot)
{
    for (int i = 0; i < static_cast<int>(battle.GetEnemies().size()); i++)
    {
        int count = battle.IsEnemyAlive(i) ? CountShownSkills(state, i) : 0;
        for (int row = 0; row < count; row++)
        {
            if (IsHovered(GetRowRect(GetSkillTileRect(state, battle, assets, i, row))))
            {
                enemy = i;
                slot = row;
                return true;
            }
        }
    }
    return false;
}

void DrawPlated(const Assets &assets, const char *text, Vector2 center, float textSize, Color color)
{
    Vector2 size = MeasureTextEx(assets.font, Tr(text), textSize, 0.0f);
    DrawRectangleRec({center.x - size.x / 2.0f - plateEdge, center.y - size.y / 2.0f, size.x + plateEdge * 2.0f, size.y}, Fade(inkColor, plateShade));
    DrawTextOutlined(assets.font, text, center, textSize, color);
}

void DrawTab(Rectangle tile, const std::vector<Color> &colors)
{
    Rectangle tab{tile.x, tile.y - tabUp, tile.width, tabHeight};
    DrawRectangleRec({tab.x - tabInk, tab.y - tabInk, tab.width + tabInk * 2.0f, tab.height + tabInk * 2.0f}, inkColor);
    float width = tab.width / colors.size();
    for (int i = 0; i < static_cast<int>(colors.size()); i++)
    {
        DrawRectangleRec({tab.x + i * width, tab.y, width, tab.height}, colors[i]);
    }
}

static bool Strikes(const Intent &skill)
{
    return HasAttackDice(skill.type) || skill.type == IntentType::Explode;
}

bool IsUnanswered(const Battle &battle, int enemy, int slot)
{
    return Strikes(GetSkill(battle.GetEnemies()[enemy], slot)) && battle.GetClasher(enemy, slot) == -1;
}

static int GetAnswer(const Battle &battle, const Focus &focus, int enemy, int slot)
{
    bool aimed = focus.choosing && focus.hero != -1 && enemy == focus.enemy && slot == focus.slot;
    if (aimed && battle.CanTakeClash(focus.hero, enemy, slot))
    {
        return focus.hero;
    }
    return battle.GetClasher(enemy, slot);
}

static void DrawSpeedDie(const Assets &assets, Rectangle tile, int speed)
{
    Vector2 center{tile.x + tile.width - cornerOut, tile.y + cornerUp};
    DrawIcon(assets.speedEnemy, center, cornerDieScale, WHITE);
    DrawTextOutlined(assets.font, TextFormat("%d", speed), center, cornerNumber, textColor);
}

Color GetOddsColor(int winPercent)
{
    if (winPercent >= goodOdds)
    {
        return goldColor;
    }
    return winPercent < badOdds ? warnColor : textColor;
}

static void DrawOffer(const Battle &battle, const Assets &assets, const Focus &focus, int enemy, int slot, Vector2 side)
{
    SkillGuess guess = GuessSkill(battle, focus.hero, focus.choice, enemy, slot);
    if (!guess.clashing)
    {
        DrawPlated(assets, "Free", side, offerText, peachColor);
        return;
    }
    DrawPlated(assets, TextFormat("%d%%", guess.winPercent), side, offerText, GetOddsColor(guess.winPercent));
}

static void DrawPips(const ActorView &view, int slot, Rectangle tile)
{
    const Intent &skill = view.skills[slot];
    int live = std::max(0, skill.hits);
    std::vector<Color> pips;
    for (int i = 0; i < live + view.broken[slot]; i++)
    {
        pips.push_back(i < live ? (HasGuardDie(skill.type) ? guardPip : enemyPip) : brokenPip);
    }
    DrawPipRow(pips, {tile.x + tile.width / 2.0f, tile.y + tile.height - pipUp}, WHITE);
}

static void DrawFrame(Rectangle tile, float edge, Color color)
{
    DrawRectangleRec({tile.x - edge, tile.y - edge, tile.width + edge * 2.0f, tile.height + edge * 2.0f}, color);
}

static void DrawOpenFrame(Rectangle tile)
{
    float wave = (std::sin(static_cast<float>(GetTime()) * openSpeed) + 1.0f) / 2.0f;
    DrawFrame(tile, openGlow, Fade(openColor, openFaint + (openStrong - openFaint) * wave));
    DrawFrame(tile, openEdge, openColor);
    DrawFrame(tile, openInk, inkColor);
}

static bool IsActiveSkill(const BattleScreenState &state, int enemy, int slot)
{
    bool acting = state.clashEnemy == enemy || state.activeEnemy == enemy;
    return IsPlayingBack(state) && acting && state.enemies[enemy].active == slot;
}

static void DrawSkillRow(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot, const Focus &focus)
{
    const ActorView &view = state.enemies[enemy];
    const Intent &skill = view.skills[slot];
    Rectangle rect = GetSkillTileRect(state, battle, assets, enemy, slot);
    Vector2 center{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f};
    const std::vector<Texture2D> &tiles = assets.skills[static_cast<int>(battle.GetEnemies()[enemy].id)];
    int answer = IsPlayingBack(state) ? -1 : GetAnswer(battle, focus, enemy, slot);
    bool broken = HasDice(skill) && skill.hits <= 0;
    bool chosen = enemy == focus.enemy && slot == focus.slot;
    if (chosen || IsActiveSkill(state, enemy, slot))
    {
        DrawFrame(rect, hotEdge, goldColor);
    }
    else if (!IsPlayingBack(state) && answer == -1 && Strikes(skill))
    {
        DrawOpenFrame(rect);
    }
    Color tint = broken || (answer != -1 && !chosen) ? brokenTint : WHITE;
    if (skill.picture < static_cast<int>(tiles.size()))
    {
        DrawToneTile(tiles[skill.picture], center, {smallTile, smallTile}, GetToneColor(GetIntentTone(skill)), tint);
    }
    if (IsCharging(battle.GetEnemies()[enemy], skill))
    {
        DrawIcon(assets.chargeIcon, center, chargeScale, tint);
    }
    if (HasDice(skill))
    {
        DrawPips(view, slot, rect);
    }
    if (answer != -1)
    {
        DrawTab(rect, {GetHeroColor(battle.GetPlayer().heroes[answer].character)});
        DrawIcon(assets.checkIcon, center, checkScale, WHITE);
    }
    DrawSpeedDie(assets, rect, skill.speed);
    if (focus.choosing && battle.CanChoose(focus.hero, focus.choice, enemy, slot))
    {
        DrawOffer(battle, assets, focus, enemy, slot, {center.x, rect.y + rect.height + offerDown});
    }
}

bool ShowsSpecialName(const Battle &battle, const Intent &skill, int enemy)
{
    return skill.special || IsCharging(battle.GetEnemies()[enemy], skill);
}

static void DrawSkillName(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot)
{
    const Intent &skill = state.enemies[enemy].skills[slot];
    bool charging = !IsPlayingBack(state) && IsCharging(battle.GetEnemies()[enemy], skill);
    std::string text = Tr(skill.name.c_str());
    if (charging)
    {
        text = TextFormat(Tr("Next: %s"), Tr(GetComingSpecial(battle.GetEnemies()[enemy]).name.c_str()));
    }
    const char *name = text.c_str();
    Rectangle row = GetRowRect(GetSkillTileRect(state, battle, assets, enemy, slot));
    float half = MeasureTextEx(assets.font, name, nameText, 0.0f).x / 2.0f + plateEdge * 2.0f;
    float x = std::min(row.x + row.width / 2.0f, screenWidth - half);
    DrawPlated(assets, name, {x, row.y - nameUp}, nameText, ShowsSpecialName(battle, skill, enemy) ? warnColor : goldColor);
}

void DrawEnemyIntent(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, const Focus &focus)
{
    if (IsClashing(state))
    {
        return;
    }
    for (int slot = 0; slot < CountShownSkills(state, enemy); slot++)
    {
        if (!IsPlayingBack(state) || IsActiveSkill(state, enemy, slot))
        {
            DrawSkillRow(state, battle, assets, enemy, slot, focus);
            if (IsPlayingBack(state) || ShowsSpecialName(battle, state.enemies[enemy].skills[slot], enemy))
            {
                DrawSkillName(state, battle, assets, enemy, slot);
            }
        }
    }
}
