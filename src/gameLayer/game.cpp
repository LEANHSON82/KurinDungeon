#include <algorithm>
#include <random>
#include <raylib.h>
#include "game.h"
#include "run/runRules.h"
#include "save/saveGame.h"
#include "screen/battle/battleLayout.h"
#include "screen/characterSelect/characterSelectScreen.h"
#include "screen/deck/deckScreen.h"
#include "screen/end/endScreen.h"
#include "screen/help/helpScreen.h"
#include "screen/map/mapScreen.h"
#include "screen/menu/menuScreen.h"
#include "screen/recruit/recruitScreen.h"
#include "screen/pause/pauseMenu.h"
#include "screen/rest/restScreen.h"
#include "screen/settings/settingsScreen.h"
#include "screen/reward/rewardScreen.h"
#include "screen/shrine/shrineScreen.h"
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
    if (nextScreen == GameScreen::Shop)
    {
        shopView = ShopScreenState{};
    }
    if (nextScreen == GameScreen::Event)
    {
        eventView = EventScreenState{};
    }
    screen = nextScreen;
    fadeTime = fadeDuration;
    reactionTime = 0.0f;
    ResetHealthBar(restBar, GetTeamHp(run.player));
}

void Game::StartRun(CharacterId starter, bool hard)
{
    battle.reset();
    std::uint32_t seed = hasFixedSeed ? fixedSeed : std::random_device{}();
    StartNewRun(run, seed, hard, starter);
    TraceLog(LOG_INFO, "Run seed: %u", static_cast<unsigned>(run.seed));
    SaveRun(run);
}

void Game::ContinueRun()
{
    battle.reset();
    if (LoadRun(run))
    {
        ChangeScreen(run.joinChoices.empty() ? GameScreen::Map : GameScreen::Recruit);
        return;
    }
    DeleteSave();
    hasSave = false;
}

const char *Game::GetCardPickTitle() const
{
    if (pickReturn == GameScreen::Shop)
    {
        return "Remove a card";
    }
    if (pickMode == CardPickMode::Remove)
    {
        return "Offer a card";
    }
    if (pickReturn == GameScreen::Map)
    {
        return "Forge: upgrade a card";
    }
    return "Upgrade a card";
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
    case GameScreen::CardPick:
    case GameScreen::Recruit:
        return true;
    default:
        return false;
    }
}

bool Game::OpenPile()
{
    for (int i = 0; i < pileCount; i++)
    {
        if (battle && IsClicked(GetPileRect(i)))
        {
            shownPile = i;
            deckPage = 0;
            overlay = Overlay::Pile;
            return true;
        }
    }
    return false;
}

const std::vector<DeckCard> &Game::GetShownPile() const
{
    const Deck &deck = battle->GetDeck();
    if (shownPile == 0)
    {
        return deck.GetDrawPile();
    }
    return shownPile == 1 ? deck.GetDiscardPile() : deck.GetExhaustPile();
}

bool Game::UpdateRunButtons()
{
    bool choosingTarget = screen == GameScreen::Battle && battleView.selectedCard != -1;
    if (IsDeckRequested() && !choosingTarget)
    {
        deckPage = 0;
        overlay = Overlay::Deck;
        return true;
    }
    if (IsHelpRequested() && !choosingTarget)
    {
        helpPage = 0;
        overlay = Overlay::Help;
        return true;
    }
    if (screen == GameScreen::Battle && !choosingTarget && OpenPile())
    {
        return true;
    }
    if (IsPauseRequested() && !choosingTarget)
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
    if (overlay == Overlay::Deck || overlay == Overlay::Pile)
    {
        const std::vector<DeckCard> &cards = overlay == Overlay::Deck ? run.player.masterDeck : GetShownPile();
        if (UpdateDeckScreen(cards, deckPage) == ScreenAction::BackPressed)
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
    else if (action == ScreenAction::HelpPressed)
    {
        helpPage = 0;
        overlay = Overlay::Help;
    }
    else if (action == ScreenAction::SettingsPressed)
    {
        overlay = Overlay::Settings;
    }
    else if (action == ScreenAction::QuitPressed)
    {
        quit = true;
    }
}

void Game::UpdateCharacterSelect()
{
    ScreenAction action = UpdateCharacterSelectScreen(characterSelect, hasSave);
    if (action == ScreenAction::CharacterConfirmed)
    {
        StartRun(static_cast<CharacterId>(characterSelect.selected), characterSelect.hard);
        ChangeScreen(GameScreen::Map);
    }
    else if (action == ScreenAction::BackPressed)
    {
        ChangeScreen(GameScreen::Menu);
    }
}

void Game::UpdateScreen(float deltaTime)
{
    UpdateHealthBar(restBar, GetTeamHp(run.player), deltaTime);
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
    case GameScreen::CharacterSelect:
        UpdateCharacterSelect();
        break;
    case GameScreen::Map:
    {
        int chosenRoom = -1;
        if (UpdateMapScreen(run.map, run.currentRoom, chosenRoom) == ScreenAction::RoomChosen)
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
    case GameScreen::CardPick:
        UpdateCardPick();
        break;
    case GameScreen::Recruit:
    {
        int chosen = -1;
        if (UpdateRecruitScreen(run, chosen) == ScreenAction::HeroRecruited && RecruitHero(run, chosen))
        {
            SaveRun(run);
            PlayGameSound(assets.audio, SoundId::Relic);
            ChangeScreen(GameScreen::Map);
        }
        break;
    }
    case GameScreen::Shrine:
        UpdateShrine();
        break;
    case GameScreen::Shop:
        UpdateShop(deltaTime);
        break;
    case GameScreen::Event:
        UpdateEvent();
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

void Game::DrawCardPick() const
{
    if (pickReturn == GameScreen::Rest)
    {
        DrawRestScreen(run, restBar, reactionTime > 0.0f, assets);
    }
    else if (pickReturn == GameScreen::Shrine)
    {
        DrawShrineScreen(run, reactionTime > 0.0f, assets);
    }
    else if (pickReturn == GameScreen::Shop)
    {
        DrawShopScreen(shopView, run, assets);
    }
    else
    {
        DrawSceneBackdrop(assets, GetRoomScene(assets, GetCurrentRoom(), run.tower), 90);
    }
    DrawCardPickScreen(run.player.masterDeck, pickMode, pickPage, GetCardPickTitle(), assets);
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
            DrawMenuScreen(hasSave, assets);
        }
        else
        {
            DrawMenuBackdrop(assets);
        }
        break;
    case GameScreen::CharacterSelect:
        DrawCharacterSelectScreen(characterSelect, assets);
        break;
    case GameScreen::Map:
        DrawMapScreen(run, assets);
        break;
    case GameScreen::Battle:
        if (battle)
        {
            DrawBattleScreen(battleView, *battle, assets);
        }
        break;
    case GameScreen::Reward:
        DrawRewardScreen(run.rewardChoices, run.rewardGold, run.hasRewardRelic, run.rewardRelic, GetRoomScene(assets, GetCurrentRoom(), run.tower), assets);
        break;
    case GameScreen::Rest:
        DrawRestScreen(run, restBar, reactionTime > 0.0f, assets);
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
        DrawShrineScreen(run, reactionTime > 0.0f, assets);
        break;
    case GameScreen::CardPick:
        DrawCardPick();
        break;
    case GameScreen::Recruit:
        DrawRecruitScreen(run, assets);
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
    if (overlay == Overlay::Deck)
    {
        DrawDeckScreen(run.player.masterDeck, "Your deck: %d cards", deckPage, assets);
    }
    if (overlay == Overlay::Pile)
    {
        const char *titles[] = {"Cards left to draw: %d", "Used cards: %d", "Cards gone this battle: %d"};
        DrawDeckScreen(GetShownPile(), titles[shownPile], deckPage, assets);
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
        DrawDeckButton(assets, static_cast<int>(run.player.masterDeck.size()));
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
