#include "testing.h"
#include "map/dungeonMap.h"

TEST(ManySeedsGiveValidMaps)
{
    for (std::uint32_t seed = 1; seed <= 300; seed++)
    {
        CHECK(DungeonMap::Generate(seed).Validate());
    }
}

TEST(SameSeedGivesSameMap)
{
    DungeonMap first = DungeonMap::Generate(2026);
    DungeonMap second = DungeonMap::Generate(2026);
    CHECK_EQUAL(first.GetRoomCount(), second.GetRoomCount());
    for (int id = 0; id < first.GetRoomCount(); id++)
    {
        CHECK(first.GetRoom(id).type == second.GetRoom(id).type);
        CHECK(first.GetRoom(id).next == second.GetRoom(id).next);
        CHECK(first.GetRoom(id).enemies == second.GetRoom(id).enemies);
    }
}

TEST(MapStartsClearedAndEndsWithBoss)
{
    DungeonMap map = DungeonMap::Generate(5);
    CHECK(map.GetRoom(map.GetStartRoom()).cleared);
    int bosses = 0;
    for (int id = 0; id < map.GetRoomCount(); id++)
    {
        const Room &room = map.GetRoom(id);
        if (room.type == RoomType::Boss)
        {
            bosses++;
            CHECK(room.next.empty());
            CHECK_EQUAL(room.floor, mapFloors);
        }
    }
    CHECK_EQUAL(bosses, 1);
}

TEST(FirstFloorIsCombatAndLastFloorIsRest)
{
    for (std::uint32_t seed = 1; seed <= 50; seed++)
    {
        DungeonMap map = DungeonMap::Generate(seed);
        for (int id = 0; id < map.GetRoomCount(); id++)
        {
            const Room &room = map.GetRoom(id);
            if (room.floor == 0)
            {
                CHECK(room.type == RoomType::Combat);
            }
            if (room.floor == mapFloors - 1)
            {
                CHECK(room.type == RoomType::Rest);
            }
        }
    }
}

TEST(OnlyLinkedUnclearedRoomsCanBeVisited)
{
    DungeonMap map = DungeonMap::Generate(9);
    int start = map.GetStartRoom();
    int next = map.GetRoom(start).next[0];
    CHECK(map.CanVisit(start, next));
    CHECK(!map.CanVisit(start, start));
    CHECK(!map.CanVisit(next, start));
    CHECK(!map.CanVisit(start, -1));

    int afterNext = map.GetRoom(next).next[0];
    CHECK(!map.CanVisit(next, afterNext));
    map.MarkCleared(next);
    CHECK(map.CanVisit(next, afterNext));
    CHECK(!map.CanVisit(start, next));
}

TEST(FightRoomsHaveEnemiesAndOtherRoomsDoNot)
{
    DungeonMap map = DungeonMap::Generate(77);
    for (int id = 0; id < map.GetRoomCount(); id++)
    {
        const Room &room = map.GetRoom(id);
        bool fight = IsFightRoom(room.type);
        CHECK(fight == !room.enemies.empty());
    }
}

TEST(EachTowerHasItsOwnBoss)
{
    for (int tower = 0; tower < towerCount; tower++)
    {
        DungeonMap map = DungeonMap::Generate(11, tower);
        CHECK(map.Validate());
        for (int id = 0; id < map.GetRoomCount(); id++)
        {
            const Room &room = map.GetRoom(id);
            if (room.type == RoomType::Boss)
            {
                CHECK(room.enemies.size() == 1u);
                CHECK(room.enemies[0] == GetTowerBoss(tower));
            }
        }
    }
    CHECK(GetTowerBoss(0) != GetTowerBoss(1));
}

TEST(SecondTowerUsesOnlyNewEnemies)
{
    for (std::uint32_t seed = 1; seed <= 50; seed++)
    {
        DungeonMap map = DungeonMap::Generate(seed, 1);
        for (int id = 0; id < map.GetRoomCount(); id++)
        {
            for (EnemyId enemy : map.GetRoom(id).enemies)
            {
                CHECK(static_cast<int>(enemy) >= static_cast<int>(EnemyId::Orc));
            }
        }
    }
}

TEST(NewRoomsAppearAndKeepToTheirFloors)
{
    int forges = 0;
    int shrines = 0;
    int arenas = 0;
    for (std::uint32_t seed = 1; seed <= 200; seed++)
    {
        DungeonMap map = DungeonMap::Generate(seed, seed % 2);
        for (int id = 0; id < map.GetRoomCount(); id++)
        {
            const Room &room = map.GetRoom(id);
            CHECK(CanHaveRoom(room.type, room.floor));
            forges += room.type == RoomType::Forge ? 1 : 0;
            shrines += room.type == RoomType::Shrine ? 1 : 0;
            arenas += room.type == RoomType::Arena ? 1 : 0;
        }
    }
    CHECK(forges > 0);
    CHECK(shrines > 0);
    CHECK(arenas > 0);
}

TEST(OnlyArenaRoomsHaveASpecialRule)
{
    for (std::uint32_t seed = 1; seed <= 200; seed++)
    {
        DungeonMap map = DungeonMap::Generate(seed, seed % 2);
        for (int id = 0; id < map.GetRoomCount(); id++)
        {
            const Room &room = map.GetRoom(id);
            CHECK((room.type == RoomType::Arena) == (room.rule != BattleRule::None));
        }
    }
}
