#include "gameData.h"
#include <exception>
#include <string>
#include <raylib.h>
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "combat/emotion.h"
#include "combat/enemies/enemyDatabase.h"
#include "combat/shots/shotDatabase.h"
#include "events/eventDatabase.h"
#include "map/towerEnemies.h"
#include "relics/relicDatabase.h"

bool LoadGameData()
{
    std::string folder = std::string(GetApplicationDirectory()) + "resources/data/";
    try
    {
        LoadCards(folder);
        LoadRelics(folder);
        LoadShots(folder);
        LoadEnemies(folder);
        LoadTowers(folder);
        LoadEvents(folder);
        LoadCharacters(folder);
        LoadEmotions(folder);
    }
    catch (const std::exception &error)
    {
        TraceLog(LOG_ERROR, "Cannot load game data: %s", error.what());
        return false;
    }
    return true;
}
