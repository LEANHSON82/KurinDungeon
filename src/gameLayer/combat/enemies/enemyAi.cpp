#include "enemyAi.h"
#include "enemyDatabase.h"

bool IsBelowHalfHp(const Enemy &enemy)
{
    return enemy.hp * 2 <= enemy.maxHp;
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

int GetNextOpening(EnemyId id, int step)
{
    const std::vector<Intent> &moves = GetEnemyDefinition(id).moves;
    int moveCount = static_cast<int>(moves.size());
    for (int next = step + 1; next < step + moveCount; next++)
    {
        bool sameMove = moves[next % moveCount].type == moves[step % moveCount].type;
        bool needsCharge = moves[(next - 1) % moveCount].type == IntentType::Charge;
        if (!sameMove && !needsCharge)
        {
            return next % moveCount;
        }
    }
    return step;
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
