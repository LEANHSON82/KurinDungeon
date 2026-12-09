#include "enemyAi.h"
#include "enemyDatabase.h"

bool IsBelowHalfHp(const Enemy &enemy)
{
    return enemy.hp * 2 <= GetEnemyDefinition(enemy.id).maxHp;
}

static bool HasSummon(const std::vector<Intent> &moves)
{
    for (const Intent &move : moves)
    {
        if (move.type == IntentType::Summon)
        {
            return true;
        }
    }
    return false;
}

bool CanSummon(EnemyId id)
{
    const EnemyDefinition &definition = GetEnemyDefinition(id);
    return HasSummon(definition.moves) || HasSummon(definition.rageMoves);
}

bool AddsEnemies(EnemyId id)
{
    return CanSummon(id) || GetEnemyDefinition(id).splitCount > 0;
}

void ChooseNextIntent(Enemy &enemy)
{
    const EnemyDefinition &definition = GetEnemyDefinition(enemy.id);

    if (!enemy.raging && !definition.rageMoves.empty() && IsBelowHalfHp(enemy))
    {
        enemy.raging = true;
        enemy.step = 0;
    }

    const std::vector<Intent> &moves = enemy.raging ? definition.rageMoves : definition.moves;
    enemy.intent = moves[enemy.step % moves.size()];
    enemy.step++;
}
