#include "enemyLoader.h"
#include "enumNames.h"
#include "jsonReader.h"

const std::set<std::string> enemyFields{"id", "name", "folder", "idle", "attack", "canBlock", "maxHp", "thorns", "anger", "summon",
                                        "splitCount", "splitInto", "moves", "rageMoves", "aloneMoves", "helpMove"};
const std::set<std::string> moveFields{"type", "status", "value", "hits"};

static Intent ReadMove(const Json &data)
{
    CheckFields(data, moveFields);

    Intent move;
    move.type = ReadName(data, "type", intentTypeNames);
    if (move.type != IntentType::Charge)
    {
        move.value = ReadPositiveNumber(data, "value");
    }
    if (move.type == IntentType::Debuff)
    {
        move.status = ReadName(data, "status", statusNames);
    }
    if (data.contains("hits"))
    {
        move.hits = ReadPositiveNumber(data, "hits");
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

static EnemyDefinition ReadEnemy(const Json &data)
{
    CheckFields(data, enemyFields);

    EnemyDefinition enemy;
    enemy.id = ReadName(data, "id", enemyIdNames);
    enemy.name = data.at("name").get<std::string>();
    enemy.maxHp = ReadPositiveNumber(data, "maxHp");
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
    enemy.attack = data.value("attack", "attack01");
    enemy.canBlock = data.value("canBlock", false);
    return enemy;
}

std::vector<EnemyDefinition> ReadEnemies(const std::string &path)
{
    return SortById(ReadTable(path, ReadEnemy), enemyIdNames);
}
