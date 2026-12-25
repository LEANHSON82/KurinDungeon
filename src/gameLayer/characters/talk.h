#pragma once
#include <string>

enum class Mood
{
    Normal,
    Tired,
    Hit,
    Panic,
    Happy,
    Fallen,
    Talking,
    Sad,
};

enum class NpcId
{
    Shopkeeper,
    Maiden,
    Traveler,
    Scholar,
    Spring,
    Chest,
    Veteran,
    Smith,
    PoolSpirit,
    Gambler,
    Deserter,
    Imp,
    Librarian,
    Ferryman,
    Magpie,
    Champion,
    EggHunter,
    LanternGirl,
    Troll,
    Shadow,
    DemonCook,
    Count,
};

const int npcCount = static_cast<int>(NpcId::Count);

struct Talk
{
    std::string heroLine;
    std::string npcLine;
    Mood npcMood = Mood::Normal;
};

const char *GetNpcName(NpcId id);
