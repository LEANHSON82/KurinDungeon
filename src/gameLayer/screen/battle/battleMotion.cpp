#include "battleMotion.h"
#include <algorithm>
#include <cmath>
#include "battleLayout.h"
#include "battlePlayback.h"
#include "clashView.h"
#include "shotMotion.h"

const float clashGap = 84.0f;
const float heroHome = 760.0f;
const float enemyHome = 1184.0f;
const float heroCrowd = 706.0f;
const float enemyCrowd = 1214.0f;
const float heroSqueeze = 0.61f;
const float enemySqueeze = 0.57f;
const float fewSqueeze = 0.85f;
const int fewActors = 3;
const float swayWidth = 12.0f;
const float swaySpeed = 2.4f;
const float dashReach = 150.0f;
const float runRate = 8.0f;
const float runRateStep = 1.4f;
const float longestStep = 0.05f;
const float runningSpeed = 160.0f;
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

bool IsRunning(const ActorView &actor)
{
    return !actor.dead && std::abs(actor.speed.x) + std::abs(actor.speed.y) > runningSpeed;
}

void StartDash(BattleScreenState &state, int actor, int target, float time)
{
    state.dashActor = actor;
    state.dashTarget = target;
    state.dashTime = time;
}

static Vector2 GetCrowdSpot(const Battle &battle, int actor)
{
    Vector2 home = GetActorFeet(battle, actor);
    float sway = std::sin(static_cast<float>(GetTime()) * swaySpeed + actor * 1.7f) * swayWidth;
    if (IsHero(actor))
    {
        return {heroCrowd - (heroHome - home.x) * heroSqueeze + sway, home.y};
    }
    float squeeze = battle.GetEnemySlots() <= fewActors ? fewSqueeze : enemySqueeze;
    return {enemyCrowd + (home.x - enemyHome) * squeeze + sway, home.y};
}

static bool ShootsInClash(const BattleScreenState &state, const Battle &battle, int actor)
{
    if (state.clashMode != ClashMode::Both && IsHero(actor) != (state.clashMode == ClashMode::HeroAttacks))
    {
        return false;
    }
    bool aims = IsHero(actor) || state.clashMode == ClashMode::EnemyAttacks;
    return aims && GetActorShot(state, battle, actor) != ShotId::None;
}

static Vector2 GetGoal(const BattleScreenState &state, const Battle &battle, const Assets &assets, int actor)
{
    if (!state.rushing)
    {
        return GetActorFeet(battle, actor);
    }
    bool clashing = IsClashing(state) && state.clashPull > 0.0f && (actor == state.clashHero || actor == state.clashEnemy);
    if (clashing && !ShootsInClash(state, battle, actor))
    {
        float room = std::min(widestGiant, GetActorSprites(battle, assets, actor).headLift * giantRoom);
        return {clashCenter.x + (IsHero(actor) ? -clashGap : clashGap + room), clashCenter.y};
    }
    if (actor == state.dashActor && state.dashTime > 0.0f)
    {
        Vector2 target = GetActorSpot(state, battle, state.dashTarget);
        return {target.x + (IsHero(actor) ? -dashReach : dashReach), target.y + 1.0f};
    }
    return GetCrowdSpot(battle, actor);
}

static void MoveActor(BattleScreenState &state, const Battle &battle, const Assets &assets, ActorView &view, int actor, float deltaTime)
{
    if (!view.placed)
    {
        view.spot = GetGoal(state, battle, assets, actor);
        view.placed = true;
        return;
    }
    if (view.dead && !state.rushing)
    {
        view.speed = {0.0f, 0.0f};
        return;
    }
    Vector2 goal = GetGoal(state, battle, assets, actor);
    float rate = runRate + std::abs(actor) % 3 * runRateStep;
    float part = std::min(1.0f, rate * std::min(deltaTime, longestStep));
    Vector2 step{(goal.x - view.spot.x) * part, (goal.y - view.spot.y) * part};
    view.spot = {view.spot.x + step.x, view.spot.y + step.y};
    if (deltaTime > 0.0f)
    {
        view.speed = {step.x / deltaTime, step.y / deltaTime};
    }
}

void UpdateMotion(BattleScreenState &state, const Battle &battle, const Assets &assets, float deltaTime)
{
    state.dashTime = std::max(0.0f, state.dashTime - deltaTime);
    for (int i = 0; i < static_cast<int>(state.heroes.size()); i++)
    {
        MoveActor(state, battle, assets, state.heroes[i], GetHeroActor(i), deltaTime);
    }
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        MoveActor(state, battle, assets, state.enemies[i], i, deltaTime);
    }
}
