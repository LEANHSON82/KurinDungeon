#include "towerLoader.h"
#include "enumNames.h"
#include "jsonReader.h"
#include "map/dungeonMap.h"

const int shortestTower = 5;

const std::set<std::string> towerFields{"tower", "floors", "bosses", "earlyGroups", "lateGroups", "eliteGroups"};

static std::vector<EnemyGroup> ReadGroups(const Json &data, const char *field)
{
    std::vector<EnemyGroup> groups;
    for (const Json &group : data.at(field))
    {
        groups.push_back(ReadNameList(group, "enemy", enemyIdNames));
    }
    if (groups.empty())
    {
        throw std::runtime_error(std::string(field) + " is empty");
    }
    return groups;
}

static TowerEnemies ReadTower(const Json &data)
{
    CheckFields(data, towerFields);

    TowerEnemies tower;
    tower.number = ReadNumber(data, "tower");
    tower.floors = ReadNumber(data, "floors");
    if (tower.floors < shortestTower)
    {
        throw std::runtime_error("floors must be at least " + std::to_string(shortestTower));
    }
    tower.bosses = ReadNameList(data.at("bosses"), "boss", enemyIdNames);
    tower.earlyGroups = ReadGroups(data, "earlyGroups");
    tower.lateGroups = ReadGroups(data, "lateGroups");
    tower.eliteGroups = ReadGroups(data, "eliteGroups");
    return tower;
}

std::vector<TowerEnemies> ReadTowers(const std::string &path)
{
    std::vector<TowerEnemies> towers = ReadTable(path, ReadTower);
    if (static_cast<int>(towers.size()) != towerCount)
    {
        throw std::runtime_error(path + ": expected " + std::to_string(towerCount) + " towers");
    }
    for (int i = 0; i < towerCount; i++)
    {
        if (towers[i].number != i + 1)
        {
            throw std::runtime_error(path + ": towers must be listed in order 1, 2, ...");
        }
    }
    return towers;
}
