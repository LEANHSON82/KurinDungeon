#include "battleCamera.h"
#include <algorithm>
#include "battleMotion.h"
#include "gameConfig.h"

const float groundLine = 790.0f;
const float nearZoom = 1.5f;
const float wideZoom = 1.25f;
const float sideRoom = 420.0f;
const float moveTime = 0.4f;
const float zoomTime = 0.5f;
const float fastestMove = 2200.0f;
const float fastestZoom = 1.2f;
const float awayZoom = 1.01f;

Camera2D GetBattleCamera(const BattleScreenState &state)
{
    float zoom = std::max(1.0f, state.camera.zoom);
    float side = screenWidth / 2.0f / zoom;
    Camera2D camera{};
    camera.offset = {screenWidth / 2.0f, groundLine};
    camera.target.x = std::clamp(state.camera.x, side, screenWidth - side);
    camera.target.y = groundLine;
    camera.zoom = zoom;
    return camera;
}

float GetCameraTop(const BattleScreenState &state)
{
    Camera2D camera = GetBattleCamera(state);
    return camera.target.y - groundLine / camera.zoom;
}

bool IsCameraAway(const BattleScreenState &state)
{
    return state.camera.zoom > awayZoom;
}

void UpdateCamera(BattleScreenState &state, const Battle &battle, float deltaTime)
{
    float x = screenWidth / 2.0f;
    float zoom = 1.0f;
    bool wideHit = state.duelEnemy != noActor && state.enemies[state.duelEnemy].intent.wide;
    if (state.duelHero != noActor && !state.pending.empty() && !wideHit)
    {
        Vector2 hero = GetActorSpot(state, battle, state.duelHero);
        Vector2 enemy = GetActorSpot(state, battle, state.duelEnemy);
        float right = state.area == AreaStyle::None ? enemy.x : state.areaRight;
        float left = state.area == AreaStyle::None ? hero.x : std::min(hero.x, state.duelHeroX);
        if (state.show.time >= 0.0f)
        {
            left = state.show.from.x;
        }
        x = (left + right) / 2.0f;
        bool wide = state.area != AreaStyle::None || state.duelRange != DuelRange::Near;
        zoom = std::clamp(screenWidth / (right - left + sideRoom), 1.0f, wide ? wideZoom : nearZoom);
    }
    BattleCamera &camera = state.camera;
    camera.x = Glide(camera.x, x, camera.speed, moveTime, fastestMove, deltaTime);
    camera.zoom = Glide(camera.zoom, zoom, camera.zoomSpeed, zoomTime, fastestZoom, deltaTime);
}
