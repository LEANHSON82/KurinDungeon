#pragma once
#include <string>

enum class ShotId
{
    Arrow,
    BoneArrow,
    DemonArrow,
    ElfArrow,
    Cannonball,
    Fireball,
    Ice,
    HolyLight,
    HealingLight,
    GhostRain,
    SummonCircle,
    Hellfire,
    HellPillar,
    Spikes,
    EyeBeam,
    FireBeam,
    Flask,
    Note,
    Soul,
    NightCircle,
    NightPillar,
    None,
};

const int shotCount = static_cast<int>(ShotId::None);

enum class ShotPath
{
    Fly,
    Strike,
    Beam,
};

struct Shot
{
    ShotId id = ShotId::None;
    std::string name;
    std::string picture;
    ShotPath path = ShotPath::Fly;
    int hitFrame = 1;
};
