#include "dashboardView.h"
#include <algorithm>
#include "assets/toneImage.h"
#include "battleLayout.h"
#include "battlePlayback.h"
#include "intentView.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "combat/autoPlan.h"
#include "language/language.h"
#include "screen/cardView.h"
#include "screen/heroColor.h"
#include "screen/portraitView.h"
#include "screen/typeMark.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float squareRim = 9.0f;
const float squareStep = 3.0f;
const float chosenEdge = 6.0f;
const float pipUp = 6.0f;
const int mostPips = 5;
const float riderScale = 2.0f;
const float riderIn = 20.0f;
const float plusIn = 42.0f;
const float hitIn = 18.0f;
const float cornerText = 40.0f;
const float holdShown = 0.08f;
const float holdIconScale = 4.0f;
const float deadShade = 0.7f;
const float costIn = 12.0f;
const float cellsX = 180.0f;
const float cellPitch = 24.0f;
const float cellWidth = 24.0f;
const float cellHeight = 42.0f;
const float cellEdge = 3.0f;
const float energyNameX = 98.0f;
const float energyNameRoom = 138.0f;
const float energyNumberX = 460.0f;
const Color cellEmpty{62, 50, 58, 255};
const Color cellSpent{150, 134, 142, 255};
const float faceLine = 6.0f;
const float lampSize = 12.0f;
const float lampEdge = 3.0f;
const float lampPitch = 21.0f;
const float dragSize = 114.0f;
const Color holdTint{79, 143, 186, 170};
const Color specialTint{236, 203, 132, 150};
const Color lampOff{92, 76, 86, 255};
const Color darkTint{98, 98, 100, 255};

static EffectType GetGuardKind(const Card &card)
{
    for (const Effect &effect : card.effects)
    {
        if (IsGuard(effect.type))
        {
            return effect.type;
        }
    }
    return EffectType::Block;
}

static bool HasBleed(const Card &card)
{
    for (const Effect &effect : card.effects)
    {
        if (effect.type == EffectType::DamageFromBleed || (effect.type == EffectType::ApplyStatus && effect.status == StatusType::Bleed))
        {
            return true;
        }
    }
    return false;
}

static void DrawHold(const BattleScreenState &state, const Battle &battle, const Assets &assets, int hero, int tile, Rectangle rect)
{
    if (state.holdHero != hero || state.holdTile != tile || state.holdTime < holdShown)
    {
        return;
    }
    float part = std::min(1.0f, state.holdTime / guardHoldTime);
    DrawRectangleRec({rect.x, rect.y + rect.height * (1.0f - part), rect.width, rect.height * part}, holdTint);
    if (GetTileChoice(battle, hero, tile) != guardChoice)
    {
        EffectType kind = GetGuardKind(GetCard(state.panels[hero].choices[guardChoice]));
        DrawIcon(GetDieIcon(assets, kind), {rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f}, holdIconScale, WHITE);
    }
}

static void DrawDieShape(Rectangle rect, Color color)
{
    DrawRectangleRec({rect.x + squareStep, rect.y, rect.width - squareStep * 2.0f, rect.height}, color);
    DrawRectangleRec({rect.x, rect.y + squareStep, rect.width, rect.height - squareStep * 2.0f}, color);
}

static void DrawSkillDie(const Assets &assets, DeckCard id, Rectangle rect, Color tint)
{
    const Card &card = GetCard(id);
    Color rim = ColorTint(GetToneColor(GetSkillTone(card)), tint);
    DrawDieShape(rect, inkColor);
    DrawRectangleRec({rect.x + squareStep, rect.y + squareStep, rect.width - squareStep * 2.0f, rect.height - squareStep * 2.0f}, rim);
    DrawCardPicture(assets, id, {rect.x + squareRim, rect.y + squareRim, rect.width - squareRim * 2.0f, rect.height - squareRim * 2.0f}, tint);
    if (card.kind == CardKind::Attack)
    {
        DrawHitMark(card.hit, {rect.x + hitIn, rect.y + hitIn}, inkColor, tint);
    }
}

static Color GetPipColor(EffectType type)
{
    switch (type)
    {
    case EffectType::Block:
        return guardPip;
    case EffectType::Evade:
        return evadePip;
    case EffectType::Counter:
        return counterPip;
    default:
        return heroPip;
    }
}

static void DrawPips(const Card &card, Rectangle rect, Color tint)
{
    std::vector<Color> pips;
    for (const Effect &effect : card.effects)
    {
        if ((IsHit(effect.type) || IsGuard(effect.type)) && static_cast<int>(pips.size()) < mostPips)
        {
            pips.push_back(GetPipColor(effect.type));
        }
    }
    DrawPipRow(pips, {rect.x + rect.width / 2.0f, rect.y + rect.height - pipUp}, tint);
}

static void DrawCost(const Assets &assets, const Card &card, Rectangle rect, Color tint)
{
    Vector2 center{rect.x + rect.width - costIn, rect.y + costIn};
    DrawTextOutlined(assets.font, TextFormat("%d", GetEnergyCost(card)), center, cornerText, ColorTint(goldColor, tint));
}

void DrawEnergyCells(Vector2 left, int energy, int kept)
{
    for (int i = 0; i < energyLimit; i++)
    {
        Rectangle cell{left.x + i * cellPitch, left.y - cellHeight / 2.0f, cellWidth, cellHeight};
        Rectangle inside{cell.x + cellEdge, cell.y + cellEdge, cell.width - cellEdge * 2.0f, cell.height - cellEdge * 2.0f};
        DrawRectangleRec(cell, inkColor);
        DrawRectangleRec(inside, i < kept ? goldColor : cellEmpty);
        if (i >= kept && i < energy)
        {
            DrawRectangleRec({inside.x, inside.y + inside.height / 2.0f, inside.width, inside.height / 2.0f}, cellSpent);
        }
    }
}

void DrawEnergy(const BattleScreenState &state, const Assets &assets)
{
    Rectangle box = GetEnergyBox();
    float y = box.y + box.height / 2.0f;
    DrawPanel(assets, box);
    DrawTextFit(assets.font, "Energy", {box.x + energyNameX, y}, smallText, energyNameRoom, peachColor);
    DrawEnergyCells({box.x + cellsX, y}, state.energy, state.energyLeft);
    DrawTextOutlined(assets.font, TextFormat("%d", state.energyLeft), {box.x + energyNumberX, y}, bigText, state.energyLeft > 0 ? goldColor : unplayableTint);
}

static void DrawFaceHold(const BattleScreenState &state, int hero, Rectangle face)
{
    if (!state.holdFace || state.holdActor != GetHeroActor(hero) || state.holdActorTime < holdShown)
    {
        return;
    }
    float part = std::min(1.0f, state.holdActorTime / guardHoldTime);
    DrawRectangleRec({face.x, face.y + face.height * (1.0f - part), face.width, face.height * part}, specialTint);
}

static void DrawSpecialPips(const HeroPanel &panel, Rectangle face)
{
    for (int i = 0; i < highestTier; i++)
    {
        if (!panel.known[firstSpecial + i])
        {
            continue;
        }
        float x = face.x + face.width / 2.0f + (i - 1) * lampPitch - lampSize / 2.0f;
        float y = face.y + face.height - lampSize - lampEdge;
        DrawRectangleRec({x - lampEdge, y - lampEdge, lampSize + lampEdge * 2.0f, lampSize + lampEdge * 2.0f}, inkColor);
        DrawRectangleRec({x, y, lampSize, lampSize}, panel.usable[firstSpecial + i] ? goldColor : lampOff);
    }
}

static void DrawChoice(const BattleScreenState &state, const Battle &battle, const Assets &assets, int hero, int tile)
{
    const HeroPanel &panel = state.panels[hero];
    bool special = tile == specialTile && panel.plan.choice >= firstSpecial;
    bool guarding = panel.plan.choice == guardChoice && panel.guardSlot == tile;
    int choice = guarding || special ? panel.plan.choice : tile;
    Rectangle rect = GetChoiceTile(hero, tile, battle.GetHeroCount());
    if (!panel.known[choice])
    {
        return;
    }
    DeckCard id = panel.choices[choice];
    const Card &card = GetCard(id);
    bool chosen = panel.plan.choice == choice;
    bool selected = hero == state.selectedHero && choice == state.selectedChoice;
    bool dragged = state.dragging && hero == state.holdHero && tile == state.holdTile;
    bool hovered = !IsPlayingBack(state) && !state.dragging && !state.heroes[hero].dead && UpdateHover(assets, rect) > 0.0f;
    bool dim = !hovered && (dragged || state.heroes[hero].dead || (panel.plan.choice != noChoice && !chosen));
    Color tint = dim ? darkTint : WHITE;
    if (chosen || selected || hovered)
    {
        DrawDieShape({rect.x - chosenEdge, rect.y - chosenEdge, rect.width + chosenEdge * 2.0f, rect.height + chosenEdge * 2.0f}, chosen ? goldColor : textColor);
    }
    DrawSkillDie(assets, id, rect, tint);
    DrawPips(card, rect, tint);
    if (special)
    {
        DrawCost(assets, card, rect, tint);
    }
    if (id.upgraded && !special)
    {
        DrawTextOutlined(assets.font, "+", {rect.x + plusIn, rect.y + riderIn}, cornerText, goldColor);
    }
    if (HasBleed(card) && !special)
    {
        DrawIcon(assets.bleedIcon, {rect.x + rect.width - riderIn, rect.y + riderIn}, riderScale, tint);
    }
    DrawHold(state, battle, assets, hero, tile, rect);
}

void DrawDraggedSkill(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Focus &focus)
{
    if (!state.dragging || focus.enemy != -1)
    {
        return;
    }
    Vector2 mouse = GetMousePosition();
    Rectangle rect{mouse.x - dragSize / 2.0f, mouse.y, dragSize, dragSize};
    DeckCard id = state.panels[state.holdHero].choices[GetTileChoice(battle, state.holdHero, state.holdTile)];
    DrawSkillDie(assets, id, rect, WHITE);
    DrawPips(GetCard(id), rect, WHITE);
}

void DrawDashboard(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Focus &focus)
{
    int count = battle.GetHeroCount();
    DrawEnergy(state, assets);
    for (int hero = 0; hero < static_cast<int>(state.panels.size()); hero++)
    {
        bool active = hero == state.activeHero || hero == focus.hero;
        CharacterId character = battle.GetPlayer().heroes[hero].character;
        Rectangle face = GetHeroFace(hero, count);
        DrawFaceBadge(assets, character, face, active ? goldColor : unplayableTint);
        DrawRectangleRec({face.x, face.y, face.width, faceLine}, GetHeroColor(character));
        if (state.heroes[hero].dead)
        {
            DrawRectangleRec(face, Fade(inkColor, deadShade));
        }
        else
        {
            DrawSpecialPips(state.panels[hero], face);
            DrawFaceHold(state, hero, face);
        }
        for (int tile = 0; tile < offerSize; tile++)
        {
            DrawChoice(state, battle, assets, hero, tile);
        }
    }
}

std::string DescribeChoice(const Battle &battle, int hero, DeckCard id, int target)
{
    const Card &card = GetCard(id);
    Statuses victim;
    if (battle.IsEnemyAlive(target))
    {
        victim = battle.GetStatuses(target);
    }
    return DescribeEffects(card, battle.GetStatuses(GetHeroActor(hero)), victim);
}
