#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <raylib.h>
#include "battleScreen.h"
#include "battleLayout.h"
#include "areaView.h"
#include "battleCamera.h"
#include "battleMotion.h"
#include "battlePlayback.h"
#include "clashView.h"
#include "dashboardView.h"
#include "infoView.h"
#include "intentView.h"
#include "matchView.h"
#include "planView.h"
#include "shotMotion.h"
#include "specialView.h"
#include "strikeView.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "combat/enemies/enemyDatabase.h"
#include "gameConfig.h"
#include "language/language.h"
#include "screen/typeMark.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float barWidth = 150.0f;
const float crowdBarWidth = 114.0f;
const float heroBarWidth = 114.0f;
const float blockOut = 9.0f;
const float markOut = 18.0f;
const float markStep = 30.0f;
const float blockScale = 3.0f;
const float blockText = 28.0f;
const int crowdSize = 4;
const int statusesPerRow = 3;
const int frontStatusesPerRow = 4;
const float frontRowY = 600.0f;
const float statusBadgeWidth = 56.0f;
const float statusRowHeight = 32.0f;
const float statusIconOffset = 17.0f;
const float statusValueOffset = 42.0f;
const float statusIconScale = 2.0f;
const float statusText = 30.0f;
const float infoBelowFeet = 32.0f;
const float statusBelowFeet = 66.0f;
const float traitBelowFeet = 2.0f;

const float longestText = 280.0f;
const Color waitingTint{172, 172, 176, 255};
const float lungeDistance = 40.0f;
const float lungeTime = 0.35f;
const float speechRoom = 340.0f;
const float speechLift = 72.0f;
const float stepLength = 34.0f;
const float textApart = 14.0f;
const float knockDistance = 16.0f;
const float knockTime = 0.25f;
const float heroSpeechRight = 60.0f;
const float heroSpeechAbove = 108.0f;

const float hintY = 126.0f;
const float turnLabelY = 36.0f;
const float ruleLabelY = 72.0f;
const float ruleText = 32.0f;
const float hintText = 32.0f;
const float damageText = 64.0f;
const float areaDamageText = 50.0f;
const float longDamageText = 32.0f;

const float autoScale = 5.0f;
const float autoTextUp = 36.0f;
const float resultY = 400.0f;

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

static unsigned char Mix(int from, int to, float part)
{
    return static_cast<unsigned char>(from + (to - from) * part);
}

static Color MixTint(float part)
{
    return {Mix(255, waitingTint.r, part), Mix(255, waitingTint.g, part), Mix(255, waitingTint.b, part), 255};
}

static void DrawActor(const ActorView &actor, const CharacterSprites &sprites, Vector2 feet, bool flip)
{
    bool walks = IsWalking(actor) && sprites.walk.frameCount > 0;
    SpriteSheet sheet = walks ? sprites.walk : GetAnimation(sprites, actor.animation, actor.attack);
    sheet.scale -= battleShrink;
    int frame = walks ? static_cast<int>(actor.walked / stepLength) % sheet.frameCount : GetActorFrame(actor, sheet);
    feet.x += flip ? -GetLunge(actor) : GetLunge(actor);
    DrawSprite(sheet, frame, feet, flip, MixTint(actor.shade));
}

static bool StandsBehind(const std::pair<float, int> &a, const std::pair<float, int> &b)
{
    return a.first < b.first;
}

static void DrawActors(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    std::vector<std::pair<float, int>> order;
    for (int i = static_cast<int>(state.heroes.size()) - 1; i >= 0; i--)
    {
        order.push_back({GetActorSpot(state, battle, GetHeroActor(i)).y, GetHeroActor(i)});
    }
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        order.push_back({GetActorSpot(state, battle, i).y, i});
    }
    std::stable_sort(order.begin(), order.end(), StandsBehind);
    for (const std::pair<float, int> &place : order)
    {
        int actor = place.second;
        Vector2 feet = GetActorSpot(state, battle, actor);
        const ActorView &view = GetView(state, actor);
        DrawActor(view, GetActorSprites(state, battle, assets, actor), feet, (IsHero(actor) == IsRunningHome(state, battle, actor)) != IsTurnedInArea(state, actor));
    }
    DrawShots(state, battle, assets);
}

static void DrawBlockBadge(const Assets &assets, Vector2 center, int block)
{
    if (block <= 0)
    {
        return;
    }
    DrawIcon(assets.blockBadge, center, blockScale, WHITE);
    DrawTextOutlined(assets.font, TextFormat("%d", block), center, blockText, textColor);
}

static void DrawStatuses(const Assets &assets, const Statuses &statuses, Vector2 center, int perRow)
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
    float half = std::min(perRow, count) * statusBadgeWidth / 2.0f;
    center.x = std::clamp(center.x, half, screenWidth - half);
    for (int i = 0; i < count; i++)
    {
        int row = i / perRow;
        int inRow = std::min(perRow, count - row * perRow);
        float x = center.x + (i % perRow - inRow / 2.0f) * statusBadgeWidth;
        float y = center.y + row * statusRowHeight;
        DrawIcon(GetStatusIcon(assets, active[i]), {x + statusIconOffset, y}, statusIconScale, WHITE);
        DrawTextOutlined(assets.font, TextFormat("%d", GetStatus(statuses, active[i])), {x + statusValueOffset, y}, statusText, textColor);
    }
}

static Vector2 GetBarCenter(Vector2 feet)
{
    return {feet.x - markStep, feet.y + infoBelowFeet};
}

static void DrawWeakMarks(Heart heart, HitType hit, Vector2 feet, float width, Color heartEdge, Color hitEdge)
{
    Vector2 bar = GetBarCenter(feet);
    float left = bar.x + width / 2.0f + markOut;
    DrawHeartMark(heart, {left + markStep, bar.y}, heartEdge, WHITE);
    DrawHitMark(hit, {left, bar.y}, hitEdge, WHITE);
}

static void DrawActorInfo(const Assets &assets, const ActorView &view, Vector2 feet, float width, int maxHp)
{
    Vector2 center = GetBarCenter(feet);
    DrawFighterBar(assets, view.bar, center, width, maxHp);
    DrawBlockBadge(assets, {center.x - width / 2.0f - blockOut, center.y}, view.block);
    DrawStatuses(assets, view.status, {feet.x, feet.y + statusBelowFeet}, feet.y > frontRowY ? frontStatusesPerRow : statusesPerRow);
}

static void DrawHeroWeakMark(const BattleScreenState &state, const Battle &battle, int hero, Vector2 feet)
{
    const CharacterDefinition &character = GetCharacter(battle.GetPlayer().heroes[hero].character);
    Heart feared = GetFearedHeart(character.heart);
    bool hitDanger = false;
    bool heartDanger = false;
    for (int enemy = 0; enemy < static_cast<int>(battle.GetEnemies().size()); enemy++)
    {
        int count = battle.IsEnemyAlive(enemy) && !IsPlayingBack(state) ? CountSkills(battle.GetEnemies()[enemy]) : 0;
        for (int slot = 0; slot < count; slot++)
        {
            const Intent &skill = GetSkill(battle.GetEnemies()[enemy], slot);
            bool aimed = (skill.aim == hero || skill.wide) && DealsDamage(skill.type);
            hitDanger = hitDanger || (aimed && skill.hit == character.weakHit);
            heartDanger = heartDanger || (aimed && skill.heart == feared);
        }
    }
    DrawWeakMarks(feared, character.weakHit, feet, heroBarWidth, heartDanger ? warnColor : edgeColor, hitDanger ? warnColor : edgeColor);
}

static void DrawWeakMark(const BattleScreenState &state, const Battle &battle, int enemy, Vector2 feet, float width, const Focus &focus)
{
    const EnemyDefinition &definition = GetEnemyDefinition(state.enemies[enemy].enemy);
    bool hitFits = false;
    bool heartFits = false;
    if (enemy == focus.enemy && focus.hero != -1 && focus.choice != noChoice)
    {
        const Card &card = GetCard(battle.GetChoice(focus.hero, focus.choice));
        hitFits = card.kind == CardKind::Attack && card.hit == definition.weakHit;
        heartFits = card.kind == CardKind::Attack && card.heart == GetFearedHeart(definition.heart);
    }
    DrawWeakMarks(GetFearedHeart(definition.heart), definition.weakHit, feet, width, heartFits ? goldColor : edgeColor, hitFits ? goldColor : edgeColor);
}

static int CountFuse(const Enemy &enemy)
{
    const std::vector<Intent> &moves = GetEnemyDefinition(enemy.id).moves;
    int count = static_cast<int>(moves.size());
    int now = (enemy.step + count - 1) % count;
    int left = 0;
    while (left < count && moves[(now + left) % count].type != IntentType::Explode)
    {
        left++;
    }
    return left;
}

static std::string GetTraitPlate(const Battle &battle, const Enemy &enemy)
{
    switch (GetEnemyDefinition(enemy.id).trait)
    {
    case EnemyTrait::Graves:
        return enemy.stack > 0 ? TextFormat(Tr("Graves %d"), enemy.stack) : "";
    case EnemyTrait::Stances:
        return Tr(GetNoteText(enemy.stance ? BattleNote::BearStance : BattleNote::PounceStance));
    case EnemyTrait::Orders:
        return enemy.stack == attackOrder ? TextFormat(Tr("Order: dice +%d"), orderDie) : (enemy.stack == shieldOrder ? Tr("Order: shields up") : Tr("No order"));
    case EnemyTrait::Challenge:
        return TextFormat(Tr("Challenges %s"), GetCharacter(battle.GetPlayer().heroes[enemy.mark].character).name.c_str());
    case EnemyTrait::HotFloor:
        return enemy.stack >= floorTurns ? TextFormat(Tr("Win %d clashes!"), floorWins) : TextFormat(Tr("Floor heat %d/%d"), enemy.stack, floorTurns);
    case EnemyTrait::Momentum:
        return enemy.stack > 0 ? TextFormat(Tr("Momentum %d"), enemy.stack) : "";
    case EnemyTrait::Bulwark:
        return enemy.block > 0 ? Tr("Block up: allies -50%") : "";
    case EnemyTrait::Marker:
        return TextFormat(Tr("Marks %s"), GetCharacter(battle.GetPlayer().heroes[enemy.mark].character).name.c_str());
    case EnemyTrait::Casting:
        return enemy.stack > 0 ? TextFormat(Tr("Dice +%d"), castingDie) : "";
    case EnemyTrait::Fuse:
        return CountFuse(enemy) > 0 ? TextFormat(Tr("Explodes in %d"), CountFuse(enemy)) : Tr("Explodes now!");
    case EnemyTrait::HotCore:
        return TextFormat(Tr("Core %d/%d"), enemy.stack, coreLimit);
    default:
        break;
    }
    return "";
}

static void DrawTraitPlate(const Battle &battle, const Assets &assets, int enemy, Vector2 feet)
{
    std::string plate = GetTraitPlate(battle, battle.GetEnemies()[enemy]);
    if (!plate.empty())
    {
        DrawPlated(assets, plate.c_str(), {feet.x, feet.y + traitBelowFeet}, statusText, goldColor);
    }
}

static void DrawInfo(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Focus &focus)
{
    for (int i = 0; i < static_cast<int>(state.heroes.size()); i++)
    {
        if (!state.heroes[i].dead)
        {
            DrawActorInfo(assets, state.heroes[i], GetActorSpot(state, battle, GetHeroActor(i)), heroBarWidth, battle.GetPlayer().heroes[i].maxHp);
            DrawHeroWeakMark(state, battle, i, GetActorSpot(state, battle, GetHeroActor(i)));
        }
    }
    float width = battle.GetEnemySlots() >= crowdSize ? crowdBarWidth : barWidth;
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        if (!state.enemies[i].dead)
        {
            DrawActorInfo(assets, state.enemies[i], GetActorSpot(state, battle, i), width, state.enemies[i].maxHp);
            DrawWeakMark(state, battle, i, GetActorSpot(state, battle, i), width, focus);
            if (!IsPlayingBack(state))
            {
                DrawTraitPlate(battle, assets, i, GetActorSpot(state, battle, i));
            }
        }
    }
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        DrawEnemyIntent(state, battle, assets, i, focus);
    }
}

static bool IsInArea(const BattleScreenState &state, int actor)
{
    return state.area != AreaStyle::None && !IsHero(actor) && (actor == state.duelEnemy || state.enemies[actor].inArea);
}

static float GetTextSize(const BattleScreenState &state, int actor, float width)
{
    if (IsInArea(state, actor))
    {
        return areaDamageText;
    }
    return width > longestText ? longDamageText : damageText;
}

static float GetTextX(const BattleScreenState &state, const Battle &battle, int actor, float x, float width)
{
    if (state.duelHero == noActor || state.area != AreaStyle::None || (actor != state.duelHero && actor != state.duelEnemy))
    {
        return x;
    }
    float middle = (GetActorSpot(state, battle, state.duelHero).x + GetActorSpot(state, battle, state.duelEnemy).x) / 2.0f;
    float room = textApart + width / 2.0f;
    return actor == state.duelHero ? std::min(x, middle - room) : std::max(x, middle + room);
}

static void DrawFloatingTexts(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    for (const FloatingText &text : state.texts)
    {
        Vector2 feet = GetActorSpot(state, battle, text.actor);
        float width = MeasureTextEx(assets.font, text.text.c_str(), damageText, 0.0f).x;
        DrawTextOutlined(assets.font, text.text.c_str(), {GetTextX(state, battle, text.actor, feet.x, std::min(width, longestText)), feet.y - text.height}, GetTextSize(state, text.actor, width), text.color);
    }
}

static bool IsAnyUnanswered(const Battle &battle)
{
    for (int enemy = 0; enemy < static_cast<int>(battle.GetEnemies().size()); enemy++)
    {
        int count = battle.IsEnemyAlive(enemy) ? CountSkills(battle.GetEnemies()[enemy]) : 0;
        for (int slot = 0; slot < count; slot++)
        {
            if (IsUnanswered(battle, enemy, slot))
            {
                return true;
            }
        }
    }
    return false;
}

static void DrawHint(const Battle &battle, const Assets &assets)
{
    int planned = 0;
    for (int i = 0; i < battle.GetHeroCount(); i++)
    {
        planned += battle.HasPlan(i) ? 1 : 0;
    }
    const char *hint = "Click a skill, then an enemy skill. Hold a skill to defend";
    if (planned > 0)
    {
        hint = "Plan the other heroes, or press End Turn";
    }
    if (planned > 0 && planned >= battle.CountHeroesAlive())
    {
        hint = IsAnyUnanswered(battle) ? "Ready. Red frames: nobody stops those attacks" : "Everyone is ready: press End Turn";
    }
    if (GetFaceUnderMouse(battle) != -1)
    {
        hint = "Hold the emblem to choose a special skill";
    }
    else if (GetHeroUnderMouse(battle) != -1 || GetEnemyUnderMouse(battle) != -1)
    {
        hint = "Hold the mouse to read about this fighter";
    }
    DrawTextOutlined(assets.font, hint, {screenWidth / 2.0f, hintY}, hintText, planned > 0 ? goldColor : peachColor);
}

static void DrawHeroSpeech(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (IsClashing(state) || state.lineTime <= 0.0f || state.talker >= static_cast<int>(state.heroes.size()) || state.heroes[state.talker].dead)
    {
        return;
    }
    int hero = GetHeroActor(state.talker);
    Vector2 feet = GetActorSpot(state, battle, hero);
    float headY = feet.y - heroSpeechAbove - GetActorSprites(state, battle, assets, hero).headLift;
    if (hero == state.duelHero && GetActorSpot(state, battle, state.duelEnemy).x - feet.x < speechRoom)
    {
        DrawSpeech(assets, state.heroLine.c_str(), {feet.x - heroSpeechRight, headY - speechLift}, true);
        return;
    }
    DrawSpeech(assets, state.heroLine.c_str(), {feet.x + heroSpeechRight, headY}, false);
}

static void DrawAutoButton(const BattleScreenState &state, const Assets &assets)
{
    Rectangle rect = GetAutoButton();
    bool locked = IsPlayingBack(state);
    bool hovered = !locked && UpdateHover(assets, rect) > 0.0f;
    bool held = hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    DrawBox(hovered && !held ? assets.hallTileLit : assets.hallTile, rect, locked ? unplayableTint : WHITE);
    DrawIcon(assets.autoIcon, {rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f}, autoScale, locked ? unplayableTint : WHITE);
    if (hovered)
    {
        DrawPlated(assets, "Auto (A): picks for the whole team", {rect.x + rect.width / 2.0f, rect.y - autoTextUp}, hintText, goldColor);
    }
}

static void DrawTurnSigns(const BattleScreenState &state, const Assets &assets)
{
    if (IsPlayingBack(state))
    {
        DrawLockedButton(assets, GetEndTurnButton(), "End Turn");
        return;
    }
    DrawButton(assets, GetEndTurnButton(), "End Turn", true);
}

static void DrawHud(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Focus &focus)
{
    DrawFireflies(assets);
    DrawDashboard(state, battle, assets, focus);
    DrawTurnSigns(state, assets);
    DrawAutoButton(state, assets);
}

void DrawBattleScreen(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    Camera2D camera = GetBattleCamera(state);
    BeginMode2D(camera);
    DrawStageScene(state.scene);
    EndMode2D();
    DrawStageBar();
    if (!state.rushing)
    {
        DrawTextOutlined(assets.font, TextFormat(Tr("Turn %d"), state.turn), {screenWidth / 2.0f, turnLabelY}, hintText, peachColor);
    }
    if (!state.rushing && battle.GetRule() != BattleRule::None)
    {
        DrawTextOutlined(assets.font, GetBattleRuleText(battle.GetRule()), {screenWidth / 2.0f, ruleLabelY}, ruleText, goldColor);
    }

    Focus focus = GetFocus(state, battle, assets);
    BeginMode2D(camera);
    DrawAreaGround(state, assets);
    DrawActors(state, battle, assets);
    DrawArcs(state, battle, assets, focus);
    DrawInfo(state, battle, assets, focus);
    if (state.finished)
    {
        DrawFloatingTexts(state, battle, assets);
        EndMode2D();
        bool won = battle.GetResult() == BattleResult::Won;
        DrawScreenShade(120);
        DrawHud(state, battle, assets, focus);
        DrawHeading(assets.titleFont, won ? "Victory" : "Defeat", {screenWidth / 2.0f, resultY}, bannerText, won ? goldColor : redColor);
        DrawButton(assets, GetContinueButton(), "Continue", true);
        return;
    }

    DrawPlan(state, battle, assets, focus);
    DrawAreaShow(state, assets);
    DrawImpacts(state, battle, assets);
    DrawClash(state, battle, assets);
    DrawHeroSpeech(state, battle, assets);
    DrawFloatingTexts(state, battle, assets);
    EndMode2D();
    DrawHud(state, battle, assets, focus);
    DrawMatch(state, battle, assets, focus);
    if (!IsPlayingBack(state) && !IsChoosingSpecial(state) && focus.enemy == -1 && focus.hero == -1)
    {
        DrawHint(battle, assets);
    }
    DrawActorInfoPanel(state, battle, assets);
    DrawDraggedSkill(state, assets, focus);
    DrawSpecials(state, battle, assets);
}
