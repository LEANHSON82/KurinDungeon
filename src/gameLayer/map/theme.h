#pragma once
#include <string>
#include <vector>
#include "combat/enemies/enemyDefinition.h"
#include "relics/relic.h"

enum class ThemeId
{
    OldForest,
    BoneCave,
    MercenaryCamp,
    BeastMoor,
    BloodPit,
    BurningThrone,
    Count,
};

const int themeCount = static_cast<int>(ThemeId::Count);
const int towerCount = 3;

using EnemyGroup = std::vector<EnemyId>;

struct Theme
{
    ThemeId id = ThemeId::OldForest;
    std::string name;
    std::string text;
    int tower = 0;
    int floors = 0;
    Keyword keyword = Keyword::None;
    std::vector<EnemyGroup> bossGroups;
    std::vector<EnemyGroup> earlyGroups;
    std::vector<EnemyGroup> lateGroups;
    std::vector<EnemyGroup> eliteGroups;
};

void LoadThemes(const std::string &folder);
const Theme &GetTheme(ThemeId id);
std::vector<ThemeId> GetTowerThemes(int tower);
