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

static bool HasAlly(const Enemy &enemy, const std::vector<Enemy> &group)
{
    for (const Enemy &other : group)
    {
        if (&other != &enemy && other.hp > 0)
        {
            return true;
        }
    }
    return false;
}

static bool HasHurtAlly(const Enemy &enemy, const std::vector<Enemy> &group)
{
    for (const Enemy &other : group)
    {
        if (&other != &enemy && other.hp > 0 && IsBelowHalfHp(other))
        {
            return true;
        }
    }
    return false;
}

static const std::vector<Intent> &GetMoves(const Enemy &enemy)
{
    const EnemyDefinition &definition = GetEnemyDefinition(enemy.id);
    if (enemy.raging)
    {
        return definition.rageMoves;
    }
    return enemy.alone ? definition.aloneMoves : definition.moves;
}

void ChooseNextIntent(Enemy &enemy, const std::vector<Enemy> &group)
{
    const EnemyDefinition &definition = GetEnemyDefinition(enemy.id);
    enemy.more.clear();

    if (!enemy.raging && !definition.rageMoves.empty() && IsBelowHalfHp(enemy))
    {
        enemy.raging = true;
        enemy.step = 0;
    }

    if (!enemy.alone && !definition.aloneMoves.empty() && !HasAlly(enemy, group))
    {
        enemy.alone = true;
        enemy.step = 0;
    }

    enemy.helped = definition.canHelp && !enemy.helped && HasHurtAlly(enemy, group);
    if (enemy.helped)
    {
        enemy.intent = definition.helpMove;
        return;
    }

    const std::vector<Intent> &moves = GetMoves(enemy);
    enemy.intent = moves[enemy.step % moves.size()];
    enemy.step++;
}

void ChooseSkills(Enemy &enemy, const std::vector<Enemy> &group, int count)
{
    ChooseNextIntent(enemy, group);
    if (enemy.helped)
    {
        return;
    }
    const std::vector<Intent> &moves = GetMoves(enemy);
    while (CountSkills(enemy) < count)
    {
        IntentType last = GetSkill(enemy, CountSkills(enemy) - 1).type;
        if (last == IntentType::Charge || last == IntentType::Explode)
        {
            return;
        }
        enemy.more.push_back(moves[enemy.step % moves.size()]);
        enemy.step++;
    }
}
