#include "clashView.h"
#include <algorithm>
#include "assets/toneImage.h"
#include "battleCamera.h"
#include "battleMotion.h"
#include "battlePlayback.h"
#include "screen/cardView.h"
#include "shotMotion.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"

const float knockTime = 0.35f;
const float dieScale = 6.0f;
const float dieWinScale = 7.0f;
const float dieNumberSize = 60.0f;
const float rollStep = 0.13f;
const float slashScale = 6.0f;
const float slashTime = 0.4f;
const float slashAboveFeet = 70.0f;
const float diceAboveFeet = 200.0f;
const float highestDice = 150.0f;
const float tileUp = 90.0f;
const float dieFar = 150.0f;
const float dieNear = 45.0f;
const float brokenNumberFade = 0.7f;

static float Ease(float x)
{
    x = std::clamp(x, 0.0f, 1.0f);
    return 1.0f - (1.0f - x) * (1.0f - x);
}

bool IsClashing(const BattleScreenState &state)
{
    return state.clashEnemy != noActor;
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
    float sinceHit = state.clashTime - clashMeet;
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
    DrawTextCenter(assets.font, TextFormat("%d", roll), center, dieNumberSize, Fade(numberColor, state.plateShow));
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

static float GetDieOut(const BattleScreenState &state, float distance)
{
    float start = std::clamp(distance / 2.0f, dieNear, dieFar);
    float part = std::clamp((state.clashTime - clashRoll) / (clashMeet - clashRoll), 0.0f, 1.0f);
    return start + (dieNear - start) * part * part;
}

static Texture2D GetGuardDie(const BattleScreenState &state, const Assets &assets)
{
    if (state.clashEvade)
    {
        return assets.dieEvade;
    }
    return state.clashCounter ? assets.dieCounter : assets.dieBlock;
}

static float GetHeadY(const BattleScreenState &state, const Battle &battle, const Assets &assets, int actor)
{
    return GetActorSpot(state, battle, actor).y - diceAboveFeet - GetActorSprites(state, battle, assets, actor).headLift;
}

static void DrawClashTiles(const BattleScreenState &state, const Assets &assets, Vector2 heroDie, Vector2 enemyDie)
{
    Color tint = Fade(WHITE, state.plateShow);
    const PlannedSkill &plan = state.panels[GetHeroIndex(state.clashHero)].plan;
    if (plan.choice != noChoice)
    {
        DrawSkillTile(assets, plan.card, {heroDie.x, heroDie.y - tileUp}, tint);
    }
    const ActorView &view = state.enemies[state.clashEnemy];
    const std::vector<Texture2D> &pictures = assets.skills[static_cast<int>(view.enemy)];
    if (view.active < static_cast<int>(view.skills.size()) && view.skills[view.active].picture < static_cast<int>(pictures.size()))
    {
        const Intent &skill = view.skills[view.active];
        DrawToneTile(pictures[skill.picture], {enemyDie.x, enemyDie.y - tileUp}, {smallTile, smallTile}, GetFrameColor(GetIntentTone(skill)), tint);
        if (DealsDamage(skill.type))
        {
            DrawTileHit(skill.hit, {enemyDie.x, enemyDie.y - tileUp}, {smallTile, smallTile}, tint);
        }
    }
}

void DrawClash(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (!IsClashing(state))
    {
        return;
    }
    Vector2 hero = GetActorSpot(state, battle, state.clashHero);
    Vector2 enemy = GetActorSpot(state, battle, state.clashEnemy);

    if (state.shotsMet)
    {
        DrawSlash(assets, {(hero.x + enemy.x) / 2.0f, (hero.y + enemy.y) / 2.0f - slashAboveFeet}, state.clashTime - clashStrike - flightTime * shotsMeet);
    }
    int winner = state.clashMine > state.clashTheirs ? state.clashHero : state.clashEnemy;
    bool shows = state.area != AreaStyle::None && winner == state.clashHero;
    if (!shows && state.clashMine != state.clashTheirs && GetActorShot(state, battle, winner) == ShotId::None)
    {
        Vector2 struck = winner == state.clashHero ? enemy : hero;
        DrawSlash(assets, {struck.x, struck.y - slashAboveFeet}, state.clashTime - clashHit);
    }

    float middle = (hero.x + enemy.x) / 2.0f;
    float out = GetDieOut(state, enemy.x - hero.x);
    float top = std::min(GetHeadY(state, battle, assets, state.clashHero), GetHeadY(state, battle, assets, state.clashEnemy));
    Vector2 heroDie{middle - out, std::max(GetCameraTop(state) + highestDice / GetBattleCamera(state).zoom, top)};
    Vector2 enemyDie{middle + out, heroDie.y};
    bool tied = state.clashMine == state.clashTheirs;
    bool heroHolds = tied && state.clashMode == ClashMode::EnemyAttacks && !state.clashTieLost;
    bool heroWon = state.clashMine > state.clashTheirs || heroHolds;
    bool enemyWon = state.clashMode == ClashMode::Both && tied ? state.clashTieLost : !heroWon;
    DrawClashTiles(state, assets, heroDie, enemyDie);
    Texture2D mine = state.clashMode == ClashMode::EnemyAttacks ? GetGuardDie(state, assets) : assets.dieHero;
    Texture2D theirs = state.clashMode == ClashMode::HeroAttacks ? assets.dieBlock : assets.dieEnemy;
    DrawSlash(assets, {middle, heroDie.y}, state.clashTime - clashMeet);
    DrawDie(state, assets, mine, heroDie, GetShownRoll(state, state.clashMine, 1), heroWon, state.clashMode == ClashMode::EnemyAttacks ? textColor : inkColor);
    DrawDie(state, assets, theirs, enemyDie, GetShownRoll(state, state.clashTheirs, 2), enemyWon, textColor);
}
