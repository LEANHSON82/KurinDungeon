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
#include "screen/pause/pauseMenu.h"
#include "screen/rest/restScreen.h"
#include "screen/settings/settingsScreen.h"
#include "screen/reward/rewardScreen.h"
#include "screen/shrine/shrineScreen.h"
#include "screen/ui/widget.h"
#include "screen/treasure/treasureScreen.h"

const float fadeDuration = 0.35f;
const float reactionDuration = 1.8f;
const float shortestReaction = 0.4f;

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

MusicTrack Game::GetWantedMusic() const
{
    MusicTrack mapMusic = run.tower == 0 ? MusicTrack::FirstMap : MusicTrack::SecondMap;
    switch (screen == GameScreen::CardPick ? pickReturn : screen)
    {
    case GameScreen::Logo:
        return MusicTrack::None;
    case GameScreen::Battle:
        return GetBattleMusic();
    case GameScreen::Reward:
    case GameScreen::Victory:
        return MusicTrack::Victory;
    case GameScreen::GameOver:
        return MusicTrack::Defeat;
    case GameScreen::Shop:
        return MusicTrack::Shop;
    case GameScreen::Rest:
        return MusicTrack::Rest;
    case GameScreen::Shrine:
    case GameScreen::Event:
        return MusicTrack::Shrine;
    default:
        return IsInRun() ? mapMusic : MusicTrack::Menu;
    }
}

MusicTrack Game::GetBattleMusic() const
{
    if (battle && battleView.finished)
    {
        return battle->GetResult() == BattleResult::Won ? MusicTrack::Victory : MusicTrack::Defeat;
    }
    bool firstTower = run.tower == 0;
    switch (run.map.GetRoom(run.currentRoom).type)
    {
    case RoomType::Boss:
        return firstTower ? MusicTrack::FirstBoss : MusicTrack::SecondBoss;
    case RoomType::Elite:
    case RoomType::Arena:
        return MusicTrack::Elite;
    default:
        return firstTower ? MusicTrack::FirstBattle : MusicTrack::SecondBattle;
    }
}

MusicTrack Game::GetWantedAmbience() const
{
    switch (screen == GameScreen::CardPick ? pickReturn : screen)
    {
    case GameScreen::Map:
    case GameScreen::Shrine:
    case GameScreen::Event:
        return MusicTrack::NightForest;
    case GameScreen::Rest:
        return MusicTrack::Campfire;
    case GameScreen::Treasure:
        return MusicTrack::Cave;
    default:
        return MusicTrack::None;
    }
}

void Game::ChangeMusic(float deltaTime)
{
    UpdateMusicPlayer(music, assets.audio, GetWantedMusic(), settings.musicVolume, deltaTime);
    UpdateMusicPlayer(ambience, assets.audio, GetWantedAmbience(), settings.soundVolume, deltaTime);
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
    ResetHealthBar(restBar, run.player.hp);
}

void Game::StartRun(CharacterId character, bool hard)
{
    battle.reset();
    std::uint32_t seed = hasFixedSeed ? fixedSeed : std::random_device{}();
    StartNewRun(run, character, seed, hard);
    TraceLog(LOG_INFO, "Run seed: %u", static_cast<unsigned>(run.seed));
    SaveRun(run);
}

void Game::ContinueRun()
{
    battle.reset();
    if (LoadRun(run))
    {
        ChangeScreen(GameScreen::Map);
        return;
    }
    DeleteSave();
    hasSave = false;
}

void Game::StartBattle(const Room &room)
{
    battle = std::make_unique<Battle>(run.player, room.enemies, run.relics, static_cast<std::uint32_t>(run.rng()), room.rule, run.hard);
    battleView = BattleScreenState{};
    PrepareBattleView(battleView, *battle);
    battleView.scene = GetRoomScene(assets, room, run.tower);
}

void Game::UpdateBattle(float deltaTime)
{
    if (!battle)
    {
        ChangeScreen(GameScreen::Map);
        return;
    }
    if (UpdateBattleScreen(battleView, *battle, assets, deltaTime) != ScreenAction::LeaveBattle)
    {
        return;
    }

    OnBattleOver(battle->GetResult());
}

void Game::EnterRoom(int roomId)
{
    if (!run.map.CanVisit(run.currentRoom, roomId))
    {
        return;
    }

    const Room &room = run.map.GetRoom(roomId);
    run.currentRoom = roomId;
    PlayGameSound(assets.audio, SoundId::Step);
    RollRoomContents(run);
    switch (room.type)
    {
    case RoomType::Combat:
    case RoomType::Elite:
    case RoomType::Arena:
    case RoomType::Boss:
        StartBattle(room);
        PlayGameSound(assets.audio, room.type == RoomType::Boss ? SoundId::BossEncounter : SoundId::Encounter);
        ChangeScreen(GameScreen::Battle);
        break;
    case RoomType::Forge:
        OpenCardPick(CardPickMode::Upgrade, GameScreen::Map);
        break;
    case RoomType::Shrine:
        ChangeScreen(GameScreen::Shrine);
        break;
    case RoomType::Rest:
        ChangeScreen(GameScreen::Rest);
        break;
    case RoomType::Shop:
        ChangeScreen(GameScreen::Shop);
        break;
    case RoomType::Event:
        ChangeScreen(GameScreen::Event);
        break;
    case RoomType::Treasure:
        ChangeScreen(GameScreen::Treasure);
        break;
    case RoomType::Start:
        break;
    }
}

void Game::OnBattleOver(BattleResult result)
{
    battle.reset();

    if (result == BattleResult::Lost)
    {
        DeleteSave();
        ChangeScreen(GameScreen::GameOver);
        return;
    }

    if (run.map.GetRoom(run.currentRoom).type == RoomType::Boss && IsLastTower(run))
    {
        run.map.MarkCleared(run.currentRoom);
        DeleteSave();
        AddWin(progress, run.player.character, run.hard);
        SaveProgress(progress);
        ChangeScreen(GameScreen::Victory);
        return;
    }

    GiveBattleRewards(run);
    PlayGameSound(assets.audio, run.hasRewardRelic ? SoundId::Relic : SoundId::Coin);
    ChangeScreen(GameScreen::Reward);
}

void Game::TakeReward(int choiceIndex)
{
    AddRewardCard(run, choiceIndex);
    FinishRoom();
}

void Game::TakeRest()
{
    RestAtFire(run);
    PlayGameSound(assets.audio, SoundId::Heal);
    StartReaction();
}

void Game::ChooseEventOption(int choiceIndex)
{
    std::size_t relicsBefore = run.relics.size();
    std::size_t cardsBefore = run.player.masterDeck.size();
    ApplyEventChoice(run, choiceIndex);
    eventView.chosen = choiceIndex;
    eventView.gotRelic = run.relics.size() > relicsBefore;
    eventView.gotCard = run.player.masterDeck.size() > cardsBefore;
    PlayGameSound(assets.audio, eventView.gotRelic ? SoundId::Relic : SoundId::Click);
}

void Game::StartReaction()
{
    reactionTime = reactionDuration;
}

void Game::UpdateReaction(float deltaTime)
{
    reactionTime -= deltaTime;
    bool skipped = IsKeyPressed(KEY_ENTER) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool canSkip = reactionTime < reactionDuration - shortestReaction;
    if (reactionTime <= 0.0f || (skipped && canSkip))
    {
        FinishReaction();
    }
}

void Game::FinishReaction()
{
    if (screen == GameScreen::Treasure)
    {
        OpenTreasure(run);
    }
    else if (screen == GameScreen::Shrine)
    {
        OfferBlood(run);
    }
    FinishRoom();
}

void Game::OpenCardPick(CardPickMode mode, GameScreen returnScreen)
{
    pickMode = mode;
    pickReturn = returnScreen;
    pickPage = 0;
    ChangeScreen(GameScreen::CardPick);
}

void Game::PickCard(int deckIndex)
{
    if (pickReturn == GameScreen::Shop)
    {
        BuyRemoval(run, deckIndex);
        PlayGameSound(assets.audio, SoundId::Buy);
        ChangeScreen(GameScreen::Shop);
        return;
    }
    if (pickMode == CardPickMode::Upgrade)
    {
        UpgradeDeckCard(run, deckIndex);
        PlayGameSound(assets.audio, SoundId::Upgrade);
    }
    else
    {
        OfferCard(run, deckIndex);
        PlayGameSound(assets.audio, SoundId::Offer);
    }
    FinishRoom();
}

void Game::LeaveCardPick()
{
    if (pickReturn == GameScreen::Map)
    {
        FinishRoom();
        return;
    }
    ChangeScreen(pickReturn);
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

void Game::FinishRoom()
{
    run.map.MarkCleared(run.currentRoom);
    if (run.map.GetRoom(run.currentRoom).type == RoomType::Boss)
    {
        EnterNextTower(run);
    }
    SaveRun(run);
    ChangeScreen(GameScreen::Map);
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

bool Game::UpdatePause()
{
    if (!paused)
    {
        bool choosingTarget = screen == GameScreen::Battle && battleView.selectedCard != -1;
        if (IsDeckRequested() && !choosingTarget)
        {
            deckPage = 0;
            overlay = Overlay::Deck;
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

void Game::UpdateReward()
{
    int chosenIndex = -1;
    ScreenAction action = UpdateRewardScreen(run.rewardChoices, chosenIndex);
    if (action == ScreenAction::CardChosen)
    {
        TakeReward(chosenIndex);
    }
    else if (action == ScreenAction::RewardSkipped)
    {
        run.rewardChoices.clear();
        FinishRoom();
    }
}

void Game::UpdateRest()
{
    ScreenAction action = UpdateRestScreen();
    if (action == ScreenAction::RestTaken)
    {
        TakeRest();
    }
    else if (action == ScreenAction::UpgradeChosen)
    {
        OpenCardPick(CardPickMode::Upgrade, GameScreen::Rest);
    }
}

void Game::UpdateCardPick()
{
    int chosenIndex = -1;
    ScreenAction action = UpdateCardPickScreen(run.player.masterDeck, pickMode, pickPage, chosenIndex);
    if (action == ScreenAction::CardPicked)
    {
        PickCard(chosenIndex);
    }
    else if (action == ScreenAction::BackPressed)
    {
        LeaveCardPick();
    }
}

void Game::UpdateShrine()
{
    ScreenAction action = UpdateShrineScreen(run);
    if (action == ScreenAction::BloodOffered)
    {
        PlayGameSound(assets.audio, SoundId::Offer);
        StartReaction();
    }
    else if (action == ScreenAction::CardOfferChosen)
    {
        OpenCardPick(CardPickMode::Remove, GameScreen::Shrine);
    }
    else if (action == ScreenAction::ShrineLeft)
    {
        FinishRoom();
    }
}

void Game::UpdateEvent()
{
    int chosenIndex = -1;
    ScreenAction action = UpdateEventScreen(eventView, run, chosenIndex);
    if (action == ScreenAction::EventChoiceMade)
    {
        ChooseEventOption(chosenIndex);
    }
    else if (action == ScreenAction::EventLeft)
    {
        FinishRoom();
    }
}

void Game::UpdateShop(float deltaTime)
{
    int chosenItem = -1;
    ScreenAction action = UpdateShopScreen(shopView, run, chosenItem, deltaTime);
    if (action == ScreenAction::ItemBought)
    {
        BuyItem(run, chosenItem);
        PlayGameSound(assets.audio, SoundId::Buy);
    }
    else if (action == ScreenAction::RemovalChosen)
    {
        OpenCardPick(CardPickMode::Remove, GameScreen::Shop);
    }
    else if (action == ScreenAction::ShopLeft)
    {
        FinishRoom();
    }
}

void Game::UpdateScreen(float deltaTime)
{
    UpdateHealthBar(restBar, run.player.hp, deltaTime);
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
        DrawSceneBackdrop(assets, GetRoomScene(assets, run.map.GetRoom(run.currentRoom), run.tower), 90);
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
            DrawSceneBackdrop(assets, assets.menuForest, 0);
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
        DrawRewardScreen(run.rewardChoices, run.rewardGold, run.hasRewardRelic, run.rewardRelic, GetRoomScene(assets, run.map.GetRoom(run.currentRoom), run.tower), assets);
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
