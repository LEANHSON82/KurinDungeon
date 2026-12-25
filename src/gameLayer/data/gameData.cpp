#include "gameData.h"
#include <exception>
#include <string>
#include <raylib.h>
#include "cards/cardDatabase.h"
#include "cards/technique.h"
#include "characters/characterDatabase.h"
#include "combat/enemies/enemyDatabase.h"
#include "combat/shots/shotDatabase.h"
#include "events/eventDatabase.h"
#include "map/theme.h"
#include "relics/relicDatabase.h"

bool LoadGameData()
{
    std::string folder = std::string(GetApplicationDirectory()) + "resources/data/";
    try
    {
        LoadTechniques(folder);
        LoadCards(folder);
        LoadRelics(folder);
        LoadShots(folder);
        LoadEnemies(folder);
        LoadThemes(folder);
        LoadEvents(folder);
        LoadCharacters(folder);
    }
    catch (const std::exception &error)
    {
        TraceLog(LOG_ERROR, "Cannot load game data: %s", error.what());
        return false;
    }
    return true;
}
