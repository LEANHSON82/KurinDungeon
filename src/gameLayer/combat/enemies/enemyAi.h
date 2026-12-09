#pragma once
#include "enemy.h"

bool IsBelowHalfHp(const Enemy &enemy);
bool CanSummon(EnemyId id);
bool AddsEnemies(EnemyId id);
void ChooseNextIntent(Enemy &enemy);
