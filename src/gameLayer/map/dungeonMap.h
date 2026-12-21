#pragma once
#include <cstdint>
#include <random>
#include <vector>
#include "combat/battleRule.h"
#include "combat/enemies/enemyDefinition.h"

const int mapColumns = 4;
const int mapPaths = 3;
const int towerCount = 3;

enum class RoomType
{
    Start,
    Combat,
    Elite,
    Rest,
    Shop,
    Event,
    Treasure,
    Forge,
    Shrine,
    Arena,
    Boss,
};

struct Room
{
    RoomType type = RoomType::Start;
    int floor = 0;
    int column = 0;
    std::vector<int> next;
    std::vector<EnemyId> enemies;
    BattleRule rule = BattleRule::None;
    bool cleared = false;

    bool IsOnGrid() const { return type != RoomType::Start && type != RoomType::Boss; }
};

bool CanHaveRoom(RoomType type, int floor, int floorCount);
bool IsFightRoom(RoomType type);
bool IsBoss(EnemyId id);

class DungeonMap
{
public:
    static DungeonMap Generate(std::uint32_t seed, int tower = 0);

    bool CanVisit(int fromRoom, int toRoom) const;
    void MarkCleared(int roomId);

    bool IsValidRoom(int roomId) const;
    bool HasEdge(int fromRoom, int toRoom) const;
    bool Validate() const;
    int GetStartRoom() const { return 0; }
    int GetFloorCount() const { return floorCount; }
    EnemyId GetBoss() const;
    int GetRoomCount() const { return static_cast<int>(rooms.size()); }
    const Room &GetRoom(int roomId) const { return rooms[roomId]; }

private:
    static DungeonMap GenerateOnce(std::uint32_t seed, int tower);

    int AddRoom(RoomType type, int floor, int column);
    void AddEdge(int fromRoom, int toRoom);
    int PickNextColumn(const std::vector<std::vector<int>> &grid, std::mt19937 &rng, int fromFloor, int column) const;
    void AddPath(std::vector<std::vector<int>> &grid, std::mt19937 &rng, int firstColumn);
    void AddBoss(const std::vector<std::vector<int>> &grid, std::mt19937 &rng, int tower);
    bool HasParentOfType(int roomId, RoomType type) const;
    RoomType RollRoomType(std::mt19937 &rng, int roomId, int tower) const;
    void AssignRooms(std::mt19937 &rng, int tower);
    void AddMissingShop(std::mt19937 &rng);

    int FindBoss() const;
    bool EveryRoomIsLinked(int bossRoom) const;
    bool EdgesCross(int fromA, int toA, int fromB, int toB) const;
    bool AnyEdgesCross() const;
    bool CanReach(int fromRoom, int toRoom) const;
    bool RoomRulesHold() const;

    int floorCount = 0;
    std::vector<Room> rooms;
};
