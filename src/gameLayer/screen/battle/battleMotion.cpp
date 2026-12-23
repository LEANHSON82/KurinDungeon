#include "battleMotion.h"
#include <algorithm>
#include <cmath>
#include "battleLayout.h"
#include "battlePlayback.h"
#include "clashView.h"
#include "shotMotion.h"
#include "screen/ui/widget.h"

const float clashGap = 84.0f;
const float heroHome = 716.0f;
const float enemyHome = 1236.0f;
const float heroCrowd = 690.0f;
const float enemyCrowd = 1244.0f;
const float heroSqueeze = 0.87f;
const float enemySqueeze = 0.87f;
const float fewSqueeze = 0.9f;
const int fewActors = 3;
const float dashReach = 150.0f;
const float glideTime = 0.24f;
const float longestStep = 0.05f;
const float highestLift = 10.0f;
const float liftPart = 0.012f;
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

float GetStepLift(const ActorView &actor)
{
    return actor.dead ? 0.0f : std::min(highestLift, std::abs(actor.speed.x) * liftPart);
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
    if (IsHero(actor))
    {
        return {heroCrowd - (heroHome - home.x) * heroSqueeze, home.y};
    }
    float squeeze = battle.GetEnemySlots() <= fewActors ? fewSqueeze : enemySqueeze;
    return {enemyCrowd + (home.x - enemyHome) * squeeze, home.y};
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

static float Glide(float from, float goal, float &speed, float deltaTime)
{
    float pull = 2.0f / glideTime;
    float step = pull * deltaTime;
    float slow = 1.0f / (1.0f + step + 0.48f * step * step + 0.235f * step * step * step);
    float gap = from - goal;
    float push = (speed + pull * gap) * deltaTime;
    speed = (speed - pull * push) * slow;
    return goal + (gap + push) * slow;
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
    float time = std::min(deltaTime, longestStep);
    view.spot.x = Glide(view.spot.x, goal.x, view.speed.x, time);
    view.spot.y = Glide(view.spot.y, goal.y, view.speed.y, time);
}

static bool IsFighting(const BattleScreenState &state, const ActorView &view, int actor)
{
    if (view.animation != AnimationType::Idle)
    {
        return true;
    }
    if (IsClashing(state))
    {
        return actor == state.clashHero || actor == state.clashEnemy;
    }
    return state.dashTime > 0.0f && (actor == state.dashActor || actor == state.dashTarget);
}

static void ShadeActor(const BattleScreenState &state, ActorView &view, int actor, float deltaTime)
{
    bool waits = state.rushing && !IsFighting(state, view, actor);
    view.shade = MoveToward(view.shade, waits ? 1.0f : 0.0f, shadeSpeed * deltaTime);
}

void UpdateMotion(BattleScreenState &state, const Battle &battle, const Assets &assets, float deltaTime)
{
    state.dashTime = std::max(0.0f, state.dashTime - deltaTime);
    for (int i = 0; i < static_cast<int>(state.heroes.size()); i++)
    {
        MoveActor(state, battle, assets, state.heroes[i], GetHeroActor(i), deltaTime);
        ShadeActor(state, state.heroes[i], GetHeroActor(i), deltaTime);
    }
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        MoveActor(state, battle, assets, state.enemies[i], i, deltaTime);
        ShadeActor(state, state.enemies[i], i, deltaTime);
    }
}
