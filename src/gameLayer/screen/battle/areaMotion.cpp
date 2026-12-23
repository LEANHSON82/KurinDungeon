#include "areaMotion.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "battleMotion.h"

const float spinStart = 0.15f;
const float spinSpeed = 1150.0f;
const float spinPast = 110.0f;
const float dashSide = 75.0f;
const float spinTurn = 0.14f;
const float spinReach = 60.0f;
const float spinEdge = 1780.0f;
const float showTail = 0.7f;

void StopArea(BattleScreenState &state)
{
    state.show = AreaShow{};
}

bool IsAreaHit(const BattleScreenState &state, const BattleEvent &event)
{
    return state.area != AreaStyle::None && event.type == BattleEventType::Damage && event.source == state.duelHero && !IsHero(event.target);
}

float GetAreaWait(const BattleScreenState &state, int enemy)
{
    if (enemy >= static_cast<int>(state.show.hits.size()))
    {
        return 0.0f;
    }
    return state.show.hits[enemy] - state.show.time;
}

static int GetDashLeg(const AreaShow &show)
{
    return static_cast<int>((show.time - dashStart) / (dashLeg + dashRest));
}

static float GetHitTime(const AreaShow &show, AreaStyle style, int order, Vector2 spot)
{
    switch (style)
    {
    case AreaStyle::Spin:
        return spinStart + std::max(0.0f, std::abs(spot.x - show.from.x) - spinReach) / spinSpeed;
    case AreaStyle::Dash:
        return dashStart + order * (dashLeg + dashRest) + dashLeg;
    case AreaStyle::Flames:
        return sweepStart + order * flameStep + shotFrame * 3.0f;
    case AreaStyle::Rain:
        return rainStart + order * rainStep + shotFrame * 3.0f;
    case AreaStyle::Throw:
        return throwTime + std::abs(spot.x - show.center.x) / burstSpeed;
    case AreaStyle::Rise:
        return pillarTime + order * pillarStep;
    case AreaStyle::Rings:
        return ringStart + (spot.x - show.from.x) / ringSpeed;
    case AreaStyle::Notes:
        return noteStart + order * noteStep + noteFall;
    default:
        return sweepStart + (spot.x - show.from.x) / sweepSpeed;
    }
}

static void AddPath(AreaShow &show, AreaStyle style, float last)
{
    show.path.push_back(show.from);
    if (style == AreaStyle::Spin)
    {
        float past = last > show.from.x ? spinPast : -spinPast;
        show.path.push_back({std::min(last + past, spinEdge), show.center.y});
    }
    if (style == AreaStyle::Dash)
    {
        for (const Vector2 &spot : show.spots)
        {
            show.path.push_back({spot.x - dashSide, spot.y + 1.0f});
        }
    }
}

void StartArea(BattleScreenState &state, const Battle &battle)
{
    StopArea(state);
    AreaShow &show = state.show;
    std::vector<std::pair<float, int>> order;
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        if (!state.enemies[i].dead)
        {
            order.push_back({GetActorSpot(state, battle, i).x, i});
        }
    }
    std::sort(order.begin(), order.end());
    show.time = 0.0f;
    show.from = GetActorSpot(state, battle, state.duelHero);
    if (!order.empty() && show.from.x > (order.front().first + order.back().first) / 2.0f)
    {
        std::reverse(order.begin(), order.end());
    }
    show.hits.assign(state.enemies.size(), 0.0f);
    for (const std::pair<float, int> &place : order)
    {
        Vector2 spot = GetActorSpot(state, battle, place.second);
        show.spots.push_back(spot);
        show.center.x += spot.x / static_cast<float>(order.size());
        show.center.y += spot.y / static_cast<float>(order.size());
    }
    for (int i = 0; i < static_cast<int>(order.size()); i++)
    {
        float time = GetHitTime(show, state.area, i, show.spots[i]);
        show.hits[order[i].second] = time;
        show.length = std::max(show.length, time + showTail);
    }
    if (!order.empty())
    {
        AddPath(show, state.area, order.back().first);
    }
}

static Vector2 GetPathSpot(const BattleScreenState &state)
{
    const AreaShow &show = state.show;
    if (state.area == AreaStyle::Spin)
    {
        float part = std::clamp((show.time - spinStart) * spinSpeed / std::abs(show.path[1].x - show.from.x), 0.0f, 1.0f);
        float down = std::min(1.0f, part * 4.0f);
        return {show.from.x + (show.path[1].x - show.from.x) * part, show.from.y + (show.center.y - show.from.y) * down};
    }
    int last = static_cast<int>(show.path.size()) - 1;
    int leg = GetDashLeg(show);
    if (show.time < dashStart)
    {
        return show.from;
    }
    if (leg >= last)
    {
        return show.path[last];
    }
    float part = std::min(1.0f, (show.time - dashStart - leg * (dashLeg + dashRest)) / dashLeg);
    float smooth = part * part * (3.0f - 2.0f * part);
    Vector2 from = show.path[leg];
    Vector2 to = show.path[leg + 1];
    return {from.x + (to.x - from.x) * smooth, from.y + (to.y - from.y) * smooth};
}

static void KeepSwinging(BattleScreenState &state, ActorView &hero)
{
    const AreaShow &show = state.show;
    float end = show.length - showTail;
    if (hero.animation == AnimationType::Idle && show.time < end)
    {
        hero.animation = AnimationType::Attack;
        hero.time = state.area == AreaStyle::Spin ? spinTurn : 0.0f;
    }
}

static void LeaveEnemies(BattleScreenState &state)
{
    const AreaShow &show = state.show;
    if (show.path.size() > 1 && show.from.x < state.duelHeroX)
    {
        state.duelHeroX = show.from.x;
        state.duelY = show.from.y;
    }
}

void UpdateArea(BattleScreenState &state, float deltaTime)
{
    AreaShow &show = state.show;
    if (show.time < 0.0f)
    {
        return;
    }
    show.time += deltaTime;
    if (show.time > show.length)
    {
        show.time = show.length;
        LeaveEnemies(state);
        return;
    }
    if (state.duelHero == noActor || show.path.size() < 2)
    {
        return;
    }
    ActorView &hero = state.heroes[GetHeroIndex(state.duelHero)];
    hero.spot = GetPathSpot(state);
    hero.speed = {0.0f, 0.0f};
    state.duelHeroX = hero.spot.x;
    state.duelY = hero.spot.y;
    KeepSwinging(state, hero);
}
