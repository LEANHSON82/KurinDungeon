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

const float nameY = 806.0f;
const float nameText = 34.0f;
const float nameWidth = 128.0f;
const float skillNameDown = 20.0f;
const float skillNameText = 26.0f;
const float skillDiceDown = 32.0f;
const float speedDieScale = 2.0f;
const float speedText = 30.0f;
const float speedInset = 26.0f;
const float moraleInset = 40.0f;
const float choiceScale = 4.0f;
const float chosenLift = 8.0f;
const float chosenEdge = 6.0f;
const float moraleText = 26.0f;
const float riderScale = 2.0f;
const float riderIn = 14.0f;
const float allText = 26.0f;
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
        case EffectType::TeamBlock:
            icon = assets.shieldIcon;
            return true;
        default:
            break;
        }
    }
    return false;
}

static void DrawChoice(const BattleScreenState &state, const Battle &battle, const Assets &assets, int hero, int choice)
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
    bool other = panel.plan.choice != noChoice && !chosen;
    bool usable = battle.GetRule() != BattleRule::NoSkills || card.kind != CardKind::Guard;
    bool dim = state.heroes[hero].dead || !usable || (other && !selected);
    Color tint = dim ? darkTint : WHITE;
    Rectangle rect = GetChoiceRect(hero, choice, battle.GetHeroCount());
    rect.y -= UpdateHover(assets, rect) * chosenLift;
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
        DrawTextOutlined(assets.font, "+", {rect.x + riderIn, rect.y + riderIn}, speedText, goldColor);
    }
    float bottom = GetChoiceRect(hero, choice, battle.GetHeroCount()).y + rect.height;
    DrawTextFit(assets.font, card.name.c_str(), {center.x, bottom + skillNameDown}, skillNameText, rect.width, dim ? peachColor : goldColor);
    DrawSkillDice(assets, GetChips(state, battle, hero, card), {center.x, bottom + skillDiceDown}, dim ? peachColor : textColor);
}

static void DrawHeader(const BattleScreenState &state, const Battle &battle, const Assets &assets, int hero)
{
    const HeroPanel &panel = state.panels[hero];
    Rectangle area = GetHeroPanel(hero, battle.GetHeroCount());
    float middle = area.x + area.width / 2.0f;
    bool dead = state.heroes[hero].dead;
    const char *name = Tr(GetCharacter(battle.GetPlayer().heroes[hero].character).name.c_str());
    DrawTextFit(assets.font, name, {middle, nameY}, nameText, nameWidth, dead ? unplayableTint : goldColor);
    if (dead)
    {
        return;
    }
    Rectangle first = GetChoiceRect(hero, 0, battle.GetHeroCount());
    Rectangle last = GetChoiceRect(hero, choiceCount - 1, battle.GetHeroCount());
    Vector2 speed{first.x + speedInset, nameY};
    DrawIcon(assets.dieHero, speed, speedDieScale, WHITE);
    DrawTextOutlined(assets.font, TextFormat("%d", panel.speed), speed, speedText, textColor);
    if (panel.morale != 0)
    {
        Color color = panel.morale > 0 ? goldColor : warnColor;
        DrawTextOutlined(assets.font, TextFormat(Tr("Morale %+d"), panel.morale), {last.x + last.width - moraleInset, nameY}, moraleText, color);
    }
}

void DrawDashboard(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    Rectangle first = GetHeroPanel(0, battle.GetHeroCount());
    for (int hero = 0; hero < static_cast<int>(state.panels.size()); hero++)
    {
        Rectangle area = GetHeroPanel(hero, battle.GetHeroCount());
        DrawRectangleRec({area.x + 3.0f, first.y, area.width - 6.0f, area.height}, panelTint);
        if (hero == state.activeHero)
        {
            DrawRectangleLinesEx({area.x + 3.0f, first.y, area.width - 6.0f, area.height}, activeEdge, goldColor);
        }
        DrawHeader(state, battle, assets, hero);
        for (int choice = 0; choice < choiceCount; choice++)
        {
            DrawChoice(state, battle, assets, hero, choice);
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
    int choice = -1;
    if (IsPlayingBack(state) || !GetChoiceUnderMouse(battle, hero, choice) || choice >= static_cast<int>(state.panels[hero].choices.size()))
    {
        return;
    }
    Rectangle rect = GetChoiceRect(hero, choice, battle.GetHeroCount());
    DeckCard id = state.panels[hero].choices[choice];
    DrawCardTooltip(assets, id, {rect.x + rect.width / 2.0f, tooltipBottom}, DescribeChoice(battle, hero, id, -1), tooltipWidth);
}
