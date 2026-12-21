#pragma once
#include <vector>
#include "enemy.h"

bool IsBelowHalfHp(const Enemy &enemy);
bool CanSummon(EnemyId id);
bool AddsEnemies(EnemyId id);
int GetNextOpening(EnemyId id, int step);
void ChooseNextIntent(Enemy &enemy, const std::vector<Enemy> &group = {});
void ChooseSkills(Enemy &enemy, const std::vector<Enemy> &group, int count);
