#pragma once
#include <string>
#include "enemyDefinition.h"

void LoadEnemies(const std::string &folder);
const EnemyDefinition &GetEnemyDefinition(EnemyId id);
