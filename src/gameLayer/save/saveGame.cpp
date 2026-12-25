#include "saveGame.h"
#include <filesystem>
#include <fstream>
#include <string>
#include <raylib.h>
#include "save/saveFolder.h"
#include "cards/cardDatabase.h"
#include "cards/skillBag.h"
#include "cards/technique.h"
#include "characters/characterDatabase.h"
#include "run/roster.h"
#include "run/runRules.h"

const int saveVersion = 15;

static std::string GetSavePath()
{
    return GetSaveFolder() + "run.txt";
}

static std::string GetOldSavePath()
{
    return GetSaveFolder() + "run-old.txt";
}

bool HasSave()
{
    return std::filesystem::exists(GetSavePath());
}

static void WriteSkills(std::ofstream &file, const char *key, const std::vector<DeckCard> &skills)
{
    file << key << " " << skills.size();
    for (DeckCard skill : skills)
    {
        file << " " << static_cast<int>(skill.id);
    }
    file << "\nupgraded " << skills.size();
    for (DeckCard skill : skills)
    {
        file << " " << (skill.upgraded ? 1 : 0);
    }
    file << "\ntechniques " << skills.size();
    for (DeckCard skill : skills)
    {
        file << " " << static_cast<int>(skill.technique);
    }
    file << "\n";
}

static void WriteHero(std::ofstream &file, const HeroState &hero)
{
    file << "hero " << static_cast<int>(hero.character) << " " << hero.hp << " " << hero.maxHp << " " << static_cast<int>(hero.guard.id) << " " << (hero.guard.upgraded ? 1 : 0) << " " << (hero.fought ? 1 : 0) << " " << static_cast<int>(hero.guard.technique) << "\n";
    WriteSkills(file, "skills", hero.skills);
    WriteSkills(file, "specials", hero.specials);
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
    file << "heroes " << run.player.heroes.size() << "\n";
    for (const HeroState &hero : run.player.heroes)
    {
        WriteHero(file, hero);
    }
    file << "bench " << run.bench.size() << "\n";
    for (const HeroState &hero : run.bench)
    {
        WriteHero(file, hero);
    }
    file << "pick " << static_cast<int>(run.teamPick) << "\n";
    file << "gold " << run.gold << "\n";
    file << "room " << run.currentRoom << "\n";
    file << "tower " << run.tower << "\n";
    file << "theme " << static_cast<int>(run.theme) << "\n";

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

    file << "themes " << run.themeChoices.size();
    for (ThemeId id : run.themeChoices)
    {
        file << " " << static_cast<int>(id);
    }
    file << "\n";
    file.close();
    return !file.fail();
}

bool ReplaceSave(const RunState &run, const std::string &path)
{
    std::string draft = path + ".new";
    if (!WriteRun(run, draft))
    {
        return false;
    }
    std::error_code error;
    std::filesystem::rename(draft, path, error);
    return !error;
}

void SaveRun(const RunState &run)
{
    std::error_code error;
    std::filesystem::create_directories(GetSaveFolder(), error);
    if (!ReplaceSave(run, GetSavePath()))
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

static bool CanCarry(CardId id, TechniqueId technique)
{
    return technique == TechniqueId::None || FitsTechnique(GetCard(id), technique);
}

static bool ReadSkills(std::ifstream &file, const char *key, CardOwner owner, std::vector<DeckCard> &skills)
{
    std::vector<int> ids;
    std::vector<int> upgraded;
    std::vector<int> techniques;
    if (!ReadList(file, key, cardCount, ids) || !ReadList(file, "upgraded", 2, upgraded) || !ReadList(file, "techniques", techniqueCount, techniques))
    {
        return false;
    }
    if (upgraded.size() != ids.size() || techniques.size() != ids.size())
    {
        return false;
    }
    skills.clear();
    for (std::size_t i = 0; i < ids.size(); i++)
    {
        CardId id = static_cast<CardId>(ids[i]);
        TechniqueId technique = static_cast<TechniqueId>(techniques[i]);
        if (GetCard(id).owner != owner || GetCard(id).kind == CardKind::Guard || !CanCarry(id, technique))
        {
            return false;
        }
        skills.push_back({id, upgraded[i] == 1, technique});
    }
    return true;
}

static bool ReadSpecials(std::ifstream &file, HeroState &hero, CardOwner owner)
{
    std::vector<DeckCard> specials;
    if (!ReadSkills(file, "specials", owner, specials))
    {
        return false;
    }
    int tier = 0;
    for (DeckCard special : specials)
    {
        if (GetCard(special.id).tier <= tier)
        {
            return false;
        }
        tier = GetCard(special.id).tier;
    }
    hero.specials = specials;
    return true;
}

static bool ReadHero(std::ifstream &file, HeroState &hero)
{
    int character = -1;
    int hp = 0;
    int maxHp = 0;
    int guard = -1;
    int guardUpgraded = 0;
    int fought = 0;
    int technique = 0;
    if (!ReadValue(file, "hero", character))
    {
        return false;
    }
    file >> hp >> maxHp >> guard >> guardUpgraded >> fought >> technique;
    if (!file || character < 0 || character >= characterCount || maxHp <= 0 || hp < 0 || hp > maxHp || guard < 0 || guard >= cardCount || technique < 0 || technique >= techniqueCount)
    {
        return false;
    }
    hero = MakeHero(static_cast<CharacterId>(character));
    hero.hp = hp;
    hero.fought = fought == 1;
    hero.maxHp = maxHp;
    CardOwner owner = GetCharacter(hero.character).cardOwner;
    hero.guard = {static_cast<CardId>(guard), guardUpgraded == 1, static_cast<TechniqueId>(technique)};
    if (GetCard(hero.guard.id).owner != owner || GetCard(hero.guard.id).kind != CardKind::Guard || !CanCarry(hero.guard.id, hero.guard.technique))
    {
        return false;
    }
    if (!ReadSkills(file, "skills", owner, hero.skills) || static_cast<int>(hero.skills.size()) != baseSkillCount)
    {
        return false;
    }
    return ReadSpecials(file, hero, owner);
}

static bool ReadHeroes(std::ifstream &file, const char *key, std::vector<HeroState> &heroes)
{
    int count = 0;
    if (!ReadValue(file, key, count) || count < 0 || count > characterCount)
    {
        return false;
    }
    heroes.clear();
    for (int i = 0; i < count; i++)
    {
        HeroState hero;
        if (!ReadHero(file, hero))
        {
            return false;
        }
        heroes.push_back(hero);
    }
    return true;
}

static bool IsRosterWhole(const RunState &run)
{
    int teamSize = static_cast<int>(run.player.heroes.size());
    if (teamSize < 1 || teamSize > maxTeamSize || GetRosterSize(run) != characterCount)
    {
        return false;
    }
    for (int i = 0; i < characterCount; i++)
    {
        if (FindRosterHero(run, static_cast<CharacterId>(i)) == -1)
        {
            return false;
        }
    }
    for (const HeroState &hero : run.player.heroes)
    {
        if (hero.hp <= 0)
        {
            return false;
        }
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
    int pick = 0;
    if (!ReadHeroes(file, "heroes", run.player.heroes) || !ReadHeroes(file, "bench", run.bench) || !ReadValue(file, "pick", pick) || !IsRosterWhole(run))
    {
        return false;
    }
    if (pick < 0 || pick >= static_cast<int>(TeamPick::Count))
    {
        return false;
    }
    run.teamPick = static_cast<TeamPick>(pick);
    if (!ReadValue(file, "gold", run.gold) || !ReadValue(file, "room", run.currentRoom) || !ReadValue(file, "tower", run.tower))
    {
        return false;
    }
    if (run.gold < 0 || run.tower < 0 || run.tower >= towerCount)
    {
        return false;
    }
    int theme = -1;
    if (!ReadValue(file, "theme", theme) || theme < 0 || theme >= themeCount || GetTheme(static_cast<ThemeId>(theme)).tower != run.tower)
    {
        return false;
    }
    run.theme = static_cast<ThemeId>(theme);

    std::vector<int> relics;
    std::vector<int> cleared;
    run.map = GenerateTowerMap(run.seed, run.tower, run.theme);
    if (!ReadList(file, "relics", relicCount, relics) || !ReadList(file, "cleared", run.map.GetRoomCount(), cleared))
    {
        return false;
    }

    file >> word >> run.rng;
    if (!file || word != "rng")
    {
        return false;
    }

    int hard = 0;
    std::vector<int> events;
    std::vector<int> themes;
    if (!ReadValue(file, "hard", hard) || !ReadList(file, "events", eventCount, events) || !ReadList(file, "themes", themeCount, themes))
    {
        return false;
    }
    run.hard = hard == 1;
    for (int event : events)
    {
        run.seenEvents.push_back(static_cast<EventId>(event));
    }
    for (int id : themes)
    {
        run.themeChoices.push_back(static_cast<ThemeId>(id));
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

void SetSaveAside()
{
    std::error_code error;
    std::filesystem::rename(GetSavePath(), GetOldSavePath(), error);
    if (error)
    {
        TraceLog(LOG_WARNING, "Cannot rename save file %s", GetSavePath().c_str());
    }
}
