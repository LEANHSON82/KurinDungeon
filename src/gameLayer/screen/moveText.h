#pragma once
#include <string>
#include <vector>
#include "combat/clash.h"
#include "combat/enemies/enemy.h"

std::string DescribeGuard(const Intent &intent, DiceRange dice);
std::string DescribeMove(const EnemyDefinition &definition, const Intent &intent, DiceRange dice);
std::string DescribeTwist(const Intent &intent);
void AddTraitLine(std::vector<std::string> &lines, const EnemyDefinition &definition);
void AddHabitLines(std::vector<std::string> &lines, const EnemyDefinition &definition);
