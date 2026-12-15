#pragma once
#include "enemy.h"

bool IsBelowHalfHp(const Enemy &enemy);
bool CanSummon(EnemyId id);
bool AddsEnemies(EnemyId id);
int GetNextOpening(EnemyId id, int step);
void ChooseNextIntent(Enemy &enemy);
