#pragma once
#include <string>
#include "characters/character.h"

struct Progress
{
    int wins[characterCount] = {};
    int hardWins[characterCount] = {};
    bool guideDone = false;
};

bool WriteProgress(const Progress &progress, const std::string &path);
bool ReadProgress(Progress &progress, const std::string &path);
bool IsHardUnlocked(const Progress &progress);
void AddWin(Progress &progress, CharacterId character, bool hard);

Progress LoadProgress();
void SaveProgress(const Progress &progress);
