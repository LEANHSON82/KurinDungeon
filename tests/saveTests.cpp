#include <cstdio>
#include <filesystem>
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

TEST(HardRunStaysHard)
{
    RunState run;
    StartTeamRun(run, 5, maxTeamSize, true);
    CHECK(WriteRun(run, testRunPath));
    RunState loaded;
    CHECK(ReadRun(loaded, testRunPath));
    CHECK(loaded.hard);
    CHECK_EQUAL(GetRestHeal(loaded), hardRestHeal);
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

TEST(MetEnemiesAreRemembered)
{
    Progress progress;
    CHECK_EQUAL(CountSeen(progress), 0);
    CHECK(MarkSeen(progress, EnemyId::Bat));
    CHECK(!MarkSeen(progress, EnemyId::Bat));
    CHECK(MarkSeen(progress, EnemyId::Captain));
    CHECK(WriteProgress(progress, testProgressPath));
    Progress loaded;
    CHECK(ReadProgress(loaded, testProgressPath));
    CHECK_EQUAL(CountSeen(loaded), 2);
    CHECK(loaded.seen[static_cast<int>(EnemyId::Bat)]);
    CHECK(loaded.seen[static_cast<int>(EnemyId::Captain)]);
    std::ofstream old(testProgressPath);
    old << "wins 1 0 0\nhardWins 0 0 0\nguide 1\n";
    old.close();
    CHECK(ReadProgress(loaded, testProgressPath));
    CHECK(loaded.guideDone);
    CHECK_EQUAL(CountSeen(loaded), 0);
    std::remove(testProgressPath);
}

TEST(SavedRunLoadsBackTheSame)
{
    RunState run;
    StartTeamRun(run, 31337);
    EnterNextTower(run);
    ChooseTheme(run, 1);
    int firstRoom = run.map.GetRoom(run.map.GetStartRoom()).next[0];
    run.currentRoom = firstRoom;
    run.map.MarkCleared(firstRoom);
    run.player.heroes[0].hp = 41;
    run.player.heroes[2].hp = 12;
    run.gold = 123;
    TakeOffer(run, {0, CardId::Execute, false});
    FindSkill(run.player.heroes[0], CardId::Execute)->upgraded = true;
    run.player.heroes[1].guard.upgraded = true;
    run.player.heroes[1].guard.technique = TechniqueId::HitBack;
    run.player.heroes[0].skills[0].technique = TechniqueId::BigBlow;
    run.relics.push_back(RelicId::WolfFang);
    run.relics.push_back(RelicId::BurningInk);
    run.seenEvents = {static_cast<EventId>(2), static_cast<EventId>(0)};
    run.rng();
    run.teamPick = TeamPick::Gap;
    run.bench[1].hp = 0;
    run.bench[2].hp = 9;
    run.bench[2].fought = true;
    run.themeChoices = {ThemeId::MercenaryCamp, ThemeId::BeastMoor};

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
    CHECK(loaded.teamPick == TeamPick::Gap);
    CHECK_EQUAL(loaded.bench.size(), run.bench.size());
    CHECK_EQUAL(loaded.bench[1].hp, 0);
    CHECK_EQUAL(loaded.bench[2].hp, 9);
    CHECK(loaded.bench[2].fought);
    CHECK(!loaded.bench[0].fought);
    CHECK(loaded.bench[3].character == run.bench[3].character);
    CHECK_EQUAL(loaded.tower, 1);
    CHECK(loaded.map.GetRoom(loaded.map.GetRoomCount() - 1).enemies == run.map.GetRoom(run.map.GetRoomCount() - 1).enemies);
    CHECK_EQUAL(loaded.currentRoom, firstRoom);
    CHECK(loaded.player.heroes[0].skills == run.player.heroes[0].skills);
    CHECK(loaded.player.heroes[3].skills == run.player.heroes[3].skills);
    CHECK_EQUAL(static_cast<int>(loaded.player.heroes[0].specials.size()), 2);
    CHECK(loaded.player.heroes[0].specials == run.player.heroes[0].specials);
    CHECK(loaded.player.heroes[0].specials[1].upgraded);
    CHECK(loaded.player.heroes[1].guard.upgraded);
    CHECK(loaded.player.heroes[1].guard.technique == TechniqueId::HitBack);
    CHECK(loaded.player.heroes[0].skills[0].technique == TechniqueId::BigBlow);
    CHECK(loaded.player.heroes[0].guard == run.player.heroes[0].guard);
    CHECK(loaded.theme == run.theme);
    CHECK(loaded.themeChoices == run.themeChoices);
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
    file << "version 13\nseed 5\nheroes 1\nhero 99 5 5 0 0 0\n";
    file.close();
    RunState run;
    run.gold = 7;
    CHECK(!ReadRun(run, testRunPath));
    CHECK_EQUAL(run.gold, 7);
    std::remove(testRunPath);
    CHECK(!ReadRun(run, "kurin_no_such_file.txt"));
}

TEST(ASaveWithAMissingOrFallenFighterIsRejected)
{
    RunState run;
    StartTeamRun(run, 5);
    run.player.heroes[0].hp = 0;
    CHECK(WriteRun(run, testRunPath));
    RunState loaded;
    CHECK(!ReadRun(loaded, testRunPath));
    run.player.heroes[0].hp = 5;
    CHECK(WriteRun(run, testRunPath));
    CHECK(ReadRun(loaded, testRunPath));
    run.bench.pop_back();
    CHECK(WriteRun(run, testRunPath));
    CHECK(!ReadRun(loaded, testRunPath));
    std::remove(testRunPath);
}

TEST(OldSaveVersionIsRejected)
{
    RunState run;
    StartTeamRun(run, 5);
    CHECK(WriteRun(run, testRunPath));
    std::ifstream file(testRunPath);
    std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    std::ofstream old(testRunPath);
    old << "version 11" << text.substr(text.find("\n"));
    old.close();
    CHECK(!ReadRun(run, testRunPath));
    std::remove(testRunPath);
}

TEST(ASaveCutShortIsRejected)
{
    RunState run;
    StartTeamRun(run, 5);
    CHECK(WriteRun(run, testRunPath));
    std::ifstream file(testRunPath);
    std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    std::ofstream cut(testRunPath);
    cut << text.substr(0, text.find("hard "));
    cut.close();
    CHECK(!ReadRun(run, testRunPath));
    std::remove(testRunPath);
}

TEST(AFailedSaveKeepsTheOldOne)
{
    RunState run;
    StartTeamRun(run, 5);
    run.gold = 11;
    CHECK(ReplaceSave(run, testRunPath));
    std::string draft = std::string(testRunPath) + ".new";
    std::filesystem::create_directory(draft);
    run.gold = 22;
    CHECK(!ReplaceSave(run, testRunPath));
    std::filesystem::remove(draft);
    RunState loaded;
    CHECK(ReadRun(loaded, testRunPath));
    CHECK_EQUAL(loaded.gold, 11);
    CHECK(ReplaceSave(run, testRunPath));
    CHECK(ReadRun(loaded, testRunPath));
    CHECK_EQUAL(loaded.gold, 22);
    CHECK(!std::filesystem::exists(draft));
    std::remove(testRunPath);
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
