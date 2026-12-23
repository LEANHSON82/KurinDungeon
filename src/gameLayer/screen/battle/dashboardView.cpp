#include "dashboardView.h"
#include <algorithm>
#include "battleLayout.h"
#include "battlePlayback.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "language/language.h"
#include "screen/cardView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float choiceScale = 4.0f;
const float chosenEdge = 6.0f;
const float riderScale = 3.0f;
const float riderIn = 14.0f;
const float allText = 30.0f;
const float plusText = 40.0f;
const float diceRight = 60.0f;
const float diceDown = 14.0f;
const float labelHeight = 34.0f;
const float labelText = 28.0f;
const float labelIcon = 18.0f;
const float labelIconScale = 2.0f;
const float labelTextLeft = 34.0f;
const float holdShown = 0.08f;
const float holdIconScale = 5.0f;
const float headDown = 24.0f;
const float speedDieScale = 2.0f;
const float speedText = 30.0f;
const float speedInset = 34.0f;
const float nameLeft = 60.0f;
const float nameRight = 12.0f;
const float moraleRoom = 44.0f;
const float nameText = 32.0f;
const float moraleText = 30.0f;
const float tooltipBottom = 772.0f;
const float tooltipWidth = 560.0f;
const float activeEdge = 4.0f;
const Color panelTint{12, 14, 24, 175};
const Color labelTint{12, 14, 24, 225};
const Color holdTint{79, 143, 186, 170};
const Color darkTint{90, 94, 112, 255};

static std::vector<DieChip> GetChips(const BattleScreenState &state, const Battle &battle, int hero, const Card &card)
{
    std::vector<DieChip> chips;
    bool live = !IsPlayingBack(state) && battle.IsHeroAlive(hero);
    int target = hero == state.selectedHero ? state.target : -1;
    for (const Effect &effect : card.effects)
    {
        if (!IsHit(effect.type) && !IsGuard(effect.type))
        {
            continue;
        }
        DiceRange dice = live ? battle.GetHeroDice(hero, effect, target) : GetDiceRange(effect.value);
        AddChip(chips, IsHit(effect.type) ? EffectType::Damage : effect.type, dice);
    }
    return chips;
}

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

static const char *GetGuardName(EffectType kind)
{
    switch (kind)
    {
    case EffectType::Evade:
        return "Evade";
    case EffectType::Counter:
        return "Counter";
    default:
        return "Guard";
    }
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

static void DrawGuardLabel(const Assets &assets, const Card &card, Rectangle rect, Color tint)
{
    EffectType kind = GetGuardKind(card);
    Rectangle label{rect.x, rect.y + rect.height - labelHeight, rect.width, labelHeight};
    float middle = label.y + label.height / 2.0f;
    DrawRectangleRec(label, labelTint);
    DrawIcon(GetDieIcon(assets, kind), {label.x + labelIcon, middle}, labelIconScale, tint);
    DrawTextLeftFit(assets.font, GetGuardName(kind), {label.x + labelTextLeft, middle - labelText / 2.0f}, labelText, label.width - labelTextLeft, tealColor);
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
    bool hovered = !IsPlayingBack(state) && !state.heroes[hero].dead && UpdateHover(assets, rect) > 0.0f;
    bool dim = !hovered && (state.heroes[hero].dead || (panel.plan.choice != noChoice && !chosen));
    Color tint = dim ? darkTint : WHITE;
    Vector2 center{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f};
    if (chosen || selected)
    {
        DrawRectangleRec({rect.x - chosenEdge, rect.y - chosenEdge, rect.width + chosenEdge * 2.0f, rect.height + chosenEdge * 2.0f}, selected ? textColor : goldColor);
    }
    DrawSkillPicture(assets, id, center, choiceScale, tint);
    if (id.upgraded)
    {
        DrawTextOutlined(assets.font, "+", {rect.x + riderIn, rect.y + riderIn}, plusText, goldColor);
    }
    if (guarding)
    {
        DrawGuardLabel(assets, card, rect, tint);
    }
    Texture2D rider{};
    if (!guarding && !dim && GetRiderIcon(assets, card, rider))
    {
        DrawIcon(rider, {rect.x + rect.width - riderIn, rect.y + rect.height - riderIn}, riderScale, tint);
    }
    if (card.target == Target::AllEnemies && !dim)
    {
        DrawTextOutlined(assets.font, "All", {center.x, rect.y + riderIn}, allText, goldColor);
    }
    if (!dim)
    {
        DrawSkillDice(assets, GetChips(state, battle, hero, card), {rect.x + rect.width + diceRight, rect.y + diceDown}, textColor);
    }
    DrawHold(state, battle, assets, hero, tile, rect);
}

static void DrawHeroHead(const BattleScreenState &state, const Battle &battle, const Assets &assets, int hero)
{
    const HeroPanel &panel = state.panels[hero];
    Rectangle area = GetHeroPanel(hero, battle.GetHeroCount());
    bool dead = state.heroes[hero].dead;
    float y = area.y + headDown;
    const char *name = GetCharacter(battle.GetPlayer().heroes[hero].character).name.c_str();
    DrawTextLeftFit(assets.font, name, {area.x + nameLeft, y - nameText / 2.0f}, nameText, area.width - nameLeft - nameRight - moraleRoom, dead ? unplayableTint : goldColor);
    if (dead)
    {
        return;
    }
    Vector2 speed{area.x + speedInset, y};
    DrawIcon(assets.speedHero, speed, speedDieScale, WHITE);
    DrawTextOutlined(assets.font, TextFormat("%d", panel.speed), speed, speedText, textColor);
    if (panel.morale != 0)
    {
        Color color = panel.morale > 0 ? goldColor : warnColor;
        DrawTextFit(assets.font, TextFormat("%+d", panel.morale), {area.x + area.width - nameRight - moraleRoom / 2.0f, y}, moraleText, moraleRoom, color);
    }
}

void DrawDashboard(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    int count = battle.GetHeroCount();
    for (int hero = 0; hero < static_cast<int>(state.panels.size()); hero++)
    {
        Rectangle area = GetHeroPanel(hero, count);
        Rectangle back{area.x + 3.0f, area.y, area.width - 6.0f, area.height};
        DrawRectangleRec(back, panelTint);
        if (hero == state.activeHero)
        {
            DrawRectangleLinesEx(back, activeEdge, goldColor);
        }
        DrawHeroHead(state, battle, assets, hero);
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

void DrawChoiceTooltip(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    int hero = -1;
    int tile = -1;
    if (IsPlayingBack(state) || !GetChoiceUnderMouse(battle, hero, tile))
    {
        return;
    }
    int choice = GetTileChoice(battle, hero, tile);
    const HeroPanel &panel = state.panels[hero];
    if (choice >= static_cast<int>(panel.choices.size()))
    {
        return;
    }
    DeckCard id = panel.choices[choice];
    std::string text = DescribeChoice(battle, hero, id, -1);
    if (choice == guardChoice)
    {
        text += std::string(", ") + Tr("Hold: back to the attack skill");
    }
    else if (battle.CanUse(hero, guardChoice))
    {
        text += std::string(", ") + TextFormat(Tr("Hold: switch to %s"), GetCardName(GetCard(panel.choices.back())).c_str());
    }
    Rectangle rect = GetChoiceTile(hero, tile, battle.GetHeroCount());
    DrawCardTooltip(assets, id, {rect.x + rect.width / 2.0f, tooltipBottom}, text, tooltipWidth);
}
