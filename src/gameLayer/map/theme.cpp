#include "theme.h"
#include "data/themeLoader.h"

static std::vector<Theme> themes;

void LoadThemes(const std::string &folder)
{
    themes = ReadThemes(folder + "themes.json");
}

const Theme &GetTheme(ThemeId id)
{
    return themes[static_cast<int>(id)];
}

std::vector<ThemeId> GetTowerThemes(int tower)
{
    std::vector<ThemeId> found;
    for (const Theme &theme : themes)
    {
        if (theme.tower == tower)
        {
            found.push_back(theme.id);
        }
    }
    return found;
}
