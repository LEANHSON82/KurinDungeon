#include "game.h"

void Game::ChangeMusic(float deltaTime)
{
    UpdateMusicPlayer(music, assets.audio, GetWantedMusic(), settings.musicVolume, deltaTime);
    UpdateMusicPlayer(ambience, assets.audio, GetWantedAmbience(), settings.soundVolume, deltaTime);
}

MusicTrack Game::GetWantedMusic() const
{
    MusicTrack mapMusic = run.tower == 0 ? MusicTrack::FirstMap : MusicTrack::SecondMap;
    switch (screen == GameScreen::SkillPick ? pickReturn : screen)
    {
    case GameScreen::Logo:
        return MusicTrack::None;
    case GameScreen::Tutorial:
        return tutorial.battle ? MusicTrack::FirstBattle : MusicTrack::Menu;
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
    switch (GetCurrentRoom().type)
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
    switch (screen == GameScreen::SkillPick ? pickReturn : screen)
    {
    case GameScreen::Map:
    case GameScreen::Shrine:
        return MusicTrack::NightForest;
    case GameScreen::Event:
        return GetEventAmbience();
    case GameScreen::Rest:
        return MusicTrack::Campfire;
    case GameScreen::Treasure:
        return MusicTrack::Cave;
    default:
        return MusicTrack::None;
    }
}

MusicTrack Game::GetEventAmbience() const
{
    switch (run.event)
    {
    case EventId::HiddenSpring:
    case EventId::GhostFerry:
    case EventId::TrollBridge:
        return MusicTrack::Stream;
    case EventId::LostScroll:
    case EventId::CursedChest:
    case EventId::RuinedLibrary:
    case EventId::ShadowMirror:
        return MusicTrack::Cave;
    case EventId::WanderingSmith:
    case EventId::DemonContract:
    case EventId::DemonKitchen:
        return MusicTrack::Campfire;
    case EventId::OldShrine:
    case EventId::ForgettingPool:
    case EventId::Crossroads:
    case EventId::LanternNight:
        return MusicTrack::NightForest;
    default:
        return MusicTrack::DayForest;
    }
}
