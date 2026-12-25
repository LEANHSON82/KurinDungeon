#include "enemyAi.h"
#include <algorithm>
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
    return HasSummon(definition.moves) || HasSummon(definition.rageMoves) || HasSummon(definition.specials);
}

bool AddsEnemies(EnemyId id)
{
    const EnemyDefinition &definition = GetEnemyDefinition(id);
    return CanSummon(id) || definition.splitCount > 0 || definition.trait == EnemyTrait::Shedding;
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

static bool HasHurtAlly(const Enemy &enemy, const std::vector<Enemy> &group, bool slightly)
{
    for (const Enemy &other : group)
    {
        if (&other != &enemy && other.hp > 0 && (IsBelowHalfHp(other) || (slightly && other.hp < other.maxHp)))
        {
            return true;
        }
    }
    return false;
}

static const std::vector<Intent> &GetMoves(const Enemy &enemy)
{
    const EnemyDefinition &definition = GetEnemyDefinition(enemy.id);
    if (enemy.stance)
    {
        return definition.stanceMoves;
    }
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

    bool heals = definition.trait == EnemyTrait::Healer;
    enemy.helped = definition.canHelp && (heals || !enemy.helped) && HasHurtAlly(enemy, group, heals);
    if (enemy.helped)
    {
        enemy.intent = definition.helpMove;
        return;
    }

    const std::vector<Intent> &moves = GetMoves(enemy);
    enemy.intent = moves[enemy.step % moves.size()];
    enemy.step++;
}

static int PickSpecial(const Enemy &enemy)
{
    bool both = GetEnemyDefinition(enemy.id).specials.size() > 1 && IsBelowHalfHp(enemy);
    return both ? 1 - enemy.special : 0;
}

static bool PrepareSpecial(Enemy &enemy, Intent &big)
{
    const EnemyDefinition &definition = GetEnemyDefinition(enemy.id);
    if (definition.specials.empty())
    {
        return false;
    }
    if (enemy.ready)
    {
        enemy.ready = false;
        big = GetComingSpecial(enemy);
        return true;
    }
    if (enemy.wait > 0)
    {
        enemy.wait--;
        return false;
    }
    enemy.special = PickSpecial(enemy);
    enemy.wait = definition.rhythm - 2;
    big = Intent{};
    big.type = IntentType::Charge;
    big.name = "Gather Power";
    big.die = definition.chargeDie;
    big.heart = definition.heart;
    big.slow = 1;
    big.picture = GetComingSpecial(enemy).picture;
    return true;
}

static void FillSkills(Enemy &enemy, const std::vector<Enemy> &group, int count)
{
    ChooseNextIntent(enemy, group);
    if (enemy.helped && !HasTrait(enemy, EnemyTrait::Healer))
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

void ChooseSkills(Enemy &enemy, const std::vector<Enemy> &group, int count)
{
    Intent big;
    bool special = PrepareSpecial(enemy, big);
    FillSkills(enemy, group, special ? std::max(1, count - 1) : count);
    if (!special)
    {
        return;
    }
    if (count > 1)
    {
        enemy.more.insert(enemy.more.begin(), enemy.intent);
    }
    enemy.intent = big;
}
