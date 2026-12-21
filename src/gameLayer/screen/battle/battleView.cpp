#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <raylib.h>
#include "battleScreen.h"
#include "battleLayout.h"
#include "battlePlayback.h"
#include "clashView.h"
#include "intentView.h"
#include "planView.h"
#include "handMotion.h"
#include "shotMotion.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "combat/damage.h"
#include "combat/enemies/enemyDatabase.h"
#include "gameConfig.h"
#include "language/language.h"
#include "screen/cardView.h"
#include "screen/relicView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float barWidth = 192.0f;
const float barHeight = 36.0f;
const float blockInset = 6.0f;
const int statusesPerRow = 2;
const float statusBadgeWidth = 110.0f;
const float statusRowHeight = 50.0f;
const float statusIconOffset = 34.0f;
const float statusValueOffset = 82.0f;
const float statusIconScale = 4.0f;

const float infoBelowFeet = 46.0f;
const float statusBelowFeet = 108.0f;

const Vector2 heartCenter{64.0f, 944.0f};
const Vector2 healthCenter{227.0f, 942.0f};
const float healthWidth = 252.0f;
const float healthHeight = 48.0f;
const Vector2 guardDiceLeft{64.0f, 1010.0f};
const Vector2 emotionCenter{226.0f, 892.0f};
const float emotionText = 30.0f;
const float heroIconScale = 5.0f;
const float energyX = 229.0f;
const float energyY = 1010.0f;
const float energyGap = 66.0f;
const float energyWidth = 150.0f;
const float energyScale = 5.0f;
const float energyBobSpeed = 3.0f;
const float moonCenterY = 830.0f;
const float moonLift = 12.0f;
const float endTurnSignY = 866.0f;

const float throwFadePart = 0.3f;
const float refuseShake = 10.0f;
const float refuseSpeed = 50.0f;

const float lungeDistance = 70.0f;
const float lungeTime = 0.35f;
const float knockDistance = 24.0f;
const float knockTime = 0.25f;
const float flashTime = 0.12f;
const float heroSpeechRight = 60.0f;
const float heroSpeechAbove = 130.0f;

const float pileValueY = 44.0f;

const float tooltipBottomY = 322.0f;
const float tooltipCenterX = 390.0f;


const float hintY = 120.0f;
const float hintUp = 30.0f;
const float hintDown = 14.0f;
const float turnLabelY = 48.0f;
const float ruleLabelY = 104.0f;

const float infoPanelTop = 190.0f;
const float infoPanelCenterX = 840.0f;
const float infoLineHeight = 50.0f;
const float infoPadding = 48.0f;
const float infoMinWidth = 420.0f;
const float infoPictureScale = 6.0f;
const float infoPictureGap = 24.0f;

const float resultY = 400.0f;
const Vector2 relicBarPosition{12.0f, 0.0f};

static const Card *GetSelectedCard(const BattleScreenState &state, const Battle &battle)
{
    if (state.selectedCard == -1)
    {
        return nullptr;
    }
    return &GetCard(battle.GetDeck().GetHand()[state.selectedCard]);
}

static float GetLunge(const ActorView &actor)
{
    if (actor.animation == AnimationType::Attack && actor.time < lungeTime)
    {
        return std::sin(actor.time / lungeTime * PI) * lungeDistance;
    }
    if (actor.animation == AnimationType::Hurt && actor.time < knockTime)
    {
        return -std::sin(actor.time / knockTime * PI) * knockDistance;
    }
    return 0.0f;
}

static void DrawActor(const ActorView &actor, const CharacterSprites &sprites, Vector2 feet, bool flip)
{
    const SpriteSheet &sheet = GetAnimation(sprites, actor.animation, actor.attack);
    int frame = GetActorFrame(actor, sheet);
    feet.x += flip ? -GetLunge(actor) : GetLunge(actor);
    DrawSprite(sheet, frame, feet, flip, WHITE);
    if (actor.animation == AnimationType::Hurt && actor.time < flashTime)
    {
        BeginBlendMode(BLEND_ADDITIVE);
        DrawSprite(sheet, frame, feet, flip, WHITE);
        EndBlendMode();
    }
}

static void DrawActors(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    int slots = battle.GetEnemySlots();
    Vector2 heroFeet = GetActorFeet(playerActor, slots);
    heroFeet.x += GetClashShift(state, battle, playerActor);
    DrawActor(state.player, GetActorSprites(battle, assets, playerActor), heroFeet, false);
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        Vector2 feet = GetActorFeet(i, slots);
        feet.x += GetClashShift(state, battle, i);
        DrawActor(state.enemies[i], GetActorSprites(battle, assets, i), feet, true);
    }
    DrawShots(state, battle, assets);
}

static void DrawBlockBadge(const Assets &assets, Vector2 center, int block)
{
    if (block <= 0)
    {
        return;
    }
    DrawIcon(assets.blockBadge, center, uiScale, WHITE);
    DrawTextOutlined(assets.font, TextFormat("%d", block), center, smallText, textColor);
}

static Vector2 GetInfoPoint(Vector2 feet)
{
    return {feet.x, feet.y + infoBelowFeet};
}

static Vector2 GetStatusPoint(Vector2 feet)
{
    return {feet.x, feet.y + statusBelowFeet};
}

static void DrawStatuses(const Assets &assets, const Statuses &statuses, Vector2 center)
{
    std::vector<StatusType> active;
    for (int i = 0; i < statusCount; i++)
    {
        if (GetStatus(statuses, static_cast<StatusType>(i)) > 0)
        {
            active.push_back(static_cast<StatusType>(i));
        }
    }

    int count = static_cast<int>(active.size());
    for (int i = 0; i < count; i++)
    {
        int row = i / statusesPerRow;
        int inRow = std::min(statusesPerRow, count - row * statusesPerRow);
        float x = center.x + (i % statusesPerRow - inRow / 2.0f) * statusBadgeWidth;
        float y = center.y + row * statusRowHeight;
        DrawIcon(GetStatusIcon(assets, active[i]), {x + statusIconOffset, y}, statusIconScale, WHITE);
        DrawTextOutlined(assets.font, TextFormat("%d", GetStatus(statuses, active[i])), {x + statusValueOffset, y}, smallText, textColor);
    }
}

static void DrawPlayerInfo(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (state.player.dead)
    {
        return;
    }
    Vector2 feet = GetActorFeet(playerActor, battle.GetEnemySlots());
    DrawStatuses(assets, state.player.status, GetInfoPoint(feet));
}

static void DrawEnemyInfo(const BattleScreenState &state, const Battle &battle, const Assets &assets, int index)
{
    if (state.enemies[index].dead)
    {
        return;
    }
    const Enemy &enemy = battle.GetEnemies()[index];
    Vector2 feet = GetActorFeet(index, battle.GetEnemySlots());
    Vector2 center = GetInfoPoint(feet);
    const ActorView &view = state.enemies[index];
    DrawHealthBar(assets, view.bar, center, barWidth, barHeight, enemy.maxHp);

    DrawBlockBadge(assets, {center.x - barWidth / 2.0f + blockInset, center.y}, view.block);
    DrawStatuses(assets, view.status, GetStatusPoint(feet));

    DrawEnemyIntent(state, battle, assets, index);
}

static void DrawFloatingTexts(const BattleScreenState &state, const Assets &assets)
{
    for (const FloatingText &text : state.texts)
    {
        DrawTextOutlined(assets.font, text.text.c_str(), text.position, titleText, text.color);
    }
}

static void DrawHint(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    const Card *card = GetSelectedCard(state, battle);
    if (state.tiredTime > 0.0f)
    {
        DrawTextOutlined(assets.font, "Not enough energy!", {screenWidth / 2.0f, hintY}, bigText, redColor);
        return;
    }
    int planned = GetPlanUnderMouse(state, battle, assets);
    if (card == nullptr && planned != -1)
    {
        bool locked = battle.GetPlan()[planned].locked;
        const char *text = locked ? "This card already took effect, it stays" : "Click to take this card back";
        DrawTextOutlined(assets.font, text, {screenWidth / 2.0f, hintY}, bigText, locked ? peachColor : goldColor);
        return;
    }
    if (card == nullptr && !battle.GetPlan().empty() && !IsPlayingBack(state))
    {
        DrawTextOutlined(assets.font, "Step 3: add more cards, or press End turn to watch", {screenWidth / 2.0f, hintY}, smallText, peachColor);
        return;
    }
    if (card == nullptr)
    {
        if (!IsPlayingBack(state) && !state.finished)
        {
            DrawTextOutlined(assets.font, "Step 1: pick a card from your hand", {screenWidth / 2.0f, hintY}, smallText, peachColor);
        }
        return;
    }
    if (battle.TakesSkill(*card) && card->target != Target::AllEnemies && battle.CanPlayCard(state.selectedCard, state.target, state.targetSlot))
    {
        int heroSlot = GetChosenHeroSlot(state, battle, state.target, state.targetSlot);
        int mine = battle.GetHeroSpeeds()[heroSlot];
        const Intent &skill = GetSkill(battle.GetEnemies()[state.target], state.targetSlot);
        Vector2 place{screenWidth / 2.0f, hintY + hintDown};
        DrawTextOutlined(assets.font, "Step 2: click an enemy skill (click one of your slots to change slot)", {screenWidth / 2.0f, hintY - hintUp}, smallText, goldColor);
        if (!battle.CanClash(state.target, state.targetSlot))
        {
            DrawTextOutlined(assets.font, "This skill has no dice: your card acts freely", place, smallText, textColor);
        }
        else if (!battle.Meets(heroSlot, state.target, state.targetSlot))
        {
            DrawTextOutlined(assets.font, TextFormat(Tr("Your slot %d is not faster than %d: your card hits freely, the skill still hits you"), mine, skill.speed), place, smallText, redColor);
        }
        else if (!battle.CanTakeClash(heroSlot, state.target, state.targetSlot))
        {
            DrawTextOutlined(assets.font, "A faster card of yours already clashes with this skill: this one hits freely", place, smallText, peachColor);
        }
        else if (skill.aim == heroSlot)
        {
            DrawTextOutlined(assets.font, "This skill aims at this slot: the dice clash", place, smallText, goldColor);
        }
        else
        {
            DrawTextOutlined(assets.font, TextFormat(Tr("Your slot %d is faster than %d: you steal the clash"), mine, skill.speed), place, smallText, goldColor);
        }
        return;
    }
    const char *hint = "";
    switch (card->target)
    {
    case Target::SingleEnemy:
        hint = "Click an enemy skill to use this card against it";
        break;
    case Target::AllEnemies:
        hint = "Click any enemy: the card faces one skill of each";
        break;
    case Target::Self:
        hint = "Click the enemy skill you want to guard against";
        break;
    }
    DrawTextOutlined(assets.font, hint, {screenWidth / 2.0f, hintY}, bigText, goldColor);
}

static void DrawEnergy(const Assets &assets, int energy, int most)
{
    int shown = std::max(energy, most);
    float gap = std::min(energyGap, energyWidth / (shown - 1));
    for (int i = 0; i < shown; i++)
    {
        bool full = i < energy;
        float bob = full && std::sin(static_cast<float>(GetTime()) * energyBobSpeed + i) > 0.0f ? energyScale : 0.0f;
        DrawIcon(full ? assets.energyFull : assets.energyEmpty, {energyX + i * gap, energyY - bob}, energyScale, WHITE);
    }
}

static void DrawHeroPage(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    const PlayerState &player = battle.GetPlayer();
    DrawIcon(assets.heartIcon, heartCenter, heroIconScale, WHITE);
    DrawHealthBar(assets, state.player.bar, healthCenter, healthWidth, healthHeight, player.maxHp);
    DrawGuardDice(battle, assets, guardDiceLeft);
    DrawEnergy(assets, state.energy, battle.GetMaxEnergy());
    const char *emotion = battle.GetEmotion() >= Battle::maxEmotion ? TextFormat(Tr("Emotion %d"), battle.GetEmotion()) : TextFormat(Tr("Emotion %d  %d/%d"), battle.GetEmotion(), battle.GetEmotionPoints(), battle.GetEmotionNeed());
    DrawTextOutlined(assets.font, emotion, emotionCenter, emotionText, peachColor);
}

static Rectangle GetCardBox(Vector2 position)
{
    return {position.x, position.y, cardWidth, cardHeight};
}

static int GetHiddenDamage(const Battle &battle, const Effect &effect, int burn)
{
    switch (effect.type)
    {
    case EffectType::DamageFromBurn:
        return burn;
    case EffectType::DamageFromThorns:
        return battle.GetStatuses(playerActor).thorns;
    case EffectType::DamagePerAttack:
        return effect.value * (battle.GetAttacksThisTurn() + 1);
    default:
        return 0;
    }
}

static std::string DescribeInBattle(const BattleScreenState &state, const Battle &battle, const Card &card)
{
    Statuses victim;
    int burn = 0;
    if (card.target == Target::SingleEnemy && battle.IsEnemyAlive(state.target))
    {
        victim = battle.GetStatuses(state.target);
        burn = victim.burn;
    }

    std::string text = DescribeEffects(card, battle.GetStatuses(playerActor), victim);
    for (const Effect &effect : card.effects)
    {
        int base = GetHiddenDamage(battle, effect, burn);
        if (base > 0)
        {
            DiceRange dice = GetDiceRange(ModifyDamage(base, battle.GetStatuses(playerActor), victim));
            text += " (" + std::to_string(dice.low) + "-" + std::to_string(dice.high) + ")";
        }
    }
    return text;
}

static void DrawSkillCard(const BattleScreenState &state, const Battle &battle, const Assets &assets, int index)
{
    if (state.hand[index].delay > 0.0f)
    {
        return;
    }
    DeckCard id = battle.GetDeck().GetHand()[index];
    Rectangle rect = GetCardBox(state.hand[index].position);
    bool playable = CanPlaySomewhere(battle, index);
    if (index == state.refusedCard && state.refuseTime > 0.0f)
    {
        rect.x += std::sin(state.refuseTime * refuseSpeed) * refuseShake;
    }

    if (index == state.selectedCard)
    {
        DrawSelection(assets, rect);
    }
    DrawCardFace(assets, id, rect, playable ? WHITE : unplayableTint, playable ? textColor : peachColor);
    DrawCostBadge(assets, {rect.x, rect.y}, GetCard(id));
    DrawCardDice(state, battle, assets, GetCard(id), rect, playable ? WHITE : unplayableTint);
}

static void DrawFlyingCards(const BattleScreenState &state, const Assets &assets)
{
    for (const FlyingCard &flying : state.flying)
    {
        float time = GetThrowProgress(flying);
        float progress = time * time;
        Vector2 position{flying.from.x + (flying.goal.x - flying.from.x) * progress, flying.from.y + (flying.goal.y - flying.from.y) * progress};
        float alpha = std::min(1.0f, (1.0f - time) / throwFadePart);
        DrawCardFace(assets, flying.card, GetCardBox(position), Fade(WHITE, alpha), Fade(textColor, alpha));
    }
}

static void DrawHeroSpeech(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (state.lineTime <= 0.0f || state.player.dead)
    {
        return;
    }
    Vector2 feet = GetActorFeet(playerActor, battle.GetEnemySlots());
    float headY = feet.y - heroSpeechAbove - GetActorSprites(battle, assets, playerActor).headLift;
    DrawSpeech(assets, state.heroLine.c_str(), {feet.x + heroSpeechRight, headY}, false);
}

static void DrawHand(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    int count = static_cast<int>(state.hand.size());
    int hovered = GetCardUnderMouse(count);
    for (int i = 0; i < count; i++)
    {
        if (i != state.selectedCard && i != hovered)
        {
            DrawSkillCard(state, battle, assets, i);
        }
    }
    if (state.selectedCard >= 0 && state.selectedCard < count)
    {
        DrawSkillCard(state, battle, assets, state.selectedCard);
    }
    if (hovered != -1 && hovered != state.selectedCard)
    {
        DrawSkillCard(state, battle, assets, hovered);
    }
}

static void DrawPile(const Assets &assets, const char *name, int count, int index)
{
    Rectangle area = GetPileRect(index);
    float x = area.x + area.width / 2.0f;
    Color nameColor = IsHovered(area) ? goldColor : peachColor;
    DrawTextCenter(assets.font, name, {x, area.y + smallText / 2.0f}, smallText, nameColor);
    DrawTextCenter(assets.font, TextFormat("%d", count), {x, area.y + pileValueY + smallText / 2.0f}, smallText, textColor);
}

static void DrawMoon(const BattleScreenState &state, const Assets &assets)
{
    Rectangle button = GetEndTurnButton();
    bool locked = IsPlayingBack(state);
    float lift = locked ? 0.0f : UpdateHover(assets, button) * moonLift;
    DrawIcon(locked ? assets.lockedMoon : assets.moon, {button.x + button.width / 2.0f, moonCenterY - lift}, uiScale, WHITE);
}

static void DrawTurnPage(const BattleScreenState &state, const Assets &assets)
{
    Rectangle button = GetEndTurnButton();
    bool locked = IsPlayingBack(state);
    Rectangle sign{button.x, endTurnSignY, button.width, buttonHeight};
    if (locked)
    {
        DrawLockedButton(assets, sign, "End Turn");
    }
    else
    {
        DrawButton(assets, sign, "End Turn", true);
    }
    DrawPile(assets, "Left", state.drawCount, 0);
    DrawPile(assets, "Used", state.discardCount, 1);
    DrawPile(assets, "Gone", state.exhaustCount, 2);
}

static void DrawHandTooltip(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    int shown = state.selectedCard;
    if (shown == -1)
    {
        shown = GetCardUnderMouse(static_cast<int>(state.hand.size()));
    }
    int planned = GetPlanUnderMouse(state, battle, assets);
    if (shown == -1 && planned != -1)
    {
        DeckCard docked = battle.GetPlan()[planned].card;
        DrawCardTooltip(assets, docked, {tooltipCenterX, tooltipBottomY}, DescribeInBattle(state, battle, GetCard(docked)));
        return;
    }
    if (shown == -1)
    {
        return;
    }

    DeckCard id = battle.GetDeck().GetHand()[shown];
    DrawCardTooltip(assets, id, {tooltipCenterX, tooltipBottomY}, DescribeInBattle(state, battle, GetCard(id)));
}

static void DrawHud(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    DrawMoon(state, assets);
    DrawStageBar(assets.battlePlants);
    DrawFireflies(assets);
    DrawHeroPage(state, battle, assets);
    DrawHand(state, battle, assets);
    DrawFlyingCards(state, assets);
    DrawTurnPage(state, assets);
    DrawHeroSpeech(state, battle, assets);
}

static std::string DescribeGuard(DiceRange dice, bool broken)
{
    if (broken)
    {
        return "";
    }
    return std::string(TextFormat(Tr("Guard die %d-%d"), dice.low, dice.high)) + ". ";
}

static std::string DescribeIntent(const Battle &battle, int index, int slot)
{
    const Enemy &enemy = battle.GetEnemies()[index];
    const Intent &intent = GetSkill(enemy, slot);
    DiceRange dice = intent.type == IntentType::Explode ? DiceRange{} : battle.GetEnemyDice(index, slot);
    bool broken = intent.hits <= 0;
    switch (intent.type)
    {
    case IntentType::Attack:
        if (broken)
        {
            return Tr("Next: nothing, you broke its attack");
        }
        if (intent.hits > 1)
        {
            return TextFormat(Tr("Next: attacks %d times for %d-%d damage"), intent.hits, dice.low, dice.high);
        }
        return TextFormat(Tr("Next: attacks for %d-%d damage"), dice.low, dice.high);
    case IntentType::Pierce:
        return broken ? Tr("Next: nothing, you broke its attack") : TextFormat(Tr("Next: attacks for %d-%d damage, ignoring your Block"), dice.low, dice.high);
    case IntentType::Drain:
        return broken ? Tr("Next: nothing, you broke its attack") : TextFormat(Tr("Next: attacks for %d-%d damage and heals by the HP you lose"), dice.low, dice.high);
    case IntentType::Buff:
        if (broken)
        {
            return TextFormat(Tr("Next: gains %d Strength"), intent.value);
        }
        return TextFormat(Tr("Next: attacks for %d-%d damage. On use: gains %d Strength"), dice.low, dice.high, intent.value);
    case IntentType::Debuff:
        if (broken)
        {
            return Tr("Next: nothing, you broke its attack");
        }
        return TextFormat(Tr("Next: attacks for %d-%d damage. On hit: you get %d %s"), dice.low, dice.high, intent.value, Tr(GetStatusDefinition(intent.status).name));
    case IntentType::Defend:
        return DescribeGuard(dice, broken) + TextFormat(Tr("On use: gains %d Block"), intent.value);
    case IntentType::DefendAll:
        return DescribeGuard(dice, broken) + TextFormat(Tr("On use: gives %d Block to every enemy"), intent.value);
    case IntentType::HealAll:
        return DescribeGuard(dice, broken) + TextFormat(Tr("On use: heals every enemy %d HP"), intent.value);
    case IntentType::Charge:
        return DescribeGuard(dice, broken) + Tr("A very big attack comes after");
    case IntentType::Summon:
        return DescribeGuard(dice, broken) + TextFormat(Tr("On use: summons %d %s"), intent.value, Tr(GetEnemyDefinition(GetEnemyDefinition(enemy.id).summon).name.c_str()));
    case IntentType::Explode:
        return TextFormat(Tr("Next: explodes for %d damage, then dies"), battle.ModifyDamage(index, playerActor, intent.value));
    }
    return "";
}

static void AddTraitLines(std::vector<std::string> &lines, const Enemy &enemy)
{
    const EnemyDefinition &definition = GetEnemyDefinition(enemy.id);
    if (definition.anger > 0)
    {
        lines.push_back(TextFormat(Tr("Anger: gains %d Strength each time an attack takes its HP"), definition.anger));
    }
    if (definition.splitCount > 0)
    {
        lines.push_back(TextFormat(Tr("Splits into %d %s when it dies"), definition.splitCount, Tr(GetEnemyDefinition(definition.splitInto).name.c_str())));
    }
    if (enemy.raging)
    {
        lines.push_back(Tr("Enraged: it now uses stronger moves"));
    }
    else if (!definition.rageMoves.empty())
    {
        lines.push_back(Tr("Becomes enraged at half HP"));
    }
    if (enemy.alone)
    {
        lines.push_back(Tr("Alone: it now uses other moves"));
    }
    else if (!definition.aloneMoves.empty())
    {
        lines.push_back(Tr("Uses other moves once it is alone"));
    }
    if (definition.canHelp)
    {
        lines.push_back(Tr("Heals everyone when an ally drops to half HP"));
    }
}

static void AddStatusLines(std::vector<std::string> &lines, const Statuses &statuses, int block)
{
    if (block > 0)
    {
        lines.push_back(TextFormat(Tr("Block %d: stops that much damage"), block));
    }
    for (int i = 0; i < statusCount; i++)
    {
        StatusType type = static_cast<StatusType>(i);
        int value = GetStatus(statuses, type);
        if (value > 0)
        {
            const StatusDefinition &status = GetStatusDefinition(type);
            lines.push_back(TextFormat("%s %d: %s", Tr(status.name), value, Tr(status.description)));
        }
    }
}

static Rectangle DrawInfoPanel(const Assets &assets, const std::vector<std::string> &lines)
{
    float width = infoMinWidth;
    for (const std::string &line : lines)
    {
        width = std::max(width, MeasureTextEx(assets.font, line.c_str(), bigText, 0.0f).x + infoPadding * 2);
    }
    float height = infoPadding * 2 + lines.size() * infoLineHeight;
    Rectangle box{infoPanelCenterX - width / 2.0f, infoPanelTop, width, height};
    DrawTooltipPanel(assets, box);

    for (int i = 0; i < static_cast<int>(lines.size()); i++)
    {
        Vector2 center{infoPanelCenterX, box.y + infoPadding + infoLineHeight * (i + 0.5f)};
        bool title = i == 0;
        DrawTextCenter(assets.font, lines[i].c_str(), center, title ? bigText : smallText, title ? goldColor : textColor);
    }
    return box;
}

static void DrawActorTooltip(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (state.selectedCard != -1 || GetCardUnderMouse(static_cast<int>(state.hand.size())) != -1)
    {
        return;
    }

    std::vector<std::string> lines;
    int shownEnemy = -1;
    int shownSkill = 0;
    int hoverEnemy = -1;
    int hoverSkill = -1;
    GetSkillUnderMouse(state, battle, assets, hoverEnemy, hoverSkill);
    int enemyCount = battle.GetEnemySlots();
    for (int i = 0; i < static_cast<int>(battle.GetEnemies().size()); i++)
    {
        if (battle.IsEnemyAlive(i) && IsHovered(GetActorInfoRect(i, enemyCount)))
        {
            const Enemy &enemy = battle.GetEnemies()[i];
            shownEnemy = i;
            lines = {Tr(GetEnemyDefinition(enemy.id).name.c_str())};
            shownSkill = hoverEnemy == i ? hoverSkill : 0;
            for (int slot = 0; slot < CountSkills(enemy); slot++)
            {
                if (hoverEnemy == i && hoverSkill != slot)
                {
                    continue;
                }
                lines.push_back(TextFormat(Tr("Skill %d: %s"), slot + 1, Tr(GetSkill(enemy, slot).name.c_str())));
                lines.push_back(DescribeIntent(battle, i, slot));
            }
            lines.push_back(Tr("Each skill takes one of your cards"));
            AddTraitLines(lines, enemy);
            AddStatusLines(lines, enemy.status, enemy.block);
        }
    }

    if (lines.empty() && (IsHovered(GetActorInfoRect(playerActor, enemyCount)) || IsHovered(GetHeroWindow())))
    {
        lines = {Tr(GetCharacter(battle.GetPlayer().character).name.c_str())};
        AddStatusLines(lines, battle.GetStatuses(playerActor), battle.GetPlayerBlock());
        if (lines.size() == 1)
        {
            lines.push_back(Tr("No statuses right now"));
        }
    }

    if (lines.empty())
    {
        return;
    }
    Rectangle box = DrawInfoPanel(assets, lines);
    if (shownEnemy == -1)
    {
        return;
    }
    const Enemy &enemy = battle.GetEnemies()[shownEnemy];
    const std::vector<Texture2D> &pictures = assets.skills[static_cast<int>(enemy.id)];
    const Intent &skill = GetSkill(enemy, std::min(shownSkill, CountSkills(enemy) - 1));
    if (skill.picture < static_cast<int>(pictures.size()))
    {
        const Texture2D &picture = pictures[skill.picture];
        Vector2 center{box.x - infoPictureGap - picture.width * infoPictureScale / 2.0f, box.y + picture.height * infoPictureScale / 2.0f + infoPictureScale * 2.0f};
        DrawSkillPicture(picture, center, infoPictureScale, skill.type, WHITE);
    }
}

void DrawBattleScreen(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    DrawStageScene(state.scene);
    DrawTextOutlined(assets.font, TextFormat(Tr("Turn %d"), state.turn), {screenWidth / 2.0f, turnLabelY}, smallText, peachColor);
    if (battle.GetRule() != BattleRule::None)
    {
        DrawTextOutlined(assets.font, GetBattleRuleText(battle.GetRule()), {screenWidth / 2.0f, ruleLabelY}, smallText, goldColor);
    }

    DrawActors(state, battle, assets);
    DrawPlayerInfo(state, battle, assets);
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        DrawEnemyInfo(state, battle, assets, i);
    }
    DrawFloatingTexts(state, assets);

    if (state.finished)
    {
        bool won = battle.GetResult() == BattleResult::Won;
        DrawScreenShade(120);
        DrawHud(state, battle, assets);
        DrawRelicBar(assets, battle.GetRelics(), relicBarPosition);
        DrawHeading(assets.titleFont, won ? "Victory" : "Defeat", {screenWidth / 2.0f, resultY}, bannerText, won ? goldColor : redColor);
        DrawButton(assets, GetContinueButton(), "Continue", true);
        return;
    }

    DrawHud(state, battle, assets);
    DrawPlan(state, battle, assets);
    DrawClash(state, battle, assets);
    DrawHandTooltip(state, battle, assets);
    DrawClashForecast(state, battle, assets);
    DrawHint(state, battle, assets);
    DrawRelicBar(assets, battle.GetRelics(), relicBarPosition);
    DrawActorTooltip(state, battle, assets);
}
