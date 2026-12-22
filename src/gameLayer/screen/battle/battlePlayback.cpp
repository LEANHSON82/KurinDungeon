#include <algorithm>
#include "battlePlayback.h"
#include "battleLayout.h"
#include "clashView.h"
#include "cards/cardDatabase.h"
#include "combat/enemies/enemyDatabase.h"
#include "combat/shots/shotDatabase.h"
#include "gameConfig.h"
#include "heroTalk.h"
#include "language/language.h"
#include "shotMotion.h"
#include "screen/ui/style.h"
#include "screen/ui/widget.h"

const float frameTime = 0.1f;
const float eventGap = 0.5f;
const float cardBeat = 0.55f;
const float textLifetime = 0.9f;
const float textRiseSpeed = 170.0f;
const float textHeight = 110.0f;
const float textSpacing = 74.0f;
const float hitPoint = 0.6f;
const float shotPoint = 0.67f;
const float longestWindup = 0.8f;
const float shakeDuration = 0.35f;
const float clashPullSpeed = 5.0f;
const float clashStayTime = 0.6f;

static ActorView &GetActor(BattleScreenState &state, int actor)
{
    return IsHero(actor) ? state.heroes[GetHeroIndex(actor)] : state.enemies[actor];
}

const CharacterSprites &GetActorSprites(const Battle &battle, const Assets &assets, int actor)
{
    if (IsHero(actor))
    {
        return GetHeroSprites(assets, battle.GetPlayer().heroes[GetHeroIndex(actor)].character);
    }
    return GetEnemySprites(assets, battle.GetEnemies()[actor].id);
}

static void StartAnimation(ActorView &actor, AnimationType type)
{
    if (actor.dead)
    {
        return;
    }
    actor.animation = type;
    actor.time = 0.0f;
}

static void ShowSkills(ActorView &view, const Enemy &enemy, bool fresh)
{
    view.skills.clear();
    for (int slot = 0; slot < CountSkills(enemy); slot++)
    {
        view.skills.push_back(GetSkill(enemy, slot));
    }
    if (fresh || view.broken.size() != view.skills.size())
    {
        view.broken.assign(view.skills.size(), 0);
    }
    view.intent = enemy.intent;
    view.active = 0;
}

static void UseSkill(ActorView &view, int slot)
{
    if (slot >= 0 && slot < static_cast<int>(view.skills.size()))
    {
        view.active = slot;
        view.intent = view.skills[slot];
    }
}

static void SpendDice(ActorView &view, int slot, int hitsLeft)
{
    if (slot < 0 || slot >= static_cast<int>(view.skills.size()))
    {
        return;
    }
    view.broken[slot] += view.skills[slot].hits - hitsLeft;
    view.skills[slot].hits = hitsLeft;
    UseSkill(view, slot);
}

static void StartAttack(BattleScreenState &state, int actor)
{
    ActorView &view = GetActor(state, actor);
    view.attack = view.intent.attack - 1;
    StartAnimation(view, AnimationType::Attack);
}

static void AdvanceActor(ActorView &actor, const CharacterSprites &sprites, float deltaTime)
{
    actor.time += deltaTime;
    if (actor.animation == AnimationType::Idle || actor.dead)
    {
        return;
    }
    if (actor.time >= GetAnimation(sprites, actor.animation, actor.attack).frameCount * frameTime)
    {
        StartAnimation(actor, AnimationType::Idle);
    }
}

struct AttackSounds
{
    SoundId swing;
    SoundId hit;
    SoundId blocked;
};

const AttackSounds swordSounds{SoundId::SwordSwing, SoundId::SwordHit, SoundId::SwordBlocked};
const AttackSounds bowSounds{SoundId::BowSwing, SoundId::BowHit, SoundId::BowBlocked};
const AttackSounds fireSounds{SoundId::FireSwing, SoundId::FireHit, SoundId::SwordBlocked};
const AttackSounds clawSounds{SoundId::ClawSwing, SoundId::BodyHit, SoundId::SwordBlocked};
const AttackSounds slimeSounds{SoundId::SlimeSwing, SoundId::BodyHit, SoundId::SwordBlocked};
const AttackSounds orcSounds{SoundId::OrcSwing, SoundId::SwordHit, SoundId::SwordBlocked};

static bool IsOrc(const Battle &battle, int actor)
{
    if (IsHero(actor))
    {
        return false;
    }
    EnemyId id = battle.GetEnemies()[actor].id;
    return id == EnemyId::Orc || id == EnemyId::OrcRider;
}

static AttackSounds GetAttackSounds(const Battle &battle, int actor)
{
    if (IsHero(actor))
    {
        switch (battle.GetPlayer().heroes[GetHeroIndex(actor)].character)
        {
        case CharacterId::Archer:
            return bowSounds;
        case CharacterId::Wizard:
            return fireSounds;
        default:
            return swordSounds;
        }
    }
    if (IsOrc(battle, actor))
    {
        return orcSounds;
    }
    switch (battle.GetEnemies()[actor].id)
    {
    case EnemyId::Bat:
    case EnemyId::Werewolf:
    case EnemyId::Werebear:
    case EnemyId::Hellbat:
    case EnemyId::Hellhound:
    case EnemyId::BloodFiend:
    case EnemyId::BloodOrb:
    case EnemyId::WhipDemoness:
        return clawSounds;
    case EnemyId::Slime:
    case EnemyId::SmallSlime:
    case EnemyId::LavaSlime:
        return slimeSounds;
    case EnemyId::SkeletonArcher:
    case EnemyId::DemonArcher:
    case EnemyId::ElfRanger:
        return bowSounds;
    case EnemyId::EvilEye:
    case EnemyId::Ghostfire:
    case EnemyId::FlameGolem:
    case EnemyId::Warlock:
    case EnemyId::Priest:
    case EnemyId::OldMage:
        return fireSounds;
    default:
        return swordSounds;
    }
}

static SoundId GetStatusSound(StatusType type)
{
    if (type == StatusType::Poison)
    {
        return SoundId::Poison;
    }
    if (type == StatusType::Burn)
    {
        return SoundId::Burn;
    }
    return GetStatusDefinition(type).harmful ? SoundId::Debuff : SoundId::Buff;
}

static void AddText(BattleScreenState &state, const Battle &battle, const Assets &assets, int actor, const char *text, Color color)
{
    Vector2 feet = GetActorFeet(actor, battle.GetEnemySlots());
    Vector2 position{feet.x, feet.y - textHeight - GetActorSprites(battle, assets, actor).headLift};
    float gap = textSpacing;
    for (const FloatingText &other : state.texts)
    {
        if (other.position.x == position.x)
        {
            gap = std::min(gap, position.y - other.position.y);
        }
    }
    for (FloatingText &other : state.texts)
    {
        if (other.position.x == position.x)
        {
            other.position.y -= textSpacing - gap;
        }
    }
    state.texts.push_back({text, position, color, 0.0f});
}

static void ShowPain(BattleScreenState &state, const Battle &battle, const BattleEvent &event)
{
    if (!IsHero(event.target))
    {
        return;
    }
    if (event.value > 0)
    {
        state.shakeTime = shakeDuration;
    }
    HeroReactToDamage(state, battle, GetHeroIndex(event.target), event.value, event.hpAfter);
}

static void ShowNewEnemy(BattleScreenState &state, int enemyIndex)
{
    if (enemyIndex >= static_cast<int>(state.enemies.size()))
    {
        state.enemies.resize(enemyIndex + 1);
    }
    state.enemies[enemyIndex] = ActorView{};
}

static void ShowEventResult(BattleScreenState &state, const BattleEvent &event)
{
    ActorView &actor = GetActor(state, event.target);
    actor.hp = event.hpAfter;
    actor.block = event.blockAfter;
    if (event.type == BattleEventType::Summon || event.type == BattleEventType::Split)
    {
        ResetHealthBar(actor.bar, actor.hp);
    }
}

void ShowResources(BattleScreenState &state, const Battle &battle)
{
    const Deck &deck = battle.GetDeck();
    state.turn = battle.GetTurn();
    state.energy = battle.GetEnergy();
    state.drawCount = static_cast<int>(deck.GetDrawPile().size());
    state.discardCount = static_cast<int>(deck.GetDiscardPile().size());
    state.exhaustCount = static_cast<int>(deck.GetExhaustPile().size());
}

static void CatchUpWithBattle(BattleScreenState &state, const Battle &battle)
{
    for (int i = 0; i < static_cast<int>(state.heroes.size()); i++)
    {
        state.heroes[i].hp = battle.GetPlayer().heroes[i].hp;
        state.heroes[i].block = battle.GetHeroBlock(i);
        state.heroes[i].status = battle.GetStatuses(GetHeroActor(i));
    }
    ShowResources(state, battle);
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        state.enemies[i].hp = battle.GetEnemies()[i].hp;
        state.enemies[i].block = battle.GetEnemies()[i].block;
        state.enemies[i].status = battle.GetEnemies()[i].status;
        ShowSkills(state.enemies[i], battle.GetEnemies()[i], battle.GetTurn() != state.diceTurn);
    }
    state.diceTurn = battle.GetTurn();
}

void PrepareBattleView(BattleScreenState &state, const Battle &battle)
{
    state.heroes.assign(battle.GetPlayer().heroes.size(), ActorView{});
    for (int i = 0; i < static_cast<int>(state.heroes.size()); i++)
    {
        state.heroes[i].hp = battle.GetPlayer().heroes[i].hp;
        state.heroes[i].dead = state.heroes[i].hp <= 0;
        ResetHealthBar(state.heroes[i].bar, state.heroes[i].hp);
    }
    state.enemies.resize(battle.GetEnemies().size());
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        state.enemies[i].hp = battle.GetEnemies()[i].maxHp;
        ResetHealthBar(state.enemies[i].bar, state.enemies[i].hp);
        ShowSkills(state.enemies[i], battle.GetEnemies()[i], true);
    }
    ShowResources(state, battle);
}

static void FinishActiveCard(BattleScreenState &state)
{
    if (state.activePlan >= 0 && state.activePlan < static_cast<int>(state.shownDone.size()))
    {
        state.shownDone[state.activePlan] = true;
    }
    state.activePlan = -1;
}

static void PlayEvent(BattleScreenState &state, const Battle &battle, const Assets &assets, const BattleEvent &event)
{
    switch (event.type)
    {
    case BattleEventType::Damage:
        StartAnimation(GetActor(state, event.target), AnimationType::Hurt);
        ShowPain(state, battle, event);
        if (event.direct)
        {
            AddText(state, battle, assets, event.target, Tr(event.spent ? "Out of dice: direct hit" : "Direct hit"), peachColor);
        }
        if (event.value > 0)
        {
            AddText(state, battle, assets, event.target, TextFormat("-%d", event.value), redColor);
            PlayGameSound(assets.audio, GetAttackSounds(battle, event.source).hit);
        }
        else
        {
            AddText(state, battle, assets, event.target, "Blocked", tealColor);
            PlayGameSound(assets.audio, GetAttackSounds(battle, event.source).blocked);
        }
        break;
    case BattleEventType::Block:
        StartAnimation(GetActor(state, event.source), AnimationType::Block);
        if (event.otherRoll > 0)
        {
            DiceRange dice = GetDiceRange(event.otherRoll);
            AddText(state, battle, assets, event.target, TextFormat(Tr(event.counter ? "Counter die %d-%d" : "Guard die %d-%d"), dice.low, dice.high), event.counter ? goldColor : tealColor);
        }
        else
        {
            AddText(state, battle, assets, event.target, TextFormat(Tr("+%d Block"), event.value), tealColor);
        }
        PlayGameSound(assets.audio, SoundId::Block);
        break;
    case BattleEventType::HpLoss:
        ShowPain(state, battle, event);
        StartAnimation(GetActor(state, event.target), AnimationType::Hurt);
        AddText(state, battle, assets, event.target, TextFormat("-%d", event.value), redColor);
        PlayGameSound(assets.audio, SoundId::BodyHit);
        break;
    case BattleEventType::Heal:
        if (!IsHero(event.source) && event.source != state.lastAttacker && !state.attackStarted && GetActor(state, event.source).animation != AnimationType::Attack)
        {
            StartAttack(state, event.source);
        }
        AddText(state, battle, assets, event.target, TextFormat("+%d HP", event.value), tealColor);
        PlayGameSound(assets.audio, SoundId::Heal);
        if (IsHero(event.target) && event.value > 0)
        {
            ShowHeroMood(state, Mood::Happy);
        }
        break;
    case BattleEventType::Status:
    {
        const StatusDefinition &status = GetStatusDefinition(event.status);
        if (event.source != state.lastAttacker && !state.attackStarted)
        {
            StartAttack(state, event.source);
        }
        AddStatus(GetActor(state, event.target).status, event.status, event.value);
        AddText(state, battle, assets, event.target, TextFormat("+%d %s", event.value, Tr(status.name)), status.harmful ? debuffColor : goldColor);
        PlayGameSound(assets.audio, GetStatusSound(event.status));
        if (IsHero(event.target) && status.harmful)
        {
            ShowHeroMood(state, Mood::Panic);
        }
        break;
    }
    case BattleEventType::Summon:
        ShowNewEnemy(state, event.target);
        if (!state.attackStarted)
        {
            StartAttack(state, event.source);
        }
        AddText(state, battle, assets, event.target, Tr("Summoned"), goldColor);
        StartAnimation(GetActor(state, event.target), AnimationType::Appear);
        PlayGameSound(assets.audio, SoundId::Summon);
        break;
    case BattleEventType::Split:
        ShowNewEnemy(state, event.target);
        AddText(state, battle, assets, event.target, Tr("Split"), goldColor);
        PlayGameSound(assets.audio, SoundId::SlimeSwing);
        break;
    case BattleEventType::Clash:
        state.clashEnemy = event.target;
        state.clashHero = event.source;
        state.clashTime = 0.0f;
        state.clashOver = false;
        state.clashMine = event.value;
        state.clashTheirs = event.otherRoll;
        state.clashLanded = false;
        state.clashStruck = false;
        state.clashMode = event.guarded ? ClashMode::HeroAttacks : ClashMode::Both;
        state.clashEvade = false;
        if (event.hitsLeft >= 0)
        {
            SpendDice(GetActor(state, event.target), event.slot, event.hitsLeft);
        }
        AddText(state, battle, assets, event.target, Tr(GetActor(state, event.target).intent.name.c_str()), peachColor);
        PlayGameSound(assets.audio, SoundId::CardPick);
        break;
    case BattleEventType::Guard:
        state.clashEnemy = event.source;
        state.clashHero = event.target;
        state.clashTime = 0.0f;
        state.clashOver = false;
        state.clashMine = event.value;
        state.clashTheirs = event.otherRoll;
        state.clashLanded = false;
        state.clashStruck = false;
        state.clashMode = ClashMode::EnemyAttacks;
        state.clashEvade = event.evade;
        if (event.hitsLeft >= 0)
        {
            SpendDice(GetActor(state, event.source), event.slot, event.hitsLeft);
        }
        AddText(state, battle, assets, event.source, Tr(GetActor(state, event.source).intent.name.c_str()), peachColor);
        PlayGameSound(assets.audio, SoundId::CardPick);
        break;
    case BattleEventType::SkillStart:
        state.clashOver = true;
        FinishActiveCard(state);
        UseSkill(GetActor(state, event.source), event.value);
        if (!IsAttack(GetActor(state, event.source).intent.type) || GetActor(state, event.source).intent.hits > 0)
        {
            AddText(state, battle, assets, event.source, Tr(GetActor(state, event.source).intent.name.c_str()), peachColor);
        }
        break;
    case BattleEventType::CardStart:
        state.clashOver = true;
        FinishActiveCard(state);
        state.activePlan = event.value;
        if (event.value < static_cast<int>(state.shownPlan.size()))
        {
            ShoutCardName(state, GetCard(state.shownPlan[event.value].card), GetHeroIndex(event.source));
            PlayGameSound(assets.audio, SoundId::CardPlay);
        }
        else
        {
            state.shownPlan.clear();
        }
        break;
    case BattleEventType::Death:
        StartAnimation(GetActor(state, event.target), AnimationType::Death);
        GetActor(state, event.target).dead = true;
        PlayGameSound(assets.audio, IsOrc(battle, event.target) ? SoundId::OrcDeath : SoundId::Death);
        if (!IsHero(event.target))
        {
            ShowHeroMood(state, Mood::Happy);
        }
        break;
    }
    ShowEventResult(state, event);
}

static void StrikeAfterClash(BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    state.clashStruck = true;
    if (state.clashMode == ClashMode::Both && state.clashMine == state.clashTheirs)
    {
        PlayGameSound(assets.audio, SoundId::SwordBlocked);
        return;
    }
    int winner = state.clashMine > state.clashTheirs ? state.clashHero : state.clashEnemy;
    if (state.clashMode != ClashMode::Both)
    {
        winner = state.clashMode == ClashMode::HeroAttacks ? state.clashHero : state.clashEnemy;
    }
    StartAttack(state, winner);
    PlayGameSound(assets.audio, GetAttackSounds(battle, winner).swing);
}

static bool IsSameFight(const BattleScreenState &state, const BattleEvent &event)
{
    bool heroHits = event.source == state.clashHero && event.target == state.clashEnemy;
    bool enemyHits = event.source == state.clashEnemy && event.target == state.clashHero;
    return !state.clashOver && event.type == BattleEventType::Damage && (heroHits || enemyHits);
}

static void UpdateClash(BattleScreenState &state, const Battle &battle, const Assets &assets, float deltaTime)
{
    if (!IsClashing(state))
    {
        return;
    }
    state.clashTime += deltaTime;
    state.clashStay = std::max(0.0f, state.clashStay - deltaTime);
    bool follows = !state.pending.empty() && IsSameFight(state, state.pending.front());
    bool holding = state.clashTime < clashLength || follows || state.clashStay > 0.0f;
    state.clashPull = MoveToward(state.clashPull, holding ? 1.0f : 0.0f, clashPullSpeed * deltaTime);
    if (state.clashTime >= clashStrike && !state.clashStruck)
    {
        StrikeAfterClash(state, battle, assets);
    }
    if (state.clashTime >= clashHit && !state.clashLanded)
    {
        state.clashLanded = true;
        state.shakeTime = state.clashMine == state.clashTheirs ? 0.0f : shakeDuration;
        if (state.clashMode != ClashMode::Both)
        {
            bool held = state.clashMode == ClashMode::EnemyAttacks ? state.clashMine >= state.clashTheirs : state.clashMine <= state.clashTheirs;
            StartAnimation(GetActor(state, state.clashMode == ClashMode::EnemyAttacks ? state.clashHero : state.clashEnemy), AnimationType::Block);
            PlayGameSound(assets.audio, held ? SoundId::Block : SoundId::SwordBlocked);
        }
    }
    if (!holding && state.clashPull <= 0.0f)
    {
        state.clashEnemy = noActor;
    }
}

static bool NeedsWindup(const BattleScreenState &state, const Battle &battle, const BattleEvent &event)
{
    if (state.attackStarted)
    {
        return false;
    }
    if (event.type == BattleEventType::Damage)
    {
        return event.source != state.lastAttacker || event.target == state.lastVictim;
    }
    return event.source != state.lastAttacker && IsShotEvent(state, battle, event);
}

static float GetWindupTime(const CharacterSprites &sprites, int attack, bool shoots)
{
    float length = GetAnimation(sprites, AnimationType::Attack, attack).frameCount * frameTime;
    return shoots ? length * shotPoint : std::min(longestWindup, length * hitPoint);
}

static float GetGapAfter(const BattleScreenState &state, const Battle &battle, const BattleEvent &event)
{
    if (state.pending.empty())
    {
        return eventGap;
    }
    const BattleEvent &next = state.pending.front();
    if (next.type == BattleEventType::Death)
    {
        return 0.0f;
    }
    if (NeedsWindup(state, battle, next))
    {
        return eventGap;
    }
    bool sameShot = next.type == event.type && next.target != event.target && IsShotEvent(state, battle, next);
    return next.type == BattleEventType::Damage || sameShot ? 0.0f : eventGap;
}

static void PlaySwingSound(const Battle &battle, const Assets &assets, int actor)
{
    PlayGameSound(assets.audio, GetAttackSounds(battle, actor).swing);
}

static void PlayNextEvent(BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    BattleEvent event = state.pending.front();
    bool shoots = IsShotEvent(state, battle, event);
    if (NeedsWindup(state, battle, event))
    {
        StartAttack(state, event.source);
        if (!shoots)
        {
            PlaySwingSound(battle, assets, event.source);
        }
        state.attackStarted = true;
        state.eventTimer = GetWindupTime(GetActorSprites(battle, assets, event.source), GetActor(state, event.source).attack, shoots);
        return;
    }
    if (shoots && state.attackStarted && !state.shotFired)
    {
        LaunchShots(state, battle);
        PlaySwingSound(battle, assets, event.source);
        state.shotFired = true;
        state.eventTimer = GetShotHitTime(GetShot(GetActorShot(state, battle, event.source)));
        return;
    }

    if (IsClashing(state) && IsSameFight(state, event))
    {
        state.clashStay = clashStayTime;
    }
    PlayEvent(state, battle, assets, event);
    state.pending.erase(state.pending.begin());
    if (event.type == BattleEventType::Damage)
    {
        state.lastVictim = event.target;
    }
    if (event.type == BattleEventType::Damage || state.attackStarted)
    {
        state.lastAttacker = event.source;
    }
    state.attackStarted = false;
    state.shotFired = false;
    state.eventTimer = GetGapAfter(state, battle, event);
    if (event.type == BattleEventType::Clash)
    {
        state.lastAttacker = event.guarded || event.value > event.otherRoll ? event.source : event.target;
        state.lastVictim = noActor;
        state.eventTimer = clashHit;
    }
    if (event.type == BattleEventType::Guard)
    {
        state.lastAttacker = event.source;
        state.lastVictim = noActor;
        state.eventTimer = clashHit;
    }
    if (event.type == BattleEventType::SkillStart)
    {
        state.lastAttacker = noActor;
        state.lastVictim = noActor;
        state.activeEnemy = event.source;
    }
    if (event.type == BattleEventType::CardStart)
    {
        state.activeEnemy = noActor;
        state.eventTimer = event.value < static_cast<int>(state.shownPlan.size()) ? cardBeat : 0.0f;
    }
}

void UpdatePlayback(BattleScreenState &state, Battle &battle, const Assets &assets, float deltaTime)
{
    for (const BattleEvent &event : battle.TakeEvents())
    {
        state.pending.push_back(event);
    }

    for (int i = 0; i < static_cast<int>(state.heroes.size()); i++)
    {
        AdvanceActor(state.heroes[i], GetActorSprites(battle, assets, GetHeroActor(i)), deltaTime);
    }
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        AdvanceActor(state.enemies[i], GetActorSprites(battle, assets, i), deltaTime);
    }
    UpdateShots(state, assets, deltaTime);
    UpdateClash(state, battle, assets, deltaTime);

    for (FloatingText &text : state.texts)
    {
        text.time += deltaTime;
        float left = 1.0f - std::min(1.0f, text.time / textLifetime);
        text.position.y -= textRiseSpeed * left * deltaTime;
        text.color.a = static_cast<unsigned char>(255.0f * std::min(1.0f, left * 3.0f));
    }
    if (!state.texts.empty() && state.texts.front().time > textLifetime)
    {
        state.texts.erase(state.texts.begin());
    }

    state.shakeTime = std::max(0.0f, state.shakeTime - deltaTime);
    state.eventTimer = std::max(0.0f, state.eventTimer - deltaTime);
    if (state.eventTimer <= 0.0f && !state.pending.empty())
    {
        PlayNextEvent(state, battle, assets);
    }

    if (!IsPlayingBack(state) && state.reshuffles != battle.GetDeck().GetReshuffles())
    {
        state.reshuffles = battle.GetDeck().GetReshuffles();
        PlayGameSound(assets.audio, SoundId::CardShuffle);
    }

    if (!IsPlayingBack(state))
    {
        state.lastAttacker = noActor;
        state.lastVictim = noActor;
        state.shownPlan.clear();
        state.activeEnemy = noActor;
        CatchUpWithBattle(state, battle);
    }
    for (ActorView &hero : state.heroes)
    {
        UpdateHealthBar(hero.bar, hero.hp, deltaTime);
    }
    for (ActorView &enemy : state.enemies)
    {
        UpdateHealthBar(enemy.bar, enemy.hp, deltaTime);
    }

    if (!IsPlayingBack(state) && battle.GetResult() != BattleResult::InProgress)
    {
        state.finished = true;
    }
}

bool IsPlayingBack(const BattleScreenState &state)
{
    return !state.pending.empty() || state.eventTimer > 0.0f || IsClashing(state);
}

int GetActorFrame(const ActorView &actor, const SpriteSheet &sheet)
{
    if (sheet.frameCount <= 0)
    {
        return 0;
    }
    int frame = static_cast<int>(actor.time / frameTime);
    if (actor.animation == AnimationType::Idle)
    {
        return frame % sheet.frameCount;
    }
    return std::min(frame, sheet.frameCount - 1);
}
