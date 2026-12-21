#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include "assets/assets.h"
#include "combat/battle.h"
#include "run/runState.h"
#include "screen/battle/battleScreen.h"
#include "screen/characterSelect/characterSelectScreen.h"
#include "screen/deck/deckScreen.h"
#include "screen/event/eventScreen.h"
#include "screen/logo/logoScreen.h"
#include "screen/screen.h"
#include "screen/shop/shopScreen.h"
#include "settings/settings.h"

enum class Overlay
{
    None,
    Settings,
    Help,
    Deck,
    Pile,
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
    void StartRun(CharacterId character, bool hard);
    void ContinueRun();
    void StartBattle(const Room &room);
    void StartEventBattle();
    void LeaveEvent();
    void UpdateBattle(float deltaTime);
    void EnterRoom(int roomId);
    void OnBattleOver(BattleResult result);
    void TakeReward(int choiceIndex);
    void TakeRest();
    void ChooseEventOption(int choiceIndex);
    void OpenCardPick(CardPickMode mode, GameScreen returnScreen);
    void PickCard(int deckIndex);
    void LeaveCardPick();
    const char *GetCardPickTitle() const;
    void FinishRoom();
    void DrawCursor() const;
    bool IsInRun() const;
    const Room &GetCurrentRoom() const { return run.map.GetRoom(run.currentRoom); }
    bool UpdateRunButtons();
    bool UpdatePause();
    void UpdateOverlay();
    bool OpenPile();
    const std::vector<DeckCard> &GetShownPile() const;
    void UpdateScreen(float deltaTime);
    void UpdateMenu();
    void UpdateCharacterSelect();
    void UpdateReward();
    void UpdateRest();
    void UpdateCardPick();
    void UpdateShrine();
    void StartReaction();
    void UpdateReaction(float deltaTime);
    void FinishReaction();
    void UpdateShop(float deltaTime);
    void UpdateEvent();
    void DrawScreen() const;
    void DrawCardPick() const;
    void DrawOverlay() const;
    void ApplySettings();
    MusicTrack GetWantedMusic() const;
    MusicTrack GetBattleMusic() const;
    MusicTrack GetWantedAmbience() const;
    void ChangeMusic(float deltaTime);

    Assets assets;

    GameScreen screen = GameScreen::Logo;
    bool quit = false;
    bool paused = false;
    Overlay overlay = Overlay::None;
    int helpPage = 0;
    int deckPage = 0;
    int shownPile = 0;
    int pickPage = 0;
    CardPickMode pickMode = CardPickMode::Upgrade;
    GameScreen pickReturn = GameScreen::Map;
    Settings settings;
    Progress progress;
    float fadeTime = 0.0f;
    float reactionTime = 0.0f;
    HealthBar restBar;
    MusicPlayer music;
    MusicPlayer ambience;
    bool hasSave = false;
    bool hasFixedSeed = false;
    std::uint32_t fixedSeed = 0;
    LogoScreenState logo;
    CharacterSelectState characterSelect;
    RunState run;
    std::unique_ptr<Battle> battle;
    BattleScreenState battleView;
    ShopScreenState shopView;
    EventScreenState eventView;
};
