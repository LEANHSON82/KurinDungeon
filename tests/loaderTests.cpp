#include <cstdio>
#include <exception>
#include <fstream>
#include <string>
#include <raylib.h>
#include "testing.h"
#include "data/cardLoader.h"
#include "data/enemyLoader.h"
#include "data/enumNames.h"
#include "data/shotLoader.h"
#include "data/towerLoader.h"

static void LoadCardFile(const std::string &path)
{
    ReadCardFile(path, CardOwner::Knight);
}

static void LoadEnemyFile(const std::string &path)
{
    ReadEnemies(path);
}

static void LoadTowerFile(const std::string &path)
{
    ReadTowers(path);
}

static void LoadShotFile(const std::string &path)
{
    ReadShots(path);
}

static std::string GetLoadError(const std::string &text, void (*load)(const std::string &) = LoadCardFile)
{
    std::string path = std::string(GetApplicationDirectory()) + "test_data.json";
    std::ofstream(path) << text;
    std::string message;
    try
    {
        load(path);
    }
    catch (const std::exception &error)
    {
        message = error.what();
    }
    std::remove(path.c_str());
    return message;
}

static std::string MakeCardText(const std::string &kind, const std::string &cost, const std::string &effect)
{
    return "[{\"id\": \"Strike\", \"name\": \"Strike\", \"art\": \"a.png\", \"kind\": \"" + kind +
           "\", \"rarity\": \"Common\", \"cost\": " + cost + ", \"target\": \"SingleEnemy\", \"effects\": [" + effect + "]}]";
}

static bool Contains(const std::string &text, const std::string &part)
{
    return text.find(part) != std::string::npos;
}

TEST(EveryIdHasAName)
{
    CHECK_EQUAL(static_cast<int>(cardIdNames.size()), cardCount);
    CHECK_EQUAL(static_cast<int>(enemyIdNames.size()), enemyTypeCount);
    CHECK_EQUAL(static_cast<int>(relicIdNames.size()), relicCount);
    CHECK_EQUAL(static_cast<int>(eventIdNames.size()), eventCount);
    CHECK_EQUAL(static_cast<int>(characterIdNames.size()), characterCount);
    CHECK_EQUAL(static_cast<int>(npcIdNames.size()), npcCount);
    CHECK_EQUAL(static_cast<int>(statusNames.size()), statusCount);
    CHECK_EQUAL(static_cast<int>(shotIdNames.size()), shotCount);
}

TEST(CorrectCardTextLoads)
{
    CHECK(GetLoadError(MakeCardText("Attack", "1", "{\"type\": \"Damage\", \"value\": 6}")).empty());
    CHECK(GetLoadError(MakeCardText("Attack", "\"X\"", "{\"type\": \"Damage\", \"value\": 6}")).empty());
}

TEST(WrongCardTextNamesTheCardAndTheMistake)
{
    std::string wrongKind = GetLoadError(MakeCardText("Atack", "1", "{\"type\": \"Damage\", \"value\": 6}"));
    CHECK(Contains(wrongKind, "Strike"));
    CHECK(Contains(wrongKind, "unknown kind \"Atack\""));

    CHECK(Contains(GetLoadError(MakeCardText("Attack", "1.5", "{\"type\": \"Damage\", \"value\": 6}")), "cost must be a whole number"));
    CHECK(Contains(GetLoadError(MakeCardText("Attack", "1", "{\"type\": \"Damage\"}")), "value"));
    CHECK(Contains(GetLoadError(MakeCardText("Attack", "1", "{\"type\": \"Damage\", \"valeu\": 6}")), "unknown field \"valeu\""));
    CHECK(Contains(GetLoadError(MakeCardText("Attack", "1", "{\"type\": \"ApplyStatus\", \"value\": 1}")), "status"));
    CHECK(!GetLoadError("[{").empty());
}

TEST(WrongEnemyTextIsRejected)
{
    const std::string slime = "{\"id\": \"Slime\", \"name\": \"Slime\", \"folder\": \"slime\", \"maxHp\": 5, \"moves\": [{\"type\": \"Attack\", \"value\": 1}]}";
    CHECK(Contains(GetLoadError("[" + slime + "]", LoadEnemyFile), "no data for"));
    CHECK(Contains(GetLoadError("[" + slime + ", " + slime + "]", LoadEnemyFile), "already taken"));
    CHECK(Contains(GetLoadError("[{\"id\": \"Slime\", \"name\": \"Slime\", \"maxHp\": 0, \"moves\": []}]", LoadEnemyFile), "maxHp must be more than 0"));
    CHECK(Contains(GetLoadError("[{\"id\": \"Slime\", \"name\": \"Slime\", \"maxHp\": 5, \"moves\": []}]", LoadEnemyFile), "move list is empty"));
    CHECK(Contains(GetLoadError("[{\"id\": \"Slime\", \"name\": \"Slime\", \"folder\": \"slime\", \"maxHp\": 5, \"moves\": [{\"type\": \"Attack\", \"value\": 1, \"attack\": 2}]}]", LoadEnemyFile), "attack 2 is not in the attacks list"));
    CHECK(Contains(GetLoadError("[{\"id\": \"Slime\", \"name\": \"Slime\", \"folder\": \"slime\", \"maxHp\": 5, \"moves\": [{\"type\": \"Attack\", \"value\": 1, \"shot\": \"Rocket\"}]}]", LoadEnemyFile), "unknown shot \"Rocket\""));
}

TEST(WrongShotTextIsRejected)
{
    CHECK(Contains(GetLoadError("[{\"id\": \"Arrow\", \"picture\": \"arrow.png\", \"path\": \"Fly\", \"hitFrame\": 1}]", LoadShotFile), "no data for"));
    CHECK(Contains(GetLoadError("[{\"id\": \"Arrow\", \"picture\": \"arrow.png\", \"path\": \"Jump\", \"hitFrame\": 1}]", LoadShotFile), "unknown path \"Jump\""));
    CHECK(Contains(GetLoadError("[{\"id\": \"Arrow\", \"picture\": \"arrow.png\", \"path\": \"Fly\", \"hitFrame\": 0}]", LoadShotFile), "hitFrame must be more than 0"));
}

TEST(WrongTowerTextIsRejected)
{
    CHECK(Contains(GetLoadError("[]", LoadTowerFile), "expected 3 towers"));
    CHECK(Contains(GetLoadError("[{\"tower\": 1, \"floors\": 7, \"bosses\": [\"Dragon\"]}]", LoadTowerFile), "unknown boss \"Dragon\""));
    CHECK(Contains(GetLoadError("[{\"tower\": 1, \"floors\": 2, \"bosses\": [\"Warden\"]}]", LoadTowerFile), "floors must be at least"));
}
