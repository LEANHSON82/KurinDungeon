#include <raylib.h>
#include "battleLog.h"
#include "combat/enemies/enemyDatabase.h"

static const char *GetResultName(BattleResult result)
{
    switch (result)
    {
    case BattleResult::InProgress:
        return "InProgress";
    case BattleResult::Won:
        return "Won";
    case BattleResult::Lost:
        return "Lost";
    }

    return "Unknown";
}

void LogBattle(const Battle &battle, const char *label)
{
    TraceLog(LOG_DEBUG, "%s | Turn %d | %s | Team HP %d", label, battle.GetTurn(), GetResultName(battle.GetResult()), GetTeamHp(battle.GetPlayer()));

    const std::vector<Enemy> &enemies = battle.GetEnemies();
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        const Enemy &enemy = enemies[i];
        TraceLog(LOG_DEBUG, "    Enemy %d %s | HP %d Block %d Strength %d | Intent %s %d",
                 i, GetEnemyDefinition(enemy.id).name.c_str(), enemy.hp, enemy.block, enemy.status.strength,
                 GetIntentName(enemy.intent.type), enemy.intent.value);
    }
}
