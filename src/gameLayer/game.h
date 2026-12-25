#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include "assets/assets.h"
#include "combat/battle.h"
#include "run/runState.h"
#include "screen/battle/battleScreen.h"
#include "screen/bestiary/bestiaryScreen.h"
#include "screen/characterSelect/characterSelectScreen.h"
#include "screen/deck/deckScreen.h"
#include "screen/event/eventScreen.h"
#include "screen/lineup/lineupScreen.h"
#include "screen/logo/logoScreen.h"
#include "screen/screen.h"
#include "screen/shop/shopScreen.h"
#include "screen/map/mapScreen.h"
#include "screen/team/teamScreen.h"
#include "screen/tutorial/tutorialScreen.h"
#include "settings/settings.h"

enum class Overlay
{
    None,
    Settings,
    Help,
    Deck,
    Team,
    Bestiary,
    Credits,
};

class Game
{
public:
    explicit Game(bool useFixedSeed = false, std::uint32_t seed = 0);
    ~Game();
    Game(const Game &) = delete;
    Game &operator=(const Game &) = delete;

    void Update(float deltaTime);
    void Draw() const;
    bool ShouldQuit() const { return quit; }

private:
    void ChangeScreen(GameScreen nextScreen);
    void StartRun();
    void ContinueRun();
    void StartBattle(const Room &room);
    void StartEventBattle();
    void LeaveEvent();
    void UpdateBattle(float deltaTime);
    void MeetEnemies();
    void OpenBestiary();
    void EnterRoom(int roomId);
    void OnBattleOver(BattleResult result);
    void TakeReward(int choiceIndex);
    void TakeRest();
    void SaveEventResult() const;
    void ChooseEventOption(int choiceIndex, int hero);
    void OpenSkillPick(GameScreen returnScreen);
    void LeaveSkillPick();
    void OpenNextTower();
    void FinishRoom();
    void DrawCursor() const;
    bool IsInRun() const;
    const Room &GetCurrentRoom() const { return run.map.GetRoom(run.currentRoom); }
    bool UpdateRunButtons();
    bool UpdatePause();
    void UpdateOverlay();
    void UpdateScreen(float deltaTime);
    void UpdateMenu();
    void UpdateTutorial(float deltaTime);
    void UpdateCharacterSelect();
    void UpdateReward();
    void UpdateRest();
    void UpdateSkillPick();
    void UpdateShrine();
    void UpdateLineup();
    void OpenBattle();
    void StartReaction();
    void UpdateReaction(float deltaTime);
    void FinishReaction();
    void UpdateShop(float deltaTime);
    void UpdateEvent(float deltaTime);
    void DrawScreen() const;
    void DrawSkillPick() const;
    void DrawOverlay() const;
    void ApplySettings();
    MusicTrack GetWantedMusic() const;
    MusicTrack GetBattleMusic() const;
    MusicTrack GetWantedAmbience() const;
    MusicTrack GetEventAmbience() const;
    void ChangeMusic(float deltaTime);

    Assets assets;

    GameScreen screen = GameScreen::Logo;
    bool quit = false;
    bool paused = false;
    Overlay overlay = Overlay::None;
    TeamScreenState teamView;
    BestiaryScreenState bestiary;
    TutorialState tutorial;
    MapScreenState mapView;
    int helpPage = 0;
    DeckScreenState deckView;
    GameScreen pickReturn = GameScreen::Map;
    Settings settings;
    Progress progress;
    float fadeTime = 0.0f;
    float reactionTime = 0.0f;
    int roomChoice = 0;
    MusicPlayer music;
    MusicPlayer ambience;
    bool hasSave = false;
    bool saveBroken = false;
    bool hasFixedSeed = false;
    std::uint32_t fixedSeed = 0;
    LogoScreenState logo;
    CharacterSelectState characterSelect;
    RunState run;
    std::unique_ptr<Battle> battle;
    BattleScreenState battleView;
    ShopScreenState shopView;
    EventScreenState eventView;
    LineupScreenState lineup;
};
