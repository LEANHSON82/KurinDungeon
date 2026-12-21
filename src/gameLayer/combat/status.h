#pragma once

enum class StatusType
{
    Strength,
    Weak,
    Vulnerable,
    Poison,
    Burn,
    Thorns,
    Fortress,
    Radiance,
    Rhythm,
    Cinders,
    ToxicTips,
    Smolder,
    Count,
};

const int statusCount = static_cast<int>(StatusType::Count);

struct Statuses
{
    int strength = 0;
    int weak = 0;
    int vulnerable = 0;
    int poison = 0;
    int burn = 0;
    int thorns = 0;
    int fortress = 0;
    int radiance = 0;
    int rhythm = 0;
    int cinders = 0;
    int toxicTips = 0;
    int smolder = 0;
};

struct StatusDefinition
{
    const char *name = "";
    const char *description = "";
    bool countsDown = false;
    bool harmful = false;
};

const StatusDefinition &GetStatusDefinition(StatusType type);
int GetStatus(const Statuses &statuses, StatusType type);
void AddStatus(Statuses &statuses, StatusType type, int amount);
