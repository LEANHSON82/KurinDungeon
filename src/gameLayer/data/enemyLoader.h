#pragma once
#include <string>
#include <vector>
#include "combat/enemies/enemyDefinition.h"

std::vector<EnemyDefinition> ReadEnemies(const std::string &path);
