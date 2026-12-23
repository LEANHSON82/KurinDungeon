#include "dashboardView.h"
#include <algorithm>
#include "battleLayout.h"
#include "battlePlayback.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "language/language.h"
#include "screen/cardView.h"
#include "screen/portraitView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float textGap = 12.0f;
const float textRight = 8.0f;
const float skillNameDown = 16.0f;
const float skillNameText = 30.0f;
const float skillDiceDown = 22.0f;
const float choiceScale = 3.0f;
const float chosenEdge = 5.0f;
const float riderScale = 2.0f;
const float riderIn = 10.0f;
const float allText = 24.0f;
const float plusText = 30.0f;
const float heroNameDown = 18.0f;
const float heroNameText = 32.0f;
const float badgeDown = 46.0f;
const float badgeText = 26.0f;
const float badgeIcon = 9.0f;
const float badgeScale = 2.0f;
const float speedDown = 74.0f;
const float speedDieScale = 2.0f;
const float speedText = 30.0f;
const float speedInset = 18.0f;
const float moraleLeft = 44.0f;
const float moraleText = 26.0f;
const float portraitGap = 16.0f;
const float tooltipBottom = 766.0f;
const float tooltipWidth = 560.0f;
const float activeEdge = 4.0f;
const Color panelTint{12, 14, 24, 175};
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
        return "Dodge";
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

static float GetTextWidth(const Battle &battle, int hero, float left)
{
    Rectangle panel = GetHeroPanel(hero, battle.GetHeroCount());
    return panel.x + panel.width - textRight - left;
}

static void DrawChoice(const BattleScreenState &state, const Battle &battle, const Assets &assets, int hero, int choice, Rectangle rect)
{
    const HeroPanel &panel = state.panels[hero];
    if (choice >= static_cast<int>(panel.choices.size()))
    {
        return;
    }
    DeckCard id = panel.choices[choice];
    const Card &card = GetCard(id);
    bool chosen = panel.plan.choice == choice;
    bool selected = hero == state.selectedHero && choice == state.selectedChoice;
    bool usable = battle.GetRule() != BattleRule::NoSkills || card.kind != CardKind::Guard;
    bool dim = state.heroes[hero].dead || !usable || (panel.plan.choice != noChoice && !chosen);
    bool hovered = !IsPlayingBack(state) && UpdateHover(assets, rect) > 0.0f;
    Color tint = dim && !hovered ? darkTint : WHITE;
    Vector2 center{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f};
    if (chosen || selected)
    {
        DrawRectangleRec({rect.x - chosenEdge, rect.y - chosenEdge, rect.width + chosenEdge * 2.0f, rect.height + chosenEdge * 2.0f}, selected ? textColor : goldColor);
    }
    DrawSkillPicture(assets, id, center, choiceScale, tint);
    Texture2D rider{};
    if (GetRiderIcon(assets, card, rider))
    {
        DrawIcon(rider, {rect.x + rect.width - riderIn, rect.y + rect.height - riderIn}, riderScale, tint);
    }
    if (card.target == Target::AllEnemies)
    {
        DrawTextOutlined(assets.font, "All", {center.x, rect.y + riderIn}, allText, dim ? peachColor : goldColor);
    }
    if (id.upgraded)
    {
        DrawTextOutlined(assets.font, "+", {rect.x + riderIn, rect.y + riderIn}, plusText, goldColor);
    }
    float left = rect.x + rect.width + textGap;
    float width = GetTextWidth(battle, hero, left);
    float middle = left + width / 2.0f;
    Color nameColor = chosen ? goldColor : (dim ? peachColor : textColor);
    DrawTextFit(assets.font, card.name.c_str(), {middle, rect.y + skillNameDown}, skillNameText, width, nameColor);
    DrawSkillDice(assets, GetChips(state, battle, hero, card), {middle, rect.y + skillDiceDown}, dim ? peachColor : textColor);
}

static void DrawHeroRow(const BattleScreenState &state, const Battle &battle, const Assets &assets, int hero)
{
    const HeroPanel &panel = state.panels[hero];
    CharacterId id = battle.GetPlayer().heroes[hero].character;
    Rectangle rect = GetPortraitTile(hero, battle.GetHeroCount());
    bool dead = state.heroes[hero].dead;
    bool guarding = panel.plan.choice == guardChoice;
    bool hovered = !dead && !IsPlayingBack(state) && UpdateHover(assets, rect) > 0.0f;
    DrawPortrait(assets, id, rect, dead ? darkTint : WHITE, guarding || hovered ? goldColor : tealColor);

    float left = rect.x + rect.width + portraitGap;
    float width = GetTextWidth(battle, hero, left);
    DrawTextFit(assets.font, GetCharacter(id).name.c_str(), {left + width / 2.0f, rect.y + heroNameDown}, heroNameText, width, dead ? unplayableTint : goldColor);
    if (dead)
    {
        return;
    }
    EffectType kind = GetGuardKind(GetCard(panel.choices.back()));
    float badge = left + badgeIcon;
    DrawIcon(GetDieIcon(assets, kind), {badge, rect.y + badgeDown}, badgeScale, WHITE);
    float badgeLeft = badge + badgeIcon * 2.0f;
    DrawTextLeftFit(assets.font, GetGuardName(kind), {badgeLeft, rect.y + badgeDown - badgeText / 2.0f}, badgeText, left + width - badgeLeft, guarding ? goldColor : tealColor);

    Vector2 speed{left + speedInset, rect.y + speedDown};
    DrawIcon(assets.dieHero, speed, speedDieScale, WHITE);
    DrawTextOutlined(assets.font, TextFormat("%d", panel.speed), speed, speedText, textColor);
    if (panel.morale != 0)
    {
        Color color = panel.morale > 0 ? goldColor : warnColor;
        float moraleRoom = width - moraleLeft;
        DrawTextFit(assets.font, TextFormat(Tr("Morale %+d"), panel.morale), {left + moraleLeft + moraleRoom / 2.0f, speed.y}, moraleText, moraleRoom, color);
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
        int lower = state.panels[hero].plan.choice == guardChoice ? guardChoice : 0;
        DrawChoice(state, battle, assets, hero, 1, GetUpperTile(hero, count));
        DrawChoice(state, battle, assets, hero, lower, GetLowerTile(hero, count));
        DrawHeroRow(state, battle, assets, hero);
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
    int choice = -1;
    Rectangle rect{};
    if (IsPlayingBack(state) || !GetChoiceUnderMouse(battle, hero, choice, rect) || choice >= static_cast<int>(state.panels[hero].choices.size()))
    {
        return;
    }
    DeckCard id = state.panels[hero].choices[choice];
    DrawCardTooltip(assets, id, {rect.x + rect.width / 2.0f, tooltipBottom}, DescribeChoice(battle, hero, id, -1), tooltipWidth);
}
