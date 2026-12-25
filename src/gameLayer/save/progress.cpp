#include "progress.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <raylib.h>
#include "data/enumNames.h"
#include "save/saveFolder.h"

const int oldCharacterCount = 3;

static std::string GetProgressPath()
{
    return GetSaveFolder() + "progress.txt";
}

static bool ReadCounts(std::ifstream &file, const char *key, int *counts)
{
    std::string word;
    file >> word;
    if (!file || word != key)
    {
        return false;
    }
    std::string line;
    std::getline(file, line);
    std::istringstream numbers(line);
    for (int i = 0; i < characterCount; i++)
    {
        counts[i] = 0;
        if (!(numbers >> counts[i]) && i < oldCharacterCount)
        {
            return false;
        }
        if (counts[i] < 0)
        {
            return false;
        }
    }
    return true;
}

static void ReadSeen(std::ifstream &file, bool *seen)
{
    std::string word;
    if (!(file >> word) || word != "seen")
    {
        return;
    }
    while (file >> word)
    {
        auto found = enemyIdNames.find(word);
        if (found != enemyIdNames.end())
        {
            seen[static_cast<int>(found->second)] = true;
        }
    }
}

bool WriteProgress(const Progress &progress, const std::string &path)
{
    std::ofstream file(path);
    if (!file)
    {
        return false;
    }

    file << "wins";
    for (int wins : progress.wins)
    {
        file << " " << wins;
    }
    file << "\nhardWins";
    for (int wins : progress.hardWins)
    {
        file << " " << wins;
    }
    file << "\nguide " << (progress.guideDone ? 1 : 0) << "\nseen";
    for (const auto &enemy : enemyIdNames)
    {
        if (progress.seen[static_cast<int>(enemy.second)])
        {
            file << " " << enemy.first;
        }
    }
    file << "\n";
    return static_cast<bool>(file);
}

bool ReadProgress(Progress &progress, const std::string &path)
{
    std::ifstream file(path);
    Progress loaded;
    if (!file || !ReadCounts(file, "wins", loaded.wins) || !ReadCounts(file, "hardWins", loaded.hardWins))
    {
        return false;
    }
    std::string word;
    int done = 0;
    if (file >> word >> done && word == "guide")
    {
        loaded.guideDone = done != 0;
        ReadSeen(file, loaded.seen);
    }
    progress = loaded;
    return true;
}

bool IsHardUnlocked(const Progress &progress)
{
    for (int i = 0; i < characterCount; i++)
    {
        if (progress.wins[i] > 0 || progress.hardWins[i] > 0)
        {
            return true;
        }
    }
    return false;
}

void AddWin(Progress &progress, CharacterId character, bool hard)
{
    int index = static_cast<int>(character);
    if (hard)
    {
        progress.hardWins[index]++;
    }
    else
    {
        progress.wins[index]++;
    }
}

bool MarkSeen(Progress &progress, EnemyId enemy)
{
    bool &seen = progress.seen[static_cast<int>(enemy)];
    bool isNew = !seen;
    seen = true;
    return isNew;
}

int CountSeen(const Progress &progress)
{
    int count = 0;
    for (bool seen : progress.seen)
    {
        count += seen ? 1 : 0;
    }
    return count;
}

Progress LoadProgress()
{
    Progress progress;
    if (std::filesystem::exists(GetProgressPath()) && !ReadProgress(progress, GetProgressPath()))
    {
        TraceLog(LOG_WARNING, "Progress file %s is damaged", GetProgressPath().c_str());
    }
    return progress;
}

void SaveProgress(const Progress &progress)
{
    std::error_code error;
    std::filesystem::create_directories(GetSaveFolder(), error);
    if (!WriteProgress(progress, GetProgressPath()))
    {
        TraceLog(LOG_WARNING, "Cannot write progress file %s", GetProgressPath().c_str());
    }
}
