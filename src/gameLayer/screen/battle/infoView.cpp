#include "infoView.h"
#include <algorithm>
#include "characters/characterDatabase.h"
#include "combat/enemies/enemyDatabase.h"
#include "language/language.h"
#include "screen/moveText.h"
#include "screen/stage.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float heroInfoX = 1350.0f;
const float enemyInfoX = 540.0f;
const float infoCenterY = 440.0f;
const float infoLineHeight = 40.0f;
const float infoPadding = 36.0f;
const float infoMinWidth = 420.0f;
const float infoWidest = 960.0f;
const float infoTitleText = 44.0f;
const float infoText = 32.0f;
const float infoTop = 12.0f;
const unsigned char infoShade = 130;

static std::string DescribeMove(const Battle &battle, int index, const Intent &intent)
{
    const Enemy &enemy = battle.GetEnemies()[index];
    DiceRange dice = battle.GetIntentDice(index, intent, intent.aim);
    if (intent.hits <= 0 && HasAttackDice(intent.type))
    {
        return Tr("Nothing: you broke its attack");
    }
    std::string guard = HasGuardDie(intent.type) ? DescribeGuard(intent, dice) : "";
    if (IsCharging(enemy, intent))
    {
        return guard + TextFormat(Tr("Next turn: %s"), Tr(GetComingSpecial(enemy).name.c_str()));
    }
    return guard + DescribeMove(GetEnemyDefinition(enemy.id), intent, dice);
}

std::string DescribeIntent(const Battle &battle, int index, int slot)
{
    const Intent &intent = GetSkill(battle.GetEnemies()[index], slot);
    std::string text = DescribeMove(battle, index, intent);
    return intent.hits > 0 ? text + DescribeTwist(intent) : text;
}

static void AddTraitLines(std::vector<std::string> &lines, const Battle &battle, int index)
{
    const Enemy &enemy = battle.GetEnemies()[index];
    const EnemyDefinition &definition = GetEnemyDefinition(enemy.id);
    AddTraitLine(lines, definition);
    for (const Intent &special : definition.specials)
    {
        lines.push_back(std::string(Tr("Special")) + ", " + Tr(special.name.c_str()) + ": " + DescribeMove(battle, index, special) + DescribeTwist(special));
    }
    AddHabitLines(lines, definition);
    if (enemy.raging)
    {
        lines.push_back(Tr("Enraged: it now uses stronger moves"));
    }
    else if (!definition.rageMoves.empty())
    {
        lines.push_back(Tr("Becomes enraged at half HP"));
    }
    if (enemy.alone)
    {
        lines.push_back(Tr("Alone: it now uses other moves"));
    }
    else if (!definition.aloneMoves.empty())
    {
        lines.push_back(Tr("Uses other moves once it is alone"));
    }
}

static void AddStatusLines(std::vector<std::string> &lines, const Statuses &statuses, int block)
{
    if (block > 0)
    {
        lines.push_back(TextFormat(Tr("Block %d: stops that much damage"), block));
    }
    for (int i = 0; i < statusCount; i++)
    {
        StatusType type = static_cast<StatusType>(i);
        int value = GetStatus(statuses, type);
        if (value > 0)
        {
            const StatusDefinition &status = GetStatusDefinition(type);
            lines.push_back(TextFormat("%s %d: %s", Tr(status.name), value, Tr(status.description)));
        }
    }
}

static void DrawInfoPanel(const Assets &assets, const std::vector<std::string> &lines, float centerX)
{
    float width = infoMinWidth;
    int rows = 0;
    for (const std::string &line : lines)
    {
        width = std::max(width, MeasureTextEx(assets.font, line.c_str(), infoText, 0.0f).x + infoPadding * 2.0f);
    }
    width = std::min(width, infoWidest);
    float room = width - infoPadding * 2.0f;
    for (const std::string &line : lines)
    {
        rows += CountTextLines(assets.font, line.c_str(), infoText, room);
    }
    float height = infoPadding * 2.0f + rows * infoLineHeight;
    Rectangle box{centerX - width / 2.0f, std::max(infoTop, infoCenterY - height / 2.0f), width, height};
    DrawScreenShade(infoShade);
    DrawPanel(assets, box);

    float y = box.y + infoPadding + infoLineHeight / 2.0f;
    for (int i = 0; i < static_cast<int>(lines.size()); i++)
    {
        DrawTextLines(assets.font, lines[i].c_str(), {centerX, y}, i == 0 ? infoTitleText : infoText, room, infoLineHeight, i == 0 ? goldColor : textColor);
        y += CountTextLines(assets.font, lines[i].c_str(), infoText, room) * infoLineHeight;
    }
}

static void DrawEnemyInfo(const BattleScreenState &state, const Battle &battle, const Assets &assets, int index)
{
    const Enemy &enemy = battle.GetEnemies()[index];
    std::vector<std::string> lines{Tr(GetEnemyDefinition(enemy.id).name.c_str())};
    const EnemyDefinition &definition = GetEnemyDefinition(enemy.id);
    lines.push_back(TextFormat(Tr("HP %d/%d, heart: %s"), enemy.hp, enemy.maxHp, Tr(GetHeartName(definition.heart))));
    lines.push_back(TextFormat(Tr("Weak (+50%%): %s, %s"), Tr(GetHitName(definition.weakHit)), Tr(GetHeartName(GetFearedHeart(definition.heart)))));
    lines.push_back(TextFormat(Tr("Resists (-50%%): %s, %s"), Tr(GetHitName(definition.resistHit)), Tr(GetHeartName(GetBeatenHeart(definition.heart)))));
    for (int slot = 0; slot < CountSkills(enemy); slot++)
    {
        lines.push_back(std::string(Tr(GetSkill(enemy, slot).name.c_str())) + ": " + DescribeIntent(battle, index, slot));
    }
    AddTraitLines(lines, battle, index);
    AddStatusLines(lines, state.enemies[index].status, enemy.block);
    DrawInfoPanel(assets, lines, enemyInfoX);
}

static void DrawHeroInfo(const BattleScreenState &state, const Battle &battle, const Assets &assets, int index)
{
    const HeroState &hero = battle.GetPlayer().heroes[index];
    const CharacterDefinition &character = GetCharacter(hero.character);
    std::vector<std::string> lines{DescribeHeroName(character)};
    lines.push_back(TextFormat(Tr("HP %d/%d, heart: %s"), hero.hp, hero.maxHp, Tr(GetHeartName(character.heart))));
    lines.push_back(TextFormat(Tr("Weak (+50%%): %s, %s"), Tr(GetHitName(character.weakHit)), Tr(GetHeartName(GetFearedHeart(character.heart)))));
    lines.push_back(TextFormat(Tr("Resists (-50%%): %s, %s"), Tr(GetHitName(character.resistHit)), Tr(GetHeartName(GetBeatenHeart(character.heart)))));
    lines.push_back(std::string(Tr(character.passiveName.c_str())) + ": " + Tr(character.passiveText.c_str()));
    if (battle.GetMorale(index) != 0)
    {
        lines.push_back(TextFormat(Tr("Morale %+d: added to every die"), battle.GetMorale(index)));
    }
    lines.push_back(TextFormat(Tr("Speed %d: faster heroes act first"), battle.GetSpeed(index)));
    AddStatusLines(lines, state.heroes[index].status, battle.GetHeroBlock(index));
    DrawInfoPanel(assets, lines, heroInfoX);
}

bool IsReadingInfo(const BattleScreenState &state)
{
    return state.holdActor != noActor && !state.holdFace && state.holdActorTime >= infoHoldTime;
}

void DrawActorInfoPanel(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (!IsReadingInfo(state))
    {
        return;
    }
    if (IsHero(state.holdActor))
    {
        DrawHeroInfo(state, battle, assets, GetHeroIndex(state.holdActor));
        return;
    }
    DrawEnemyInfo(state, battle, assets, state.holdActor);
}
