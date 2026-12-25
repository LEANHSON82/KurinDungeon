#pragma once

enum class BattleRule
{
    None,
    NoSkills,
    StrongEnemies,
    Practice,
};

const char *GetBattleRuleText(BattleRule rule);
