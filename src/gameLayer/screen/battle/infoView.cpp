#include "infoView.h"
#include <algorithm>
#include "characters/characterDatabase.h"
#include "combat/enemies/enemyDatabase.h"
#include "language/language.h"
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

static std::string DescribeGuard(DiceRange dice, bool broken)
{
    if (broken)
    {
        return "";
    }
    return std::string(TextFormat(Tr("Guard die %d-%d (beat it to cancel this)"), dice.low, dice.high)) + ". ";
}

static std::string DescribeHits(const Intent &intent, DiceRange dice)
{
    if (intent.hits > 1)
    {
        return TextFormat(Tr("Attacks %d times for %d-%d damage"), intent.hits, dice.low, dice.high);
    }
    return TextFormat(Tr("Attacks for %d-%d damage"), dice.low, dice.high);
}

static std::string DescribeMove(const Battle &battle, int index, const Intent &intent)
{
    const Enemy &enemy = battle.GetEnemies()[index];
    DiceRange dice = battle.GetIntentDice(index, intent, intent.aim);
    bool broken = intent.hits <= 0;
    if (broken && HasAttackDice(intent.type))
    {
        return Tr("Nothing: you broke its attack");
    }
    switch (intent.type)
    {
    case IntentType::Attack:
        return DescribeHits(intent, dice);
    case IntentType::Pierce:
        return DescribeHits(intent, dice) + ", " + Tr("ignores Block");
    case IntentType::Drain:
        return DescribeHits(intent, dice) + ", " + Tr("heals by the HP you lose");
    case IntentType::Buff:
        return DescribeHits(intent, dice) + ", " + TextFormat(Tr("on hit: gains %d %s"), intent.value, Tr(GetStatusDefinition(intent.status).name));
    case IntentType::Debuff:
        return DescribeHits(intent, dice) + ", " + TextFormat(Tr("on hit: %d %s"), intent.value, Tr(GetStatusDefinition(intent.status).name));
    case IntentType::Defend:
        return DescribeGuard(dice, broken) + TextFormat(Tr("On use: gains %d Block"), intent.value);
    case IntentType::DefendAll:
        return DescribeGuard(dice, broken) + TextFormat(Tr("On use: gives %d Block to every enemy"), intent.value);
    case IntentType::HealAll:
        if (HasTrait(enemy, EnemyTrait::Healer))
        {
            return DescribeGuard(dice, broken) + TextFormat(Tr("On use: heals its weakest ally %d HP"), intent.value);
        }
        return DescribeGuard(dice, broken) + TextFormat(Tr("On use: heals every enemy %d HP"), intent.value);
    case IntentType::Charge:
        if (IsCharging(enemy, intent))
        {
            return DescribeGuard(dice, broken) + TextFormat(Tr("Next turn: %s"), Tr(GetComingSpecial(enemy).name.c_str()));
        }
        return DescribeGuard(dice, broken) + Tr("A very big attack comes after");
    case IntentType::Summon:
        return DescribeGuard(dice, broken) + TextFormat(Tr("On use: summons %d %s"), intent.value, Tr(GetEnemyDefinition(GetEnemyDefinition(enemy.id).summon).name.c_str()));
    case IntentType::Explode:
        return TextFormat(Tr("Explodes for %d-%d damage, then dies"), dice.low, dice.high);
    }
    return "";
}

static std::string DescribeTwist(const Intent &intent)
{
    std::string text = intent.wide ? std::string(". ") + Tr("Hits your whole team") : "";
    switch (intent.twist)
    {
    case Twist::RaiseAll:
        return text + ". " + Tr("Raises every grave");
    case Twist::ExtraDie:
        return text + ". " + TextFormat(Tr("Each hit adds one more die, up to %d"), intent.extra);
    case Twist::Lock:
        return text + ". " + Tr("On hit: no special skills for that hero next turn");
    case Twist::Sacrifice:
        return text + ". " + TextFormat(Tr("On hit: kills its followers and heals %d HP for each"), sacrificeHeal);
    case Twist::SpendMomentum:
        return text + ". " + TextFormat(Tr("Dice +%d for each Momentum"), momentumSpent);
    case Twist::Slow:
        return text + ". " + TextFormat(Tr("On hit: %d less speed next turn"), twistSlow);
    case Twist::Scare:
        return text + ". " + Tr("On hit: the hero loses 1 Morale");
    case Twist::StealEnergy:
        return text + ". " + TextFormat(Tr("On hit: steals %d energy"), twistEnergy);
    case Twist::Rally:
        return text + ". " + Tr("Its allies gain the same");
    case Twist::None:
        break;
    }
    return text;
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
    if (definition.trait != EnemyTrait::None)
    {
        const TraitDefinition &trait = GetTraitDefinition(definition.trait);
        lines.push_back(std::string(Tr(trait.name)) + ": " + Tr(trait.text));
    }
    for (const Intent &special : definition.specials)
    {
        lines.push_back(std::string(Tr("Special")) + ", " + Tr(special.name.c_str()) + ": " + DescribeMove(battle, index, special) + DescribeTwist(special));
    }
    if (definition.anger > 0)
    {
        lines.push_back(TextFormat(Tr("Anger: gains %d Strength each time an attack takes its HP"), definition.anger));
    }
    if (definition.splitCount > 0)
    {
        lines.push_back(TextFormat(Tr("Splits into %d %s when it dies"), definition.splitCount, Tr(GetEnemyDefinition(definition.splitInto).name.c_str())));
    }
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
    if (definition.canHelp && definition.trait != EnemyTrait::Healer)
    {
        lines.push_back(Tr("Heals everyone when an ally drops to half HP"));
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
