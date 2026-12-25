#include <algorithm>
#include <memory>
#include <raylib.h>
#include "game.h"
#include "run/roster.h"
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
        OpenBattle();
        break;
    case RoomType::Boss:
        ChangeScreen(GameScreen::Lineup);
        break;
    case RoomType::Forge:
        OpenSkillPick(GameScreen::Map);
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

void Game::OpenBattle()
{
    const Room &room = GetCurrentRoom();
    StartBattle(room);
    PlayGameSound(assets.audio, room.type == RoomType::Boss ? SoundId::BossEncounter : SoundId::Encounter);
    ChangeScreen(GameScreen::Battle);
}

void Game::UpdateLineup()
{
    if (UpdateLineupScreen(lineup, run) != ScreenAction::TeamConfirmed || !FieldTeam(run, lineup.team))
    {
        return;
    }
    if (GetCurrentRoom().cleared)
    {
        SaveRun(run);
        ChangeScreen(GameScreen::Map);
        return;
    }
    OpenBattle();
}

void Game::FinishRoom()
{
    run.map.MarkCleared(run.currentRoom);
    BenchFallenHeroes(run);
    if (GetCurrentRoom().type == RoomType::Boss)
    {
        EnterNextTower(run);
    }
    SaveRun(run);
    OpenNextTower();
}

void Game::StartBattle(const Room &room)
{
    battle = std::make_unique<Battle>(run.player, room.enemies, run.relics, static_cast<std::uint32_t>(run.rng()), room.rule, run.hard);
    battleView = BattleScreenState{};
    PrepareBattleView(battleView, *battle);
    battleView.scene = GetRoomScene(assets, room, run.theme);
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

void Game::MeetEnemies()
{
    bool metNew = false;
    for (const Enemy &enemy : battle->GetEnemies())
    {
        metNew = MarkSeen(progress, enemy.id) || metNew;
    }
    if (metNew)
    {
        SaveProgress(progress);
    }
}

void Game::UpdateBattle(float deltaTime)
{
    if (!battle)
    {
        ChangeScreen(GameScreen::Map);
        return;
    }
    ScreenAction action = UpdateBattleScreen(battleView, *battle, assets, deltaTime);
    MeetEnemies();
    if (battle->GetResult() == BattleResult::Lost && HasSave())
    {
        DeleteSave();
    }
    if (action == ScreenAction::LeaveBattle)
    {
        OnBattleOver(battle->GetResult());
    }
}

void Game::OnBattleOver(BattleResult result)
{
    battle.reset();

    if (result == BattleResult::Lost)
    {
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
    ScreenAction action = UpdateRewardScreen(run, roomChoice);
    if (action == ScreenAction::OfferChosen)
    {
        TakeReward(roomChoice);
    }
    else if (action == ScreenAction::RewardSkipped)
    {
        run.rewardChoices.clear();
        FinishRoom();
    }
}

void Game::TakeReward(int choiceIndex)
{
    ::TakeReward(run, choiceIndex);
    FinishRoom();
}

void Game::UpdateRest()
{
    ScreenAction action = UpdateRestScreen(run, roomChoice);
    if (action == ScreenAction::RestTaken)
    {
        TakeRest();
    }
    else if (action == ScreenAction::UpgradeChosen)
    {
        OpenSkillPick(GameScreen::Rest);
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
    if (action == ScreenAction::SkillBought)
    {
        BuySkill(run, chosenItem);
        PlayGameSound(assets.audio, SoundId::Buy);
    }
    else if (action == ScreenAction::RelicBought)
    {
        BuyRelic(run, chosenItem);
        PlayGameSound(assets.audio, SoundId::Buy);
    }
    else if (action == ScreenAction::RelicsFused)
    {
        FuseRelics(run, GetFuseChoices(run)[0]);
        PlayGameSound(assets.audio, SoundId::Upgrade);
    }
    else if (action == ScreenAction::ShopRerolled)
    {
        RerollShop(run);
        PlayGameSound(assets.audio, SoundId::Coin);
    }
    else if (action == ScreenAction::TeamHealed)
    {
        BuyHeal(run, chosenItem);
        PlayGameSound(assets.audio, SoundId::Heal);
    }
    else if (action == ScreenAction::HeroRevived)
    {
        BuyRevive(run, chosenItem);
        PlayGameSound(assets.audio, SoundId::Heal);
    }
    else if (action == ScreenAction::ShopLeft)
    {
        FinishRoom();
    }
}

void Game::UpdateEvent(float deltaTime)
{
    int chosenIndex = -1;
    int hero = -1;
    ScreenAction action = UpdateEventScreen(eventView, run, chosenIndex, hero, deltaTime);
    if (action == ScreenAction::EventChoiceMade)
    {
        ChooseEventOption(chosenIndex, hero);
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

static std::vector<DeckCard> FindUpgrades(const RunState &before, const RunState &after)
{
    std::vector<DeckCard> found;
    for (int i = 0; i < GetRosterSize(after); i++)
    {
        const HeroState &hero = GetRosterHero(after, i);
        const HeroState &old = GetRosterHero(before, i);
        std::vector<DeckCard> skills = GetAllSkills(hero);
        for (const DeckCard &now : skills)
        {
            DeckCard plain{now.id, false, now.technique};
            std::vector<DeckCard> past = GetAllSkills(old);
            if (now.upgraded && std::find(past.begin(), past.end(), plain) != past.end())
            {
                found.push_back(now);
            }
        }
    }
    return found;
}

void Game::SaveEventResult() const
{
    if (!run.eventEnemies.empty() || !run.rewardChoices.empty())
    {
        return;
    }
    RunState after = run;
    after.map.MarkCleared(after.currentRoom);
    BenchFallenHeroes(after);
    SaveRun(after);
}

static RelicId FindGivenRelic(const RunState &before, const RunState &after)
{
    std::size_t place = 0;
    while (place < after.relics.size() && after.relics[place] == before.relics[place])
    {
        place++;
    }
    return before.relics[place];
}

void Game::ChooseEventOption(int choiceIndex, int hero)
{
    RunState before = run;
    eventView.result = ApplyEventChoice(run, choiceIndex, hero);
    eventView.chosen = choiceIndex;
    eventView.picking = -1;
    eventView.gotRelic = run.relics.size() > before.relics.size();
    eventView.gaveRelic = run.relics.size() < before.relics.size();
    if (eventView.gaveRelic)
    {
        eventView.givenRelic = FindGivenRelic(before, run);
    }
    eventView.skills = FindUpgrades(before, run);
    eventView.goldChange = run.gold - before.gold;
    eventView.rollTime = eventView.result.checked ? rollLength : 0.0f;
    if (eventView.result.checked)
    {
        PlayGameSound(assets.audio, SoundId::DiceRoll);
    }
    else
    {
        PlayGameSound(assets.audio, eventView.gotRelic ? SoundId::Relic : SoundId::Click);
    }
    SaveEventResult();
}

void Game::UpdateShrine()
{
    ScreenAction action = UpdateShrineScreen(run, roomChoice);
    if (action == ScreenAction::BloodOffered)
    {
        PlayGameSound(assets.audio, SoundId::Offer);
        StartReaction();
    }
    else if (action == ScreenAction::ShrineLeft)
    {
        FinishRoom();
    }
}

void Game::OpenSkillPick(GameScreen returnScreen)
{
    pickReturn = returnScreen;
    ChangeScreen(GameScreen::SkillPick);
}

void Game::UpdateSkillPick()
{
    int hero = -1;
    int skill = -1;
    ScreenAction action = UpdateSkillPickScreen(run.player, hero, skill);
    if (action == ScreenAction::SkillPicked && UpgradeSkill(run, hero, skill))
    {
        PlayGameSound(assets.audio, SoundId::Upgrade);
        FinishRoom();
    }
    else if (action == ScreenAction::BackPressed)
    {
        LeaveSkillPick();
    }
}

void Game::LeaveSkillPick()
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
