#pragma once
#include <string>
#include "characters/character.h"
#include "combat/enemies/enemyDefinition.h"

struct Progress
{
    int wins[characterCount] = {};
    int hardWins[characterCount] = {};
    bool guideDone = false;
    bool seen[enemyTypeCount] = {};
};

bool WriteProgress(const Progress &progress, const std::string &path);
bool ReadProgress(Progress &progress, const std::string &path);
bool IsHardUnlocked(const Progress &progress);
void AddWin(Progress &progress, CharacterId character, bool hard);
bool MarkSeen(Progress &progress, EnemyId enemy);
int CountSeen(const Progress &progress);

Progress LoadProgress();
void SaveProgress(const Progress &progress);
