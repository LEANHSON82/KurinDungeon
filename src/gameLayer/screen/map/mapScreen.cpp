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
#include "screen/relicView.h"
#include "screen/ui/healthBar.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const int shortTowerFloors = 7;
const float shortTowerGap = 190.0f;
const float longTowerGap = 176.0f;
const float gateGap = 70.0f;
const float columnGap = 155.0f;
const float mapLeft = 130.0f;
const float mapCenterY = 590.0f;
const float roomShift = 10.0f;
const Vector2 roomArea{138.0f, 156.0f};
const Vector2 gateArea{222.0f, 252.0f};
const float roomAreaRise = 24.0f;
const float stoneWidth = 85.0f;
const float stoneHeight = 55.0f;
const float gateWidth = 130.0f;
const float stepGap = 42.0f;
const float stepWave = 8.0f;
const float iconRise = 48.0f;
const float iconLift = 12.0f;
const float gateIconDrop = 24.0f;
const float gateIconScale = 6.0f;
const float mapRightMargin = 20.0f;

const Vector2 heartCenter{56.0f, 60.0f};
const float heartScale = 5.0f;
const Vector2 healthCenter{220.0f, 58.0f};
const float healthWidth = 252.0f;
const float healthHeight = 48.0f;
const Vector2 goldCenter{450.0f, 58.0f};
const Vector2 relicBarPosition{12.0f, 84.0f};
const float towerLabelY = 72.0f;
const float roomIconScale = 5.0f;

const Color clearedTint{110, 115, 125, 255};

static float GetMiddleColumn(const DungeonMap &map)
{
    int lowest = mapColumns;
    int highest = -1;
    for (int id = 0; id < map.GetRoomCount(); id++)
    {
        const Room &room = map.GetRoom(id);
        if (room.IsOnGrid())
        {
            lowest = std::min(lowest, room.column);
            highest = std::max(highest, room.column);
        }
    }
    return (lowest + highest) / 2.0f;
}

static float GetMapShift(const DungeonMap &map, int currentRoom, float floorGap)
{
    float gateX = mapLeft + (map.GetFloorCount() + 1) * floorGap + gateGap;
    float hidden = std::max(0.0f, gateX + gateArea.x / 2.0f + mapRightMargin - screenWidth);
    float walked = static_cast<float>(map.GetRoom(currentRoom).floor + 1) / map.GetFloorCount();
    return hidden * std::min(1.0f, walked);
}

static std::vector<Vector2> GetRoomPositions(const DungeonMap &map, int currentRoom)
{
    int count = map.GetRoomCount();
    std::vector<Vector2> positions(count);
    float middleColumn = GetMiddleColumn(map);
    float floorGap = map.GetFloorCount() > shortTowerFloors ? longTowerGap : shortTowerGap;
    float shift = GetMapShift(map, currentRoom, floorGap);
    for (int id = 0; id < count; id++)
    {
        const Room &room = map.GetRoom(id);
        float x = mapLeft + (room.floor + 1) * floorGap - shift;
        float y = mapCenterY;
        if (room.IsOnGrid())
        {
            x += (id * 5 % 3 - 1) * roomShift;
            y += (room.column - middleColumn) * columnGap + (id * 7 % 3 - 1) * roomShift;
        }
        if (room.type == RoomType::Boss)
        {
            x += gateGap;
        }
        positions[id] = {x, y};
    }
    return positions;
}

static Rectangle GetRoomRect(const Room &room, Vector2 position)
{
    Vector2 size = room.type == RoomType::Boss ? gateArea : roomArea;
    return {position.x - size.x / 2.0f, position.y - roomAreaRise - size.y / 2.0f, size.x, size.y};
}

static int GetRoomAtMouse(const DungeonMap &map, const std::vector<Vector2> &positions)
{
    for (int id = 0; id < map.GetRoomCount(); id++)
    {
        if (IsHovered(GetRoomRect(map.GetRoom(id), positions[id])))
        {
            return id;
        }
    }
    return -1;
}

ScreenAction UpdateMapScreen(const DungeonMap &map, int currentRoom, int &chosenRoom)
{
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        return ScreenAction::None;
    }

    int room = GetRoomAtMouse(map, GetRoomPositions(map, currentRoom));
    if (!map.CanVisit(currentRoom, room))
    {
        return ScreenAction::None;
    }

    chosenRoom = room;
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

static bool IsOnStone(Vector2 position, Vector2 room, float width)
{
    return std::hypot((position.x - room.x) / width, (position.y - room.y) / stoneHeight) < 1.0f;
}

static void DrawPath(Texture2D step, Vector2 from, Vector2 to, float toWidth)
{
    float distance = std::hypot(to.x - from.x, to.y - from.y);
    int count = static_cast<int>(distance / stepGap);
    for (int i = 1; i < count; i++)
    {
        float part = static_cast<float>(i) / count;
        float wave = i % 2 == 0 ? stepWave : -stepWave;
        Vector2 position{from.x + (to.x - from.x) * part, from.y + (to.y - from.y) * part + wave};
        if (!IsOnStone(position, from, stoneWidth) && !IsOnStone(position, to, toWidth))
        {
            DrawIcon(step, position, uiScale, WHITE);
        }
    }
}

static bool IsWalked(const DungeonMap &map, int from, int to)
{
    return map.GetRoom(from).cleared && map.GetRoom(to).cleared;
}

static bool IsChoice(const DungeonMap &map, int currentRoom, int from, int to)
{
    return from == currentRoom && map.CanVisit(currentRoom, to);
}

static Texture2D GetStep(const DungeonMap &map, int currentRoom, int from, int to, const Assets &assets)
{
    if (IsWalked(map, from, to))
    {
        return assets.walkedStep;
    }
    if (IsChoice(map, currentRoom, from, to))
    {
        return assets.openStep;
    }
    return assets.lockedStep;
}

static void DrawPaths(const DungeonMap &map, int currentRoom, const std::vector<Vector2> &positions, const Assets &assets)
{
    for (int id = 0; id < map.GetRoomCount(); id++)
    {
        for (int next : map.GetRoom(id).next)
        {
            float width = map.GetRoom(next).type == RoomType::Boss ? gateWidth : stoneWidth;
            DrawPath(GetStep(map, currentRoom, id, next, assets), positions[id], positions[next], width);
        }
    }
}

static Texture2D GetStone(const Assets &assets, const Room &room, bool lit)
{
    if (lit)
    {
        return assets.openStone;
    }
    return room.cleared ? assets.oldStone : assets.roomStone;
}

static void DrawBossRoom(const Room &room, bool open, Vector2 position, float wave, const Assets &assets)
{
    Vector2 center{position.x, position.y - roomAreaRise};
    float bob = open ? wave * uiScale : 0.0f;
    DrawIcon(open ? assets.openBossGate : assets.bossGate, center, uiScale, WHITE);
    DrawIcon(assets.bossRoom, {center.x, center.y + gateIconDrop + bob}, gateIconScale, room.cleared ? clearedTint : WHITE);
}

static void DrawRoom(const DungeonMap &map, int currentRoom, int id, Vector2 position, float wave, const Assets &assets)
{
    const Room &room = map.GetRoom(id);
    bool open = map.CanVisit(currentRoom, id);
    if (room.type == RoomType::Boss)
    {
        DrawBossRoom(room, open, position, wave, assets);
        return;
    }
    DrawIcon(GetStone(assets, room, open), position, uiScale, WHITE);
    if (id == currentRoom)
    {
        return;
    }
    float lift = UpdateHover(assets, GetRoomRect(room, position)) * iconLift;
    float bob = open ? wave * uiScale : 0.0f;
    Color tint = room.cleared && !open ? clearedTint : WHITE;
    DrawIcon(GetRoomIcon(assets, room.type), {position.x, position.y - iconRise - lift + bob}, roomIconScale, tint);
}

static void DrawRoomInfo(const RunState &run, int room, Vector2 position, const Assets &assets)
{
    const DungeonMap &map = run.map;
    const float infoPadding = 48.0f;
    const float ruleLine = 44.0f;
    const float gap = 130.0f;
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
    DrawRelicBar(assets, run.relics, relicBarPosition);
}

void DrawMapScreen(const RunState &run, const Assets &assets)
{
    const DungeonMap &map = run.map;
    int currentRoom = run.currentRoom;
    std::vector<Vector2> positions = GetRoomPositions(map, currentRoom);
    int pointed = GetRoomAtMouse(map, positions);
    float wave = std::sin(static_cast<float>(GetTime()) * 5.0f);

    DrawSceneBackdrop(assets, GetMapScene(assets, run.theme), 130);
    DrawRibbon(assets, TextFormat(Tr(run.hard ? "Tower %d: %s - Hard" : "Tower %d: %s"), run.tower + 1, Tr(GetTheme(run.theme).name.c_str())), {screenWidth / 2.0f, towerLabelY});
    DrawPaths(map, currentRoom, positions, assets);
    for (int id = 0; id < map.GetRoomCount(); id++)
    {
        DrawRoom(map, currentRoom, id, positions[id], wave, assets);
    }
    const SpriteSheet &hero = GetHeroSprites(assets, GetSpeaker(run.player)).idle;
    Vector2 feet{positions[currentRoom].x, positions[currentRoom].y};
    DrawSprite(hero, GetLoopFrame(hero, static_cast<float>(GetTime())), feet, false, WHITE);
    DrawPlants(assets.mapPlants);
    DrawFireflies(assets);
    DrawRunPanel(run, assets);

    if (pointed != -1)
    {
        DrawRoomInfo(run, pointed, positions[pointed], assets);
    }
}
