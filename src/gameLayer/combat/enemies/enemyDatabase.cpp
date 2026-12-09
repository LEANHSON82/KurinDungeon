#include "enemyDatabase.h"

const IntentType attack = IntentType::Attack;
const IntentType pierce = IntentType::Pierce;
const IntentType drain = IntentType::Drain;
const IntentType defend = IntentType::Defend;
const IntentType defendAll = IntentType::DefendAll;
const IntentType healAll = IntentType::HealAll;
const IntentType buff = IntentType::Buff;
const IntentType debuff = IntentType::Debuff;
const IntentType charge = IntentType::Charge;
const IntentType summon = IntentType::Summon;
const StatusType weak = StatusType::Weak;
const StatusType vulnerable = StatusType::Vulnerable;
const StatusType poison = StatusType::Poison;
const StatusType burn = StatusType::Burn;

const EnemyDefinition &GetEnemyDefinition(EnemyId id)
{
    static const EnemyDefinition enemies[enemyTypeCount]{
        {"Slime", 32, {{attack, 7}, {attack, 7}, {debuff, 1, 1, weak}, {buff, 2}}, {}, 0, 0, EnemyId::Skeleton, 2, EnemyId::SmallSlime},
        {"Guardian", 66, {{defendAll, 8}, {attack, 12}, {healAll, 8}, {debuff, 2, 1, vulnerable}, {attack, 12}, {buff, 3}}},
        {"Brute", 98, {{attack, 13}, {debuff, 2, 1, weak}, {attack, 13}, {defend, 10}}, {}, 0, 1},
        {"Axeman", 86, {{charge}, {attack, 24}, {debuff, 2, 1, vulnerable}, {attack, 13}, {buff, 3}}},
        {"Warden", 130, {{summon, 1}, {debuff, 2, 1, weak}, {attack, 10}, {defend, 10}, {attack, 12}, {buff, 2}}, {{drain, 8}, {attack, 12}, {summon, 1}, {drain, 8}, {buff, 2}}},
        {"Bat", 22, {{attack, 3, 2}, {drain, 5}, {buff, 1}}},
        {"Skeleton", 36, {{defend, 6}, {attack, 10}, {attack, 7}, {buff, 2}}},
        {"Werewolf", 74, {{attack, 7, 2}, {buff, 2}, {attack, 7, 2}, {defend, 6}}, {{attack, 6, 3}, {buff, 2}}},
        {"Orc", 52, {{attack, 11}, {attack, 11}, {buff, 3}}},
        {"Skeleton Archer", 38, {{attack, 5, 2}, {debuff, 4, 1, burn}, {attack, 5, 2}, {buff, 2}}},
        {"Armored Skeleton", 56, {{defend, 14}, {attack, 11}, {debuff, 1, 1, weak}, {defend, 14}, {attack, 11}, {buff, 2}}},
        {"Deserter", 58, {{attack, 6, 2}, {debuff, 3, 1, poison}, {attack, 6, 2}, {buff, 2}}},
        {"Mercenary", 68, {{attack, 12}, {defend, 9}, {attack, 12}, {debuff, 1, 1, vulnerable}, {buff, 2}}, {}, 2},
        {"Orc Rider", 110, {{charge}, {attack, 24}, {attack, 12}, {debuff, 2, 1, weak}, {buff, 2}}},
        {"Greatsword Skeleton", 100, {{attack, 9}, {buff, 2}, {attack, 19}}},
        {"Black Lancer", 100, {{pierce, 7}, {attack, 8, 2}, {debuff, 2, 1, weak}, {pierce, 7}, {buff, 2}}},
        {"Werebear", 215, {{attack, 15}, {debuff, 2, 1, vulnerable}, {attack, 15}, {defend, 12}, {buff, 2}}, {{attack, 6, 2}, {buff, 1}, {attack, 6, 3}, {defend, 10}}},
        {"Small Slime", 10, {{attack, 3}, {debuff, 1, 1, weak}, {attack, 4}}},
    };
    return enemies[static_cast<int>(id)];
}
