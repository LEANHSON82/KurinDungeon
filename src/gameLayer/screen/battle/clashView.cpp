#include "clashView.h"
#include <algorithm>
#include <cmath>
#include "battleMotion.h"
#include "battlePlayback.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "language/language.h"
#include "screen/cardView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float knockBack = 20.0f;
const float knockTime = 0.45f;
const float dieScale = 5.0f;
const float dieWinScale = 5.8f;
const float dieNumberSize = 60.0f;
const float rollStep = 0.22f;
const float slashScale = 6.0f;
const float slashTime = 0.4f;
const float slashAboveFeet = 70.0f;
const float shotStart = 60.0f;
const float skillOut = 80.0f;
const float skillScale = 3.0f;
const float skillNameUp = 66.0f;
const float skillNameText = 34.0f;
const float plateWidth = 348.0f;
const float plateHeight = 132.0f;
const float plateDieGap = 102.0f;
const float resultUp = 104.0f;
const float resultRise = 16.0f;
const float outcomeDown = 96.0f;
const float brokenNumberFade = 0.7f;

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

float GetClashPush(const BattleScreenState &state, int actor)
{
    float sinceHit = state.clashTime - clashHit;
    bool fights = IsClashing(state) && (actor == state.clashHero || actor == state.clashEnemy);
    if (!fights || sinceHit <= 0.0f || sinceHit >= knockTime)
    {
        return 0.0f;
    }
    return std::sin(sinceHit / knockTime * PI) * knockBack * (actor == state.clashHero ? -1.0f : 1.0f);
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
        DrawIcon(assets.dieBroken, center, dieScale, Fade(WHITE, state.plateShow));
        DrawTextCenter(assets.font, TextFormat("%d", roll), center, dieNumberSize, Fade(textColor, brokenNumberFade * state.plateShow));
        return;
    }
    float scale = dieScale;
    if (sinceHit > 0.0f)
    {
        scale = dieWinScale - (dieWinScale - dieScale) * Ease(sinceHit / knockTime);
    }
    DrawIcon(die, center, scale, Fade(WHITE, state.plateShow));
    DrawTextCenter(assets.font, TextFormat("%d", roll), center, dieNumberSize * scale / dieScale, Fade(numberColor, state.plateShow));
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

static void DrawClashSkill(const BattleScreenState &state, const Assets &assets)
{
    const PlannedSkill &plan = state.panels[GetHeroIndex(state.clashHero)].plan;
    if (plan.choice == noChoice)
    {
        return;
    }
    Vector2 center{clashPlate.x - plateWidth / 2.0f - skillOut, clashPlate.y};
    DrawSkillPicture(assets, plan.card, center, skillScale, WHITE);
    DrawTextOutlined(assets.font, GetCardName(GetCard(plan.card)).c_str(), {center.x, center.y - skillNameUp}, skillNameText, goldColor);
}

void DrawClash(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (!IsClashing(state))
    {
        return;
    }
    Vector2 hero = GetActorSpot(state, battle, state.clashHero);
    Vector2 meeting = clashCenter;

    bool heroStrikes = state.clashMode == ClashMode::HeroAttacks || (state.clashMode == ClashMode::Both && state.clashMine > state.clashTheirs);
    if (IsRanged(state, battle) && heroStrikes && state.clashTime > clashStrike && state.clashTime < clashHit)
    {
        const SpriteSheet &shot = assets.shots[static_cast<int>(GetHeroShot(state, battle))];
        float flight = (state.clashTime - clashStrike) / (clashHit - clashStrike);
        float from = hero.x + shotStart;
        DrawSprite(shot, 0, {from + (meeting.x - from) * flight, hero.y + (meeting.y - hero.y) * flight}, false, WHITE);
    }
    DrawSlash(assets, {meeting.x, meeting.y - slashAboveFeet}, state.clashMode == ClashMode::Both && state.clashMine == state.clashTheirs ? -1.0f : state.clashTime - clashHit);

    DrawClashSkill(state, assets);
    bool heroWon = state.clashMode == ClashMode::EnemyAttacks ? state.clashMine >= state.clashTheirs : state.clashMine > state.clashTheirs;
    bool landed = state.clashTime >= clashRoll;
    Vector2 center = clashPlate;
    DrawBox(assets.speechBox, {center.x - plateWidth / 2.0f, center.y - plateHeight / 2.0f, plateWidth, plateHeight}, Fade(WHITE, state.plateShow));
    Texture2D mine = state.clashMode == ClashMode::EnemyAttacks ? GetGuardDie(state, assets) : assets.dieHero;
    Texture2D theirs = state.clashMode == ClashMode::HeroAttacks ? assets.dieBlock : assets.dieEnemy;
    DrawDie(state, assets, mine, {center.x - plateDieGap, center.y}, GetShownRoll(state, state.clashMine, 1), heroWon, state.clashMode == ClashMode::EnemyAttacks ? textColor : inkColor);
    DrawDie(state, assets, theirs, {center.x + plateDieGap, center.y}, GetShownRoll(state, state.clashTheirs, 2), !heroWon, textColor);
    if (!landed)
    {
        DrawTextCenter(assets.font, "VS", center, smallText, Fade(peachColor, state.plateShow));
        return;
    }
    const char *sign = heroWon ? (state.clashMine == state.clashTheirs ? "=" : ">") : (state.clashMine == state.clashTheirs ? "=" : "<");
    Color color = Fade(heroWon ? goldColor : redColor, state.plateShow);
    float rise = Ease((state.clashTime - clashRoll) / knockTime) * resultRise;
    DrawTextCenter(assets.font, sign, center, bigText, color);
    DrawTextOutlined(assets.font, GetClashTitle(state, heroWon), {center.x, center.y - resultUp - rise}, bigText, color);
    DrawTextOutlined(assets.font, GetClashOutcome(state, heroWon), {center.x, center.y + outcomeDown}, smallText, Fade(textColor, state.plateShow));
}
