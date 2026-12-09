#pragma once

enum class BattleRule
{
    None,
    NoSkills,
    StrongEnemies,
};

const char *GetBattleRuleText(BattleRule rule);
