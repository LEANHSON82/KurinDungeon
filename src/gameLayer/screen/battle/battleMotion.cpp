#include "battleMotion.h"
#include <algorithm>
#include <cmath>
#include "battleLayout.h"
#include "battlePlayback.h"
#include "screen/ui/widget.h"

const float fieldLeft = 650.0f;
const float fieldRight = 1270.0f;
const float heroEdge = 90.0f;
const float heroHome = 140.0f;
const float enemyEdge = 1812.0f;
const float enemyHome = 1812.0f;
const float lineSqueeze = 0.6f;
const float touchGap = 168.0f;
const float startExtra = 100.0f;
const float topSpeed = 1500.0f;
const float walkSpeed = 90.0f;
const float homeRunSpeed = 200.0f;
const float glideTime = 0.16f;
const float longestStep = 0.05f;
const float shadeSpeed = 2.5f;
const float giantRoom = 0.5f;
const float widestGiant = 70.0f;

static const ActorView &GetView(const BattleScreenState &state, int actor)
{
    return IsHero(actor) ? state.heroes[GetHeroIndex(actor)] : state.enemies[actor];
}

Vector2 GetActorSpot(const BattleScreenState &state, const Battle &battle, int actor)
{
    const ActorView &view = GetView(state, actor);
    return view.placed ? view.spot : GetActorFeet(battle, actor);
}

static bool IsDueling(const BattleScreenState &state, int actor)
{
    return state.duelEnemy != noActor && (actor == state.duelHero || actor == state.duelEnemy);
}

void StopDuel(BattleScreenState &state)
{
    state.duelHero = noActor;
    state.duelEnemy = noActor;
}

static float GetRoom(const Battle &battle, const Assets &assets, int enemy)
{
    return std::min(widestGiant, GetActorSprites(battle, assets, enemy).headLift * giantRoom);
}

static float GetRangeGap(DuelRange range)
{
    switch (range)
    {
    case DuelRange::Far:
        return 500.0f;
    case DuelRange::Middle:
        return 390.0f;
    default:
        return 280.0f;
    }
}

static void PlaceDuel(BattleScreenState &state, float center, float gap)
{
    float middle = (fieldLeft + fieldRight) / 2.0f;
    if (gap < fieldRight - fieldLeft)
    {
        middle = std::clamp(center, fieldLeft + gap / 2.0f, fieldRight - gap / 2.0f);
    }
    state.duelHeroX = middle - gap / 2.0f;
    state.duelEnemyX = middle + gap / 2.0f;
}

void OpenDuel(BattleScreenState &state, const Battle &battle, const Assets &assets, float lean)
{
    Vector2 hero = GetActorFeet(battle, state.duelHero);
    Vector2 enemy = GetActorFeet(battle, state.duelEnemy);
    float center = hero.x + (enemy.x - hero.x) * lean;
    state.duelY = (hero.y + enemy.y) / 2.0f;
    PlaceDuel(state, center, GetRangeGap(state.duelRange) + startExtra + GetRoom(battle, assets, state.duelEnemy));
}

void StepBackInDuel(BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    float center = (state.duelHeroX + state.duelEnemyX) / 2.0f;
    PlaceDuel(state, center, GetRangeGap(state.duelRange) + GetRoom(battle, assets, state.duelEnemy));
}

void MeetInDuel(BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    float center = (state.duelHeroX + state.duelEnemyX) / 2.0f;
    PlaceDuel(state, center, touchGap + GetRoom(battle, assets, state.duelEnemy));
}

void ReachInDuel(BattleScreenState &state, const Battle &battle, const Assets &assets, int mover)
{
    float gap = touchGap + GetRoom(battle, assets, state.duelEnemy);
    if (IsHero(mover))
    {
        state.duelHeroX = state.duelEnemyX - gap;
        return;
    }
    state.duelEnemyX = state.duelHeroX + gap;
}

void PushInDuel(BattleScreenState &state, int loser, float distance)
{
    if (loser == state.duelHero)
    {
        state.duelHeroX -= distance;
    }
    if (loser == state.duelEnemy)
    {
        state.duelEnemyX += distance;
    }
}

bool IsWalking(const ActorView &actor)
{
    return actor.animation == AnimationType::Idle && !actor.dead && std::abs(actor.speed.x) > walkSpeed;
}

bool IsRunningHome(const BattleScreenState &state, const Battle &battle, int actor)
{
    const ActorView &view = GetView(state, actor);
    if (IsDueling(state, actor) || !IsWalking(view) || GetActorSpot(state, battle, actor).x == 0.0f)
    {
        return false;
    }
    return IsHero(actor) ? view.speed.x < -homeRunSpeed : view.speed.x > homeRunSpeed;
}

static Vector2 GetGoal(const BattleScreenState &state, const Battle &battle, int actor)
{
    Vector2 home = GetActorFeet(battle, actor);
    if (!state.rushing)
    {
        return home;
    }
    if (IsDueling(state, actor))
    {
        return {IsHero(actor) ? state.duelHeroX : state.duelEnemyX, state.duelY};
    }
    if (IsHero(actor))
    {
        return {heroEdge + (home.x - heroHome) * lineSqueeze, home.y};
    }
    return {enemyEdge - (enemyHome - home.x) * lineSqueeze, home.y};
}

static float Glide(float from, float goal, float &speed, float deltaTime)
{
    float pull = 2.0f / glideTime;
    float step = pull * deltaTime;
    float slow = 1.0f / (1.0f + step + 0.48f * step * step + 0.235f * step * step * step);
    float gap = std::clamp(from - goal, -topSpeed * glideTime, topSpeed * glideTime);
    goal = from - gap;
    float push = (speed + pull * gap) * deltaTime;
    speed = (speed - pull * push) * slow;
    return goal + (gap + push) * slow;
}

static void MoveActor(BattleScreenState &state, const Battle &battle, ActorView &view, int actor, float deltaTime)
{
    if (!view.placed)
    {
        view.spot = GetGoal(state, battle, actor);
        view.placed = true;
        return;
    }
    if (view.dead)
    {
        view.speed = {0.0f, 0.0f};
        return;
    }
    Vector2 goal = GetGoal(state, battle, actor);
    float time = std::min(deltaTime, longestStep);
    view.spot.x = Glide(view.spot.x, goal.x, view.speed.x, time);
    view.walked += std::abs(view.speed.x) * time;
    view.spot.y = Glide(view.spot.y, goal.y, view.speed.y, time);
}

static bool IsFighting(const BattleScreenState &state, const ActorView &view, int actor)
{
    return view.animation != AnimationType::Idle || IsDueling(state, actor);
}

static void ShadeActor(const BattleScreenState &state, ActorView &view, int actor, float deltaTime)
{
    bool waits = state.rushing && !IsFighting(state, view, actor);
    view.shade = MoveToward(view.shade, waits ? 1.0f : 0.0f, shadeSpeed * deltaTime);
}

void UpdateMotion(BattleScreenState &state, const Battle &battle, float deltaTime)
{
    for (int i = 0; i < static_cast<int>(state.heroes.size()); i++)
    {
        MoveActor(state, battle, state.heroes[i], GetHeroActor(i), deltaTime);
        ShadeActor(state, state.heroes[i], GetHeroActor(i), deltaTime);
    }
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        MoveActor(state, battle, state.enemies[i], i, deltaTime);
        ShadeActor(state, state.enemies[i], i, deltaTime);
    }
}
