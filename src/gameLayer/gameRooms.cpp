#include <memory>
#include <raylib.h>
#include "game.h"
#include "run/runRules.h"
#include "save/saveGame.h"
#include "screen/rest/restScreen.h"
#include "screen/reward/rewardScreen.h"
#include "screen/shrine/shrineScreen.h"

const float reactionDuration = 1.8f;
const float shortestReaction = 0.4f;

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

void Game::FinishRoom()
{
    run.map.MarkCleared(run.currentRoom);
    if (GetCurrentRoom().type == RoomType::Boss)
    {
        EnterNextTower(run);
    }
    SaveRun(run);
    ChangeScreen(GameScreen::Map);
}

void Game::StartBattle(const Room &room)
{
    battle = std::make_unique<Battle>(run.player, room.enemies, run.relics, static_cast<std::uint32_t>(run.rng()), room.rule, run.hard);
    battleView = BattleScreenState{};
    PrepareBattleView(battleView, *battle);
    battleView.scene = GetRoomScene(assets, room, run.tower);
    if (!progress.guideDone)
    {
        progress.guideDone = true;
        SaveProgress(progress);
        helpPage = 0;
        overlay = Overlay::Help;
    }
}

void Game::StartEventBattle()
{
    battle = std::make_unique<Battle>(run.player, run.eventEnemies, run.relics, static_cast<std::uint32_t>(run.rng()), BattleRule::None, run.hard);
    battleView = BattleScreenState{};
    PrepareBattleView(battleView, *battle);
    battleView.scene = GetEventScene(assets, run.event);
    PlayGameSound(assets.audio, SoundId::Encounter);
    ChangeScreen(GameScreen::Battle);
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

void Game::OnBattleOver(BattleResult result)
{
    battle.reset();

    if (result == BattleResult::Lost)
    {
        DeleteSave();
        ChangeScreen(GameScreen::GameOver);
        return;
    }

    if (GetCurrentRoom().type == RoomType::Boss && IsLastTower(run))
    {
        run.map.MarkCleared(run.currentRoom);
        DeleteSave();
        for (const HeroState &hero : run.player.heroes)
        {
            AddWin(progress, hero.character, run.hard);
        }
        SaveProgress(progress);
        ChangeScreen(GameScreen::Victory);
        return;
    }

    GiveBattleRewards(run);
    PlayGameSound(assets.audio, run.hasRewardRelic ? SoundId::Relic : SoundId::Coin);
    ChangeScreen(GameScreen::Reward);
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

void Game::TakeReward(int choiceIndex)
{
    AddRewardCard(run, choiceIndex);
    FinishRoom();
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

void Game::TakeRest()
{
    RestAtFire(run);
    PlayGameSound(assets.audio, SoundId::Heal);
    StartReaction();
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
    else if (action == ScreenAction::ShopRerolled)
    {
        RerollShop(run);
        PlayGameSound(assets.audio, SoundId::Coin);
    }
    else if (action == ScreenAction::ShopLeft)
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
        LeaveEvent();
    }
}

void Game::LeaveEvent()
{
    if (!run.eventEnemies.empty())
    {
        StartEventBattle();
    }
    else if (!run.rewardChoices.empty())
    {
        ChangeScreen(GameScreen::Reward);
    }
    else
    {
        FinishRoom();
    }
}

void Game::ChooseEventOption(int choiceIndex)
{
    std::size_t relicsBefore = run.relics.size();
    std::size_t cardsBefore = run.player.masterDeck.size();
    eventView.lucky = ApplyEventChoice(run, choiceIndex);
    eventView.chosen = choiceIndex;
    eventView.gotRelic = run.relics.size() > relicsBefore;
    eventView.gotCard = run.player.masterDeck.size() > cardsBefore;
    PlayGameSound(assets.audio, eventView.gotRelic ? SoundId::Relic : SoundId::Click);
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

void Game::OpenCardPick(CardPickMode mode, GameScreen returnScreen)
{
    pickMode = mode;
    pickReturn = returnScreen;
    pickPage = 0;
    ChangeScreen(GameScreen::CardPick);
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
