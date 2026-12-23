#include <algorithm>
#include "battlePlayback.h"
#include "battleLayout.h"
#include "areaMotion.h"
#include "battleCamera.h"
#include "battleMotion.h"
#include "clashView.h"
#include "cards/cardDatabase.h"
#include "combat/enemies/enemyDatabase.h"
#include "combat/shots/shotDatabase.h"
#include "gameConfig.h"
#include "heroTalk.h"
#include "language/language.h"
#include "shotMotion.h"
#include "strikeView.h"
#include "screen/ui/style.h"
#include "screen/ui/widget.h"

const float frameTime = 0.1f;
const float eventGap = 0.3f;
const float cardBeat = 0.15f;
const float textLifetime = 0.9f;
const float textRiseSpeed = 70.0f;
const float textHeight = 90.0f;
const float textHurry = 0.8f;
const float rushTime = 0.3f;
const float meetTime = 0.5f;
const float reachTime = 0.25f;
const float pushBack = 50.0f;
const float pushFollow = 20.0f;
const float evenLean = 0.5f;
const float speedLean = 0.06f;
const float shooterLean = 0.12f;
const float lowestLean = 0.25f;
const float settleTime = 0.3f;
const float textSpacing = 60.0f;
const float hitPoint = 0.6f;
const float shotPoint = 0.67f;
const float longestWindup = 0.45f;
const float clashPullSpeed = 5.0f;
const float clashStayTime = 0.35f;
const float plateSpeed = 9.0f;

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
        case CharacterId::Alchemist:
            return slimeSounds;
        case CharacterId::Hexer:
            return fireSounds;
        case CharacterId::Berserker:
            return orcSounds;
        case CharacterId::Monk:
            return clawSounds;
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
    float height = textHeight + GetActorSprites(battle, assets, actor).headLift;
    float gap = textSpacing;
    for (const FloatingText &other : state.texts)
    {
        if (other.actor == actor)
        {
            gap = std::min(gap, other.height - height);
        }
    }
    for (FloatingText &other : state.texts)
    {
        if (other.actor == actor)
        {
            other.height += textSpacing - gap;
        }
    }
    state.texts.push_back({text, actor, height, color, 0.0f});
}

static void HurryTexts(BattleScreenState &state)
{
    for (FloatingText &text : state.texts)
    {
        text.time = std::max(text.time, textLifetime * textHurry);
    }
}

static void ShowPain(BattleScreenState &state, const Battle &battle, const BattleEvent &event)
{
    if (!IsHero(event.target))
    {
        return;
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

void StartRush(BattleScreenState &state)
{
    StopDuel(state);
    state.energy = state.energyLeft;
    state.rushing = true;
    state.eventTimer = rushTime;
}

void ShowPanels(BattleScreenState &state, const Battle &battle)
{
    state.turn = battle.GetTurn();
    state.energy = battle.GetEnergy();
    state.energyLeft = battle.GetEnergyLeft();
    state.panels.assign(battle.GetHeroCount(), HeroPanel{});
    for (int i = 0; i < battle.GetHeroCount(); i++)
    {
        HeroPanel &panel = state.panels[i];
        for (int choice = 0; choice < choiceCount; choice++)
        {
            bool known = battle.HasChoice(i, choice);
            panel.known.push_back(known);
            panel.usable.push_back(battle.CanUse(i, choice));
            panel.choices.push_back(known ? battle.GetChoice(i, choice) : DeckCard{});
        }
        panel.plan = battle.GetPlan(i);
        panel.guardSlot = battle.GetGuardSlot(i);
        panel.speed = battle.GetSpeed(i);
        panel.morale = battle.GetMorale(i);
    }
}

static void CatchUpWithBattle(BattleScreenState &state, const Battle &battle)
{
    for (int i = 0; i < static_cast<int>(state.heroes.size()); i++)
    {
        state.heroes[i].hp = battle.GetPlayer().heroes[i].hp;
        state.heroes[i].block = battle.GetHeroBlock(i);
        state.heroes[i].status = battle.GetStatuses(GetHeroActor(i));
    }
    ShowPanels(state, battle);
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
        state.enemies[i].hp = battle.GetEnemies()[i].hp;
        ResetHealthBar(state.enemies[i].bar, state.enemies[i].hp);
        ShowSkills(state.enemies[i], battle.GetEnemies()[i], true);
    }
    ShowPanels(state, battle);
}

static bool IsWideHit(const BattleScreenState &state, const BattleEvent &event)
{
    return !IsHero(event.source) && IsHero(event.target) && state.enemies[event.source].intent.wide;
}

static const char *GetHitText(const BattleScreenState &state, const BattleEvent &event)
{
    if (IsWideHit(state, event))
    {
        return TextFormat("-%d", event.value);
    }
    if (event.weak)
    {
        return TextFormat(Tr("-%d weak"), event.value);
    }
    return TextFormat(event.resisted ? Tr("-%d resisted") : "-%d", event.value);
}

static void ShowNewEnergy(BattleScreenState &state)
{
    state.energy = AddEnergy(state.energy, state.energyWon);
    state.energyLeft = state.energy;
    state.energyWon = 0;
}

static void PlayEvent(BattleScreenState &state, const Battle &battle, const Assets &assets, const BattleEvent &event)
{
    switch (event.type)
    {
    case BattleEventType::Damage:
        AddImpact(state, event);
        StartAnimation(GetActor(state, event.target), AnimationType::Hurt);
        if (!IsWideHit(state, event) || event.target == state.duelHero)
        {
            ShowPain(state, battle, event);
        }
        if (event.direct && state.area == AreaStyle::None)
        {
            AddText(state, battle, assets, event.target, Tr(event.spent ? "Out of dice: direct hit" : "Direct hit"), peachColor);
        }
        if (event.value > 0)
        {
            AddText(state, battle, assets, event.target, GetHitText(state, event), event.weak ? goldColor : redColor);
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
        AddText(state, battle, assets, event.target, TextFormat(Tr("+%d Block"), event.value), tealColor);
        PlayGameSound(assets.audio, SoundId::Block);
        break;
    case BattleEventType::HpLoss:
        ShowPain(state, battle, event);
        StartAnimation(GetActor(state, event.target), AnimationType::Hurt);
        AddText(state, battle, assets, event.target, event.bleed ? TextFormat(Tr("-%d Bleed"), event.value) : TextFormat("-%d", event.value), redColor);
        PlayGameSound(assets.audio, SoundId::BodyHit);
        break;
    case BattleEventType::Heal:
        if (!IsHero(event.source) && event.source != event.target && event.source != state.lastAttacker && !state.attackStarted && GetActor(state, event.source).animation != AnimationType::Attack)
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
        if (event.source != state.lastAttacker && !state.attackStarted && !event.quiet)
        {
            StartAttack(state, event.source);
        }
        AddStatus(GetActor(state, event.target).status, event.status, event.value);
        bool wide = state.area != AreaStyle::None && !IsHero(event.target);
        if (!event.quiet || !IsWideHit(state, event))
        {
            AddText(state, battle, assets, event.target, wide ? TextFormat("+%d", event.value) : TextFormat("+%d %s", event.value, Tr(status.name)), status.harmful ? debuffColor : goldColor);
        }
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
    case BattleEventType::Note:
    {
        BattleNote note = static_cast<BattleNote>(event.value);
        bool danger = IsHero(event.target) || note == BattleNote::FloorBurns || note == BattleNote::CoreErupts || note == BattleNote::Charging || note == BattleNote::Stronger || note == BattleNote::EnergyStolen;
        AddText(state, battle, assets, event.target, Tr(GetNoteText(note)), danger ? warnColor : goldColor);
        if (note == BattleNote::EnergyStolen)
        {
            state.energy = std::max(0, state.energy - thiefEnergy);
            state.energyLeft = state.energy;
        }
        if (note == BattleNote::FloorBurns || note == BattleNote::CoreErupts)
        {
            StartAttack(state, event.source);
        }
        PlayGameSound(assets.audio, danger ? SoundId::Debuff : SoundId::Buff);
        break;
    }
    case BattleEventType::Split:
        ShowNewEnemy(state, event.target);
        AddText(state, battle, assets, event.target, Tr("Split"), goldColor);
        PlayGameSound(assets.audio, SoundId::SlimeSwing);
        break;
    case BattleEventType::Clash:
        state.clashEnemy = event.target;
        state.clashHero = event.source;
        HurryTexts(state);
        state.clashTime = 0.0f;
        state.clashOver = false;
        state.clashMine = event.value;
        state.clashTheirs = event.otherRoll;
        state.clashLanded = false;
        state.energyWon = event.energy;
        state.clashStruck = false;
        state.shotsMet = false;
        state.clashDashed = false;
        state.duelReached = false;
        StepBackInDuel(state, battle, assets);
        state.clashTieLost = event.tieLost;
        state.clashMode = event.guarded ? ClashMode::HeroAttacks : ClashMode::Both;
        state.clashEvade = false;
        state.clashCounter = false;
        if (event.hitsLeft >= 0)
        {
            SpendDice(GetActor(state, event.target), event.slot, event.hitsLeft);
        }
        PlayGameSound(assets.audio, SoundId::CardPick);
        break;
    case BattleEventType::Guard:
        state.clashEnemy = event.source;
        state.clashHero = event.target;
        HurryTexts(state);
        state.clashTime = 0.0f;
        state.clashOver = false;
        state.clashMine = event.value;
        state.clashTheirs = event.otherRoll;
        state.clashLanded = false;
        state.energyWon = event.energy;
        state.clashStruck = false;
        state.shotsMet = false;
        state.clashDashed = false;
        state.duelReached = false;
        StepBackInDuel(state, battle, assets);
        state.clashMode = ClashMode::EnemyAttacks;
        state.clashEvade = event.evade;
        state.clashCounter = event.counter;
        if (event.hitsLeft >= 0)
        {
            SpendDice(GetActor(state, event.source), event.slot, event.hitsLeft);
        }
        PlayGameSound(assets.audio, SoundId::CardPick);
        break;
    case BattleEventType::SkillStart:
        HurryTexts(state);
        state.clashOver = true;
        state.activeHero = -1;
        UseSkill(GetActor(state, event.source), event.value);
        break;
    case BattleEventType::CardStart:
        state.clashOver = true;
        state.activeHero = -1;
        state.activeHero = event.value;
        ShoutCardName(state, GetCard(state.panels[event.value].plan.card), event.value);
        PlayGameSound(assets.audio, SoundId::CardPlay);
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

static void Strike(BattleScreenState &state, const Battle &battle, const Assets &assets, int actor, int other, float reach)
{
    StartAttack(state, actor);
    PlayGameSound(assets.audio, GetAttackSounds(battle, actor).swing);
    if (GetActorShot(state, battle, actor) != ShotId::None)
    {
        LaunchClashShot(state, battle, actor, other, reach);
    }
}

static bool Shoots(const BattleScreenState &state, const Battle &battle, int actor)
{
    return GetActorShot(state, battle, actor) != ShotId::None;
}

static int GetWinner(const BattleScreenState &state)
{
    if (state.clashMode == ClashMode::HeroAttacks)
    {
        return state.clashHero;
    }
    if (state.clashMode == ClashMode::EnemyAttacks)
    {
        return state.clashEnemy;
    }
    if (state.clashMine == state.clashTheirs)
    {
        return state.clashTieLost ? state.clashEnemy : noActor;
    }
    return state.clashMine > state.clashTheirs ? state.clashHero : state.clashEnemy;
}

static void StrikeAfterClash(BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    state.clashStruck = true;
    if (state.area != AreaStyle::None)
    {
        if (GetWinner(state) == state.clashEnemy)
        {
            Strike(state, battle, assets, state.clashEnemy, state.clashHero, 1.0f);
        }
        return;
    }
    if (state.clashMode == ClashMode::HeroAttacks)
    {
        Strike(state, battle, assets, state.clashHero, state.clashEnemy, 1.0f);
        return;
    }
    if (state.clashMode == ClashMode::EnemyAttacks)
    {
        Strike(state, battle, assets, state.clashEnemy, state.clashHero, 1.0f);
        return;
    }
    Strike(state, battle, assets, state.clashHero, state.clashEnemy, state.clashMine > state.clashTheirs ? 1.0f : shotsMeet);
    Strike(state, battle, assets, state.clashEnemy, state.clashHero, state.clashTheirs > state.clashMine ? 1.0f : shotsMeet);
    state.shotsMet = GetActorShot(state, battle, state.clashHero) != ShotId::None && GetActorShot(state, battle, state.clashEnemy) != ShotId::None;
}

static bool IsSameFight(const BattleScreenState &state, const BattleEvent &event)
{
    bool heroHits = event.source == state.clashHero && event.target == state.clashEnemy;
    bool enemyHits = event.source == state.clashEnemy && event.target == state.clashHero;
    return !state.clashOver && event.type == BattleEventType::Damage && (heroHits || enemyHits);
}

static void DashInClash(BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    state.clashDashed = true;
    if (state.area != AreaStyle::None)
    {
        if (GetWinner(state) == state.clashEnemy && !Shoots(state, battle, state.clashEnemy))
        {
            ReachInDuel(state, battle, assets, state.clashEnemy);
        }
        return;
    }
    if (state.duelRange == DuelRange::Near)
    {
        MeetInDuel(state, battle, assets);
        return;
    }
    int winner = GetWinner(state);
    if (winner != noActor && !Shoots(state, battle, winner))
    {
        ReachInDuel(state, battle, assets, winner);
    }
}

static void PushLoser(BattleScreenState &state)
{
    int winner = GetWinner(state);
    if (winner == noActor || state.clashMode != ClashMode::Both || state.area != AreaStyle::None)
    {
        return;
    }
    int loser = winner == state.clashHero ? state.clashEnemy : state.clashHero;
    PushInDuel(state, loser, pushBack);
    PushInDuel(state, winner, -pushFollow);
}

static void UpdateClash(BattleScreenState &state, const Battle &battle, const Assets &assets, float deltaTime)
{
    if (!IsClashing(state))
    {
        return;
    }
    state.clashTime += deltaTime;
    state.clashStay = std::max(0.0f, state.clashStay - deltaTime);
    state.plateShow = MoveToward(state.plateShow, state.clashTime < clashLength ? 1.0f : 0.0f, plateSpeed * deltaTime);
    bool follows = !state.pending.empty() && IsSameFight(state, state.pending.front());
    bool holding = state.clashTime < clashLength || follows || state.clashStay > 0.0f;
    state.clashPull = MoveToward(state.clashPull, holding ? 1.0f : 0.0f, clashPullSpeed * deltaTime);
    if (state.clashTime >= clashDash && !state.clashDashed)
    {
        DashInClash(state, battle, assets);
    }
    if (state.clashTime >= clashStrike && !state.clashStruck)
    {
        StrikeAfterClash(state, battle, assets);
    }
    if (state.clashTime >= clashHit && !state.clashLanded)
    {
        state.clashLanded = true;
        ShowNewEnergy(state);
        PushLoser(state);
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
        state.plateShow = 0.0f;
    }
}

static bool NeedsWindup(const BattleScreenState &state, const Battle &battle, const BattleEvent &event)
{
    if (state.attackStarted || event.quiet || event.type == BattleEventType::Note)
    {
        return false;
    }
    if (event.type == BattleEventType::Damage)
    {
        if (IsAreaHit(state, event))
        {
            return state.show.left == 0;
        }
        return event.source != state.lastAttacker || event.target == state.lastVictim;
    }
    return event.source != state.lastAttacker && IsShotEvent(state, battle, event);
}

static DuelRange PickRange(const BattleScreenState &state, const Battle &battle, const BattleEvent &event)
{
    bool attacker = Shoots(state, battle, event.source);
    if (event.type != BattleEventType::Clash || event.guarded)
    {
        return attacker ? DuelRange::Middle : DuelRange::Near;
    }
    bool other = Shoots(state, battle, event.target);
    if (attacker && other)
    {
        return DuelRange::Far;
    }
    return attacker || other ? DuelRange::Middle : DuelRange::Near;
}

static float GetLean(const BattleScreenState &state, const Battle &battle)
{
    int faster = state.panels[GetHeroIndex(state.duelHero)].speed - state.enemies[state.duelEnemy].intent.speed;
    float lean = evenLean + static_cast<float>(faster) * speedLean;
    lean -= Shoots(state, battle, state.duelHero) ? shooterLean : 0.0f;
    lean += Shoots(state, battle, state.duelEnemy) ? shooterLean : 0.0f;
    return std::clamp(lean, lowestLean, 1.0f - lowestLean);
}

static AreaStyle PickArea(const BattleScreenState &state, const BattleEvent &event)
{
    if (!IsHero(event.source) || state.activeHero != GetHeroIndex(event.source))
    {
        return AreaStyle::None;
    }
    const PlannedSkill &plan = state.panels[state.activeHero].plan;
    return plan.choice == noChoice ? AreaStyle::None : GetCard(plan.card).area;
}

static bool EndsGroup(const BattleScreenState &state, const BattleEvent &event, bool last)
{
    if (event.type == BattleEventType::Damage)
    {
        return true;
    }
    bool follows = event.type == BattleEventType::Death || event.type == BattleEventType::Split;
    if (last)
    {
        return !follows;
    }
    return event.type == BattleEventType::Clash || event.type == BattleEventType::Guard || event.type == BattleEventType::CardStart || event.type == BattleEventType::SkillStart || state.duelHero == noActor;
}

static bool HasMoreHits(const BattleScreenState &state, std::size_t from, const std::vector<int> &struck)
{
    for (std::size_t i = from; i < state.pending.size(); i++)
    {
        const BattleEvent &event = state.pending[i];
        if (event.type == BattleEventType::Damage)
        {
            return IsAreaHit(state, event) && std::find(struck.begin(), struck.end(), event.target) == struck.end();
        }
        if (EndsGroup(state, event, false))
        {
            return false;
        }
    }
    return false;
}

struct HitGroup
{
    float time;
    std::vector<BattleEvent> events;
};

static bool HitsSooner(const HitGroup &first, const HitGroup &second)
{
    return first.time < second.time;
}

static void SortAreaHits(BattleScreenState &state)
{
    std::vector<HitGroup> groups;
    std::vector<int> struck;
    std::size_t next = 0;
    bool more = true;
    while (more)
    {
        HitGroup group;
        const BattleEvent &hit = state.pending[next];
        group.time = GetAreaWait(state, hit.target);
        group.events.push_back(hit);
        struck.push_back(hit.target);
        next++;
        more = HasMoreHits(state, next, struck);
        while (next < state.pending.size() && !EndsGroup(state, state.pending[next], !more))
        {
            group.events.push_back(state.pending[next]);
            next++;
        }
        groups.push_back(group);
    }
    std::stable_sort(groups.begin(), groups.end(), HitsSooner);
    std::vector<BattleEvent> sorted;
    for (const HitGroup &group : groups)
    {
        sorted.insert(sorted.end(), group.events.begin(), group.events.end());
    }
    std::copy(sorted.begin(), sorted.end(), state.pending.begin());
    state.show.left = static_cast<int>(groups.size());
}

static bool StartDuel(BattleScreenState &state, const Battle &battle, const Assets &assets, const BattleEvent &event)
{
    bool clash = event.type == BattleEventType::Clash;
    bool guard = event.type == BattleEventType::Guard;
    bool hit = event.type == BattleEventType::Damage && NeedsWindup(state, battle, event);
    if ((!clash && !guard && !hit) || IsHero(event.source) == IsHero(event.target))
    {
        return false;
    }
    if (clash)
    {
        UseSkill(state.enemies[event.target], event.slot);
    }
    if (guard)
    {
        UseSkill(state.enemies[event.source], event.slot);
    }
    int hero = IsHero(event.source) ? event.source : event.target;
    int enemy = IsHero(event.source) ? event.target : event.source;
    DuelRange range = PickRange(state, battle, event);
    if (hero != state.duelHero || enemy != state.duelEnemy)
    {
        state.duelHero = hero;
        state.duelEnemy = enemy;
        state.duelRange = range;
        state.duelReached = false;
        StopArea(state);
        state.area = PickArea(state, event);
        float runTime = OpenDuel(state, battle, assets, GetLean(state, battle));
        state.eventTimer = std::max(meetTime, runTime + settleTime);
        return true;
    }
    state.duelRange = range;
    if (hit && !IsAreaHit(state, event) && !Shoots(state, battle, event.source) && !state.duelReached)
    {
        state.duelReached = true;
        ReachInDuel(state, battle, assets, event.source);
        state.eventTimer = reachTime;
        return true;
    }
    return false;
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
    bool sameNote = event.type == BattleEventType::Note && next.type == BattleEventType::Note && event.target != next.target;
    if ((event.quiet && next.quiet) || sameNote)
    {
        return 0.0f;
    }
    if (next.type == BattleEventType::Death)
    {
        return 0.0f;
    }
    if (NeedsWindup(state, battle, next))
    {
        return eventGap;
    }
    if (state.area != AreaStyle::None && next.type == event.type && next.target != event.target && IsHero(event.source) && !IsHero(event.target))
    {
        return 0.0f;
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
    if (StartDuel(state, battle, assets, event))
    {
        return;
    }
    if (IsAreaHit(state, event))
    {
        if (state.show.left == 0)
        {
            StartArea(state, battle);
            StartAttack(state, event.source);
            PlaySwingSound(battle, assets, event.source);
            SortAreaHits(state);
        }
        float wait = GetAreaWait(state, state.pending.front().target);
        if (wait > 0.0f)
        {
            state.eventTimer = wait;
            return;
        }
        event = state.pending.front();
        state.show.left--;
    }
    bool shoots = !IsAreaHit(state, event) && IsShotEvent(state, battle, event);
    if (!IsAreaHit(state, event) && NeedsWindup(state, battle, event))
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
        state.eventTimer = cardBeat;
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
    UpdateImpacts(state, deltaTime);
    UpdateClash(state, battle, assets, deltaTime);
    UpdateMotion(state, battle, deltaTime);
    UpdateArea(state, deltaTime);
    UpdateCamera(state, battle, deltaTime);

    for (FloatingText &text : state.texts)
    {
        text.time += deltaTime;
        float left = 1.0f - std::min(1.0f, text.time / textLifetime);
        text.height += textRiseSpeed * left * deltaTime;
        text.color.a = static_cast<unsigned char>(255.0f * std::min(1.0f, left * 3.0f));
    }
    if (!state.texts.empty() && state.texts.front().time > textLifetime)
    {
        state.texts.erase(state.texts.begin());
    }

    state.eventTimer = std::max(0.0f, state.eventTimer - deltaTime);
    if (state.eventTimer <= 0.0f && !state.pending.empty())
    {
        PlayNextEvent(state, battle, assets);
    }

    if (!IsPlayingBack(state))
    {
        state.rushing = false;
        StopDuel(state);
        state.lastAttacker = noActor;
        state.lastVictim = noActor;
        state.activeHero = -1;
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
    return !state.pending.empty() || state.eventTimer > 0.0f || IsClashing(state) || IsCameraAway(state);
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
