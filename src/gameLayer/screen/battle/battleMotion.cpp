#include "battleMotion.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include "battleLayout.h"
#include "battlePlayback.h"
#include "screen/ui/widget.h"

const float fieldLeft = 330.0f;
const float fieldRight = 1580.0f;
const float crowdLeft = 90.0f;
const float crowdRight = 1812.0f;
const float crowdStep = 170.0f;
const float sameRowRoom = 200.0f;
const float otherRowRoom = 110.0f;
const float sameRowHeight = 90.0f;
const float rowSplit = 640.0f;
const float outCost = 20.0f;
const float wrongSideCost = 1200.0f;
const float shortestSpace = 400.0f;
const float openPart = 0.85f;
const float stepPart = 0.7f;
const float touchGap = 168.0f;
const float startExtra = 100.0f;
const float runSpeed = 1800.0f;
const float walkSpeed = 90.0f;
const float homeRunSpeed = 200.0f;
const float runGlide = 0.16f;
const float areaNear = 260.0f;
const float areaFar = 420.0f;
const float longestStep = 0.05f;
const float shadeSpeed = 2.5f;
const float giantRoom = 0.5f;
const float widestGiant = 70.0f;

struct Bystander
{
    int actor;
    float x;
};

static bool StandsBefore(const Bystander &first, const Bystander &second)
{
    return first.x < second.x;
}

const ActorView &GetView(const BattleScreenState &state, int actor)
{
    return IsHero(actor) ? state.heroes[GetHeroIndex(actor)] : state.enemies[actor];
}

ActorView &GetView(BattleScreenState &state, int actor)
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
    state.area = AreaStyle::None;
    state.show = AreaShow{};
    for (ActorView &enemy : state.enemies)
    {
        enemy.inArea = false;
    }
}

static float GetRoom(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy)
{
    return std::min(widestGiant, GetActorSprites(state, battle, assets, enemy).headLift * giantRoom);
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
    float middle = std::clamp(center, fieldLeft + gap / 2.0f, fieldRight - gap / 2.0f);
    state.duelHeroX = middle - gap / 2.0f;
    state.duelEnemyX = middle + gap / 2.0f;
}

static float GetStepGap(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    return std::min(GetRangeGap(state.duelRange), state.duelSpace * stepPart) + GetRoom(state, battle, assets, state.duelEnemy);
}

static float PlaceSide(const std::vector<Bystander> &crowd, int split, float left, float right, std::vector<float> &places)
{
    float cost = 0.0f;
    float limit = left;
    for (int i = split - 1; i >= 0; i--)
    {
        places[i] = std::min(crowd[i].x, limit);
        limit = places[i] - crowdStep;
        cost += crowd[i].x - places[i] + std::max(0.0f, crowdLeft - places[i]) * outCost;
        cost += IsHero(crowd[i].actor) ? 0.0f : wrongSideCost;
    }
    limit = right;
    for (int i = split; i < static_cast<int>(crowd.size()); i++)
    {
        places[i] = std::max(crowd[i].x, limit);
        limit = places[i] + crowdStep;
        cost += places[i] - crowd[i].x + std::max(0.0f, places[i] - crowdRight) * outCost;
        cost += IsHero(crowd[i].actor) ? wrongSideCost : 0.0f;
    }
    return cost;
}

static void MoveRowAside(BattleScreenState &state, const Battle &battle, std::vector<Bystander> &crowd, float left, float right)
{
    std::sort(crowd.begin(), crowd.end(), StandsBefore);
    std::vector<float> places(crowd.size());
    int best = 0;
    float lowest = PlaceSide(crowd, 0, left, right, places);
    for (int split = 1; split <= static_cast<int>(crowd.size()); split++)
    {
        float cost = PlaceSide(crowd, split, left, right, places);
        if (cost < lowest)
        {
            lowest = cost;
            best = split;
        }
    }
    PlaceSide(crowd, best, left, right, places);
    for (int i = 0; i < static_cast<int>(crowd.size()); i++)
    {
        float x = std::clamp(places[i], crowdLeft, crowdRight);
        GetView(state, crowd[i].actor).post = {x, GetActorFeet(battle, crowd[i].actor).y};
    }
}

static void AddBystander(const BattleScreenState &state, const Battle &battle, int actor, bool lowRow, std::vector<Bystander> &crowd)
{
    Vector2 home = GetActorFeet(battle, actor);
    if (!IsDueling(state, actor) && !GetView(state, actor).inArea && !GetView(state, actor).dead && (home.y > rowSplit) == lowRow)
    {
        crowd.push_back({actor, home.x});
    }
}

static void MakeWay(BattleScreenState &state, const Battle &battle, float gap)
{
    float center = (state.duelHeroX + state.duelEnemyX) / 2.0f;
    for (int row = 0; row < 2; row++)
    {
        std::vector<Bystander> crowd;
        for (int i = 0; i < static_cast<int>(state.heroes.size()); i++)
        {
            AddBystander(state, battle, GetHeroActor(i), row == 0, crowd);
        }
        for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
        {
            AddBystander(state, battle, i, row == 0, crowd);
        }
        if (crowd.empty())
        {
            continue;
        }
        float rowY = GetActorFeet(battle, crowd[0].actor).y;
        float room = gap / 2.0f + (std::abs(rowY - state.duelY) < sameRowHeight ? sameRowRoom : otherRowRoom);
        MoveRowAside(state, battle, crowd, state.area == AreaStyle::None ? center - room : state.duelHeroX - sameRowRoom, state.area == AreaStyle::None ? center + room : crowdRight);
    }
}

static void MarkTargets(BattleScreenState &state)
{
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        state.enemies[i].inArea = state.area != AreaStyle::None && i != state.duelEnemy && !state.enemies[i].dead;
    }
}

static void PlaceArea(BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    Vector2 home = GetActorFeet(battle, state.duelEnemy);
    float front = home.x;
    state.areaRight = home.x;
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        if (state.enemies[i].inArea)
        {
            front = std::min(front, GetActorFeet(battle, i).x);
            state.areaRight = std::max(state.areaRight, GetActorFeet(battle, i).x);
        }
    }
    float gap = state.duelRange == DuelRange::Near ? areaNear : areaFar;
    state.duelHeroX = front - gap - GetRoom(state, battle, assets, state.duelEnemy);
    state.duelY = home.y;
    state.duelEnemyX = home.x;
    state.duelEnemyY = home.y;
}

float OpenDuel(BattleScreenState &state, const Battle &battle, const Assets &assets, float lean)
{
    Vector2 hero = GetActorFeet(battle, state.duelHero);
    Vector2 enemy = GetActorFeet(battle, state.duelEnemy);
    state.duelSpace = std::max(shortestSpace, enemy.x - hero.x);
    state.duelY = hero.y + (enemy.y - hero.y) * lean;
    state.duelEnemyY = state.duelY;
    MarkTargets(state);
    float gap = std::min(GetRangeGap(state.duelRange) + startExtra, state.duelSpace * openPart);
    PlaceDuel(state, hero.x + (enemy.x - hero.x) * lean, gap + GetRoom(state, battle, assets, state.duelEnemy));
    if (state.area != AreaStyle::None)
    {
        PlaceArea(state, battle, assets);
    }
    MakeWay(state, battle, GetStepGap(state, battle, assets));
    float heroRun = std::abs(state.duelHeroX - GetActorSpot(state, battle, state.duelHero).x);
    float enemyRun = std::abs(state.duelEnemyX - GetActorSpot(state, battle, state.duelEnemy).x);
    return std::max(heroRun, enemyRun) / runSpeed;
}

void StepBackInDuel(BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (state.area != AreaStyle::None)
    {
        PlaceArea(state, battle, assets);
        return;
    }
    float center = (state.duelHeroX + state.duelEnemyX) / 2.0f;
    float gap = GetStepGap(state, battle, assets);
    PlaceDuel(state, center, gap);
    MakeWay(state, battle, gap);
}

void MeetInDuel(BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    float center = (state.duelHeroX + state.duelEnemyX) / 2.0f;
    PlaceDuel(state, center, touchGap + GetRoom(state, battle, assets, state.duelEnemy));
}

void ReachInDuel(BattleScreenState &state, const Battle &battle, const Assets &assets, int mover)
{
    float gap = touchGap + GetRoom(state, battle, assets, state.duelEnemy);
    if (IsHero(mover))
    {
        state.duelHeroX = state.duelEnemyX - gap;
        return;
    }
    state.duelEnemyX = state.duelHeroX + gap;
    state.duelEnemyY = state.duelY;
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
    bool returns = state.area != AreaStyle::None && actor == state.duelHero;
    if ((IsDueling(state, actor) && !returns) || view.inArea || !IsWalking(view) || GetActorSpot(state, battle, actor).x == 0.0f)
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
        return IsHero(actor) ? Vector2{state.duelHeroX, state.duelY} : Vector2{state.duelEnemyX, state.duelEnemyY};
    }
    const ActorView &view = GetView(state, actor);
    if (view.inArea && state.duelHero != noActor)
    {
        return home;
    }
    return state.duelHero != noActor && view.post.x > 0.0f ? view.post : home;
}

float Glide(float from, float goal, float &speed, float glideTime, float topSpeed, float deltaTime)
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
    view.spot.x = Glide(view.spot.x, goal.x, view.speed.x, runGlide, runSpeed, time);
    view.walked += std::abs(view.speed.x) * time;
    view.spot.y = Glide(view.spot.y, goal.y, view.speed.y, runGlide, runSpeed, time);
}

static bool IsFighting(const BattleScreenState &state, const ActorView &view, int actor)
{
    return view.animation != AnimationType::Idle || view.inArea || IsDueling(state, actor);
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
