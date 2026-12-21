#pragma once
#include <string>
#include <vector>
#include "combat/enemies/enemyDefinition.h"

using EnemyGroup = std::vector<EnemyId>;

struct TowerEnemies
{
    int number = 0;
    int floors = 0;
    std::vector<EnemyId> bosses;
    std::vector<EnemyGroup> earlyGroups;
    std::vector<EnemyGroup> lateGroups;
    std::vector<EnemyGroup> eliteGroups;
};

void LoadTowers(const std::string &folder);
const TowerEnemies &GetTowerEnemies(int tower);
