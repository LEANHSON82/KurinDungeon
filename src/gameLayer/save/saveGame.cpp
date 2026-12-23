#include "saveGame.h"
#include <filesystem>
#include <fstream>
#include <string>
#include <raylib.h>
#include "run/runRules.h"

const int saveVersion = 9;

static std::string GetSaveFolder()
{
    return std::string(GetApplicationDirectory()) + "saves/";
}

static std::string GetSavePath()
{
    return GetSaveFolder() + "run.txt";
}

bool HasSave()
{
    return std::filesystem::exists(GetSavePath());
}

bool WriteRun(const RunState &run, const std::string &path)
{
    std::ofstream file(path);
    if (!file)
    {
        return false;
    }

    file << "version " << saveVersion << "\n";
    file << "seed " << run.seed << "\n";
    file << "heroes " << run.player.heroes.size();
    for (const HeroState &hero : run.player.heroes)
    {
        file << " " << static_cast<int>(hero.character) << " " << hero.hp << " " << hero.maxHp;
    }
    file << "\n";
    file << "gold " << run.gold << "\n";
    file << "room " << run.currentRoom << "\n";
    file << "tower " << run.tower << "\n";

    file << "deck " << run.player.masterDeck.size();
    for (DeckCard card : run.player.masterDeck)
    {
        file << " " << static_cast<int>(card.id);
    }
    file << "\n";

    file << "upgraded " << run.player.masterDeck.size();
    for (DeckCard card : run.player.masterDeck)
    {
        file << " " << (card.upgraded ? 1 : 0);
    }
    file << "\n";

    file << "relics " << run.relics.size();
    for (RelicId relic : run.relics)
    {
        file << " " << static_cast<int>(relic);
    }
    file << "\n";

    std::vector<int> cleared;
    for (int id = 0; id < run.map.GetRoomCount(); id++)
    {
        if (run.map.GetRoom(id).cleared)
        {
            cleared.push_back(id);
        }
    }
    file << "cleared " << cleared.size();
    for (int id : cleared)
    {
        file << " " << id;
    }
    file << "\n";

    file << "rng " << run.rng << "\n";
    file << "hard " << (run.hard ? 1 : 0) << "\n";

    file << "events " << run.seenEvents.size();
    for (EventId event : run.seenEvents)
    {
        file << " " << static_cast<int>(event);
    }
    file << "\n";

    file << "join " << run.joinChoices.size();
    for (CharacterId id : run.joinChoices)
    {
        file << " " << static_cast<int>(id);
    }
    file << "\n";
    return static_cast<bool>(file);
}

void SaveRun(const RunState &run)
{
    std::error_code error;
    std::filesystem::create_directories(GetSaveFolder(), error);
    if (!WriteRun(run, GetSavePath()))
    {
        TraceLog(LOG_WARNING, "Cannot write save file %s", GetSavePath().c_str());
    }
}

static bool ReadValue(std::ifstream &file, const char *key, int &value)
{
    std::string word;
    file >> word >> value;
    return file && word == key;
}

static bool ReadList(std::ifstream &file, const char *key, int limit, std::vector<int> &values)
{
    int count = 0;
    if (!ReadValue(file, key, count) || count < 0 || count > 1000)
    {
        return false;
    }
    values.clear();
    for (int i = 0; i < count; i++)
    {
        int value = -1;
        file >> value;
        if (!file || value < 0 || value >= limit)
        {
            return false;
        }
        values.push_back(value);
    }
    return true;
}

static bool ReadRunFields(std::ifstream &file, RunState &run)
{
    int version = 0;
    if (!ReadValue(file, "version", version) || version != saveVersion)
    {
        return false;
    }
    std::string word;
    unsigned long seedValue = 0;
    file >> word >> seedValue;
    if (!file || word != "seed")
    {
        return false;
    }

    run.seed = static_cast<std::uint32_t>(seedValue);
    int heroCount = 0;
    if (!ReadValue(file, "heroes", heroCount) || heroCount <= 0 || heroCount > characterCount)
    {
        return false;
    }
    run.player.heroes.clear();
    for (int i = 0; i < heroCount; i++)
    {
        int character = -1;
        HeroState hero;
        file >> character >> hero.hp >> hero.maxHp;
        if (!file || character < 0 || character >= characterCount || hero.maxHp <= 0 || hero.hp <= 0 || hero.hp > hero.maxHp)
        {
            return false;
        }
        hero.character = static_cast<CharacterId>(character);
        run.player.heroes.push_back(hero);
    }
    if (!ReadValue(file, "gold", run.gold) || !ReadValue(file, "room", run.currentRoom) || !ReadValue(file, "tower", run.tower))
    {
        return false;
    }
    if (run.gold < 0 || run.tower < 0 || run.tower >= towerCount)
    {
        return false;
    }

    std::vector<int> deck;
    std::vector<int> upgraded;
    std::vector<int> relics;
    std::vector<int> cleared;
    run.map = GenerateTowerMap(run.seed, run.tower);
    if (!ReadList(file, "deck", cardCount, deck) || !ReadList(file, "upgraded", 2, upgraded) ||
        upgraded.size() != deck.size() || !ReadList(file, "relics", relicCount, relics) ||
        !ReadList(file, "cleared", run.map.GetRoomCount(), cleared))
    {
        return false;
    }

    file >> word >> run.rng;
    if (!file || word != "rng")
    {
        return false;
    }

    int hard = 0;
    run.hard = ReadValue(file, "hard", hard) && hard == 1;
    std::vector<int> events;
    if (ReadList(file, "events", eventCount, events))
    {
        for (int event : events)
        {
            run.seenEvents.push_back(static_cast<EventId>(event));
        }
    }
    std::vector<int> join;
    if (ReadList(file, "join", characterCount, join))
    {
        for (int id : join)
        {
            run.joinChoices.push_back(static_cast<CharacterId>(id));
        }
    }

    for (int i = 0; i < static_cast<int>(deck.size()); i++)
    {
        run.player.masterDeck.push_back({static_cast<CardId>(deck[i]), upgraded[i] == 1});
    }
    for (int relic : relics)
    {
        run.relics.push_back(static_cast<RelicId>(relic));
    }
    for (int id : cleared)
    {
        run.map.MarkCleared(id);
    }
    return run.map.IsValidRoom(run.currentRoom) && run.map.GetRoom(run.currentRoom).cleared;
}

bool ReadRun(RunState &run, const std::string &path)
{
    std::ifstream file(path);
    if (!file)
    {
        return false;
    }

    RunState loaded;
    if (!ReadRunFields(file, loaded))
    {
        return false;
    }
    run = loaded;
    return true;
}

bool LoadRun(RunState &run)
{
    if (!ReadRun(run, GetSavePath()))
    {
        TraceLog(LOG_WARNING, "Save file %s is missing or damaged", GetSavePath().c_str());
        return false;
    }
    TraceLog(LOG_INFO, "Run loaded, seed %u", static_cast<unsigned>(run.seed));
    return true;
}

void DeleteSave()
{
    std::error_code error;
    std::filesystem::remove(GetSavePath(), error);
}
