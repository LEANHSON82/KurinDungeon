#include "clashView.h"
#include "planView.h"
#include <algorithm>
#include <cmath>
#include "battleLayout.h"
#include "battlePlayback.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "combat/damage.h"
#include "language/language.h"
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

const float forecastCenterX = 810.0f;
const float forecastTop = 580.0f;
const float forecastWidth = 600.0f;
const float forecastHeight = 204.0f;
const float forecastDiceY = 46.0f;
const float forecastBarY = 104.0f;
const float forecastVerdictY = 162.0f;
const float forecastSide = 160.0f;
const float forecastDieScale = 3.0f;
const float forecastDieLeft = 78.0f;
const float forecastTextRight = 30.0f;
const float forecastBarWidth = 456.0f;
const float forecastBarHeight = 30.0f;
const float forecastBarEdge = 6.0f;
const float chipSide = 12.0f;
const float chipTop = 146.0f;
const float chipHeight = 36.0f;
const float chipShade = 0.85f;
const float chipDieScale = 2.0f;
const float chipText = 28.0f;
const float chipGap = 6.0f;
const float smallDieScale = 1.0f;
const float pairText = 24.0f;
const float crowdText = 20.0f;
const float guardPlateRight = 120.0f;
const float guardDieScale = 3.0f;
const float guardDieStep = 64.0f;
const float guardRangeUp = 40.0f;
const int goodOdds = 65;
const int badOdds = 35;

static float Ease(float x)
{
    x = std::clamp(x, 0.0f, 1.0f);
    return 1.0f - (1.0f - x) * (1.0f - x);
}

static bool IsRanged(const Battle &battle)
{
    return GetCharacter(battle.GetPlayer().character).shot != ShotId::None;
}

bool IsClashing(const BattleScreenState &state)
{
    return state.clashEnemy != noActor;
}

static bool EnemyShoots(const BattleScreenState &state)
{
    return state.enemies[state.clashEnemy].intent.shot != ShotId::None;
}

static float GetMeetingX(const BattleScreenState &state, const Battle &battle)
{
    int slots = battle.GetEnemySlots();
    float hero = GetActorFeet(playerActor, slots).x;
    float enemy = GetActorFeet(state.clashEnemy, slots).x;
    if (state.clashMode == ClashMode::HeroAttacks)
    {
        return enemy - meetGap;
    }
    if (state.clashMode == ClashMode::EnemyAttacks)
    {
        return hero + meetGap;
    }
    if (IsRanged(battle))
    {
        return enemy - (enemy - hero) * rangedReach - meetGap;
    }
    return (hero + enemy) / 2.0f;
}

float GetClashShift(const BattleScreenState &state, const Battle &battle, int actor)
{
    if (!IsClashing(state) || (actor != playerActor && actor != state.clashEnemy))
    {
        return 0.0f;
    }
    bool hero = actor == playerActor;
    float home = GetActorFeet(actor, battle.GetEnemySlots()).x;
    float goal = GetMeetingX(state, battle) + (hero ? -meetGap : meetGap);
    bool waits = (hero && state.clashMode == ClashMode::EnemyAttacks) || (!hero && state.clashMode == ClashMode::HeroAttacks);
    bool shoots = hero ? IsRanged(battle) : (state.clashMode == ClashMode::EnemyAttacks && EnemyShoots(state));
    if (waits || shoots)
    {
        goal = home;
    }
    float push = 0.0f;
    float sinceHit = state.clashTime - clashHit;
    if (sinceHit > 0.0f && sinceHit < knockTime && goal != home)
    {
        push = std::sin(sinceHit / knockTime * PI) * knockBack * (hero ? -1.0f : 1.0f);
    }
    return (goal - home) * Ease(state.clashPull) + push;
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
        return heroWon ? TextFormat(Tr("%d gets through"), gap) : Tr("Its guard stops your hit");
    case ClashMode::EnemyAttacks:
        if (state.clashEvade)
        {
            return gap > 0 ? Tr("The die stays for the next hit") : (gap == 0 ? Tr("Both dice break") : Tr("You take the hit"));
        }
        return heroWon ? Tr("Your guard stops the hit") : TextFormat(Tr("%d gets through"), -gap);
    }
    return "";
}

void DrawClash(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (!IsClashing(state))
    {
        return;
    }
    int slots = battle.GetEnemySlots();
    Vector2 hero = GetActorFeet(playerActor, slots);
    Vector2 enemy = GetActorFeet(state.clashEnemy, slots);
    float heroHome = hero.x;
    hero.x += GetClashShift(state, battle, playerActor);
    enemy.x += GetClashShift(state, battle, state.clashEnemy);
    float meetingX = GetMeetingX(state, battle);

    bool heroStrikes = state.clashMode == ClashMode::HeroAttacks || (state.clashMode == ClashMode::Both && state.clashMine > state.clashTheirs);
    if (IsRanged(battle) && heroStrikes && state.clashTime > clashStrike && state.clashTime < clashHit)
    {
        const SpriteSheet &shot = assets.shots[static_cast<int>(GetCharacter(battle.GetPlayer().character).shot)];
        float flight = (state.clashTime - clashStrike) / (clashHit - clashStrike);
        float from = heroHome + shotStart;
        DrawSprite(shot, 0, {from + (meetingX - from) * flight, hero.y}, false, WHITE);
    }
    DrawSlash(assets, {meetingX, hero.y - slashAboveFeet}, state.clashMode == ClashMode::Both && state.clashMine == state.clashTheirs ? -1.0f : state.clashTime - clashHit);

    if (state.clashTime > clashLength)
    {
        return;
    }
    bool heroWon = state.clashMode == ClashMode::EnemyAttacks ? state.clashMine >= state.clashTheirs : state.clashMine > state.clashTheirs;
    bool landed = state.clashTime >= clashRoll;
    Vector2 center{meetingX, hero.y - plateAboveFeet};
    DrawBox(assets.speechBox, {center.x - plateWidth / 2.0f, center.y - plateHeight / 2.0f, plateWidth, plateHeight}, WHITE);
    Texture2D mine = state.clashMode == ClashMode::EnemyAttacks ? (state.clashEvade ? assets.dieEvade : assets.dieBlock) : assets.dieHero;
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

static int GetHitBase(const Battle &battle, const Effect &effect, int target)
{
    switch (effect.type)
    {
    case EffectType::Damage:
        return effect.value;
    case EffectType::DamageFromBurn:
        return battle.IsEnemyAlive(target) ? battle.GetStatuses(target).burn : 0;
    case EffectType::DamageFromThorns:
        return battle.GetStatuses(playerActor).thorns;
    case EffectType::DamagePerAttack:
        return effect.value * (battle.GetAttacksThisTurn() + 1);
    default:
        return 0;
    }
}

static bool GetCardDice(const Battle &battle, const Card &card, int target, DiceRange &range, int &dice)
{
    if (card.kind != CardKind::Attack)
    {
        return false;
    }
    dice = 0;
    int base = 0;
    for (const Effect &effect : card.effects)
    {
        int hit = GetHitBase(battle, effect, target);
        if (hit > 0)
        {
            dice++;
            base = base == 0 ? hit : base;
        }
    }
    if (dice == 0)
    {
        return false;
    }
    if (card.cost == costX)
    {
        dice *= std::max(1, battle.GetEnergy());
    }
    Statuses victim;
    if (card.target == Target::SingleEnemy && battle.IsEnemyAlive(target))
    {
        victim = battle.GetStatuses(target);
    }
    range = GetDiceRange(ModifyDamage(base, battle.GetStatuses(playerActor), victim));
    return range.high > 0;
}

struct DieChip
{
    EffectType kind = EffectType::Damage;
    DiceRange range;
    int count = 1;
};

static void AddChip(std::vector<DieChip> &chips, EffectType kind, DiceRange range)
{
    if (range.high <= 0)
    {
        return;
    }
    if (!chips.empty() && chips.back().kind == kind && chips.back().range.low == range.low && chips.back().range.high == range.high)
    {
        chips.back().count++;
        return;
    }
    chips.push_back({kind, range, 1});
}

static Texture2D GetDieIcon(const Assets &assets, EffectType kind)
{
    switch (kind)
    {
    case EffectType::Block:
        return assets.dieBlockPips;
    case EffectType::Evade:
        return assets.dieEvadePips;
    case EffectType::Counter:
        return assets.dieCounterPips;
    default:
        return assets.dieHeroPips;
    }
}

static std::vector<DieChip> GetCardChips(const Battle &battle, const Card &card, int target)
{
    Statuses victim;
    if (card.target == Target::SingleEnemy && battle.IsEnemyAlive(target))
    {
        victim = battle.GetStatuses(target);
    }
    std::vector<DieChip> chips;
    Statuses source = battle.GetStatuses(playerActor);
    for (const Effect &effect : card.effects)
    {
        int hit = card.kind == CardKind::Attack ? GetHitBase(battle, effect, target) : 0;
        if (hit > 0)
        {
            AddChip(chips, EffectType::Damage, GetDiceRange(ModifyDamage(hit, source, victim)));
        }
        if (IsHit(effect.type))
        {
            source.strength = std::min(0, source.strength);
        }
        if (IsGuard(effect.type))
        {
            AddChip(chips, effect.type, GetDiceRange(effect.value));
        }
        if (effect.type == EffectType::Counter)
        {
            AddChip(chips, effect.type, GetDiceRange(ModifyDamage(effect.value, battle.GetStatuses(playerActor), Statuses{})));
        }
    }
    for (DieChip &chip : chips)
    {
        chip.count *= card.cost == costX ? std::max(1, std::min(battle.GetEnergy(), Battle::maxRepeats)) : 1;
    }
    return chips;
}

static void DrawChip(const Assets &assets, const DieChip &chip, Vector2 center, float iconScale, float size, Color tint)
{
    Texture2D die = GetDieIcon(assets, chip.kind);
    const char *text = chip.count > 1 ? TextFormat("%d-%d x%d", chip.range.low, chip.range.high, chip.count) : TextFormat("%d-%d", chip.range.low, chip.range.high);
    float dieWidth = die.width * iconScale;
    float gap = chipGap * iconScale / chipDieScale;
    float textWidth = MeasureTextEx(assets.font, text, size, 0.0f).x;
    float left = center.x - (dieWidth + gap + textWidth) / 2.0f;
    DrawIcon(die, {left + dieWidth / 2.0f, center.y}, iconScale, tint);
    DrawTextCenter(assets.font, text, {left + dieWidth + gap + textWidth / 2.0f, center.y}, size, tint);
}

void DrawCardDice(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Card &card, Rectangle rect, Color tint)
{
    std::vector<DieChip> chips = GetCardChips(battle, card, state.target);
    if (chips.empty())
    {
        return;
    }
    Rectangle strip{rect.x + chipSide, rect.y + chipTop, rect.width - chipSide * 2.0f, chipHeight};
    DrawRectangleRec(strip, Fade(shadeColor, chipShade));
    float y = strip.y + strip.height / 2.0f;
    int count = static_cast<int>(chips.size());
    if (count == 1)
    {
        DrawChip(assets, chips[0], {strip.x + strip.width / 2.0f, y}, chipDieScale, chipText, tint);
        return;
    }
    for (int i = 0; i < count; i++)
    {
        float x = strip.x + strip.width * (i + 0.5f) / count;
        DrawChip(assets, chips[i], {x, y}, smallDieScale, count == 2 ? pairText : crowdText, tint);
    }
}

void DrawGuardDice(const Battle &battle, const Assets &assets, Vector2 left)
{
    for (const HeldDie &held : battle.GetHeldDice())
    {
        DiceRange range = GetDiceRange(held.attack ? ModifyDamage(held.base, battle.GetStatuses(playerActor), Statuses{}) : held.base);
        DrawIcon(held.attack ? assets.dieCounterPips : assets.dieBlockPips, left, guardDieScale, WHITE);
        DrawTextOutlined(assets.font, TextFormat("%d-%d", range.low, range.high), {left.x, left.y - guardRangeUp}, chipText, textColor);
        left.x += guardDieStep;
    }
}

static void DrawForecastSide(const Assets &assets, Texture2D die, float centerX, float y, DiceRange range, int count)
{
    DrawIcon(die, {centerX - forecastDieLeft, y}, forecastDieScale, WHITE);
    const char *text = count > 1 ? TextFormat("%d-%d x%d", range.low, range.high, count) : TextFormat("%d-%d", range.low, range.high);
    DrawTextCenter(assets.font, text, {centerX + forecastTextRight, y}, smallText, textColor);
}

static bool GetGuardDice(const Card &card, DiceRange &range, int &dice)
{
    dice = CountBlockDice(card);
    for (const Effect &effect : card.effects)
    {
        if (IsGuard(effect.type) && effect.value > 0)
        {
            range = GetDiceRange(effect.value);
            return true;
        }
    }
    return false;
}

void DrawClashForecast(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (state.selectedCard == -1 || !battle.IsEnemyAlive(state.target))
    {
        return;
    }
    const Card &card = GetCard(battle.GetDeck().GetHand()[state.selectedCard]);
    int slot = card.target == Target::AllEnemies ? battle.GetFreeSlot(state.target) : state.targetSlot;
    if (!battle.CanClash(state.target, slot) || battle.HasDuel(state.target, slot))
    {
        return;
    }
    int heroSlot = GetChosenHeroSlot(state, battle, card.target == Target::AllEnemies ? -1 : state.target, slot);
    if (battle.TakesSkill(card) && !battle.Meets(heroSlot, state.target, slot))
    {
        Rectangle panel{forecastCenterX - forecastWidth / 2.0f, forecastTop, forecastWidth, forecastHeight};
        DrawTooltipPanel(assets, panel);
        DrawTextCenter(assets.font, Tr("One-sided: too slow to clash"), {forecastCenterX, panel.y + forecastDiceY}, smallText, peachColor);
        DrawTextCenter(assets.font, Tr("Your attack dice hit freely"), {forecastCenterX, panel.y + forecastBarY}, smallText, textColor);
        DrawTextCenter(assets.font, Tr("This skill still hits you"), {forecastCenterX, panel.y + forecastVerdictY}, smallText, redColor);
        return;
    }
    const Intent &skill = GetSkill(battle.GetEnemies()[state.target], slot);
    int hits = skill.hits;
    bool guards = HasGuardDie(skill.type);
    DiceRange mine;
    int dice = 0;
    bool attack = card.kind == CardKind::Attack && card.target != Target::Self && GetCardDice(battle, card, state.target, mine, dice);
    if (!attack && (guards || !GetGuardDice(card, mine, dice)))
    {
        return;
    }

    EffectType kind = attack ? EffectType::Damage : EffectType::Block;
    for (const DieChip &chip : GetCardChips(battle, card, state.target))
    {
        if (chip.kind != EffectType::Counter)
        {
            mine = chip.range;
            dice = chip.count;
            kind = chip.kind;
            break;
        }
    }
    attack = kind == EffectType::Damage;
    if (!attack && guards)
    {
        return;
    }
    DiceRange theirs = battle.GetEnemyDice(state.target, slot);
    int odds = attack || kind == EffectType::Evade ? GetWinPercent(mine, theirs) : 100 - GetWinPercent(theirs, mine);
    Rectangle box{forecastCenterX - forecastWidth / 2.0f, forecastTop, forecastWidth, forecastHeight};
    DrawTooltipPanel(assets, box);
    DrawForecastSide(assets, GetDieIcon(assets, kind), forecastCenterX - forecastSide, box.y + forecastDiceY, mine, dice);
    DrawTextCenter(assets.font, "VS", {forecastCenterX, box.y + forecastDiceY}, smallText, peachColor);
    DrawForecastSide(assets, guards ? assets.dieBlockPips : assets.dieEnemyPips, forecastCenterX + forecastSide, box.y + forecastDiceY, theirs, hits);

    Rectangle bar{forecastCenterX - forecastBarWidth / 2.0f, box.y + forecastBarY - forecastBarHeight / 2.0f, forecastBarWidth, forecastBarHeight};
    Rectangle inside{bar.x + forecastBarEdge, bar.y + forecastBarEdge, bar.width - forecastBarEdge * 2.0f, bar.height - forecastBarEdge * 2.0f};
    DrawRectangleRec(bar, inkColor);
    DrawRectangleRec(inside, redColor);
    DrawRectangleRec({inside.x, inside.y, inside.width * odds / 100.0f, inside.height}, attack ? goldColor : tealColor);

    if (!attack)
    {
        DrawTextCenter(assets.font, TextFormat(Tr(kind == EffectType::Evade ? "Dodge: %d%%" : "Full block: %d%%"), odds), {forecastCenterX, box.y + forecastVerdictY}, smallText, tealColor);
        return;
    }
    if (guards)
    {
        DrawTextCenter(assets.font, TextFormat(Tr("Gets through its guard: %d%%"), odds), {forecastCenterX, box.y + forecastVerdictY}, smallText, goldColor);
        return;
    }
    const char *verdict = Tr("Even: %d%% to win");
    Color color = textColor;
    if (odds >= goodOdds)
    {
        verdict = Tr("Strong: %d%% to win");
        color = goldColor;
    }
    if (odds < badOdds)
    {
        verdict = Tr("Risky: %d%% to win");
        color = redColor;
    }
    DrawTextCenter(assets.font, TextFormat(verdict, odds), {forecastCenterX, box.y + forecastVerdictY}, smallText, color);
}
