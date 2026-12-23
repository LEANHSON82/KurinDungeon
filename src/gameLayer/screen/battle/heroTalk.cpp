#include "heroTalk.h"
#include <algorithm>
#include "characters/heroLines.h"

const float lineLength = 1.6f;
const float shortestLine = 0.7f;
const float moodLength = 1.2f;
const int badHitPercent = 15;
const int lowHpPercent = 30;

void ShowHeroMood(BattleScreenState &state, Mood mood)
{
    state.heroMood = mood;
    state.moodTime = moodLength;
}

void ShoutCardName(BattleScreenState &state, const Card &card, int hero)
{
    state.talker = hero;
    ShowHeroMood(state, card.rarity == CardRarity::Rare ? Mood::Happy : Mood::Talking);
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
        ShowHeroMood(state, Mood::Happy);
        return;
    }

    bool alreadyHurt = state.heroMood == Mood::Hit && state.lineTime > lineLength - shortestLine && state.talker == hero;
    ShowHeroMood(state, Mood::Hit);
    if (alreadyHurt)
    {
        return;
    }
    const HeroState &player = battle.GetPlayer().heroes[hero];
    std::vector<std::string> lines = GetHeroLines(player.character, GetHurtMoment(lost, hpLeft, player.maxHp));
    state.talker = hero;
    state.heroLine = lines[GetRandomValue(0, static_cast<int>(lines.size()) - 1)];
    state.lineTime = lineLength;
}

void UpdateHeroTalk(BattleScreenState &state, float deltaTime)
{
    state.lineTime = std::max(0.0f, state.lineTime - deltaTime);
    state.moodTime = std::max(0.0f, state.moodTime - deltaTime);
}
