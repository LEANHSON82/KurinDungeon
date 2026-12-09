#include "assets.h"

void PlayGameSound(const Sound &sound)
{
    if (IsSoundReady(sound))
    {
        PlaySound(sound);
    }
}

void SetSoundLevel(const Assets &assets, int percent)
{
    const Sound sounds[] = {assets.playCard, assets.hit, assets.block, assets.victory, assets.defeat,
                            assets.click, assets.coin, assets.heal, assets.relic};
    for (const Sound &sound : sounds)
    {
        if (IsSoundReady(sound))
        {
            SetSoundVolume(sound, percent / 100.0f);
        }
    }
}

static Music GetMusic(const Assets &assets, MusicTrack track)
{
    switch (track)
    {
    case MusicTrack::None:
        break;
    case MusicTrack::Menu:
        return assets.menuMusic;
    case MusicTrack::Map:
        return assets.mapMusic;
    case MusicTrack::Battle:
        return assets.battleMusic;
    case MusicTrack::Boss:
        return assets.bossMusic;
    }
    return Music{};
}

void SetMusicLevel(const Assets &assets, int percent)
{
    const MusicTrack tracks[] = {MusicTrack::Menu, MusicTrack::Map, MusicTrack::Battle, MusicTrack::Boss};
    for (MusicTrack track : tracks)
    {
        Music music = GetMusic(assets, track);
        if (IsMusicReady(music))
        {
            SetMusicVolume(music, percent / 100.0f);
        }
    }
}

void StartMusic(const Assets &assets, MusicTrack track)
{
    Music music = GetMusic(assets, track);
    if (IsMusicReady(music))
    {
        PlayMusicStream(music);
    }
}

void StopMusic(const Assets &assets, MusicTrack track)
{
    Music music = GetMusic(assets, track);
    if (IsMusicReady(music))
    {
        StopMusicStream(music);
    }
}

void UpdateMusic(const Assets &assets, MusicTrack track)
{
    Music music = GetMusic(assets, track);
    if (IsMusicReady(music))
    {
        UpdateMusicStream(music);
    }
}
