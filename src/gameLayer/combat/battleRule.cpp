#include "battleRule.h"

const char *GetBattleRuleText(BattleRule rule)
{
    switch (rule)
    {
    case BattleRule::None:
        return "";
    case BattleRule::NoSkills:
        return "Arena rule: Skill cards without a guard die cannot be played";
    case BattleRule::StrongEnemies:
        return "Arena rule: enemies start with 3 Strength";
    }
    return "";
}
