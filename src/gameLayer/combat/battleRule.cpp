#include "battleRule.h"

const char *GetBattleRuleText(BattleRule rule)
{
    switch (rule)
    {
    case BattleRule::None:
        return "";
    case BattleRule::NoSkills:
        return "Arena rule: guard skills cannot be used";
    case BattleRule::StrongEnemies:
        return "Arena rule: enemies start with 3 Strength";
    case BattleRule::Practice:
        return "Practice: one enemy attack for each hero";
    }
    return "";
}
