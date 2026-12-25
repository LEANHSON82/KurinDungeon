#include "combat/enemies/enemy.h"
#include "enemyLoader.h"
#include "enumNames.h"
#include "jsonReader.h"

const std::set<std::string> enemyFields{"id", "name", "folder", "idle", "attacks", "appear", "canBlock", "maxHp", "weakHit", "resistHit", "heart", "skills", "speedLow", "speedHigh", "thorns", "anger", "summon",
                                        "splitCount", "splitInto", "moves", "rageMoves", "aloneMoves", "helpMove", "stanceMoves", "specials", "rhythm", "chargeDie", "trait"};
const std::set<std::string> moveFields{"name", "die", "type", "status", "value", "hit", "heart", "hits", "attack", "strike", "shot", "slow", "wide", "twist", "extra"};

static Intent ReadMove(const Json &data, Heart heart)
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
    if (move.type == IntentType::Buff)
    {
        move.status = data.contains("status") ? ReadName(data, "status", statusNames) : StatusType::Strength;
    }
    if (DealsDamage(move.type))
    {
        move.hit = ReadName(data, "hit", hitTypeNames);
    }
    move.heart = heart;
    if (data.contains("heart"))
    {
        move.heart = ReadName(data, "heart", heartNames);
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
    if (data.contains("strike"))
    {
        move.strike = ReadName(data, "strike", strikeStyleNames);
    }
    if (data.contains("shot"))
    {
        move.shot = ReadName(data, "shot", shotIdNames);
    }
    if (data.contains("slow"))
    {
        move.slow = ReadPositiveNumber(data, "slow");
    }
    move.wide = data.value("wide", false);
    if (data.contains("twist"))
    {
        move.twist = ReadName(data, "twist", twistNames);
    }
    if (data.contains("extra"))
    {
        move.extra = ReadPositiveNumber(data, "extra");
    }
    return move;
}

static std::vector<Intent> ReadMoves(const Json &list, Heart heart)
{
    std::vector<Intent> moves;
    for (const Json &move : list)
    {
        moves.push_back(ReadMove(move, heart));
    }
    if (moves.empty())
    {
        throw std::runtime_error("move list is empty");
    }
    return moves;
}

static void NumberPictures(std::vector<Intent> &moves, int &picture)
{
    for (Intent &move : moves)
    {
        move.picture = picture++;
    }
}

static void NumberAllPictures(EnemyDefinition &enemy)
{
    int picture = 0;
    NumberPictures(enemy.moves, picture);
    NumberPictures(enemy.rageMoves, picture);
    NumberPictures(enemy.aloneMoves, picture);
    NumberPictures(enemy.stanceMoves, picture);
    if (enemy.canHelp)
    {
        enemy.helpMove.picture = picture++;
    }
    NumberPictures(enemy.specials, picture);
}

static void CheckAttacks(const EnemyDefinition &enemy)
{
    for (const Intent &move : GetAllMoves(enemy))
    {
        if (move.attack > static_cast<int>(enemy.attacks.size()))
        {
            throw std::runtime_error("attack " + std::to_string(move.attack) + " is not in the attacks list");
        }
    }
}

static void ReadSpecials(const Json &data, EnemyDefinition &enemy)
{
    enemy.specials = ReadMoves(data.at("specials"), enemy.heart);
    enemy.rhythm = ReadPositiveNumber(data, "rhythm");
    enemy.chargeDie = ReadPositiveNumber(data, "chargeDie");
    if (enemy.rhythm < 2 || enemy.specials.size() > 2)
    {
        throw std::runtime_error("an enemy needs a rhythm of 2 or more and at most 2 specials");
    }
    for (Intent &special : enemy.specials)
    {
        special.special = true;
        special.slow = 1;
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
    enemy.heart = ReadName(data, "heart", heartNames);
    if (data.contains("skills"))
    {
        enemy.skills = ReadPositiveNumber(data, "skills");
    }
    if (data.contains("speedLow"))
    {
        enemy.speedLow = ReadPositiveNumber(data, "speedLow");
        enemy.speedHigh = ReadPositiveNumber(data, "speedHigh");
    }
    if (enemy.speedLow > enemy.speedHigh)
    {
        throw std::runtime_error("speedLow cannot be above speedHigh");
    }
    enemy.moves = ReadMoves(data.at("moves"), enemy.heart);
    if (data.contains("rageMoves"))
    {
        enemy.rageMoves = ReadMoves(data.at("rageMoves"), enemy.heart);
    }
    if (data.contains("aloneMoves"))
    {
        enemy.aloneMoves = ReadMoves(data.at("aloneMoves"), enemy.heart);
    }
    if (data.contains("helpMove"))
    {
        enemy.canHelp = true;
        enemy.helpMove = ReadMove(data.at("helpMove"), enemy.heart);
    }
    if (data.contains("trait"))
    {
        enemy.trait = ReadName(data, "trait", enemyTraitNames);
    }
    if (data.contains("stanceMoves"))
    {
        enemy.stanceMoves = ReadMoves(data.at("stanceMoves"), enemy.heart);
    }
    if ((enemy.trait == EnemyTrait::Stances) == enemy.stanceMoves.empty())
    {
        throw std::runtime_error("only an enemy with two stances has stance moves");
    }
    if (data.contains("specials"))
    {
        ReadSpecials(data, enemy);
    }
    NumberAllPictures(enemy);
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
