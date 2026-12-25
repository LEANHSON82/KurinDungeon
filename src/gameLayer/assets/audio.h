#pragma once
#include <raylib.h>
#include <vector>

enum class SoundId
{
    Hover,
    Click,
    Open,
    Close,
    Denied,
    CardPick,
    CardPlay,
    Dice,
    DiceRoll,
    SwordSwing,
    SwordHit,
    SwordBlocked,
    BowSwing,
    BowHit,
    BowBlocked,
    FireSwing,
    FireHit,
    ClawSwing,
    SlimeSwing,
    OrcSwing,
    BodyHit,
    Block,
    Heal,
    Buff,
    Debuff,
    Poison,
    Burn,
    Death,
    OrcDeath,
    Summon,
    Encounter,
    BossEncounter,
    Step,
    Chest,
    Buy,
    Coin,
    Relic,
    Upgrade,
    Offer,
    Count,
};

enum class MusicTrack
{
    None,
    Menu,
    FirstMap,
    SecondMap,
    Shop,
    Rest,
    Shrine,
    FirstBattle,
    SecondBattle,
    Elite,
    FirstBoss,
    SecondBoss,
    Victory,
    Defeat,
    NightForest,
    Campfire,
    Cave,
    DayForest,
    Stream,
    Count,
};

const int soundCount = static_cast<int>(SoundId::Count);
const int trackCount = static_cast<int>(MusicTrack::Count);

struct GameAudio
{
    std::vector<Sound> sounds[soundCount];
    Music music[trackCount]{};
};

struct MusicPlayer
{
    MusicTrack track = MusicTrack::None;
    float loudness = 0.0f;
};

void LoadAudio(GameAudio &audio);
void UnloadAudio(GameAudio &audio);
void PlayGameSound(const GameAudio &audio, SoundId id);
void SetSoundLevel(const GameAudio &audio, int percent);
void UpdateMusicPlayer(MusicPlayer &player, const GameAudio &audio, MusicTrack wanted, int percent, float deltaTime);
