#include "audio.h"
#include <algorithm>
#include "assets.h"

const float musicFadeTime = 0.6f;
const float pitchChange = 0.04f;

struct SoundFile
{
    SoundId id;
    const char *name;
};

struct MusicFile
{
    MusicTrack track;
    const char *name;
};

static const SoundFile soundFiles[] = {
    {SoundId::Hover, "hover"},
    {SoundId::Click, "click"},
    {SoundId::Open, "open"},
    {SoundId::Close, "close"},
    {SoundId::Denied, "denied"},
    {SoundId::CardPick, "card_pick"},
    {SoundId::CardPlay, "card_play"},
    {SoundId::Dice, "dice"},
    {SoundId::DiceRoll, "dice_roll"},
    {SoundId::SwordSwing, "sword_swing"},
    {SoundId::SwordHit, "sword_hit"},
    {SoundId::SwordBlocked, "sword_blocked"},
    {SoundId::BowSwing, "bow_swing"},
    {SoundId::BowHit, "bow_hit"},
    {SoundId::BowBlocked, "bow_blocked"},
    {SoundId::FireSwing, "fire_swing"},
    {SoundId::FireHit, "fire_hit"},
    {SoundId::ClawSwing, "claw_swing"},
    {SoundId::SlimeSwing, "slime_swing"},
    {SoundId::OrcSwing, "orc_swing"},
    {SoundId::BodyHit, "body_hit"},
    {SoundId::Block, "block"},
    {SoundId::Heal, "heal"},
    {SoundId::Buff, "buff"},
    {SoundId::Debuff, "debuff"},
    {SoundId::Poison, "poison"},
    {SoundId::Burn, "burn"},
    {SoundId::Death, "death"},
    {SoundId::OrcDeath, "orc_death"},
    {SoundId::Summon, "summon"},
    {SoundId::Encounter, "encounter"},
    {SoundId::BossEncounter, "boss_encounter"},
    {SoundId::Step, "step"},
    {SoundId::Chest, "chest"},
    {SoundId::Buy, "buy"},
    {SoundId::Coin, "coin"},
    {SoundId::Relic, "relic"},
    {SoundId::Upgrade, "upgrade"},
    {SoundId::Offer, "offer"},
};

static const MusicFile musicFiles[] = {
    {MusicTrack::Menu, "menu"},
    {MusicTrack::FirstMap, "map_1"},
    {MusicTrack::SecondMap, "map_2"},
    {MusicTrack::Shop, "shop"},
    {MusicTrack::Rest, "rest"},
    {MusicTrack::Shrine, "shrine"},
    {MusicTrack::FirstBattle, "battle_1"},
    {MusicTrack::SecondBattle, "battle_2"},
    {MusicTrack::Elite, "elite"},
    {MusicTrack::FirstBoss, "boss_1"},
    {MusicTrack::SecondBoss, "boss_2"},
    {MusicTrack::Victory, "victory"},
    {MusicTrack::Defeat, "defeat"},
    {MusicTrack::NightForest, "night"},
    {MusicTrack::Campfire, "fire"},
    {MusicTrack::Cave, "cave"},
    {MusicTrack::DayForest, "day"},
    {MusicTrack::Stream, "stream"},
};

void LoadAudio(GameAudio &audio)
{
    for (const SoundFile &file : soundFiles)
    {
        std::vector<Sound> &variants = audio.sounds[static_cast<int>(file.id)];
        const char *path = ResourcePath(TextFormat("sounds/%s_1.ogg", file.name));
        while (FileExists(path))
        {
            variants.push_back(LoadSound(path));
            int next = static_cast<int>(variants.size()) + 1;
            path = ResourcePath(TextFormat("sounds/%s_%d.ogg", file.name, next));
        }
    }
    for (const MusicFile &file : musicFiles)
    {
        const char *path = ResourcePath(TextFormat("music/%s.ogg", file.name));
        if (FileExists(path))
        {
            audio.music[static_cast<int>(file.track)] = LoadMusicStream(path);
        }
    }
    audio.music[static_cast<int>(MusicTrack::Defeat)].looping = false;
}

void UnloadAudio(GameAudio &audio)
{
    for (std::vector<Sound> &variants : audio.sounds)
    {
        for (Sound sound : variants)
        {
            UnloadSound(sound);
        }
        variants.clear();
    }
    for (Music &music : audio.music)
    {
        if (IsMusicReady(music))
        {
            UnloadMusicStream(music);
        }
        music = Music{};
    }
}

void PlayGameSound(const GameAudio &audio, SoundId id)
{
    const std::vector<Sound> &variants = audio.sounds[static_cast<int>(id)];
    if (variants.empty())
    {
        return;
    }
    Sound sound = variants[GetRandomValue(0, static_cast<int>(variants.size()) - 1)];
    SetSoundPitch(sound, 1.0f + pitchChange * GetRandomValue(-100, 100) / 100.0f);
    PlaySound(sound);
}

void SetSoundLevel(const GameAudio &audio, int percent)
{
    for (const std::vector<Sound> &variants : audio.sounds)
    {
        for (Sound sound : variants)
        {
            SetSoundVolume(sound, percent / 100.0f);
        }
    }
}

static void StopTrack(const Music &music, MusicTrack track)
{
    if (!IsMusicReady(music))
    {
        return;
    }
    if (track == MusicTrack::FirstMap || track == MusicTrack::SecondMap)
    {
        PauseMusicStream(music);
        return;
    }
    StopMusicStream(music);
}

void UpdateMusicPlayer(MusicPlayer &player, const GameAudio &audio, MusicTrack wanted, int percent, float deltaTime)
{
    float step = deltaTime / musicFadeTime;
    if (player.track != wanted)
    {
        player.loudness -= step;
        if (player.loudness <= 0.0f)
        {
            StopTrack(audio.music[static_cast<int>(player.track)], player.track);
            player.track = wanted;
            player.loudness = 0.0f;
            if (IsMusicReady(audio.music[static_cast<int>(wanted)]))
            {
                PlayMusicStream(audio.music[static_cast<int>(wanted)]);
            }
        }
    }
    else
    {
        player.loudness = std::min(1.0f, player.loudness + step);
    }

    const Music &music = audio.music[static_cast<int>(player.track)];
    if (IsMusicReady(music))
    {
        SetMusicVolume(music, player.loudness * percent / 100.0f);
        UpdateMusicStream(music);
    }
}
