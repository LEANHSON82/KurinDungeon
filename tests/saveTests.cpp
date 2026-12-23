#include <cstdio>
#include <fstream>
#include <string>
#include "testing.h"
#include "testHelpers.h"
#include "run/runRules.h"
#include "save/progress.h"
#include "save/saveGame.h"
#include "settings/settings.h"

const char *testRunPath = "kurin_test_run.txt";
const char *testSettingsPath = "kurin_test_settings.txt";
const char *testProgressPath = "kurin_test_progress.txt";

TEST(HardRunStaysHardAndOldSavesAreNormal)
{
    RunState run;
    StartTeamRun(run, 5, true);
    CHECK(WriteRun(run, testRunPath));
    RunState loaded;
    CHECK(ReadRun(loaded, testRunPath));
    CHECK(loaded.hard);
    CHECK_EQUAL(GetRestHeal(loaded), hardRestHeal);

    std::ifstream file(testRunPath);
    std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    std::ofstream old(testRunPath);
    old << text.substr(0, text.find("hard "));
    old.close();
    CHECK(ReadRun(loaded, testRunPath));
    CHECK(!loaded.hard);
    std::remove(testRunPath);
}

TEST(FirstWinUnlocksHard)
{
    Progress progress;
    CHECK(!IsHardUnlocked(progress));
    AddWin(progress, CharacterId::Wizard, false);
    CHECK(IsHardUnlocked(progress));
    AddWin(progress, CharacterId::Wizard, true);
    CHECK(WriteProgress(progress, testProgressPath));
    Progress loaded;
    CHECK(ReadProgress(loaded, testProgressPath));
    CHECK_EQUAL(loaded.wins[static_cast<int>(CharacterId::Wizard)], 1);
    CHECK_EQUAL(loaded.hardWins[static_cast<int>(CharacterId::Wizard)], 1);
    CHECK_EQUAL(loaded.wins[0], 0);
    std::remove(testProgressPath);
}

TEST(PracticeBattleIsRememberedAndOldProgressFilesStillLoad)
{
    Progress progress;
    CHECK(WriteProgress(progress, testProgressPath));
    Progress loaded;
    loaded.guideDone = true;
    CHECK(ReadProgress(loaded, testProgressPath));
    CHECK(!loaded.guideDone);
    progress.guideDone = true;
    CHECK(WriteProgress(progress, testProgressPath));
    CHECK(ReadProgress(loaded, testProgressPath));
    CHECK(loaded.guideDone);
    std::ofstream old(testProgressPath);
    old << "wins 1 0 0\nhardWins 0 0 0\n";
    old.close();
    CHECK(ReadProgress(loaded, testProgressPath));
    CHECK(!loaded.guideDone);
    CHECK_EQUAL(loaded.wins[0], 1);
    std::remove(testProgressPath);
}

TEST(SavedRunLoadsBackTheSame)
{
    RunState run;
    StartTeamRun(run, 31337);
    EnterNextTower(run);
    int firstRoom = run.map.GetRoom(run.map.GetStartRoom()).next[0];
    run.currentRoom = firstRoom;
    run.map.MarkCleared(firstRoom);
    run.player.heroes[0].hp = 41;
    run.player.heroes[2].hp = 12;
    run.gold = 123;
    run.player.masterDeck.push_back({CardId::Bulwark, true});
    run.relics.push_back(RelicId::WolfFang);
    run.relics.push_back(RelicId::BurningInk);
    run.seenEvents = {static_cast<EventId>(2), static_cast<EventId>(0)};
    run.rng();
    run.joinChoices = {CharacterId::Wizard, CharacterId::Archer};

    CHECK(WriteRun(run, testRunPath));
    RunState loaded;
    CHECK(ReadRun(loaded, testRunPath));
    CHECK(loaded.player.heroes[0].character == run.player.heroes[0].character);
    CHECK_EQUAL(loaded.seed, run.seed);
    CHECK_EQUAL(loaded.player.heroes[0].hp, 41);
    CHECK_EQUAL(loaded.player.heroes[0].maxHp, run.player.heroes[0].maxHp);
    CHECK_EQUAL(loaded.player.heroes.size(), run.player.heroes.size());
    CHECK_EQUAL(loaded.player.heroes[2].hp, 12);
    CHECK(loaded.player.heroes[2].character == run.player.heroes[2].character);
    CHECK_EQUAL(loaded.gold, 123);
    CHECK_EQUAL(static_cast<int>(loaded.joinChoices.size()), 2);
    CHECK(loaded.joinChoices[0] == CharacterId::Wizard);
    CHECK(loaded.joinChoices[1] == CharacterId::Archer);
    CHECK_EQUAL(loaded.tower, 1);
    CHECK(loaded.map.GetRoom(loaded.map.GetRoomCount() - 1).enemies == run.map.GetRoom(run.map.GetRoomCount() - 1).enemies);
    CHECK_EQUAL(loaded.currentRoom, firstRoom);
    CHECK(loaded.player.masterDeck == run.player.masterDeck);
    CHECK(loaded.relics == run.relics);
    CHECK(loaded.map.GetRoom(firstRoom).cleared);
    CHECK_EQUAL(loaded.map.GetRoomCount(), run.map.GetRoomCount());
    CHECK(loaded.rng == run.rng);
    CHECK(loaded.seenEvents == run.seenEvents);
    std::remove(testRunPath);
}

TEST(DamagedSaveIsRejected)
{
    std::ofstream file(testRunPath);
    file << "version 2\ncharacter 99\nseed 5\n";
    file.close();
    RunState run;
    run.gold = 7;
    CHECK(!ReadRun(run, testRunPath));
    CHECK_EQUAL(run.gold, 7);
    std::remove(testRunPath);
    CHECK(!ReadRun(run, "kurin_no_such_file.txt"));
}

TEST(SettingsLoadBackTheSame)
{
    Settings settings;
    settings.musicVolume = 30;
    settings.soundVolume = 100;
    settings.fullscreen = true;
    settings.language = Language::Vietnamese;
    CHECK(WriteSettings(settings, testSettingsPath));

    Settings loaded;
    CHECK(ReadSettings(loaded, testSettingsPath));
    CHECK_EQUAL(loaded.musicVolume, 30);
    CHECK_EQUAL(loaded.soundVolume, 100);
    CHECK(loaded.fullscreen);
    CHECK(loaded.language == Language::Vietnamese);
    std::remove(testSettingsPath);
}

TEST(OldSettingsFileStartsInEnglish)
{
    std::ofstream file(testSettingsPath);
    file << "music 40\nsound 80\nfullscreen 0\n";
    file.close();
    Settings settings;
    CHECK(ReadSettings(settings, testSettingsPath));
    CHECK_EQUAL(settings.musicVolume, 40);
    CHECK(settings.language == Language::English);
    std::remove(testSettingsPath);
}

TEST(DamagedSettingsKeepDefaults)
{
    std::ofstream file(testSettingsPath);
    file << "music 500\nsound 80\nfullscreen 0\n";
    file.close();
    Settings settings;
    CHECK(!ReadSettings(settings, testSettingsPath));
    CHECK_EQUAL(settings.musicVolume, Settings{}.musicVolume);
    std::remove(testSettingsPath);
}
