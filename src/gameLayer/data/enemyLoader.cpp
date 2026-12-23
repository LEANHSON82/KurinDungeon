#include "combat/enemies/enemy.h"
#include "enemyLoader.h"
#include "enumNames.h"
#include "jsonReader.h"

const std::set<std::string> enemyFields{"id", "name", "folder", "idle", "attacks", "appear", "canBlock", "maxHp", "weakHit", "resistHit", "weak", "resist", "skills", "speedLow", "speedHigh", "thorns", "anger", "summon",
                                        "splitCount", "splitInto", "moves", "rageMoves", "aloneMoves", "helpMove"};
const std::set<std::string> moveFields{"name", "die", "type", "status", "value", "hit", "damage", "hits", "attack", "shot", "slow"};

static Intent ReadMove(const Json &data)
{
    CheckFields(data, moveFields);

    Intent move;
    move.name = data.at("name").get<std::string>();
    move.type = ReadName(data, "type", intentTypeNames);
    if (move.type != IntentType::Charge)
    {
        move.value = ReadPositiveNumber(data, "value");
    }
    if (move.type == IntentType::Debuff)
    {
        move.status = ReadName(data, "status", statusNames);
    }
    if (DealsDamage(move.type))
    {
        move.hit = ReadName(data, "hit", hitTypeNames);
    }
    if (data.contains("damage"))
    {
        move.damage = ReadName(data, "damage", damageTypeNames);
    }
    if (!IsAttack(move.type))
    {
        move.die = ReadPositiveNumber(data, "die");
    }
    if (data.contains("hits"))
    {
        move.hits = ReadPositiveNumber(data, "hits");
    }
    if (data.contains("attack"))
    {
        move.attack = ReadPositiveNumber(data, "attack");
    }
    if (data.contains("shot"))
    {
        move.shot = ReadName(data, "shot", shotIdNames);
    }
    if (data.contains("slow"))
    {
        move.slow = ReadPositiveNumber(data, "slow");
    }
    return move;
}

static std::vector<Intent> ReadMoves(const Json &list)
{
    std::vector<Intent> moves;
    for (const Json &move : list)
    {
        moves.push_back(ReadMove(move));
    }
    if (moves.empty())
    {
        throw std::runtime_error("move list is empty");
    }
    return moves;
}

static void NumberPictures(EnemyDefinition &enemy)
{
    int picture = 0;
    for (Intent &move : enemy.moves)
    {
        move.picture = picture++;
    }
    for (Intent &move : enemy.rageMoves)
    {
        move.picture = picture++;
    }
    for (Intent &move : enemy.aloneMoves)
    {
        move.picture = picture++;
    }
    enemy.helpMove.picture = picture;
}

static void CheckAttacks(const EnemyDefinition &enemy)
{
    std::vector<Intent> moves = enemy.moves;
    moves.insert(moves.end(), enemy.rageMoves.begin(), enemy.rageMoves.end());
    moves.insert(moves.end(), enemy.aloneMoves.begin(), enemy.aloneMoves.end());
    moves.push_back(enemy.helpMove);
    for (const Intent &move : moves)
    {
        if (move.attack > static_cast<int>(enemy.attacks.size()))
        {
            throw std::runtime_error("attack " + std::to_string(move.attack) + " is not in the attacks list");
        }
    }
}

static EnemyDefinition ReadEnemy(const Json &data)
{
    CheckFields(data, enemyFields);

    EnemyDefinition enemy;
    enemy.id = ReadName(data, "id", enemyIdNames);
    enemy.name = data.at("name").get<std::string>();
    enemy.maxHp = ReadPositiveNumber(data, "maxHp");
    enemy.weakHit = ReadName(data, "weakHit", hitTypeNames);
    enemy.resistHit = ReadName(data, "resistHit", hitTypeNames);
    if (enemy.resistHit == enemy.weakHit)
    {
        throw std::runtime_error("an enemy cannot resist the hit it is weak to");
    }
    enemy.weak = ReadName(data, "weak", damageTypeNames);
    if (enemy.weak == DamageType::Physical)
    {
        throw std::runtime_error("weak must be Fire, Poison or Magic");
    }
    if (data.contains("resist"))
    {
        enemy.resists = true;
        enemy.resist = ReadName(data, "resist", damageTypeNames);
        if (enemy.resist == enemy.weak)
        {
            throw std::runtime_error("an enemy cannot resist the damage it is weak to");
        }
    }
    if (data.contains("skills"))
    {
        enemy.skills = ReadPositiveNumber(data, "skills");
    }
    if (data.contains("speedLow"))
    {
        enemy.speedLow = ReadPositiveNumber(data, "speedLow");
        enemy.speedHigh = ReadPositiveNumber(data, "speedHigh");
    }
    enemy.moves = ReadMoves(data.at("moves"));
    if (data.contains("rageMoves"))
    {
        enemy.rageMoves = ReadMoves(data.at("rageMoves"));
    }
    if (data.contains("aloneMoves"))
    {
        enemy.aloneMoves = ReadMoves(data.at("aloneMoves"));
    }
    if (data.contains("helpMove"))
    {
        enemy.canHelp = true;
        enemy.helpMove = ReadMove(data.at("helpMove"));
    }
    NumberPictures(enemy);
    if (data.contains("thorns"))
    {
        enemy.thorns = ReadNumber(data, "thorns");
    }
    if (data.contains("anger"))
    {
        enemy.anger = ReadNumber(data, "anger");
    }
    if (data.contains("summon"))
    {
        enemy.summon = ReadName(data, "summon", enemyIdNames);
    }
    if (data.contains("splitCount"))
    {
        enemy.splitCount = ReadPositiveNumber(data, "splitCount");
        enemy.splitInto = ReadName(data, "splitInto", enemyIdNames);
    }
    enemy.folder = data.at("folder").get<std::string>();
    enemy.idle = data.value("idle", "idle");
    enemy.attacks = {"attack01"};
    if (data.contains("attacks"))
    {
        enemy.attacks = data.at("attacks").get<std::vector<std::string>>();
    }
    enemy.appear = data.value("appear", "");
    enemy.canBlock = data.value("canBlock", false);
    CheckAttacks(enemy);
    return enemy;
}

std::vector<EnemyDefinition> ReadEnemies(const std::string &path)
{
    return SortById(ReadTable(path, ReadEnemy), enemyIdNames);
}
