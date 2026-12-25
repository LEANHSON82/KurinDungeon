#include <algorithm>
#include <random>
#include <raylib.h>
#include "game.h"
#include "relics/relicDatabase.h"
#include "run/roster.h"
#include "run/runRules.h"
#include "save/saveGame.h"
#include "screen/credits/creditsScreen.h"
#include "screen/characterSelect/characterSelectScreen.h"
#include "screen/deck/deckScreen.h"
#include "screen/end/endScreen.h"
#include "screen/help/helpScreen.h"
#include "screen/map/mapScreen.h"
#include "screen/menu/menuScreen.h"
#include "screen/pause/pauseMenu.h"
#include "screen/rest/restScreen.h"
#include "screen/settings/settingsScreen.h"
#include "screen/reward/rewardScreen.h"
#include "screen/shrine/shrineScreen.h"
#include "screen/theme/themeScreen.h"
#include "screen/ui/widget.h"
#include "screen/treasure/treasureScreen.h"

const float fadeDuration = 0.35f;

Game::Game(bool useFixedSeed, std::uint32_t seed)
    : hasFixedSeed(useFixedSeed), fixedSeed(seed)
{
    LoadAssets(assets);
    settings = LoadSettings();
    progress = LoadProgress();
    ApplySettings();
    HideCursor();
}

Game::~Game()
{
    battle.reset();
    UnloadAssets(assets);
}

void Game::ApplySettings()
{
    SetLanguage(settings.language);
    SetSoundLevel(assets.audio, settings.soundVolume);
    if (settings.fullscreen != IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE))
    {
        ToggleBorderlessWindowed();
    }
}

void Game::ChangeScreen(GameScreen nextScreen)
{
    if (nextScreen == GameScreen::Logo)
    {
        logo = LogoScreenState{};
    }
    if (nextScreen == GameScreen::Menu)
    {
        hasSave = HasSave();
    }
    if (nextScreen == GameScreen::CharacterSelect)
    {
        characterSelect = CharacterSelectState{};
        characterSelect.progress = progress;
    }
    if (nextScreen == GameScreen::Map)
    {
        OpenMapView(mapView, run.map, run.currentRoom);
    }
    if (nextScreen == GameScreen::Shop)
    {
        shopView = ShopScreenState{};
    }
    if (nextScreen == GameScreen::Lineup)
    {
        OpenLineup(lineup, run);
    }
    if (nextScreen == GameScreen::Event)
    {
        eventView = EventScreenState{};
    }
    screen = nextScreen;
    fadeTime = fadeDuration;
    reactionTime = 0.0f;
    roomChoice = 0;
}

void Game::StartRun()
{
    battle.reset();
    std::uint32_t seed = hasFixedSeed ? fixedSeed : std::random_device{}();
    StartNewRun(run, seed, characterSelect.team, GetStartingRelics()[characterSelect.relic], characterSelect.hard);
    TraceLog(LOG_INFO, "Run seed: %u", static_cast<unsigned>(run.seed));
    SaveRun(run);
}

void Game::OpenNextTower()
{
    if (!run.themeChoices.empty())
    {
        ChangeScreen(GameScreen::ThemeChoice);
        return;
    }
    ChangeScreen(run.teamPick == TeamPick::None ? GameScreen::Map : GameScreen::Lineup);
}

void Game::ContinueRun()
{
    battle.reset();
    if (LoadRun(run))
    {
        OpenNextTower();
        return;
    }
    SetSaveAside();
    hasSave = false;
    saveBroken = true;
}

void Game::DrawCursor() const
{
    const float cursorScale = 4.0f;
    const float cursorTip = 2.0f;
    Vector2 mouse = GetMousePosition();
    DrawTextureEx(assets.cursor, {mouse.x - cursorTip * cursorScale, mouse.y - cursorTip * cursorScale}, 0.0f, cursorScale, WHITE);
}

bool Game::IsInRun() const
{
    switch (screen)
    {
    case GameScreen::Map:
    case GameScreen::Battle:
    case GameScreen::Reward:
    case GameScreen::Rest:
    case GameScreen::Shop:
    case GameScreen::Event:
    case GameScreen::Treasure:
    case GameScreen::Shrine:
    case GameScreen::SkillPick:
    case GameScreen::Lineup:
    case GameScreen::ThemeChoice:
        return true;
    default:
        return false;
    }
}

void Game::OpenBestiary()
{
    bestiary = BestiaryScreenState{};
    bestiary.enemy = GetFirstSeen(progress);
    overlay = Overlay::Bestiary;
}

bool Game::UpdateRunButtons()
{
    bool dragging = screen == GameScreen::Battle && battleView.dragging;
    bool choosing = screen == GameScreen::Battle && (battleView.selectedHero != -1 || battleView.specialHero != -1);
    if (dragging || (choosing && IsKeyPressed(KEY_ESCAPE)))
    {
        return false;
    }
    if (IsDeckRequested())
    {
        overlay = Overlay::Deck;
        deckView = DeckScreenState{};
        return true;
    }
    if (IsTeamRequested())
    {
        overlay = Overlay::Team;
        teamView = TeamScreenState{};
        return true;
    }
    if (IsHelpRequested())
    {
        helpPage = 0;
        overlay = Overlay::Help;
        return true;
    }
    if (IsPauseRequested())
    {
        paused = true;
        return true;
    }
    return false;
}

bool Game::UpdatePause()
{
    if (!paused)
    {
        return UpdateRunButtons();
    }

    ScreenAction action = UpdatePauseMenu();
    if (action == ScreenAction::ResumePressed)
    {
        paused = false;
    }
    else if (action == ScreenAction::BestiaryPressed)
    {
        OpenBestiary();
    }
    else if (action == ScreenAction::HelpPressed)
    {
        helpPage = 0;
        overlay = Overlay::Help;
    }
    else if (action == ScreenAction::SettingsPressed)
    {
        overlay = Overlay::Settings;
    }
    else if (action == ScreenAction::ReturnToMenu)
    {
        paused = false;
        battle.reset();
        ChangeScreen(GameScreen::Menu);
    }
    else if (action == ScreenAction::QuitPressed)
    {
        quit = true;
    }
    return true;
}

void Game::UpdateOverlay()
{
    if (overlay == Overlay::Help)
    {
        if (UpdateHelpScreen(helpPage) == ScreenAction::BackPressed)
        {
            overlay = Overlay::None;
        }
        return;
    }
    if (overlay == Overlay::Deck)
    {
        if (UpdateDeckScreen(deckView, run) == ScreenAction::BackPressed)
        {
            overlay = Overlay::None;
        }
        return;
    }
    if (overlay == Overlay::Team)
    {
        if (UpdateTeamScreen(teamView) == ScreenAction::BackPressed)
        {
            overlay = Overlay::None;
        }
        return;
    }
    if (overlay == Overlay::Bestiary)
    {
        if (UpdateBestiaryScreen(bestiary, progress) == ScreenAction::BackPressed)
        {
            overlay = Overlay::None;
        }
        return;
    }
    if (overlay == Overlay::Credits)
    {
        if (UpdateCreditsScreen() == ScreenAction::BackPressed)
        {
            overlay = Overlay::None;
        }
        return;
    }

    ScreenAction action = UpdateSettingsScreen(settings);
    if (action == ScreenAction::SettingsChanged)
    {
        ApplySettings();
        PlayGameSound(assets.audio, SoundId::Click);
    }
    else if (action == ScreenAction::BackPressed)
    {
        SaveSettings(settings);
        overlay = Overlay::None;
    }
}

void Game::Update(float deltaTime)
{
    GameScreen screenBefore = screen;
    Overlay overlayBefore = overlay;
    bool pausedBefore = paused;
    fadeTime = std::max(0.0f, fadeTime - deltaTime);

    if (overlay != Overlay::None)
    {
        UpdateOverlay();
    }
    else if (!IsInRun() || !UpdatePause())
    {
        UpdateScreen(deltaTime);
    }

    if (overlay != overlayBefore || paused != pausedBefore)
    {
        bool opened = overlay != Overlay::None || (paused && overlayBefore == Overlay::None);
        PlayGameSound(assets.audio, opened ? SoundId::Open : SoundId::Close);
    }
    else if (screen != screenBefore)
    {
        PlayGameSound(assets.audio, SoundId::Click);
    }
    ChangeMusic(deltaTime);
}

void Game::UpdateMenu()
{
    ScreenAction action = UpdateMenuScreen(hasSave);
    if (action == ScreenAction::StartPressed)
    {
        ChangeScreen(GameScreen::CharacterSelect);
    }
    else if (action == ScreenAction::ContinuePressed)
    {
        ContinueRun();
    }
    else if (action == ScreenAction::TutorialPressed)
    {
        ChangeScreen(GameScreen::Tutorial);
    }
    else if (action == ScreenAction::BestiaryPressed)
    {
        OpenBestiary();
    }
    else if (action == ScreenAction::SettingsPressed)
    {
        overlay = Overlay::Settings;
    }
    else if (action == ScreenAction::CreditsPressed)
    {
        overlay = Overlay::Credits;
    }
    else if (action == ScreenAction::QuitPressed)
    {
        quit = true;
    }
}

void Game::UpdateTutorial(float deltaTime)
{
    ScreenAction action = UpdateTutorialScreen(tutorial, assets, deltaTime);
    if (action == ScreenAction::HelpPressed)
    {
        helpPage = 0;
        overlay = Overlay::Help;
    }
    else if (action == ScreenAction::BackPressed)
    {
        ChangeScreen(GameScreen::Menu);
    }
}

void Game::UpdateCharacterSelect()
{
    ScreenAction action = UpdateCharacterSelectScreen(characterSelect, hasSave);
    if (action == ScreenAction::CharacterConfirmed)
    {
        StartRun();
        OpenNextTower();
    }
    else if (action == ScreenAction::BackPressed)
    {
        ChangeScreen(GameScreen::Menu);
    }
}

void Game::UpdateScreen(float deltaTime)
{
    if (reactionTime > 0.0f)
    {
        UpdateReaction(deltaTime);
        return;
    }

    switch (screen)
    {
    case GameScreen::Logo:
        if (UpdateLogoScreen(logo, deltaTime) == ScreenAction::LogoFinished)
        {
            ChangeScreen(GameScreen::Menu);
        }
        break;
    case GameScreen::Menu:
        UpdateMenu();
        break;
    case GameScreen::Tutorial:
        UpdateTutorial(deltaTime);
        break;
    case GameScreen::CharacterSelect:
        UpdateCharacterSelect();
        break;
    case GameScreen::Map:
    {
        int chosenRoom = -1;
        if (UpdateMapScreen(mapView, run.map, run.currentRoom, chosenRoom, deltaTime) == ScreenAction::RoomChosen)
        {
            EnterRoom(chosenRoom);
        }
        break;
    }
    case GameScreen::Battle:
        UpdateBattle(deltaTime);
        break;
    case GameScreen::Reward:
        UpdateReward();
        break;
    case GameScreen::Rest:
        UpdateRest();
        break;
    case GameScreen::SkillPick:
        UpdateSkillPick();
        break;
    case GameScreen::ThemeChoice:
    {
        int chosen = -1;
        if (UpdateThemeScreen(run, chosen) == ScreenAction::ThemeChosen && ChooseTheme(run, chosen))
        {
            SaveRun(run);
            OpenNextTower();
        }
        break;
    }
    case GameScreen::Lineup:
        UpdateLineup();
        break;
    case GameScreen::Shrine:
        UpdateShrine();
        break;
    case GameScreen::Shop:
        UpdateShop(deltaTime);
        break;
    case GameScreen::Event:
        UpdateEvent(deltaTime);
        break;
    case GameScreen::Treasure:
        if (UpdateTreasureScreen() == ScreenAction::TreasureTaken)
        {
            PlayGameSound(assets.audio, SoundId::Chest);
            StartReaction();
        }
        break;
    case GameScreen::Victory:
    case GameScreen::GameOver:
        if (UpdateEndScreen() == ScreenAction::ReturnToMenu)
        {
            ChangeScreen(GameScreen::Menu);
        }
        break;
    }
}

void Game::DrawSkillPick() const
{
    DrawSkillPickScreen(run.player, pickReturn == GameScreen::Map ? "Forge: upgrade a skill" : "Upgrade a skill", assets);
}

void Game::DrawScreen() const
{
    switch (screen)
    {
    case GameScreen::Logo:
        DrawLogoScreen(logo, assets);
        break;
    case GameScreen::Menu:
        if (overlay == Overlay::None)
        {
            DrawMenuScreen(hasSave, saveBroken, assets);
        }
        else
        {
            DrawMenuBackdrop(assets);
        }
        break;
    case GameScreen::Tutorial:
        DrawTutorialScreen(tutorial, assets);
        break;
    case GameScreen::CharacterSelect:
        DrawCharacterSelectScreen(characterSelect, assets);
        break;
    case GameScreen::Map:
        DrawMapScreen(mapView, run, assets);
        break;
    case GameScreen::Battle:
        if (battle)
        {
            DrawBattleScreen(battleView, *battle, assets);
        }
        break;
    case GameScreen::Reward:
        DrawRewardScreen(run, roomChoice, GetRoomScene(assets, GetCurrentRoom(), run.theme), assets);
        break;
    case GameScreen::Rest:
        DrawRestScreen(run, roomChoice, reactionTime > 0.0f, assets);
        break;
    case GameScreen::Shop:
        DrawShopScreen(shopView, run, assets);
        break;
    case GameScreen::Event:
        DrawEventScreen(eventView, run, assets);
        break;
    case GameScreen::Treasure:
        DrawTreasureScreen(run, reactionTime > 0.0f, assets);
        break;
    case GameScreen::Shrine:
        DrawShrineScreen(run, roomChoice, reactionTime > 0.0f, assets);
        break;
    case GameScreen::SkillPick:
        DrawSkillPick();
        break;
    case GameScreen::ThemeChoice:
        DrawThemeScreen(run, assets);
        break;
    case GameScreen::Lineup:
        DrawLineupScreen(lineup, run, assets);
        break;
    case GameScreen::Victory:
        DrawEndScreen(run, true, assets);
        break;
    case GameScreen::GameOver:
        DrawEndScreen(run, false, assets);
        break;
    }
}

void Game::DrawOverlay() const
{
    if (overlay == Overlay::Settings)
    {
        DrawSettingsScreen(settings, assets);
    }
    if (overlay == Overlay::Help)
    {
        DrawHelpScreen(helpPage, assets);
    }
    if (overlay == Overlay::Team)
    {
        DrawTeamScreen(teamView, run, assets);
    }
    if (overlay == Overlay::Bestiary)
    {
        DrawBestiaryScreen(bestiary, progress, assets);
    }
    if (overlay == Overlay::Credits)
    {
        DrawCreditsScreen(assets);
    }
    if (overlay == Overlay::Deck)
    {
        DrawDeckScreen(run, deckView, assets);
    }
}

void Game::Draw() const
{
    SetHoverEnabled(!paused && overlay == Overlay::None);
    DrawScreen();
    if (IsInRun())
    {
        DrawPauseButton(assets);
        DrawHelpButton(assets);
        DrawDeckButton(assets);
        DrawTeamButton(assets, CountLivingHeroes(run));
    }

    SetHoverEnabled(overlay == Overlay::None);
    if (paused)
    {
        DrawPauseMenu(assets);
    }

    SetHoverEnabled(true);
    DrawOverlay();
    DrawScreenShade(static_cast<unsigned char>(255.0f * fadeTime / fadeDuration));
    DrawCursor();
}
