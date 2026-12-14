#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <raylib.h>
#include "battleScreen.h"
#include "battleLayout.h"
#include "battlePlayback.h"
#include "handMotion.h"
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

const float barWidth = 216.0f;
const float statIconGap = 6.0f;
const float statusRowHeight = 215.0f;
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

const float heroTextGap = 18.0f;
const float heroRightInset = 34.0f;
const float heroNameY = 50.0f;
const float heroHealthY = 112.0f;
const float heroEnergyY = 152.0f;
const float heroBlockY = 196.0f;
const float heroBadgeInset = 14.0f;

const float pipSize = 32.0f;
const float pipGap = 10.0f;
const float pipScale = 6.0f;
const float heroBadgeIconScale = 4.0f;
const float heroBadgeValueOffset = 56.0f;

const float cardFrameScale = 6.0f;
const float cardPictureScale = 6.0f;
const float cardPictureY = 96.0f;
const float cardNameY = 211.0f;
const float cardNameSize = 30.0f;
const float cardNameWidth = 146.0f;
const float cardWidth = 168.0f;
const float cardHeight = 246.0f;
const float throwFadePart = 0.3f;
const float refuseShake = 10.0f;
const float refuseSpeed = 50.0f;

const float lungeDistance = 70.0f;
const float lungeTime = 0.35f;
const float knockDistance = 24.0f;
const float knockTime = 0.25f;
const float flashTime = 0.12f;
const float faceShake = 8.0f;
const float faceShakeSpeed = 60.0f;
const float heroSpeechY = 722.0f;
const float heroSpeechGap = 8.0f;

const float pileInset = 40.0f;
const float pileTop = 114.0f;
const float pileLineHeight = 44.0f;

const float tooltipGap = 12.0f;
const float tooltipCenterX = 820.0f;

const float arrowAboveFeet = 190.0f;
const float arrowScale = 8.0f;
const float arrowBobSpeed = 6.0f;
const float arrowBobHeight = 8.0f;

const float hintY = 170.0f;
const float turnLabelY = 54.0f;
const float ruleLabelY = 104.0f;

const float infoPanelTop = 100.0f;
const float infoPanelCenterX = 840.0f;
const float infoLineHeight = 50.0f;
const float infoPadding = 36.0f;
const float infoMinWidth = 420.0f;

const float resultY = 400.0f;
const Vector2 relicBarPosition{30.0f, 30.0f};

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
    const SpriteSheet &sheet = GetAnimation(sprites, actor.animation);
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

static Texture2D GetIntentIcon(const Assets &assets, const Intent &intent)
{
    switch (intent.type)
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
        return GetStatusIcon(assets, intent.status);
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
    if (state.player.block > 0)
    {
        DrawStatIcon(assets, assets.shieldIcon, GetInfoPoint(feet), state.player.block);
    }
    DrawStatuses(assets, state.player.status, GetStatusPoint(feet));
}

static void DrawIntent(const Battle &battle, const Assets &assets, const Intent &intent, int index, Vector2 feet)
{
    Vector2 center{feet.x, feet.y + intentBelowFeet};
    DrawTooltipPanel(assets, {center.x - intentWidth / 2.0f, center.y - intentBoxHeight / 2.0f, intentWidth, intentBoxHeight});

    int value = intent.value;
    if (IsAttack(intent.type))
    {
        value = battle.ModifyDamage(index, playerActor, intent.value);
    }
    if (intent.type == IntentType::Charge)
    {
        DrawIcon(GetIntentIcon(assets, intent), center, intentIconScale, WHITE);
        return;
    }
    DrawIcon(GetIntentIcon(assets, intent), {center.x - intentIconOffset, center.y}, intentIconScale, WHITE);
    const char *text = intent.hits > 1 ? TextFormat("%dx%d", value, intent.hits) : TextFormat("%d", value);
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
    const ActorView &view = state.enemies[index];
    DrawMovingHealthBar(assets, center, barWidth, view.hp, GetEnemyDefinition(enemy.id).maxHp, view.barHp);

    if (view.block > 0)
    {
        DrawStatIcon(assets, assets.shieldIcon, {center.x - barWidth / 2.0f - statIconGap, center.y}, view.block);
    }
    DrawStatuses(assets, view.status, GetStatusPoint(feet));

    if (battle.IsEnemyAlive(index))
    {
        DrawIntent(battle, assets, view.intent, index, feet);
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
    if (state.tiredTime > 0.0f)
    {
        DrawTextOutlined(assets.font, "Not enough energy!", {screenWidth / 2.0f, hintY}, bigText, redColor);
        return;
    }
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
    DrawTextOutlined(assets.font, hint, {screenWidth / 2.0f, hintY}, bigText, goldColor);
}

static void DrawEnergyPips(const Assets &assets, Vector2 left, float width, int energy)
{
    int shown = std::max(energy, Battle::startingEnergy);
    float pitch = std::min(pipSize + pipGap, (width - pipSize) / (shown - 1));
    for (int i = 0; i < shown; i++)
    {
        Vector2 center{left.x + i * pitch + pipSize / 2.0f, left.y + pipSize / 2.0f};
        DrawIcon(i < energy ? assets.energyFull : assets.energyEmpty, center, pipScale, WHITE);
    }
}

static void DrawHeroBadge(const Assets &assets, Texture2D icon, int value, Vector2 left)
{
    float centerY = left.y + smallText / 2.0f;
    DrawIcon(icon, {left.x + heroBadgeIconScale * 8.0f, centerY}, heroBadgeIconScale, WHITE);
    DrawTextLeft(assets.font, TextFormat("%d", value), {left.x + heroBadgeValueOffset, left.y}, smallText, textColor);
}

static Mood GetHeroMood(const BattleScreenState &state, const Battle &battle)
{
    if (state.player.dead)
    {
        return Mood::Fallen;
    }
    if (state.moodTime > 0.0f)
    {
        return state.heroMood;
    }
    if (battle.GetResult() == BattleResult::Won && !IsPlayingBack(state))
    {
        return Mood::Happy;
    }
    return GetMoodFromHp(battle.GetPlayer());
}

static void DrawHeroWindow(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    const PlayerState &player = battle.GetPlayer();
    Rectangle window = GetHeroWindow();
    Rectangle face = GetHeroFaceWindow();
    float left = face.x + face.width + heroTextGap;
    float width = window.x + window.width - heroRightInset - left;
    float centerX = left + width / 2.0f;
    DrawPanel(assets, window);
    if (state.shakeTime > 0.0f)
    {
        face.x += std::sin(state.shakeTime * faceShakeSpeed) * faceShake;
    }
    DrawFace(assets, assets.heroFaces[static_cast<int>(player.character)], GetHeroMood(state, battle), face);

    DrawTextFit(assets.font, GetCharacter(player.character).name.c_str(), {centerX, window.y + heroNameY}, bigText, width, goldColor);
    DrawMovingHealthBar(assets, {centerX, window.y + heroHealthY}, width, state.player.hp, player.maxHp, state.player.barHp);
    DrawEnergyPips(assets, {left, window.y + heroEnergyY}, width, state.energy);
    DrawHeroBadge(assets, assets.shieldIcon, state.player.block, {left - heroBadgeInset, window.y + heroBlockY});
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

static Rectangle GetCardBox(Vector2 position)
{
    return {position.x, position.y, cardWidth, cardHeight};
}

static void DrawCardFace(const Assets &assets, DeckCard id, Rectangle rect, Color tint, Color nameColor)
{
    const Card &card = GetCard(id);
    float centerX = rect.x + rect.width / 2.0f;
    DrawIcon(assets.cardPictures[static_cast<int>(id.id)], {centerX, rect.y + cardPictureY}, cardPictureScale, tint);
    DrawIcon(GetCardFrame(assets, card.kind), {centerX, rect.y + rect.height / 2.0f}, cardFrameScale, tint);
    DrawTextFit(assets.font, GetCardName(card).c_str(), {centerX, rect.y + cardNameY}, cardNameSize, cardNameWidth, nameColor);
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
        if (effect.type == EffectType::DamageFromBlock || effect.type == EffectType::DamageFromBurn)
        {
            int base = effect.type == EffectType::DamageFromBlock ? battle.GetPlayerBlock() : burn;
            text += " (" + std::to_string(ModifyDamage(base, battle.GetStatuses(playerActor), victim)) + ")";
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
    bool playable = battle.CanPlayCard(index, state.target);
    if (index == state.refusedCard && state.refuseTime > 0.0f)
    {
        rect.x += std::sin(state.refuseTime * refuseSpeed) * refuseShake;
    }

    if (index == state.selectedCard)
    {
        DrawSelection(assets, rect);
    }
    DrawCardFace(assets, id, rect, playable ? WHITE : unplayableTint, playable ? textColor : unplayableTint);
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

static void DrawHeroSpeech(const BattleScreenState &state, const Assets &assets)
{
    if (state.lineTime <= 0.0f || state.player.dead)
    {
        return;
    }
    Rectangle face = GetHeroFaceWindow();
    DrawSpeech(assets, state.heroLine.c_str(), {face.x + face.width + heroSpeechGap, heroSpeechY}, false);
}

static void DrawSkillWindow(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    DrawPanel(assets, GetSkillWindow());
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

static void DrawTurnWindow(const BattleScreenState &state, const Assets &assets)
{
    Rectangle window = GetTurnWindow();
    float x = window.x + pileInset;
    float y = window.y + pileTop;
    DrawPanel(assets, window);
    if (IsPlayingBack(state))
    {
        DrawLockedButton(assets, GetEndTurnButton(), "End Turn");
    }
    else
    {
        DrawButton(assets, GetEndTurnButton(), "End Turn", true);
    }
    DrawTextLeft(assets.font, TextFormat(Tr("Draw pile  %d"), state.drawCount), {x, y}, smallText, textColor);
    DrawTextLeft(assets.font, TextFormat(Tr("Discard  %d"), state.discardCount), {x, y + pileLineHeight}, smallText, textColor);
    DrawTextLeft(assets.font, TextFormat(Tr("Exhaust  %d"), state.exhaustCount), {x, y + pileLineHeight * 2}, smallText, peachColor);
}

static void DrawHandTooltip(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    int shown = state.selectedCard;
    if (shown == -1)
    {
        shown = GetCardUnderMouse(static_cast<int>(state.hand.size()));
    }
    if (shown == -1)
    {
        return;
    }

    DeckCard id = battle.GetDeck().GetHand()[shown];
    DrawCardTooltip(assets, id, {tooltipCenterX, hudTop - tooltipGap}, DescribeInBattle(state, battle, GetCard(id)));
}

static void DrawHud(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    DrawStageBar(assets);
    DrawHeroWindow(state, battle, assets);
    DrawSkillWindow(state, battle, assets);
    DrawFlyingCards(state, assets);
    DrawTurnWindow(state, assets);
    DrawHeroSpeech(state, assets);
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
    if (state.selectedCard != -1 || GetCardUnderMouse(static_cast<int>(state.hand.size())) != -1)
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

    if (lines.empty() && (IsHovered(GetActorInfoRect(playerActor, enemyCount)) || IsHovered(GetHeroWindow()) || IsHovered(GetHeroFaceWindow())))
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
    DrawStageScene(state.scene);
    DrawTextOutlined(assets.font, TextFormat(Tr("Turn %d"), state.turn), {screenWidth / 2.0f, turnLabelY}, bigText, peachColor);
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
        DrawHud(state, battle, assets);
        DrawRelicBar(assets, battle.GetRelics(), relicBarPosition);
        DrawHeading(assets.titleFont, won ? "Victory" : "Defeat", {screenWidth / 2.0f, resultY}, bannerText, won ? goldColor : redColor);
        DrawButton(assets, GetContinueButton(), "Continue", true);
        return;
    }

    DrawHud(state, battle, assets);
    DrawHandTooltip(state, battle, assets);
    DrawHint(state, battle, assets);
    DrawRelicBar(assets, battle.GetRelics(), relicBarPosition);
    DrawActorTooltip(state, battle, assets);
}
