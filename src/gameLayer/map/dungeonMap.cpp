#include "dungeonMap.h"
#include <algorithm>
#include <queue>
#include <raylib.h>
#include "towerEnemies.h"

const int mapAttempts = 16;
const int eliteFirstFloor = 3;
const int roomKindCount = 9;

DungeonMap DungeonMap::Generate(std::uint32_t seed, int tower)
{
    for (int attempt = 0; attempt < mapAttempts; attempt++)
    {
        std::uint32_t mapSeed = seed + static_cast<std::uint32_t>(attempt);
        DungeonMap map = GenerateOnce(mapSeed, tower);
        if (map.Validate())
        {
            return map;
        }
        TraceLog(LOG_WARNING, "Map check failed for seed %u, trying again", static_cast<unsigned>(mapSeed));
    }

    TraceLog(LOG_ERROR, "Could not generate a valid map, using seed %u anyway", static_cast<unsigned>(seed));
    return GenerateOnce(seed, tower);
}

DungeonMap DungeonMap::GenerateOnce(std::uint32_t seed, int tower)
{
    DungeonMap map;
    map.floorCount = GetTowerEnemies(tower).floors;
    std::mt19937 rng(seed);

    int start = map.AddRoom(RoomType::Start, -1, 0);
    map.rooms[start].cleared = true;
    std::vector<std::vector<int>> grid(map.floorCount, std::vector<int>(mapColumns, -1));

    std::uniform_int_distribution<int> pickColumn(0, mapColumns - 1);
    int firstColumn = -1;
    for (int path = 0; path < mapPaths; path++)
    {
        int column = pickColumn(rng);
        while (path == 1 && column == firstColumn)
        {
            column = pickColumn(rng);
        }
        if (path == 0)
        {
            firstColumn = column;
        }
        map.AddPath(grid, rng, column);
    }

    map.AddBoss(grid, rng, tower);
    map.AssignRooms(rng, tower);
    map.AddMissingShop(rng);
    return map;
}

bool DungeonMap::IsValidRoom(int roomId) const
{
    return roomId >= 0 && roomId < GetRoomCount();
}

bool DungeonMap::HasEdge(int fromRoom, int toRoom) const
{
    if (!IsValidRoom(fromRoom) || !IsValidRoom(toRoom))
    {
        return false;
    }
    const std::vector<int> &next = rooms[fromRoom].next;
    return std::find(next.begin(), next.end(), toRoom) != next.end();
}

bool DungeonMap::CanVisit(int fromRoom, int toRoom) const
{
    if (!IsValidRoom(fromRoom) || !IsValidRoom(toRoom))
    {
        return false;
    }
    if (!rooms[fromRoom].cleared || rooms[toRoom].cleared)
    {
        return false;
    }
    return HasEdge(fromRoom, toRoom);
}

void DungeonMap::MarkCleared(int roomId)
{
    if (IsValidRoom(roomId))
    {
        rooms[roomId].cleared = true;
    }
}

int DungeonMap::AddRoom(RoomType type, int floor, int column)
{
    Room room;
    room.type = type;
    room.floor = floor;
    room.column = column;
    rooms.push_back(room);
    return GetRoomCount() - 1;
}

void DungeonMap::AddEdge(int fromRoom, int toRoom)
{
    if (!HasEdge(fromRoom, toRoom))
    {
        rooms[fromRoom].next.push_back(toRoom);
    }
}

int DungeonMap::PickNextColumn(const std::vector<std::vector<int>> &grid, std::mt19937 &rng, int fromFloor, int column) const
{
    std::vector<int> choices;
    for (int nextColumn = column - 1; nextColumn <= column + 1; nextColumn++)
    {
        if (nextColumn < 0 || nextColumn >= mapColumns)
        {
            continue;
        }
        if (nextColumn != column && HasEdge(grid[fromFloor][nextColumn], grid[fromFloor + 1][column]))
        {
            continue;
        }
        choices.push_back(nextColumn);
    }

    std::uniform_int_distribution<int> pick(0, static_cast<int>(choices.size()) - 1);
    return choices[pick(rng)];
}

void DungeonMap::AddPath(std::vector<std::vector<int>> &grid, std::mt19937 &rng, int firstColumn)
{
    int column = firstColumn;
    int previous = GetStartRoom();
    for (int floor = 0; floor < floorCount; floor++)
    {
        if (floor > 0)
        {
            column = PickNextColumn(grid, rng, floor - 1, column);
        }
        if (grid[floor][column] == -1)
        {
            grid[floor][column] = AddRoom(RoomType::Combat, floor, column);
        }
        AddEdge(previous, grid[floor][column]);
        previous = grid[floor][column];
    }
}

void DungeonMap::AddBoss(const std::vector<std::vector<int>> &grid, std::mt19937 &rng, int tower)
{
    int boss = AddRoom(RoomType::Boss, floorCount, 0);
    for (int column = 0; column < mapColumns; column++)
    {
        if (grid[floorCount - 1][column] != -1)
        {
            AddEdge(grid[floorCount - 1][column], boss);
        }
    }
    const std::vector<EnemyId> &bosses = GetTowerEnemies(tower).bosses;
    std::uniform_int_distribution<int> pickBoss(0, static_cast<int>(bosses.size()) - 1);
    rooms[boss].enemies = {bosses[pickBoss(rng)]};
}

bool DungeonMap::HasParentOfType(int roomId, RoomType type) const
{
    for (int id = 0; id < GetRoomCount(); id++)
    {
        if (rooms[id].type == type && HasEdge(id, roomId))
        {
            return true;
        }
    }
    return false;
}

bool IsBoss(EnemyId id)
{
    for (int tower = 0; tower < towerCount; tower++)
    {
        const std::vector<EnemyId> &bosses = GetTowerEnemies(tower).bosses;
        if (std::find(bosses.begin(), bosses.end(), id) != bosses.end())
        {
            return true;
        }
    }
    return false;
}

EnemyId DungeonMap::GetBoss() const
{
    return rooms[FindBoss()].enemies[0];
}

static EnemyGroup PickGroup(std::mt19937 &rng, const std::vector<EnemyGroup> &groups)
{
    std::uniform_int_distribution<int> pickGroup(0, static_cast<int>(groups.size()) - 1);
    return groups[pickGroup(rng)];
}

static EnemyGroup PickEnemyGroup(std::mt19937 &rng, int floor, int tower)
{
    const TowerEnemies &enemies = GetTowerEnemies(tower);
    bool early = floor < enemies.floors / 2;
    return PickGroup(rng, early ? enemies.earlyGroups : enemies.lateGroups);
}

static EnemyGroup PickEliteGroup(std::mt19937 &rng, int tower)
{
    return PickGroup(rng, GetTowerEnemies(tower).eliteGroups);
}

bool CanHaveRoom(RoomType type, int floor, int floorCount)
{
    switch (type)
    {
    case RoomType::Combat:
        return floor < floorCount - 1;
    case RoomType::Event:
        return floor >= 1 && floor < floorCount - 1;
    case RoomType::Shop:
    case RoomType::Treasure:
        return floor >= 2 && floor < floorCount - 1;
    case RoomType::Elite:
        return floor >= eliteFirstFloor && floor < floorCount - 1;
    case RoomType::Rest:
        return floor == floorCount - 1 || (floor >= 2 && floor < floorCount - 2);
    case RoomType::Forge:
        return floor >= 2 && floor < floorCount - 1;
    case RoomType::Shrine:
        return floor >= 1 && floor < floorCount - 1;
    case RoomType::Arena:
        return floor >= eliteFirstFloor && floor < floorCount - 1;
    case RoomType::Start:
        return floor == -1;
    case RoomType::Boss:
        return floor == floorCount;
    }
    return false;
}

bool IsFightRoom(RoomType type)
{
    return type == RoomType::Combat || type == RoomType::Elite || type == RoomType::Arena || type == RoomType::Boss;
}

RoomType DungeonMap::RollRoomType(std::mt19937 &rng, int roomId, int tower) const
{
    const Room &room = rooms[roomId];
    if (room.floor == floorCount - 1)
    {
        return RoomType::Rest;
    }
    if (room.floor == 0)
    {
        return RoomType::Combat;
    }

    const RoomType types[roomKindCount] = {RoomType::Combat, RoomType::Event, RoomType::Shop, RoomType::Elite, RoomType::Treasure,
                                           RoomType::Rest, RoomType::Forge, RoomType::Shrine, RoomType::Arena};
    const int towerWeights[towerCount][roomKindCount] = {
        {41, 18, 12, 12, 5, 11, 5, 4, 3},
        {37, 16, 12, 12, 5, 11, 6, 5, 7},
        {37, 16, 12, 12, 5, 11, 6, 5, 7},
    };
    const int *weights = towerWeights[tower];
    std::vector<RoomType> allowed;
    std::vector<int> allowedWeights;
    int total = 0;
    for (int i = 0; i < roomKindCount; i++)
    {
        bool restAfterRest = types[i] == RoomType::Rest && HasParentOfType(roomId, RoomType::Rest);
        bool shopAfterShop = types[i] == RoomType::Shop && HasParentOfType(roomId, RoomType::Shop);
        if (CanHaveRoom(types[i], room.floor, floorCount) && !restAfterRest && !shopAfterShop)
        {
            allowed.push_back(types[i]);
            allowedWeights.push_back(weights[i]);
            total += weights[i];
        }
    }

    std::uniform_int_distribution<int> roll(1, total);
    int value = roll(rng);
    for (int i = 0; i < static_cast<int>(allowed.size()); i++)
    {
        value -= allowedWeights[i];
        if (value <= 0)
        {
            return allowed[i];
        }
    }
    return RoomType::Combat;
}

void DungeonMap::AssignRooms(std::mt19937 &rng, int tower)
{
    for (int floor = 0; floor < floorCount; floor++)
    {
        for (int id = 0; id < GetRoomCount(); id++)
        {
            Room &room = rooms[id];
            if (room.floor != floor || room.type == RoomType::Start || room.type == RoomType::Boss)
            {
                continue;
            }

            room.type = RollRoomType(rng, id, tower);
            if (room.type == RoomType::Combat)
            {
                room.enemies = PickEnemyGroup(rng, floor, tower);
            }
            else if (room.type == RoomType::Elite)
            {
                room.enemies = PickEliteGroup(rng, tower);
            }
            else if (room.type == RoomType::Arena)
            {
                room.enemies = PickEliteGroup(rng, tower);
                std::uniform_int_distribution<int> pickRule(0, 1);
                room.rule = pickRule(rng) == 0 ? BattleRule::NoSkills : BattleRule::StrongEnemies;
            }
        }
    }
}

void DungeonMap::AddMissingShop(std::mt19937 &rng)
{
    std::vector<int> choices;
    for (int id = 0; id < GetRoomCount(); id++)
    {
        const Room &room = rooms[id];
        if (room.type == RoomType::Shop)
        {
            return;
        }
        if ((room.type == RoomType::Combat || room.type == RoomType::Event) && CanHaveRoom(RoomType::Shop, room.floor, floorCount))
        {
            choices.push_back(id);
        }
    }
    if (choices.empty())
    {
        return;
    }
    std::uniform_int_distribution<int> pick(0, static_cast<int>(choices.size()) - 1);
    Room &room = rooms[choices[pick(rng)]];
    room.type = RoomType::Shop;
    room.enemies.clear();
}

int DungeonMap::FindBoss() const
{
    int boss = -1;
    for (int id = 0; id < GetRoomCount(); id++)
    {
        if (rooms[id].type == RoomType::Boss)
        {
            boss = id;
        }
    }
    return boss;
}

bool DungeonMap::EveryRoomIsLinked(int bossRoom) const
{
    std::vector<int> incoming(rooms.size(), 0);
    for (const Room &room : rooms)
    {
        for (int next : room.next)
        {
            incoming[next]++;
        }
    }

    for (int id = 0; id < GetRoomCount(); id++)
    {
        bool deadEnd = id != bossRoom && rooms[id].next.empty();
        bool noWayIn = id != GetStartRoom() && incoming[id] == 0;
        if (deadEnd || noWayIn)
        {
            return false;
        }
    }
    return true;
}

bool DungeonMap::EdgesCross(int fromA, int toA, int fromB, int toB) const
{
    const Room &a = rooms[fromA];
    const Room &aNext = rooms[toA];
    const Room &b = rooms[fromB];
    const Room &bNext = rooms[toB];
    bool allOnGrid = a.IsOnGrid() && aNext.IsOnGrid() && b.IsOnGrid() && bNext.IsOnGrid();
    if (!allOnGrid || a.floor != b.floor)
    {
        return false;
    }
    return a.column < b.column && aNext.column > bNext.column;
}

bool DungeonMap::AnyEdgesCross() const
{
    for (int a = 0; a < GetRoomCount(); a++)
    {
        for (int b = 0; b < GetRoomCount(); b++)
        {
            for (int aNext : rooms[a].next)
            {
                for (int bNext : rooms[b].next)
                {
                    if (EdgesCross(a, aNext, b, bNext))
                    {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

bool DungeonMap::CanReach(int fromRoom, int toRoom) const
{
    std::vector<bool> visited(rooms.size(), false);
    std::queue<int> queue;
    queue.push(fromRoom);
    visited[fromRoom] = true;
    while (!queue.empty())
    {
        int room = queue.front();
        queue.pop();
        for (int next : rooms[room].next)
        {
            if (!visited[next])
            {
                visited[next] = true;
                queue.push(next);
            }
        }
    }
    return visited[toRoom];
}

bool DungeonMap::RoomRulesHold() const
{
    int shops = 0;
    for (int id = 0; id < GetRoomCount(); id++)
    {
        const Room &room = rooms[id];
        if (!CanHaveRoom(room.type, room.floor, floorCount))
        {
            return false;
        }
        if (room.type == RoomType::Shop && HasParentOfType(id, RoomType::Shop))
        {
            return false;
        }
        shops += room.type == RoomType::Shop ? 1 : 0;
        if (room.type == RoomType::Rest && room.floor < floorCount - 1 && HasParentOfType(id, RoomType::Rest))
        {
            return false;
        }
        bool isFight = IsFightRoom(room.type);
        if (isFight == room.enemies.empty())
        {
            return false;
        }
    }
    return shops > 0;
}

bool DungeonMap::Validate() const
{
    int boss = FindBoss();
    if (rooms.empty() || boss == -1)
    {
        return false;
    }
    return EveryRoomIsLinked(boss) && !AnyEdgesCross() && CanReach(GetStartRoom(), boss) && RoomRulesHold();
}
