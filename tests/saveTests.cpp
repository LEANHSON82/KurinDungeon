#include <cstdio>
#include <fstream>
#include <string>
#include "testing.h"
#include "run/runRules.h"
#include "save/saveGame.h"
#include "settings/settings.h"

const char *testRunPath = "kurin_test_run.txt";
const char *testSettingsPath = "kurin_test_settings.txt";

TEST(SavedRunLoadsBackTheSame)
{
    RunState run;
    StartNewRun(run, CharacterId::Archer, 31337);
    EnterNextTower(run);
    int firstRoom = run.map.GetRoom(run.map.GetStartRoom()).next[0];
    run.currentRoom = firstRoom;
    run.map.MarkCleared(firstRoom);
    run.player.hp = 41;
    run.gold = 123;
    run.player.masterDeck.push_back({CardId::Bulwark, true});
    run.relics.push_back(RelicId::WolfFang);
    run.rng();

    CHECK(WriteRun(run, testRunPath));
    RunState loaded;
    CHECK(ReadRun(loaded, testRunPath));
    CHECK(loaded.player.character == run.player.character);
    CHECK_EQUAL(loaded.seed, run.seed);
    CHECK_EQUAL(loaded.player.hp, 41);
    CHECK_EQUAL(loaded.player.maxHp, run.player.maxHp);
    CHECK_EQUAL(loaded.gold, 123);
    CHECK_EQUAL(loaded.tower, 1);
    CHECK(loaded.map.GetRoom(loaded.map.GetRoomCount() - 1).enemies == run.map.GetRoom(run.map.GetRoomCount() - 1).enemies);
    CHECK_EQUAL(loaded.currentRoom, firstRoom);
    CHECK(loaded.player.masterDeck == run.player.masterDeck);
    CHECK(loaded.relics == run.relics);
    CHECK(loaded.map.GetRoom(firstRoom).cleared);
    CHECK_EQUAL(loaded.map.GetRoomCount(), run.map.GetRoomCount());
    CHECK(loaded.rng == run.rng);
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
    settings.language = Language::English;
    CHECK(WriteSettings(settings, testSettingsPath));

    Settings loaded;
    CHECK(ReadSettings(loaded, testSettingsPath));
    CHECK_EQUAL(loaded.musicVolume, 30);
    CHECK_EQUAL(loaded.soundVolume, 100);
    CHECK(loaded.fullscreen);
    CHECK(loaded.language == Language::English);
    std::remove(testSettingsPath);
}

TEST(OldSettingsFileStartsInVietnamese)
{
    std::ofstream file(testSettingsPath);
    file << "music 40\nsound 80\nfullscreen 0\n";
    file.close();
    Settings settings;
    CHECK(ReadSettings(settings, testSettingsPath));
    CHECK_EQUAL(settings.musicVolume, 40);
    CHECK(settings.language == Language::Vietnamese);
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
