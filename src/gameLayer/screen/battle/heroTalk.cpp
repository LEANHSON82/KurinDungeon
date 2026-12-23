#include "heroTalk.h"
#include <algorithm>
#include "characters/heroLines.h"

const float lineLength = 1.6f;
const float shortestLine = 0.7f;
const int badHitPercent = 15;
const int lowHpPercent = 30;

void ShoutCardName(BattleScreenState &state, const Card &card, int hero)
{
    state.talker = hero;
    state.hurtLine = false;
    state.heroLine = GetCardName(card) + "!";
    state.lineTime = lineLength;
}

static HeroMoment GetHurtMoment(int lost, int hpLeft, int maxHp)
{
    if (hpLeft * 100 < maxHp * lowHpPercent)
    {
        return HeroMoment::LowHp;
    }
    if (lost * 100 >= maxHp * badHitPercent)
    {
        return HeroMoment::BadlyHurt;
    }
    return HeroMoment::Hurt;
}

void HeroReactToDamage(BattleScreenState &state, const Battle &battle, int hero, int lost, int hpLeft)
{
    if (lost == 0)
    {
        return;
    }

    bool alreadyHurt = state.hurtLine && state.lineTime > lineLength - shortestLine && state.talker == hero;
    if (alreadyHurt)
    {
        return;
    }
    state.hurtLine = true;
    const HeroState &player = battle.GetPlayer().heroes[hero];
    std::vector<std::string> lines = GetHeroLines(player.character, GetHurtMoment(lost, hpLeft, player.maxHp));
    state.talker = hero;
    state.heroLine = lines[GetRandomValue(0, static_cast<int>(lines.size()) - 1)];
    state.lineTime = lineLength;
}

void UpdateHeroTalk(BattleScreenState &state, float deltaTime)
{
    state.lineTime = std::max(0.0f, state.lineTime - deltaTime);
}
