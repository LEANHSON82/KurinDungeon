#include "towerEnemies.h"
#include "data/towerLoader.h"

static std::vector<TowerEnemies> towers;

void LoadTowers(const std::string &folder)
{
    towers = ReadTowers(folder + "towers.json");
}

const TowerEnemies &GetTowerEnemies(int tower)
{
    return towers[tower];
}
