#include <algorithm>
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
            CHECK_EQUAL(room.floor, map.GetFloorCount());
        }
    }
    CHECK_EQUAL(bosses, 1);
}

TEST(FirstFloorIsCombatAndAShopWaitsBeforeTheBoss)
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
            if (room.floor == map.GetFloorCount() - 1)
            {
                CHECK(room.type == RoomType::Shop);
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

TEST(NewRoomsAppearAndKeepToTheirFloors)
{
    int forges = 0;
    int shrines = 0;
    int arenas = 0;
    for (std::uint32_t seed = 1; seed <= 200; seed++)
    {
        DungeonMap map = DungeonMap::Generate(seed, static_cast<ThemeId>(seed % themeCount));
        for (int id = 0; id < map.GetRoomCount(); id++)
        {
            const Room &room = map.GetRoom(id);
            CHECK(CanHaveRoom(room.type, room.floor, map.GetFloorCount()));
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
        DungeonMap map = DungeonMap::Generate(seed, static_cast<ThemeId>(seed % themeCount));
        for (int id = 0; id < map.GetRoomCount(); id++)
        {
            const Room &room = map.GetRoom(id);
            CHECK((room.type == RoomType::Arena) == (room.rule != BattleRule::None));
        }
    }
}

TEST(EveryTowerOffersTwoThemes)
{
    for (int tower = 0; tower < towerCount; tower++)
    {
        CHECK_EQUAL(static_cast<int>(GetTowerThemes(tower).size()), 2);
        CHECK(GetTheme(GetTowerThemes(tower)[0]).keyword != GetTheme(GetTowerThemes(tower)[1]).keyword);
    }
}

static bool IsInGroups(const std::vector<EnemyGroup> &groups, const EnemyGroup &wanted)
{
    return std::find(groups.begin(), groups.end(), wanted) != groups.end();
}

TEST(EveryThemeUsesItsOwnEnemiesBossAndLength)
{
    for (int i = 0; i < themeCount; i++)
    {
        const Theme &theme = GetTheme(static_cast<ThemeId>(i));
        for (std::uint32_t seed = 1; seed <= 100; seed++)
        {
            DungeonMap map = DungeonMap::Generate(seed, theme.id);
            CHECK(map.Validate());
            CHECK_EQUAL(map.GetFloorCount(), theme.floors);
            CHECK(IsBoss(map.GetBoss()));
            for (int id = 0; id < map.GetRoomCount(); id++)
            {
                const EnemyGroup &group = map.GetRoom(id).enemies;
                bool known = IsInGroups(theme.earlyGroups, group) || IsInGroups(theme.lateGroups, group) || IsInGroups(theme.eliteGroups, group);
                CHECK(group.empty() || group.size() <= 5u);
                CHECK(group.empty() || (map.GetRoom(id).type == RoomType::Boss ? IsInGroups(theme.bossGroups, group) : known));
            }
        }
    }
}

TEST(EveryThemeHasAShopButNotTwoInARow)
{
    for (int i = 0; i < themeCount; i++)
    {
        for (std::uint32_t seed = 1; seed <= 50; seed++)
        {
            DungeonMap map = DungeonMap::Generate(seed, static_cast<ThemeId>(i));
            int shops = 0;
            for (int id = 0; id < map.GetRoomCount(); id++)
            {
                if (map.GetRoom(id).type != RoomType::Shop)
                {
                    continue;
                }
                shops++;
                for (int next : map.GetRoom(id).next)
                {
                    CHECK(map.GetRoom(next).type != RoomType::Shop);
                }
            }
            CHECK(shops > 0);
        }
    }
}
