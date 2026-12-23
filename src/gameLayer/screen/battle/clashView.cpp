#include "clashView.h"
#include "planView.h"
#include <algorithm>
#include <cmath>
#include "battleLayout.h"
#include "battlePlayback.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "combat/autoPlan.h"
#include "language/language.h"
#include "screen/cardView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float meetGap = 84.0f;
const float rangedReach = 0.35f;
const float knockBack = 30.0f;
const float knockTime = 0.3f;
const float dieAboveFeet = 310.0f;
const float dieScale = 5.0f;
const float dieWinScale = 6.5f;
const float dieNumberSize = 60.0f;
const float rollStep = 0.05f;
const float slashScale = 6.0f;
const float slashTime = 0.28f;
const float slashAboveFeet = 100.0f;
const float shotStart = 60.0f;
const float plateAboveFeet = 330.0f;
const float plateWidth = 348.0f;
const float plateHeight = 132.0f;
const float plateDieGap = 102.0f;
const float resultUp = 104.0f;
const float resultRise = 16.0f;
const float outcomeDown = 96.0f;
const float brokenNumberFade = 0.7f;

const float plateHighest = 200.0f;

const float forecastCenterX = 960.0f;
const float forecastTop = 100.0f;
const float forecastWidth = 640.0f;
const float forecastHeight = 212.0f;
const float forecastTitleY = 30.0f;
const float forecastBarY = 66.0f;
const float forecastVerdictY = 102.0f;
const float forecastWorthY = 140.0f;
const float forecastHintY = 178.0f;
const float forecastTitleText = 32.0f;
const float forecastRoom = 590.0f;
const float forecastBarWidth = 480.0f;
const float forecastBarHeight = 24.0f;
const float forecastBarEdge = 6.0f;
const int goodOdds = 65;
const int badOdds = 35;

static float Ease(float x)
{
    x = std::clamp(x, 0.0f, 1.0f);
    return 1.0f - (1.0f - x) * (1.0f - x);
}

static ShotId GetHeroShot(const BattleScreenState &state, const Battle &battle)
{
    return GetCharacter(battle.GetPlayer().heroes[GetHeroIndex(state.clashHero)].character).shot;
}

static bool IsRanged(const BattleScreenState &state, const Battle &battle)
{
    return GetHeroShot(state, battle) != ShotId::None;
}

bool IsClashing(const BattleScreenState &state)
{
    return state.clashEnemy != noActor;
}

static bool EnemyShoots(const BattleScreenState &state)
{
    return state.enemies[state.clashEnemy].intent.shot != ShotId::None;
}

static Vector2 GetMeeting(const BattleScreenState &state, const Battle &battle)
{
    Vector2 hero = GetActorFeet(battle, state.clashHero);
    Vector2 enemy = GetActorFeet(battle, state.clashEnemy);
    if (state.clashMode == ClashMode::HeroAttacks)
    {
        return {enemy.x - meetGap, enemy.y};
    }
    if (state.clashMode == ClashMode::EnemyAttacks)
    {
        return {hero.x + meetGap, hero.y};
    }
    if (IsRanged(state, battle))
    {
        return {enemy.x - (enemy.x - hero.x) * rangedReach - meetGap, hero.y};
    }
    return {(hero.x + enemy.x) / 2.0f, (hero.y + enemy.y) / 2.0f};
}

Vector2 GetClashShift(const BattleScreenState &state, const Battle &battle, int actor)
{
    if (!IsClashing(state) || (actor != state.clashHero && actor != state.clashEnemy))
    {
        return {0.0f, 0.0f};
    }
    bool hero = actor == state.clashHero;
    bool waits = (hero && state.clashMode == ClashMode::EnemyAttacks) || (!hero && state.clashMode == ClashMode::HeroAttacks);
    bool shoots = hero ? IsRanged(state, battle) : (state.clashMode == ClashMode::EnemyAttacks && EnemyShoots(state));
    if (waits || shoots)
    {
        return {0.0f, 0.0f};
    }
    Vector2 home = GetActorFeet(battle, actor);
    Vector2 goal = GetMeeting(state, battle);
    goal.x += hero ? -meetGap : meetGap;
    float push = 0.0f;
    float sinceHit = state.clashTime - clashHit;
    if (sinceHit > 0.0f && sinceHit < knockTime)
    {
        push = std::sin(sinceHit / knockTime * PI) * knockBack * (hero ? -1.0f : 1.0f);
    }
    float pull = Ease(state.clashPull);
    return {(goal.x - home.x) * pull + push, (goal.y - home.y) * pull};
}

static int GetShownRoll(const BattleScreenState &state, int roll, int seed)
{
    if (state.clashTime >= clashRoll)
    {
        return roll;
    }
    int step = static_cast<int>(state.clashTime / rollStep);
    return std::max(1, roll + (step * 7 + seed * 3) % 3 - 1);
}

static void DrawDie(const BattleScreenState &state, const Assets &assets, Texture2D die, Vector2 center, int roll, bool won, Color numberColor)
{
    float sinceHit = state.clashTime - clashRoll;
    if (sinceHit > 0.0f && !won)
    {
        DrawIcon(assets.dieBroken, center, dieScale, WHITE);
        DrawTextCenter(assets.font, TextFormat("%d", roll), center, dieNumberSize, Fade(textColor, brokenNumberFade));
        return;
    }
    float scale = dieScale;
    if (sinceHit > 0.0f)
    {
        scale = dieWinScale - (dieWinScale - dieScale) * Ease(sinceHit / knockTime);
    }
    DrawIcon(die, center, scale, WHITE);
    DrawTextCenter(assets.font, TextFormat("%d", roll), center, dieNumberSize * scale / dieScale, numberColor);
}

static void DrawSlash(const Assets &assets, Vector2 center, float age)
{
    if (age < 0.0f || age > slashTime)
    {
        return;
    }
    float part = age / slashTime;
    float size = assets.slashIcon.width * slashScale * (0.6f + 0.6f * Ease(part));
    Color tint = Fade(WHITE, 1.0f - part * part);
    Rectangle box{center.x - size / 2.0f, center.y - size / 2.0f, size, size};
    float side = static_cast<float>(assets.slashIcon.width);
    DrawPart(assets.slashIcon, {0.0f, 0.0f, side, side}, box, tint);
    DrawPart(assets.slashIcon, {0.0f, 0.0f, -side, side}, box, tint);
}

static const char *GetClashTitle(const BattleScreenState &state, bool heroWon)
{
    switch (state.clashMode)
    {
    case ClashMode::Both:
        if (state.clashMine == state.clashTheirs)
        {
            return Tr("Tie!");
        }
        return heroWon ? Tr("Clash won!") : Tr("Clash lost!");
    case ClashMode::HeroAttacks:
        return heroWon ? Tr("Guard broken!") : Tr("Blocked!");
    case ClashMode::EnemyAttacks:
        if (state.clashEvade)
        {
            return state.clashMine > state.clashTheirs ? Tr("Dodged!") : (heroWon ? Tr("Tie!") : Tr("Caught!"));
        }
        return heroWon ? Tr("Blocked!") : Tr("Guard broken!");
    }
    return "";
}

static const char *GetClashOutcome(const BattleScreenState &state, bool heroWon)
{
    int gap = state.clashMine - state.clashTheirs;
    switch (state.clashMode)
    {
    case ClashMode::Both:
        return heroWon ? Tr("Your hit lands") : (gap == 0 ? Tr("Both dice break") : Tr("You take the hit"));
    case ClashMode::HeroAttacks:
        return heroWon ? TextFormat(Tr("%d gets through"), state.clashMine) : Tr("Its guard stops your hit");
    case ClashMode::EnemyAttacks:
        if (state.clashEvade)
        {
            return gap > 0 ? Tr("The die stays for the next hit") : (gap == 0 ? Tr("Both dice break") : Tr("You take the hit"));
        }
        return heroWon ? Tr("Your guard stops the hit") : TextFormat(Tr("%d gets through"), -gap);
    }
    return "";
}

static Texture2D GetGuardDie(const BattleScreenState &state, const Assets &assets)
{
    if (state.clashEvade)
    {
        return assets.dieEvade;
    }
    return state.clashCounter ? assets.dieCounter : assets.dieBlock;
}

void DrawClash(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (!IsClashing(state))
    {
        return;
    }
    Vector2 hero = GetActorFeet(battle, state.clashHero);
    Vector2 meeting = GetMeeting(state, battle);

    bool heroStrikes = state.clashMode == ClashMode::HeroAttacks || (state.clashMode == ClashMode::Both && state.clashMine > state.clashTheirs);
    if (IsRanged(state, battle) && heroStrikes && state.clashTime > clashStrike && state.clashTime < clashHit)
    {
        const SpriteSheet &shot = assets.shots[static_cast<int>(GetHeroShot(state, battle))];
        float flight = (state.clashTime - clashStrike) / (clashHit - clashStrike);
        float from = hero.x + shotStart;
        DrawSprite(shot, 0, {from + (meeting.x - from) * flight, hero.y + (meeting.y - hero.y) * flight}, false, WHITE);
    }
    DrawSlash(assets, {meeting.x, meeting.y - slashAboveFeet}, state.clashMode == ClashMode::Both && state.clashMine == state.clashTheirs ? -1.0f : state.clashTime - clashHit);

    if (state.clashTime > clashLength)
    {
        return;
    }
    bool heroWon = state.clashMode == ClashMode::EnemyAttacks ? state.clashMine >= state.clashTheirs : state.clashMine > state.clashTheirs;
    bool landed = state.clashTime >= clashRoll;
    Vector2 center{meeting.x, std::max(plateHighest, meeting.y - plateAboveFeet)};
    DrawBox(assets.speechBox, {center.x - plateWidth / 2.0f, center.y - plateHeight / 2.0f, plateWidth, plateHeight}, WHITE);
    Texture2D mine = state.clashMode == ClashMode::EnemyAttacks ? GetGuardDie(state, assets) : assets.dieHero;
    Texture2D theirs = state.clashMode == ClashMode::HeroAttacks ? assets.dieBlock : assets.dieEnemy;
    DrawDie(state, assets, mine, {center.x - plateDieGap, center.y}, GetShownRoll(state, state.clashMine, 1), heroWon, state.clashMode == ClashMode::EnemyAttacks ? textColor : inkColor);
    DrawDie(state, assets, theirs, {center.x + plateDieGap, center.y}, GetShownRoll(state, state.clashTheirs, 2), !heroWon, textColor);
    if (!landed)
    {
        DrawTextCenter(assets.font, "VS", center, smallText, peachColor);
        return;
    }
    const char *sign = heroWon ? (state.clashMine == state.clashTheirs ? "=" : ">") : (state.clashMine == state.clashTheirs ? "=" : "<");
    Color color = heroWon ? goldColor : redColor;
    float rise = Ease((state.clashTime - clashRoll) / knockTime) * resultRise;
    DrawTextCenter(assets.font, sign, center, bigText, color);
    DrawTextOutlined(assets.font, GetClashTitle(state, heroWon), {center.x, center.y - resultUp - rise}, bigText, color);
    DrawTextOutlined(assets.font, GetClashOutcome(state, heroWon), {center.x, center.y + outcomeDown}, smallText, textColor);
}

static const char *GetForecastTitle(const Battle &battle, int hero, int target, int slot)
{
    const Intent &skill = GetSkill(battle.GetEnemies()[target], slot);
    if (!battle.CanClash(target, slot))
    {
        return Tr("This skill has no dice: yours acts freely");
    }
    if (!battle.Meets(hero, target, slot))
    {
        return TextFormat(Tr("Speed %d is not above %d: no clash, a free hit"), battle.GetSpeed(hero), skill.speed);
    }
    if (!battle.CanTakeClash(hero, target, slot))
    {
        return Tr("A faster hero already clashes here: a free hit");
    }
    if (skill.aim == hero)
    {
        return Tr("This skill aims at this hero: the dice clash");
    }
    return TextFormat(Tr("Speed %d beats %d: this hero takes the clash"), battle.GetSpeed(hero), skill.speed);
}

static void DrawOdds(const Assets &assets, Rectangle box, const SkillGuess &guess)
{
    Rectangle bar{forecastCenterX - forecastBarWidth / 2.0f, box.y + forecastBarY - forecastBarHeight / 2.0f, forecastBarWidth, forecastBarHeight};
    Rectangle inside{bar.x + forecastBarEdge, bar.y + forecastBarEdge, bar.width - forecastBarEdge * 2.0f, bar.height - forecastBarEdge * 2.0f};
    DrawRectangleRec(bar, inkColor);
    DrawRectangleRec(inside, redColor);
    DrawRectangleRec({inside.x, inside.y, inside.width * guess.winPercent / 100.0f, inside.height}, goldColor);

    const char *verdict = Tr("Even: %d%% to win");
    Color color = textColor;
    if (guess.winPercent >= goodOdds)
    {
        verdict = Tr("Strong: %d%% to win");
        color = goldColor;
    }
    if (guess.winPercent < badOdds)
    {
        verdict = Tr("Risky: %d%% to win");
        color = redColor;
    }
    DrawTextCenter(assets.font, TextFormat(verdict, guess.winPercent), {forecastCenterX, box.y + forecastVerdictY}, smallText, color);
}

void DrawForecast(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (state.selectedHero == -1 || !battle.CanChoose(state.selectedHero, state.selectedChoice, state.target, state.targetSlot))
    {
        return;
    }
    SkillGuess guess = GuessSkill(battle, state.selectedHero, state.selectedChoice, state.target, state.targetSlot);
    Rectangle box{forecastCenterX - forecastWidth / 2.0f, forecastTop, forecastWidth, forecastHeight};
    DrawTooltipPanel(assets, box);
    const char *title = GetForecastTitle(battle, state.selectedHero, state.target, state.targetSlot);
    DrawTextFit(assets.font, title, {forecastCenterX, box.y + forecastTitleY}, forecastTitleText, forecastRoom, peachColor);
    if (guess.clashing)
    {
        DrawOdds(assets, box, guess);
    }
    else
    {
        DrawTextCenter(assets.font, Tr("No clash"), {forecastCenterX, box.y + forecastVerdictY - forecastBarHeight / 2.0f}, smallText, textColor);
    }
    int damage = static_cast<int>(std::round(guess.damage));
    int saved = static_cast<int>(std::round(guess.saved));
    DrawTextFit(assets.font, TextFormat(Tr("About %d damage dealt, %d stopped"), damage, saved), {forecastCenterX, box.y + forecastWorthY}, forecastTitleText, forecastRoom, tealColor);
    DrawTextFit(assets.font, Tr("Click an enemy skill to change the target"), {forecastCenterX, box.y + forecastHintY}, forecastTitleText, forecastRoom, peachColor);
}
