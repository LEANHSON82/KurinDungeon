#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <raylib.h>
#include "language/language.h"
#include "mapScreen.h"
#include "gameConfig.h"
#include "combat/enemies/enemyDatabase.h"
#include "run/runRules.h"
#include "screen/hallView.h"
#include "screen/relicView.h"
#include "screen/ui/healthBar.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float floorGap = 430.0f;
const float gateGap = 60.0f;
const float columnGap = 208.0f;
const float walkerX = 260.0f;
const float mapCenterY = 556.0f;
const float mapMargin = 140.0f;
const float tileSize = 132.0f;
const Vector2 gateArea{294.0f, 294.0f};
const float iconLift = 9.0f;
const float gateIconDrop = 24.0f;
const float gateIconScale = 6.0f;
const float gateReach = 120.0f;
const float labelDrop = 96.0f;
const float gateLabelDrop = 176.0f;
const float walkerDrop = 45.0f;
const float pathGap = 12.0f;
const float pathThick = 9.0f;
const float openPathThick = 15.0f;
const float pathEdge = 3.0f;
const float lookStep = 1.0f;
const float cameraSpeed = 6.0f;
const float cameraStop = 0.004f;

const float stripY = 1006.0f;
const float stripPitch = 42.0f;
const float stripSquare = 24.0f;
const float stripEdge = 3.0f;
const float stripBossScale = 3.0f;
const float lookHintY = 1050.0f;

const Vector2 heartCenter{56.0f, 60.0f};
const float heartScale = 5.0f;
const Vector2 healthCenter{220.0f, 58.0f};
const float healthWidth = 252.0f;
const float healthHeight = 48.0f;
const Vector2 goldCenter{450.0f, 58.0f};
const float towerLabelY = 72.0f;
const float roomIconScale = 5.0f;

const Color clearedTint{115, 115, 118, 255};
const Color laterTint{196, 188, 192, 255};
const Color pathColor{132, 116, 126, 255};

static int GetLastLook(const DungeonMap &map, int currentRoom)
{
    return std::max(0, map.GetFloorCount() - 1 - map.GetRoom(currentRoom).floor);
}

static float GetFloorX(const MapScreenState &view, int floor)
{
    return walkerX + (static_cast<float>(floor) - view.camera) * floorGap;
}

static Vector2 GetRoomPosition(const MapScreenState &view, const Room &room)
{
    float x = GetFloorX(view, room.floor);
    if (!room.IsOnGrid())
    {
        return {x + (room.type == RoomType::Boss ? gateGap : 0.0f), mapCenterY};
    }
    return {x, mapCenterY + (room.column - (mapColumns - 1) / 2.0f) * columnGap};
}

static std::vector<bool> GetRoomsAhead(const DungeonMap &map, int currentRoom)
{
    std::vector<bool> ahead(map.GetRoomCount(), false);
    std::vector<int> open{currentRoom};
    ahead[currentRoom] = true;
    while (!open.empty())
    {
        int room = open.back();
        open.pop_back();
        for (int next : map.GetRoom(room).next)
        {
            if (!ahead[next])
            {
                ahead[next] = true;
                open.push_back(next);
            }
        }
    }
    return ahead;
}

static Rectangle GetRoomRect(const Room &room, Vector2 position)
{
    Vector2 size = room.type == RoomType::Boss ? gateArea : Vector2{tileSize, tileSize};
    return {position.x - size.x / 2.0f, position.y - size.y / 2.0f, size.x, size.y};
}

static int GetRoomAtMouse(const MapScreenState &view, const DungeonMap &map, int currentRoom)
{
    std::vector<bool> ahead = GetRoomsAhead(map, currentRoom);
    for (int id = 0; id < map.GetRoomCount(); id++)
    {
        const Room &room = map.GetRoom(id);
        if (ahead[id] && IsHovered(GetRoomRect(room, GetRoomPosition(view, room))))
        {
            return id;
        }
    }
    return -1;
}

void OpenMapView(MapScreenState &view, const DungeonMap &map, int currentRoom)
{
    view.look = 0.0f;
    view.camera = static_cast<float>(map.GetRoom(currentRoom).floor);
}

static void MoveCamera(MapScreenState &view, const DungeonMap &map, int currentRoom, float deltaTime)
{
    float wheel = -GetMouseWheelMove();
    if (IsKeyPressed(KEY_RIGHT) || wheel > 0.0f)
    {
        view.look += lookStep;
    }
    if (IsKeyPressed(KEY_LEFT) || wheel < 0.0f)
    {
        view.look -= lookStep;
    }
    view.look = std::clamp(view.look, 0.0f, static_cast<float>(GetLastLook(map, currentRoom)));
    float goal = static_cast<float>(map.GetRoom(currentRoom).floor) + view.look;
    view.camera += (goal - view.camera) * std::min(1.0f, deltaTime * cameraSpeed);
    if (std::abs(goal - view.camera) < cameraStop)
    {
        view.camera = goal;
    }
    view.moving = view.camera != goal;
}

ScreenAction UpdateMapScreen(MapScreenState &view, const DungeonMap &map, int currentRoom, int &chosenRoom, float deltaTime)
{
    MoveCamera(view, map, currentRoom, deltaTime);
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        return ScreenAction::None;
    }

    int room = GetRoomAtMouse(view, map, currentRoom);
    if (!map.CanVisit(currentRoom, room))
    {
        return ScreenAction::None;
    }

    chosenRoom = room;
    view.look = 0.0f;
    return ScreenAction::RoomChosen;
}

static const char *GetRoomName(RoomType type)
{
    switch (type)
    {
    case RoomType::Start:
        return "Start";
    case RoomType::Combat:
        return "Enemy";
    case RoomType::Elite:
        return "Elite";
    case RoomType::Rest:
        return "Rest";
    case RoomType::Shop:
        return "Shop";
    case RoomType::Event:
        return "Unknown";
    case RoomType::Treasure:
        return "Treasure";
    case RoomType::Forge:
        return "Forge";
    case RoomType::Shrine:
        return "Shrine";
    case RoomType::Arena:
        return "Arena";
    case RoomType::Boss:
        return "Boss";
    }
    return "";
}

static std::string DescribeEnemies(const std::vector<EnemyId> &enemies)
{
    std::string text;
    std::vector<EnemyId> counted;
    for (EnemyId id : enemies)
    {
        if (std::find(counted.begin(), counted.end(), id) != counted.end())
        {
            continue;
        }
        counted.push_back(id);

        int count = static_cast<int>(std::count(enemies.begin(), enemies.end(), id));
        if (!text.empty())
        {
            text += ", ";
        }
        text += Tr(GetEnemyDefinition(id).name.c_str());
        if (count > 1)
        {
            text += " x" + std::to_string(count);
        }
    }
    return text;
}

static std::string DescribeRoom(const Room &room, int heal)
{
    switch (room.type)
    {
    case RoomType::Start:
        return Tr("Your journey begins");
    case RoomType::Combat:
    case RoomType::Elite:
    case RoomType::Arena:
    case RoomType::Boss:
        return DescribeEnemies(room.enemies);
    case RoomType::Rest:
        return TextFormat(Tr("Heal %d%% HP or upgrade a skill"), heal);
    case RoomType::Forge:
        return Tr("Upgrade a skill");
    case RoomType::Shrine:
        return Tr("Trade HP for a relic");
    case RoomType::Shop:
        return Tr("Buy skills and relics, heal and revive");
    case RoomType::Event:
        return Tr("Something strange");
    case RoomType::Treasure:
        return Tr("A chest with a relic");
    }
    return "";
}

static const char *DescribeState(const DungeonMap &map, int currentRoom, int room)
{
    if (room == currentRoom)
    {
        return "You are here";
    }
    if (map.CanVisit(currentRoom, room))
    {
        return "Click to enter";
    }
    if (map.GetRoom(room).cleared)
    {
        return "Cleared";
    }
    return "Not reachable yet";
}

static void DrawPath(Vector2 from, Vector2 to, bool open)
{
    float thick = open ? openPathThick : pathThick;
    DrawLineEx(from, to, thick + pathEdge * 2.0f, inkColor);
    DrawLineEx(from, to, thick, open ? goldColor : pathColor);
}

static bool IsOnScreen(float x)
{
    return x > -mapMargin && x < screenWidth + mapMargin;
}

static void DrawPaths(const MapScreenState &view, const DungeonMap &map, int currentRoom, const std::vector<bool> &ahead)
{
    for (int pass = 0; pass < 2; pass++)
    {
        for (int id = 0; id < map.GetRoomCount(); id++)
        {
            const Room &room = map.GetRoom(id);
            bool open = id == currentRoom;
            if (!ahead[id] || open != (pass == 1))
            {
                continue;
            }
            Vector2 from = GetRoomPosition(view, room);
            for (int next : room.next)
            {
                Vector2 to = GetRoomPosition(view, map.GetRoom(next));
                float reach = map.GetRoom(next).type == RoomType::Boss ? gateReach : tileSize / 2.0f + pathGap;
                if (IsOnScreen(from.x) || IsOnScreen(to.x))
                {
                    DrawPath({from.x + tileSize / 2.0f + pathGap, from.y}, {to.x - reach, to.y}, open && map.CanVisit(currentRoom, next));
                }
            }
        }
    }
}

static void DrawBossRoom(const Room &room, bool open, Vector2 position, float wave, const Assets &assets)
{
    float bob = open ? wave * uiScale : 0.0f;
    DrawIcon(open ? assets.openBossGate : assets.bossGate, position, uiScale, WHITE);
    DrawIcon(assets.bossRoom, {position.x, position.y + gateIconDrop + bob}, gateIconScale, room.cleared ? clearedTint : WHITE);
}

static void DrawRoom(const MapScreenState &view, const DungeonMap &map, int currentRoom, int id, float wave, const Assets &assets)
{
    const Room &room = map.GetRoom(id);
    Vector2 position = GetRoomPosition(view, room);
    if (!IsOnScreen(position.x))
    {
        return;
    }
    bool open = map.CanVisit(currentRoom, id);
    bool boss = room.type == RoomType::Boss;
    float lift = view.moving ? 0.0f : UpdateHover(assets, GetRoomRect(room, position)) * iconLift;
    if (boss)
    {
        DrawBossRoom(room, open, position, wave, assets);
    }
    else
    {
        DrawHallTile(assets, GetRoomRect(room, position), open, open || id == currentRoom ? WHITE : laterTint);
    }
    if (!boss && id != currentRoom)
    {
        float bob = open ? wave * plateScale : 0.0f;
        DrawIcon(GetRoomIcon(assets, room.type), {position.x, position.y - lift + bob}, roomIconScale, open ? WHITE : laterTint);
    }
    if (open)
    {
        DrawTextOutlined(assets.font, GetRoomName(room.type), {position.x, position.y + (boss ? gateLabelDrop : labelDrop)}, smallText, goldColor);
    }
}

static void DrawFloorStrip(const RunState &run, const Assets &assets)
{
    int floors = run.map.GetFloorCount();
    int here = run.map.GetRoom(run.currentRoom).floor;
    float left = screenWidth / 2.0f - floors * stripPitch / 2.0f;
    for (int floor = 0; floor < floors; floor++)
    {
        Rectangle square{left + floor * stripPitch - stripSquare / 2.0f, stripY - stripSquare / 2.0f, stripSquare, stripSquare};
        DrawRectangleRec({square.x - stripEdge, square.y - stripEdge, square.width + stripEdge * 2.0f, square.height + stripEdge * 2.0f}, inkColor);
        DrawRectangleRec(square, floor == here ? goldColor : (floor < here ? peachColor : pathColor));
    }
    DrawIcon(assets.bossRoom, {left + floors * stripPitch, stripY}, stripBossScale, here >= floors ? goldColor : WHITE);
    DrawTextOutlined(assets.font, "Scroll the mouse to look ahead", {screenWidth / 2.0f, lookHintY}, smallText, peachColor);
}

static void DrawRoomInfo(const RunState &run, int room, Vector2 position, const Assets &assets)
{
    const DungeonMap &map = run.map;
    const float infoPadding = 48.0f;
    const float ruleLine = 44.0f;
    const float gap = 100.0f;
    const float screenMargin = 20.0f;
    bool hasRule = map.GetRoom(room).rule != BattleRule::None;
    float width = hasRule ? 690.0f : 470.0f;
    float height = hasRule ? 204.0f + ruleLine : 204.0f;

    float x = position.x + gap;
    if (x + width > screenWidth - screenMargin)
    {
        x = position.x - gap - width;
    }
    float y = std::clamp(position.y - height / 2.0f, screenMargin, screenHeight - height - screenMargin);
    Rectangle box{x, y, width, height};
    DrawTooltipPanel(assets, box);

    float centerX = box.x + box.width / 2.0f;
    DrawTextCenter(assets.font, GetRoomName(map.GetRoom(room).type), {centerX, box.y + 56.0f}, bigText, goldColor);
    DrawTextFit(assets.font, DescribeRoom(map.GetRoom(room), GetRestHeal(run)).c_str(), {centerX, box.y + 108.0f}, smallText, box.width - infoPadding * 2, textColor);
    float stateY = box.y + 150.0f;
    if (hasRule)
    {
        DrawTextCenter(assets.font, GetBattleRuleText(map.GetRoom(room).rule), {centerX, stateY}, smallText, goldColor);
        stateY += ruleLine;
    }
    DrawTextCenter(assets.font, DescribeState(map, run.currentRoom, room), {centerX, stateY}, smallText, peachColor);
}

static void DrawRunPanel(const RunState &run, const Assets &assets)
{
    const PlayerState &player = run.player;
    HealthBar bar;
    ResetHealthBar(bar, GetTeamHp(player));
    DrawIcon(assets.heartIcon, heartCenter, heartScale, WHITE);
    DrawHealthBar(assets, bar, healthCenter, healthWidth, healthHeight, GetTeamMaxHp(player));
    DrawGoldAmount(assets, TextFormat("%d", run.gold), goldCenter);
}

void DrawMapScreen(const MapScreenState &view, const RunState &run, const Assets &assets)
{
    const DungeonMap &map = run.map;
    int currentRoom = run.currentRoom;
    int pointed = GetRoomAtMouse(view, map, currentRoom);
    float wave = std::sin(static_cast<float>(GetTime()) * 5.0f);
    std::vector<bool> ahead = GetRoomsAhead(map, currentRoom);

    DrawSceneBackdrop(assets, GetMapScene(assets, run.theme), 130);
    DrawFloorShade();
    DrawPaths(view, map, currentRoom, ahead);
    for (int id = 0; id < map.GetRoomCount(); id++)
    {
        if (ahead[id])
        {
            DrawRoom(view, map, currentRoom, id, wave, assets);
        }
    }
    const SpriteSheet &hero = GetHeroSprites(assets, GetSpeaker(run.player)).idle;
    Vector2 here = GetRoomPosition(view, map.GetRoom(currentRoom));
    DrawSprite(hero, GetLoopFrame(hero, static_cast<float>(GetTime())), {here.x, here.y + walkerDrop}, false, WHITE);
    DrawFireflies(assets);
    DrawRibbon(assets, TextFormat(Tr(run.hard ? "Tower %d: %s - Hard" : "Tower %d: %s"), run.tower + 1, Tr(GetTheme(run.theme).name.c_str())), {screenWidth / 2.0f, towerLabelY});
    DrawRunPanel(run, assets);
    DrawFloorStrip(run, assets);

    if (pointed != -1)
    {
        DrawRoomInfo(run, pointed, GetRoomPosition(view, map.GetRoom(pointed)), assets);
    }
}
