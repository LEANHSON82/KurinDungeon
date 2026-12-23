#include "dashboardView.h"
#include <algorithm>
#include "battleLayout.h"
#include "battlePlayback.h"
#include "intentView.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "combat/autoPlan.h"
#include "language/language.h"
#include "screen/cardView.h"
#include "screen/portraitView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float squareSource = 24.0f;
const float squareRim = 6.0f;
const float squareStep = 3.0f;
const float chosenEdge = 4.0f;
const float pipScale = 1.0f;
const float pipStep = 20.0f;
const float pipUp = 6.0f;
const int mostPips = 4;
const float riderScale = 2.0f;
const float riderIn = 16.0f;
const float cornerText = 30.0f;
const float holdShown = 0.08f;
const float holdIconScale = 4.0f;
const float deadShade = 0.7f;
const float dragSize = 84.0f;
const Color holdTint{79, 143, 186, 170};
const Color darkTint{90, 94, 112, 255};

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

static bool GetRiderIcon(const Assets &assets, const Card &card, Texture2D &icon)
{
    for (const Effect &effect : card.effects)
    {
        switch (effect.type)
        {
        case EffectType::ApplyStatus:
        case EffectType::GainStatus:
        case EffectType::GiveStatus:
            icon = GetStatusIcon(assets, effect.status);
            return true;
        case EffectType::DoublePoison:
        case EffectType::TriggerPoison:
            icon = assets.poisonIcon;
            return true;
        case EffectType::SpreadBurn:
        case EffectType::DamageFromBurn:
            icon = assets.burnIcon;
            return true;
        case EffectType::DamageFromBleed:
            icon = assets.bleedIcon;
            return true;
        case EffectType::DamageFromMomentum:
            icon = assets.momentumIcon;
            return true;
        case EffectType::HealAlly:
        case EffectType::HealTeam:
            icon = assets.heartIcon;
            return true;
        case EffectType::TeamMorale:
            icon = assets.strengthIcon;
            return true;
        case EffectType::TeamBlock:
            icon = assets.shieldIcon;
            return true;
        default:
            break;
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
        EffectType kind = GetGuardKind(GetCard(state.panels[hero].choices.back()));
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
    Color rim = ColorTint(card.kind == CardKind::Attack ? redColor : tealColor, tint);
    Texture2D picture = assets.cardPictures[static_cast<int>(id.id)];
    Rectangle source{0.0f, (picture.height - squareSource) / 2.0f, squareSource, squareSource};
    DrawDieShape(rect, inkColor);
    DrawDieShape({rect.x + squareStep, rect.y + squareStep, rect.width - squareStep * 2.0f, rect.height - squareStep * 2.0f}, rim);
    DrawPart(picture, source, {rect.x + squareRim, rect.y + squareRim, rect.width - squareRim * 2.0f, rect.height - squareRim * 2.0f}, tint);
}

static void DrawPips(const Assets &assets, const Card &card, Rectangle rect, Color tint)
{
    std::vector<Texture2D> dice;
    for (const Effect &effect : card.effects)
    {
        if ((IsHit(effect.type) || IsGuard(effect.type)) && static_cast<int>(dice.size()) < mostPips)
        {
            dice.push_back(GetDieIcon(assets, IsHit(effect.type) ? EffectType::Damage : effect.type));
        }
    }
    int count = static_cast<int>(dice.size());
    for (int i = 0; i < count; i++)
    {
        float x = rect.x + rect.width / 2.0f + (i - (count - 1) / 2.0f) * pipStep;
        DrawIcon(dice[i], {x, rect.y + rect.height - pipUp}, pipScale, tint);
    }
}

static void DrawChoice(const BattleScreenState &state, const Battle &battle, const Assets &assets, int hero, int tile)
{
    const HeroPanel &panel = state.panels[hero];
    bool guarding = panel.plan.choice == guardChoice && panel.guardSlot == tile;
    int choice = guarding ? guardChoice : tile;
    if (choice >= static_cast<int>(panel.choices.size()))
    {
        return;
    }
    Rectangle rect = GetChoiceTile(hero, tile, battle.GetHeroCount());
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
    DrawPips(assets, card, rect, tint);
    if (id.upgraded)
    {
        DrawTextOutlined(assets.font, "+", {rect.x + riderIn, rect.y + riderIn}, cornerText, goldColor);
    }
    Texture2D rider{};
    if (!guarding && GetRiderIcon(assets, card, rider))
    {
        DrawIcon(rider, {rect.x + rect.width - riderIn, rect.y + riderIn}, riderScale, tint);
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
    DrawPips(assets, GetCard(id), rect, WHITE);
}

void DrawDashboard(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Focus &focus)
{
    int count = battle.GetHeroCount();
    for (int hero = 0; hero < static_cast<int>(state.panels.size()); hero++)
    {
        bool active = hero == state.activeHero || hero == focus.hero;
        CharacterId character = battle.GetPlayer().heroes[hero].character;
        Rectangle face = GetHeroFace(hero, count);
        DrawFaceBadge(assets, character, face, active ? goldColor : unplayableTint);
        if (state.heroes[hero].dead)
        {
            DrawRectangleRec(face, Fade(inkColor, deadShade));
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
