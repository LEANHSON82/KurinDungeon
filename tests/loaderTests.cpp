#include <cstdio>
#include <exception>
#include <fstream>
#include <string>
#include <raylib.h>
#include "testing.h"
#include "data/cardLoader.h"
#include "data/characterLoader.h"
#include "data/enemyLoader.h"
#include "data/enumNames.h"
#include "data/eventLoader.h"
#include "data/shotLoader.h"
#include "data/themeLoader.h"

static void LoadCardFile(const std::string &path)
{
    ReadCardFile(path, CardOwner::Knight);
}

static void LoadEnemyFile(const std::string &path)
{
    ReadEnemies(path);
}

static void LoadThemeFile(const std::string &path)
{
    ReadThemes(path);
}

static void LoadCharacterFile(const std::string &path)
{
    ReadCharacters(path);
}

static void LoadEventFile(const std::string &path)
{
    ReadEvents(path);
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

static std::string MakeCardText(const std::string &kind, const std::string &target, const std::string &effect)
{
    return "[{\"id\": \"Strike\", \"name\": \"Strike\", \"art\": \"a.png\", \"kind\": \"" + kind +
           "\", \"hit\": \"Slash\", \"heart\": \"Fury\", \"tier\": 0, \"target\": \"" + target + "\", \"effects\": [" + effect + "]}]";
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
    CHECK_EQUAL(static_cast<int>(themeIdNames.size()), themeCount);
    CHECK_EQUAL(static_cast<int>(keywordNames.size()), keywordCount);
}

TEST(CorrectCardTextLoads)
{
    CHECK(GetLoadError(MakeCardText("Attack", "SingleEnemy", "{\"type\": \"Damage\", \"value\": 6}")).empty());
}

TEST(WrongCardTextNamesTheCardAndTheMistake)
{
    std::string wrongKind = GetLoadError(MakeCardText("Atack", "SingleEnemy", "{\"type\": \"Damage\", \"value\": 6}"));
    CHECK(Contains(wrongKind, "Strike"));
    CHECK(Contains(wrongKind, "unknown kind \"Atack\""));
    CHECK(Contains(GetLoadError(MakeCardText("Attack", "Self", "{\"type\": \"Damage\", \"value\": 6}")), "a skill must be used against an enemy skill"));
    CHECK(Contains(GetLoadError(MakeCardText("Attack", "SingleEnemy", "{\"type\": \"Damage\"}")), "value"));
    CHECK(Contains(GetLoadError(MakeCardText("Attack", "SingleEnemy", "{\"type\": \"Damage\", \"valeu\": 6}")), "unknown field \"valeu\""));
    CHECK(Contains(GetLoadError(MakeCardText("Attack", "SingleEnemy", "{\"type\": \"ApplyStatus\", \"value\": 1}")), "status"));
    CHECK(!GetLoadError("[{").empty());
}

TEST(WrongCharacterTextIsRejected)
{
    const std::string start = "[{\"id\": \"Knight\", \"name\": \"Kurin\", \"job\": \"Knight\", \"folder\": \"k\", \"cardOwner\": \"Knight\", \"speedLow\": 1, \"speedHigh\": 2, \"guard\": \"Defend\", "
                              "\"passiveName\": \"p\", \"passiveText\": \"p\", \"role\": \"r\", \"heart\": \"Valor\", ";
    CHECK(Contains(GetLoadError(start + "\"maxHp\": 0, \"skills\": [\"Strike\"]}]", LoadCharacterFile), "maxHp must be more than 0"));
    CHECK(Contains(GetLoadError(start + "\"maxHp\": 9, \"skills\": [\"Strike\"]}]", LoadCharacterFile), "skills must list 3 skills"));
    CHECK(Contains(GetLoadError(start + "\"maxHp\": 9, \"skills\": [\"Punch\"]}]", LoadCharacterFile), "unknown skill \"Punch\""));
    std::string swapped = start;
    swapped.replace(swapped.find("\"speedLow\": 1"), 13, "\"speedLow\": 5");
    CHECK(Contains(GetLoadError(swapped + "\"maxHp\": 9, \"skills\": [\"Strike\"]}]", LoadCharacterFile), "speedLow cannot be above speedHigh"));
}

TEST(WrongEnemyTextIsRejected)
{
    const std::string slime = "{\"id\": \"Slime\", \"name\": \"Slime\", \"folder\": \"slime\", \"maxHp\": 5, \"weakHit\": \"Slash\", \"resistHit\": \"Blunt\", \"heart\": \"Valor\", \"moves\": [{\"name\": \"Slam\", \"type\": \"Attack\", \"hit\": \"Blunt\", \"value\": 1}]}";
    CHECK(Contains(GetLoadError("[" + slime + "]", LoadEnemyFile), "no data for"));
    CHECK(Contains(GetLoadError("[" + slime + ", " + slime + "]", LoadEnemyFile), "already taken"));
    CHECK(Contains(GetLoadError("[{\"id\": \"Slime\", \"name\": \"Slime\", \"maxHp\": 0, \"moves\": []}]", LoadEnemyFile), "maxHp must be more than 0"));
    CHECK(Contains(GetLoadError("[{\"id\": \"Slime\", \"name\": \"Slime\", \"maxHp\": 5, \"weakHit\": \"Slash\", \"resistHit\": \"Blunt\", \"heart\": \"Valor\", \"moves\": []}]", LoadEnemyFile), "move list is empty"));
    CHECK(Contains(GetLoadError("[{\"id\": \"Slime\", \"name\": \"Slime\", \"folder\": \"slime\", \"maxHp\": 5, \"weakHit\": \"Slash\", \"resistHit\": \"Blunt\", \"heart\": \"Valor\", \"moves\": [{\"name\": \"Slam\", \"type\": \"Attack\", \"hit\": \"Blunt\", \"value\": 1, \"attack\": 2}]}]", LoadEnemyFile), "attack 2 is not in the attacks list"));
    CHECK(Contains(GetLoadError("[{\"id\": \"Slime\", \"name\": \"Slime\", \"folder\": \"slime\", \"maxHp\": 5, \"weakHit\": \"Slash\", \"resistHit\": \"Blunt\", \"heart\": \"Valor\", \"moves\": [{\"name\": \"Slam\", \"type\": \"Attack\", \"hit\": \"Blunt\", \"value\": 1, \"shot\": \"Rocket\"}]}]", LoadEnemyFile), "unknown shot \"Rocket\""));
    CHECK(Contains(GetLoadError("[{\"id\": \"Slime\", \"name\": \"Slime\", \"maxHp\": 5, \"weakHit\": \"Slash\", \"resistHit\": \"Blunt\", \"heart\": \"Love\"}]", LoadEnemyFile), "unknown heart \"Love\""));
    CHECK(Contains(GetLoadError("[{\"id\": \"Slime\", \"name\": \"Slime\", \"maxHp\": 5, \"weakHit\": \"Slash\", \"resistHit\": \"Slash\"}]", LoadEnemyFile), "cannot resist"));
    CHECK(Contains(GetLoadError("[{\"id\": \"Slime\", \"name\": \"Slime\", \"maxHp\": 5, \"weakHit\": \"Slash\", \"resistHit\": \"Blunt\", \"heart\": \"Valor\", \"speedLow\": 6, \"speedHigh\": 2}]", LoadEnemyFile), "speedLow cannot be above speedHigh"));
}

TEST(WrongShotTextIsRejected)
{
    CHECK(Contains(GetLoadError("[{\"id\": \"Arrow\", \"picture\": \"arrow.png\", \"path\": \"Fly\", \"hitFrame\": 1}]", LoadShotFile), "no data for"));
    CHECK(Contains(GetLoadError("[{\"id\": \"Arrow\", \"picture\": \"arrow.png\", \"path\": \"Jump\", \"hitFrame\": 1}]", LoadShotFile), "unknown path \"Jump\""));
    CHECK(Contains(GetLoadError("[{\"id\": \"Arrow\", \"picture\": \"arrow.png\", \"path\": \"Fly\", \"hitFrame\": 0}]", LoadShotFile), "hitFrame must be more than 0"));
}

TEST(WrongThemeTextIsRejected)
{
    const std::string start = "[{\"id\": \"OldForest\", \"name\": \"a\", \"text\": \"b\", \"keyword\": \"Burn\", ";
    CHECK(Contains(GetLoadError("[]", LoadThemeFile), "no data for"));
    CHECK(Contains(GetLoadError(start + "\"tower\": 4, \"floors\": 7}]", LoadThemeFile), "tower must be 1 to 3"));
    CHECK(Contains(GetLoadError(start + "\"tower\": 1, \"floors\": 2}]", LoadThemeFile), "floors must be at least"));
    CHECK(Contains(GetLoadError(start + "\"tower\": 1, \"floors\": 7, \"bossGroups\": []}]", LoadThemeFile), "bossGroups is empty"));
    CHECK(Contains(GetLoadError(start + "\"tower\": 1, \"floors\": 7, \"bossGroups\": [[\"Dragon\"]]}]", LoadThemeFile), "unknown enemy \"Dragon\""));
}

static std::string MakeEventText(const std::string &choice, const std::string &extra)
{
    const std::string talk = "{\"heroLine\": \"a\", \"npcLine\": \"b\", \"npcMood\": \"Normal\"}";
    return "[{\"id\": \"Ambush\", \"name\": \"Ambush\", \"text\": \"t\", \"npc\": \"Deserter\", \"talk\": " + talk +
           ", \"choices\": [{\"label\": \"c\", \"talk\": " + talk + ", " + choice + "}]" + extra + "}]";
}

TEST(WrongEventTextIsRejected)
{
    const std::string groups = ", \"enemies\": [[\"Deserter\"], [\"Deserter\"], [\"Deserter\"]]";
    CHECK(Contains(GetLoadError(MakeEventText("\"outcomes\": [{\"type\": \"Fight\"}]", ""), LoadEventFile), "enemies must be given"));
    CHECK(Contains(GetLoadError(MakeEventText("\"outcomes\": []", groups), LoadEventFile), "enemies must be given"));
    CHECK(Contains(GetLoadError(MakeEventText("\"outcomes\": [{\"type\": \"Fight\"}]", ", \"enemies\": [[\"Deserter\"]]"), LoadEventFile), "one group for each tower"));
    CHECK(Contains(GetLoadError(MakeEventText("\"outcomes\": [{\"type\": \"Fight\", \"value\": 2}]", groups), LoadEventFile), "value is not used"));
    CHECK(Contains(GetLoadError(MakeEventText("\"outcomes\": [{\"type\": \"LoseGold\"}]", ""), LoadEventFile), "value"));
    CHECK(Contains(GetLoadError(MakeEventText("\"outcomes\": []", ", \"towers\": [4]"), LoadEventFile), "towers must be between"));
    CHECK(Contains(GetLoadError(MakeEventText("\"outcomes\": [], \"friend\": \"Bard\"", ""), LoadEventFile), "a friend choice needs outcomes"));
    const std::string check = "\"outcomes\": [], \"target\": 12, \"heart\": \"Fury\", ";
    const std::string lose = "\"loseTalk\": {\"heroLine\": \"a\", \"npcLine\": \"b\", \"npcMood\": \"Normal\"}";
    CHECK(Contains(GetLoadError(MakeEventText("\"outcomes\": [], \"target\": 12", ""), LoadEventFile), "heart"));
    CHECK(Contains(GetLoadError(MakeEventText("\"outcomes\": [], \"heart\": \"Fury\"", ""), LoadEventFile), "target"));
    CHECK(Contains(GetLoadError(MakeEventText(check + "\"winOutcomes\": [{\"type\": \"Fight\"}], \"loseOutcomes\": [], " + lose, groups), LoadEventFile), "cannot be a fight"));
    CHECK(Contains(GetLoadError(MakeEventText(check + "\"winOutcomes\": [{\"type\": \"GainRelic\"}], \"loseOutcomes\": [{\"type\": \"Fight\"}], " + lose, ""), LoadEventFile), "enemies must be given"));
}
