#include "themeLoader.h"
#include "enumNames.h"
#include "jsonReader.h"

const int shortestTower = 5;

const std::set<std::string> themeFields{"id", "name", "text", "tower", "floors", "keyword", "bossGroups", "earlyGroups", "lateGroups", "eliteGroups"};

static std::vector<EnemyGroup> ReadGroups(const Json &data, const char *field)
{
    std::vector<EnemyGroup> groups;
    for (const Json &group : data.at(field))
    {
        groups.push_back(ReadNameList(group, "enemy", enemyIdNames));
    }
    if (groups.empty())
    {
        throw std::runtime_error(std::string(field) + " is empty");
    }
    return groups;
}

static Theme ReadTheme(const Json &data)
{
    CheckFields(data, themeFields);

    Theme theme;
    theme.id = ReadName(data, "id", themeIdNames);
    theme.name = data.at("name").get<std::string>();
    theme.text = data.at("text").get<std::string>();
    theme.tower = ReadPositiveNumber(data, "tower") - 1;
    theme.floors = ReadNumber(data, "floors");
    if (theme.tower >= towerCount)
    {
        throw std::runtime_error("tower must be 1 to " + std::to_string(towerCount));
    }
    if (theme.floors < shortestTower)
    {
        throw std::runtime_error("floors must be at least " + std::to_string(shortestTower));
    }
    theme.keyword = ReadName(data, "keyword", keywordNames);
    theme.bossGroups = ReadGroups(data, "bossGroups");
    theme.earlyGroups = ReadGroups(data, "earlyGroups");
    theme.lateGroups = ReadGroups(data, "lateGroups");
    theme.eliteGroups = ReadGroups(data, "eliteGroups");
    return theme;
}

std::vector<Theme> ReadThemes(const std::string &path)
{
    return SortById(ReadTable(path, ReadTheme), themeIdNames);
}
