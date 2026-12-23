#include "enemy.h"
#include <algorithm>
#include "enemyDatabase.h"

Enemy CreateEnemy(EnemyId id)
{
    const EnemyDefinition &definition = GetEnemyDefinition(id);
    Enemy enemy;
    enemy.id = id;
    enemy.maxHp = definition.maxHp;
    enemy.hp = definition.maxHp;
    enemy.status.thorns = definition.thorns;
    return enemy;
}

int CountSkills(const Enemy &enemy)
{
    return 1 + static_cast<int>(enemy.more.size());
}

const Intent &GetSkill(const Enemy &enemy, int skill)
{
    return skill <= 0 ? enemy.intent : enemy.more[skill - 1];
}

Intent &EditSkill(Enemy &enemy, int skill)
{
    return skill <= 0 ? enemy.intent : enemy.more[skill - 1];
}

bool HasTrait(const Enemy &enemy, EnemyTrait trait)
{
    return GetEnemyDefinition(enemy.id).trait == trait;
}

const Intent &GetComingSpecial(const Enemy &enemy)
{
    return GetEnemyDefinition(enemy.id).specials[enemy.special];
}

bool IsCharging(const Enemy &enemy, const Intent &intent)
{
    return intent.type == IntentType::Charge && !GetEnemyDefinition(enemy.id).specials.empty();
}

std::vector<Intent> GetAllMoves(const EnemyDefinition &definition)
{
    std::vector<Intent> moves = definition.moves;
    moves.insert(moves.end(), definition.rageMoves.begin(), definition.rageMoves.end());
    moves.insert(moves.end(), definition.aloneMoves.begin(), definition.aloneMoves.end());
    moves.insert(moves.end(), definition.stanceMoves.begin(), definition.stanceMoves.end());
    if (definition.canHelp)
    {
        moves.push_back(definition.helpMove);
    }
    moves.insert(moves.end(), definition.specials.begin(), definition.specials.end());
    return moves;
}

bool IsAttack(IntentType type)
{
    return type == IntentType::Attack || type == IntentType::Pierce || type == IntentType::Drain || type == IntentType::Explode;
}

bool HasAttackDice(IntentType type)
{
    return type == IntentType::Attack || type == IntentType::Pierce || type == IntentType::Drain || type == IntentType::Buff || type == IntentType::Debuff;
}

bool HasGuardDie(IntentType type)
{
    return type == IntentType::Defend || type == IntentType::DefendAll || type == IntentType::HealAll || type == IntentType::Charge || type == IntentType::Summon;
}

int GetDieBase(const Intent &intent)
{
    return IsAttack(intent.type) ? intent.value : intent.die;
}

const char *GetIntentName(IntentType type)
{
    switch (type)
    {
    case IntentType::Attack:
        return "Attack";
    case IntentType::Pierce:
        return "Pierce";
    case IntentType::Drain:
        return "Drain";
    case IntentType::Defend:
        return "Defend";
    case IntentType::DefendAll:
        return "DefendAll";
    case IntentType::HealAll:
        return "HealAll";
    case IntentType::Buff:
        return "Buff";
    case IntentType::Debuff:
        return "Debuff";
    case IntentType::Charge:
        return "Charge";
    case IntentType::Summon:
        return "Summon";
    case IntentType::Explode:
        return "Explode";
    }
    return "Unknown";
}

int GetTypePercent(EnemyId id, HitType hit, Heart heart)
{
    const EnemyDefinition &enemy = GetEnemyDefinition(id);
    int percent = 100 + GetHitBonus(hit, enemy.weakHit, enemy.resistHit) + GetHeartBonus(heart, enemy.heart);
    return std::max(lowestPercent, percent);
}

bool DealsDamage(IntentType type)
{
    return HasAttackDice(type) || type == IntentType::Explode;
}
