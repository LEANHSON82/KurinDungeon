#include "enemyDatabase.h"
#include "data/enemyLoader.h"

static std::vector<EnemyDefinition> enemies;

void LoadEnemies(const std::string &folder)
{
    enemies = ReadEnemies(folder + "enemies.json");
}

const EnemyDefinition &GetEnemyDefinition(EnemyId id)
{
    return enemies[static_cast<int>(id)];
}
