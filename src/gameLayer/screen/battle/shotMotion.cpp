#include "shotMotion.h"
#include <algorithm>
#include "battleMotion.h"
#include "characters/characterDatabase.h"
#include "combat/shots/shotDatabase.h"
#include "screen/ui/image.h"

const float shotFrameTime = 0.1f;
const float shotStart = 60.0f;
const float beamHeadPart = 0.2f;

ShotId GetActorShot(const BattleScreenState &state, const Battle &battle, int actor)
{
    if (IsHero(actor))
    {
        return GetCharacter(battle.GetPlayer().heroes[GetHeroIndex(actor)].character).shot;
    }
    return state.enemies[actor].intent.shot;
}

bool IsShotEvent(const BattleScreenState &state, const Battle &battle, const BattleEvent &event)
{
    if (event.quiet || GetActorShot(state, battle, event.source) == ShotId::None)
    {
        return false;
    }
    switch (event.type)
    {
    case BattleEventType::Damage:
    case BattleEventType::Summon:
        return true;
    case BattleEventType::Status:
        return event.source != event.target;
    case BattleEventType::Heal:
        return !IsHero(event.source);
    default:
        return false;
    }
}

float GetShotHitTime(const Shot &shot)
{
    return shot.path == ShotPath::Fly ? flightTime : shot.hitFrame * shotFrameTime;
}

static bool IsShotAt(const std::vector<FlyingShot> &shots, int target)
{
    for (const FlyingShot &shot : shots)
    {
        if (shot.target == target)
        {
            return true;
        }
    }
    return false;
}

static bool StartsNewDie(const BattleEvent &event)
{
    return event.type == BattleEventType::CardStart || event.type == BattleEventType::SkillStart || event.type == BattleEventType::Clash || event.type == BattleEventType::Guard;
}

void LaunchShots(BattleScreenState &state, const Battle &battle)
{
    int shooter = state.pending.front().source;
    ShotId id = GetActorShot(state, battle, shooter);
    std::vector<FlyingShot> launched;
    for (const BattleEvent &event : state.pending)
    {
        if (StartsNewDie(event))
        {
            break;
        }
        if (event.source != shooter || !IsShotEvent(state, battle, event))
        {
            continue;
        }
        bool alreadyShot = IsShotAt(launched, event.target);
        if (alreadyShot && event.type == BattleEventType::Damage)
        {
            break;
        }
        if (!alreadyShot)
        {
            launched.push_back({id, shooter, event.target, 0.0f, 1.0f});
        }
    }
    state.shots.insert(state.shots.end(), launched.begin(), launched.end());
}

void LaunchClashShot(BattleScreenState &state, const Battle &battle, int shooter, int target, float reach)
{
    ShotId id = GetActorShot(state, battle, shooter);
    if (reach < 1.0f && GetShot(id).path != ShotPath::Fly)
    {
        return;
    }
    state.shots.push_back({id, shooter, target, 0.0f, reach});
}

static float GetShotLength(const Shot &shot, const SpriteSheet &sheet)
{
    return GetShotHitTime(shot) + (sheet.frameCount - shot.hitFrame) * shotFrameTime;
}

void UpdateShots(BattleScreenState &state, const Assets &assets, float deltaTime)
{
    std::vector<FlyingShot> left;
    for (FlyingShot shot : state.shots)
    {
        shot.time += deltaTime;
        if (shot.time < GetShotLength(GetShot(shot.id), assets.shots[static_cast<int>(shot.id)]))
        {
            left.push_back(shot);
        }
    }
    state.shots = left;
}

static int GetShotFrame(const Shot &shot, float time)
{
    float hitTime = GetShotHitTime(shot);
    if (time < hitTime)
    {
        return static_cast<int>(time / shotFrameTime) % shot.hitFrame;
    }
    return shot.hitFrame + static_cast<int>((time - hitTime) / shotFrameTime);
}

static void DrawBeam(const SpriteSheet &sheet, int frame, Vector2 from, Vector2 to)
{
    float frameSize = static_cast<float>(sheet.texture.height);
    float size = frameSize * sheet.scale;
    float head = size * beamHeadPart;
    float length = std::max(head, from.x - to.x);
    float top = from.y - size * feetPart;
    float headFrame = frameSize * beamHeadPart;
    float x = frame * frameSize;
    DrawPart(sheet.texture, {x, 0.0f, -headFrame, frameSize}, {from.x - head, top, head, size}, WHITE);
    DrawPart(sheet.texture, {x + headFrame, 0.0f, headFrame - frameSize, frameSize}, {from.x - length, top, length - head, size}, WHITE);
}

void DrawShots(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    for (const FlyingShot &flying : state.shots)
    {
        const Shot &shot = GetShot(flying.id);
        SpriteSheet sheet = assets.shots[static_cast<int>(flying.id)];
        sheet.scale -= battleShrink;
        bool toLeft = !IsHero(flying.shooter);
        int frame = std::min(GetShotFrame(shot, flying.time), sheet.frameCount - 1);
        Vector2 from = GetActorSpot(state, battle, flying.shooter);
        Vector2 to = GetActorSpot(state, battle, flying.target);
        from.x += toLeft ? -shotStart : shotStart;

        if (shot.path == ShotPath::Beam)
        {
            DrawBeam(sheet, frame, from, to);
            continue;
        }
        if (shot.path == ShotPath::Fly)
        {
            float progress = std::min(1.0f, flying.time / flightTime);
            if (flying.reach < 1.0f && progress >= flying.reach)
            {
                continue;
            }
            to = {from.x + (to.x - from.x) * progress, from.y + (to.y - from.y) * progress};
        }
        DrawSprite(sheet, frame, to, toLeft, WHITE);
    }
}
