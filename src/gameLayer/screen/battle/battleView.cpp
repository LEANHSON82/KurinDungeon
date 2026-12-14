#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <raylib.h>
#include "battleScreen.h"
#include "battleLayout.h"
#include "battlePlayback.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "combat/enemies/enemyDatabase.h"
#include "gameConfig.h"
#include "language/language.h"
#include "screen/cardView.h"
#include "screen/relicView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float barWidth = 216.0f;
const float statIconGap = 6.0f;
const float statusRowHeight = 250.0f;
const float statusBadgeWidth = 110.0f;
const float statusIconOffset = 34.0f;
const float statusValueOffset = 82.0f;
const float statusIconScale = 4.0f;

const float infoBelowFeet = 46.0f;
const float intentBelowFeet = 130.0f;
const float intentWidth = 168.0f;
const float intentBoxHeight = 88.0f;
const float intentIconScale = 4.0f;
const float intentIconOffset = 32.0f;
const float intentValueOffset = 30.0f;

const float heroPadding = 40.0f;
const float heroNameY = 18.0f;
const float heroHealthY = 106.0f;
const float heroEnergyY = 148.0f;
const float heroBlockY = 196.0f;
const float heroLabelWidth = 176.0f;

const float pipSize = 32.0f;
const float pipGap = 10.0f;
const float pipScale = 6.0f;
const float heroBadgeWidth = 110.0f;
const float heroBadgeIconScale = 4.0f;
const float heroBadgeValueOffset = 56.0f;

const float cardIconScale = 6.0f;
const float cardIconY = 78.0f;
const float cardNameY = 161.0f;
const float cardNameSize = 30.0f;
const float cardNameWidth = 138.0f;
const float costOverlap = 4.0f;

const float pileInset = 40.0f;
const float pileTop = 122.0f;
const float pileLineHeight = 44.0f;

const float tooltipGap = 12.0f;
const float tooltipCenterX = 820.0f;

const float backdropDrop = 90.0f;
const unsigned char backdropShade = 60;

const float arrowAboveFeet = 190.0f;
const float arrowScale = 8.0f;
const float arrowBobSpeed = 6.0f;
const float arrowBobHeight = 8.0f;

const float turnLabelY = 54.0f;
const float ruleLabelY = 104.0f;

const float infoPanelTop = 100.0f;
const float infoPanelCenterX = 840.0f;
const float infoLineHeight = 50.0f;
const float infoPadding = 36.0f;
const float infoMinWidth = 420.0f;

const float resultY = 400.0f;
const Vector2 relicBarPosition{30.0f, 30.0f};

const Rectangle hudBar{-40.0f, hudTop, screenWidth + 80.0f, screenHeight - hudTop + 40.0f};
const Color hudTint{150, 140, 160, 255};

static const Card *GetSelectedCard(const BattleScreenState &state, const Battle &battle)
{
    if (state.selectedCard == -1)
    {
        return nullptr;
    }
    return &GetCard(battle.GetDeck().GetHand()[state.selectedCard]);
}

static bool IsCardTarget(const BattleScreenState &state, const Battle &battle, const Card &card, int actor)
{
    switch (card.target)
    {
    case Target::SingleEnemy:
        return actor == state.target && battle.IsEnemyAlive(actor);
    case Target::AllEnemies:
        return actor != playerActor && battle.IsEnemyAlive(actor);
    case Target::Self:
        return actor == playerActor;
    }
    return false;
}

static void DrawActor(const ActorView &actor, const CharacterSprites &sprites, Vector2 feet, bool flip)
{
    const SpriteSheet &sheet = GetAnimation(sprites, actor.animation);
    DrawSprite(sheet, GetActorFrame(actor, sheet), feet, flip, WHITE);
}

static void DrawTargetArrow(const BattleScreenState &state, const Battle &battle, const Assets &assets, int actor, Vector2 feet)
{
    const Card *card = GetSelectedCard(state, battle);
    if (card == nullptr || !IsCardTarget(state, battle, *card, actor))
    {
        return;
    }
    float bob = std::sin(static_cast<float>(GetTime()) * arrowBobSpeed) * arrowBobHeight;
    DrawIcon(assets.targetArrow, {feet.x, feet.y - arrowAboveFeet + bob}, arrowScale, WHITE);
}

static void DrawActors(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    int slots = battle.GetEnemySlots();
    Vector2 heroFeet = GetActorFeet(playerActor, slots);
    DrawActor(state.player, GetActorSprites(battle, assets, playerActor), heroFeet, false);
    DrawTargetArrow(state, battle, assets, playerActor, heroFeet);
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        Vector2 feet = GetActorFeet(i, slots);
        DrawActor(state.enemies[i], GetActorSprites(battle, assets, i), feet, true);
        DrawTargetArrow(state, battle, assets, i, feet);
    }
}

static void DrawStatIcon(const Assets &assets, Texture2D icon, Vector2 center, int value)
{
    DrawIcon(icon, center, iconScale, WHITE);
    DrawTextOutlined(assets.font, TextFormat("%d", value), {center.x, center.y}, smallText, textColor);
}

static Texture2D GetIntentIcon(const Assets &assets, const Enemy &enemy)
{
    switch (enemy.intent.type)
    {
    case IntentType::Attack:
        return assets.swordIcon;
    case IntentType::Pierce:
        return assets.pierceIcon;
    case IntentType::Drain:
        return assets.drainIcon;
    case IntentType::Defend:
        return assets.shieldIcon;
    case IntentType::DefendAll:
        return assets.defendAllIcon;
    case IntentType::HealAll:
        return assets.healAllIcon;
    case IntentType::Buff:
        return GetStatusIcon(assets, StatusType::Strength);
    case IntentType::Debuff:
        return GetStatusIcon(assets, enemy.intent.status);
    case IntentType::Charge:
        return assets.chargeIcon;
    case IntentType::Summon:
        return assets.summonIcon;
    }
    return assets.swordIcon;
}

static Vector2 GetInfoPoint(Vector2 feet)
{
    return {feet.x, feet.y + infoBelowFeet};
}

static Vector2 GetStatusPoint(Vector2 feet)
{
    return {feet.x, feet.y - statusRowHeight};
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

    float x = center.x - active.size() * statusBadgeWidth / 2.0f;
    for (StatusType type : active)
    {
        DrawIcon(GetStatusIcon(assets, type), {x + statusIconOffset, center.y}, statusIconScale, WHITE);
        DrawTextOutlined(assets.font, TextFormat("%d", GetStatus(statuses, type)), {x + statusValueOffset, center.y}, smallText, textColor);
        x += statusBadgeWidth;
    }
}

static void DrawPlayerInfo(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (state.player.dead)
    {
        return;
    }
    Vector2 feet = GetActorFeet(playerActor, battle.GetEnemySlots());
    if (battle.GetPlayerBlock() > 0)
    {
        DrawStatIcon(assets, assets.shieldIcon, GetInfoPoint(feet), battle.GetPlayerBlock());
    }
    DrawStatuses(assets, battle.GetStatuses(playerActor), GetStatusPoint(feet));
}

static void DrawIntent(const Battle &battle, const Assets &assets, int index, Vector2 feet)
{
    const Enemy &enemy = battle.GetEnemies()[index];
    Vector2 center{feet.x, feet.y + intentBelowFeet};
    DrawTooltipPanel(assets, {center.x - intentWidth / 2.0f, center.y - intentBoxHeight / 2.0f, intentWidth, intentBoxHeight});

    int value = enemy.intent.value;
    if (IsAttack(enemy.intent.type))
    {
        value = battle.ModifyDamage(index, playerActor, enemy.intent.value);
    }
    if (enemy.intent.type == IntentType::Charge)
    {
        DrawIcon(GetIntentIcon(assets, enemy), center, intentIconScale, WHITE);
        return;
    }
    DrawIcon(GetIntentIcon(assets, enemy), {center.x - intentIconOffset, center.y}, intentIconScale, WHITE);
    const char *text = enemy.intent.hits > 1 ? TextFormat("%dx%d", value, enemy.intent.hits) : TextFormat("%d", value);
    DrawTextOutlined(assets.font, text, {center.x + intentValueOffset, center.y}, bigText, textColor);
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
    DrawHealthBar(assets, center, barWidth, enemy.hp, GetEnemyDefinition(enemy.id).maxHp);

    if (enemy.block > 0)
    {
        DrawStatIcon(assets, assets.shieldIcon, {center.x - barWidth / 2.0f - statIconGap, center.y}, enemy.block);
    }
    DrawStatuses(assets, enemy.status, GetStatusPoint(feet));

    if (battle.IsEnemyAlive(index))
    {
        DrawIntent(battle, assets, index, feet);
    }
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
    if (card == nullptr)
    {
        return;
    }
    const char *hint = "";
    switch (card->target)
    {
    case Target::SingleEnemy:
        hint = "Click an enemy";
        break;
    case Target::AllEnemies:
        hint = "Click any enemy";
        break;
    case Target::Self:
        break;
    }
    DrawTextOutlined(assets.font, hint, {screenWidth / 2.0f, headerY}, bigText, goldColor);
}

static void DrawEnergyPips(const Assets &assets, Vector2 left, int energy)
{
    int shown = energy > Battle::startingEnergy ? energy : Battle::startingEnergy;
    for (int i = 0; i < shown; i++)
    {
        Vector2 center{left.x + i * (pipSize + pipGap) + pipSize / 2.0f, left.y + pipSize / 2.0f};
        DrawIcon(i < energy ? assets.energyFull : assets.energyEmpty, center, pipScale, WHITE);
    }
}

static void DrawHeroBadge(const Assets &assets, Texture2D icon, int value, Vector2 left)
{
    float centerY = left.y + smallText / 2.0f;
    DrawIcon(icon, {left.x + heroBadgeIconScale * 8.0f, centerY}, heroBadgeIconScale, WHITE);
    DrawTextLeft(assets.font, TextFormat("%d", value), {left.x + heroBadgeValueOffset, left.y}, smallText, textColor);
}

static void DrawHeroWindow(const Battle &battle, const Assets &assets)
{
    const PlayerState &player = battle.GetPlayer();
    const Statuses &statuses = battle.GetStatuses(playerActor);
    Rectangle window = GetHeroWindow();
    float left = window.x + heroPadding;
    float width = window.width - heroPadding * 2;
    DrawPanel(assets, window);

    DrawTextLeft(assets.font, GetCharacter(player.character).name.c_str(), {left, window.y + heroNameY}, bigText, goldColor);
    DrawHealthBar(assets, {left + width / 2.0f, window.y + heroHealthY}, width, player.hp, player.maxHp);
    DrawTextLeft(assets.font, "Energy", {left, window.y + heroEnergyY}, smallText, peachColor);
    DrawEnergyPips(assets, {left + heroLabelWidth, window.y + heroEnergyY + (smallText - pipSize) / 2.0f}, battle.GetEnergy());

    float x = left;
    DrawHeroBadge(assets, assets.shieldIcon, battle.GetPlayerBlock(), {x, window.y + heroBlockY});
    for (int i = 0; i < statusCount; i++)
    {
        StatusType type = static_cast<StatusType>(i);
        if (GetStatus(statuses, type) > 0)
        {
            x += heroBadgeWidth;
            DrawHeroBadge(assets, GetStatusIcon(assets, type), GetStatus(statuses, type), {x, window.y + heroBlockY});
        }
    }
}

static Texture2D GetCardFrame(const Assets &assets, CardKind kind)
{
    switch (kind)
    {
    case CardKind::Attack:
        return assets.attackFrame;
    case CardKind::Skill:
        return assets.skillFrame;
    case CardKind::Power:
        return assets.powerFrame;
    }
    return assets.attackFrame;
}

static void DrawSkillCard(const BattleScreenState &state, const Battle &battle, const Assets &assets, int index, int count)
{
    DeckCard id = battle.GetDeck().GetHand()[index];
    const Card &card = GetCard(id);
    Rectangle rect = GetCardRect(index, count);
    bool playable = battle.CanPlayCard(index, state.target);
    bool selected = index == state.selectedCard;
    float centerX = rect.x + rect.width / 2.0f;
    Color tint = playable ? WHITE : unplayableTint;

    if (selected)
    {
        DrawSelection(assets, rect);
    }
    DrawIcon(GetCardFrame(assets, card.kind), {centerX, rect.y + rect.height / 2.0f}, uiScale, tint);
    DrawIcon(assets.cardArt[static_cast<int>(id.id)], {centerX, rect.y + cardIconY}, cardIconScale, tint);
    DrawTextFit(assets.font, GetCardName(card).c_str(), {centerX, rect.y + cardNameY}, cardNameSize, cardNameWidth, playable ? textColor : unplayableTint);
    DrawCostBadge(assets, {rect.x - costOverlap, rect.y - costOverlap}, card, playable);
}

static void DrawSkillWindow(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    DrawPanel(assets, GetSkillWindow());
    int count = static_cast<int>(battle.GetDeck().GetHand().size());
    for (int i = 0; i < count; i++)
    {
        DrawSkillCard(state, battle, assets, i, count);
    }
}

static void DrawTurnWindow(const Battle &battle, const Assets &assets)
{
    const Deck &deck = battle.GetDeck();
    Rectangle window = GetTurnWindow();
    float x = window.x + pileInset;
    float y = window.y + pileTop;
    DrawPanel(assets, window);
    DrawButton(assets, GetEndTurnButton(), "End Turn", true);
    DrawTextLeft(assets.font, TextFormat(Tr("Draw pile  %d"), static_cast<int>(deck.GetDrawPile().size())), {x, y}, smallText, textColor);
    DrawTextLeft(assets.font, TextFormat(Tr("Discard  %d"), static_cast<int>(deck.GetDiscardPile().size())), {x, y + pileLineHeight}, smallText, textColor);
    DrawTextLeft(assets.font, TextFormat(Tr("Exhaust  %d"), static_cast<int>(deck.GetExhaustPile().size())), {x, y + pileLineHeight * 2}, smallText, peachColor);
}

static void DrawHandTooltip(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    int shown = state.selectedCard;
    if (shown == -1)
    {
        shown = GetCardUnderMouse(battle);
    }
    if (shown == -1)
    {
        return;
    }

    DeckCard id = battle.GetDeck().GetHand()[shown];
    Statuses victim;
    if (GetCard(id).target == Target::SingleEnemy && battle.IsEnemyAlive(state.target))
    {
        victim = battle.GetStatuses(state.target);
    }
    DrawCardTooltip(assets, id, {tooltipCenterX, hudTop - tooltipGap}, battle.GetStatuses(playerActor), victim);
}

static void DrawHud(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    DrawBox(assets.tooltipBox, hudBar, hudTint);
    DrawHeroWindow(battle, assets);
    DrawSkillWindow(state, battle, assets);
    DrawTurnWindow(battle, assets);
    DrawHandTooltip(state, battle, assets);
}

static std::string DescribeIntent(const Battle &battle, int index)
{
    const Enemy &enemy = battle.GetEnemies()[index];
    const Intent &intent = enemy.intent;
    switch (intent.type)
    {
    case IntentType::Attack:
    {
        int damage = battle.ModifyDamage(index, playerActor, intent.value);
        if (intent.hits > 1)
        {
            return TextFormat(Tr("Next: attacks %d times for %d damage"), intent.hits, damage);
        }
        return TextFormat(Tr("Next: attacks for %d damage"), damage);
    }
    case IntentType::Pierce:
        return TextFormat(Tr("Next: attacks for %d damage, ignoring your Block"), battle.ModifyDamage(index, playerActor, intent.value));
    case IntentType::Drain:
        return TextFormat(Tr("Next: attacks for %d damage and heals by the HP you lose"), battle.ModifyDamage(index, playerActor, intent.value));
    case IntentType::Defend:
        return TextFormat(Tr("Next: gains %d Block"), intent.value);
    case IntentType::DefendAll:
        return TextFormat(Tr("Next: gives %d Block to every enemy"), intent.value);
    case IntentType::HealAll:
        return TextFormat(Tr("Next: heals every enemy %d HP"), intent.value);
    case IntentType::Buff:
        return TextFormat(Tr("Next: gains %d Strength"), intent.value);
    case IntentType::Debuff:
        return TextFormat(Tr("Next: gives you %d %s"), intent.value, Tr(GetStatusDefinition(intent.status).name));
    case IntentType::Charge:
        return Tr("Next: gets ready, a very big attack comes after");
    case IntentType::Summon:
        return TextFormat(Tr("Next: summons %d %s"), intent.value, Tr(GetEnemyDefinition(GetEnemyDefinition(enemy.id).summon).name.c_str()));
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

static void DrawInfoPanel(const Assets &assets, const std::vector<std::string> &lines)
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
}

static void DrawActorTooltip(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (state.selectedCard != -1 || GetCardUnderMouse(battle) != -1)
    {
        return;
    }

    std::vector<std::string> lines;
    int enemyCount = battle.GetEnemySlots();
    for (int i = 0; i < static_cast<int>(battle.GetEnemies().size()); i++)
    {
        if (battle.IsEnemyAlive(i) && IsHovered(GetActorInfoRect(i, enemyCount)))
        {
            const Enemy &enemy = battle.GetEnemies()[i];
            lines = {Tr(GetEnemyDefinition(enemy.id).name.c_str()), DescribeIntent(battle, i)};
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
            lines.push_back(Tr("No Block or statuses right now"));
        }
    }

    if (!lines.empty())
    {
        DrawInfoPanel(assets, lines);
    }
}

void DrawBattleScreen(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    DrawLayer(state.scene.backdrop, hudTop + backdropDrop);
    DrawScreenShade(backdropShade);
    DrawLayer(state.scene.ground, hudTop);
    DrawTextOutlined(assets.font, TextFormat(Tr("Turn %d"), battle.GetTurn()), {screenWidth / 2.0f, turnLabelY}, bigText, peachColor);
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

    if (battle.GetResult() != BattleResult::InProgress && !IsPlayingBack(state))
    {
        bool won = battle.GetResult() == BattleResult::Won;
        DrawScreenShade(120);
        DrawHeading(assets.titleFont, won ? "Victory" : "Defeat", {screenWidth / 2.0f, resultY}, bannerText, won ? goldColor : redColor);
        DrawButton(assets, GetContinueButton(), "Continue", true);
        return;
    }

    DrawHud(state, battle, assets);
    DrawHint(state, battle, assets);
    DrawRelicBar(assets, battle.GetRelics(), relicBarPosition);
    DrawActorTooltip(state, battle, assets);
}
