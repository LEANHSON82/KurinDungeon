#pragma once

enum class DamageType
{
    Physical,
    Fire,
    Magic,
    Count,
};

const int damageTypeCount = static_cast<int>(DamageType::Count);
const int weakPercent = 150;
const int resistPercent = 50;
