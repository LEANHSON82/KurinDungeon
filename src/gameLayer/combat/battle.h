#pragma once
#include <cstdint>
#include <random>
#include <vector>
#include "cards/skillBag.h"
#include "combat/battleEvent.h"
#include "combat/battleRule.h"
#include "combat/clash.h"
#include "combat/enemies/enemy.h"
#include "combat/energy.h"
#include "relics/relic.h"
#include "run/player.h"

enum class BattleResult
{
    InProgress,
    Won,
    Lost,
};

const int noChoice = -1;
const int guardChoice = offerSize;
const int firstSpecial = guardChoice + 1;
const int choiceCount = firstSpecial + highestTier;

struct PlannedSkill
{
    int choice = noChoice;
    DeckCard card;
    int target = -1;
    int slot = 0;
};

struct HeroFighter
{
    SkillBag bag;
    Statuses status;
    Statuses fresh;
    PlannedSkill plan;
    int guardSlot = 0;
    int locked = 0;
    int block = 0;
    int speed = 1;
    int morale = 0;
    int slowed = 0;
    int bitten = -1;
};

class Battle
{
public:
    static constexpr int maxEnemies = 5;
    static constexpr int leastSkills = 3;
    static constexpr int eliteSkillCap = 3;
    static constexpr int bossSkillCap = 5;
    static constexpr int speedLow = 1;
    static constexpr int slowSpeedHigh = 2;
    static constexpr int moraleLimit = 2;
    static constexpr int maxMomentum = 6;

    static constexpr int counterHurt = 3;
    static constexpr int toxicHit = 1;
    static constexpr int kindleHit = 2;
    static constexpr int ambushDie = 3;
    static constexpr int medicineHeal = 2;
    static constexpr int quiverDie = 4;
    static constexpr int bootSpeed = 2;
    static constexpr int rageDie = 3;
    static constexpr int hexDie = 2;
    static constexpr int flowDie = 2;

    static constexpr int strongEnemyStrength = 3;
    static constexpr int hardEnemyHpPercent = 115;
    static constexpr int hardBossHpPercent = 115;
    static constexpr int hardBossStrength = 1;

    Battle(PlayerState &playerState, const std::vector<EnemyId> &enemyIds, const std::vector<RelicId> &relicIds, std::uint32_t seed,
           BattleRule battleRule = BattleRule::None, bool hardMode = false);

    bool HasChoice(int hero, int choice) const;
    DeckCard GetChoice(int hero, int choice) const;
    bool CanAfford(int hero, int choice) const;
    bool CanUse(int hero, int choice) const;
    bool CanChoose(int hero, int choice, int target, int slot) const;
    bool Choose(int hero, int choice, int target, int slot);
    void ClearChoice(int hero);
    void SetGuardSlot(int hero, int slot);
    int GetGuardSlot(int hero) const { return heroes[hero].guardSlot; }
    void EndPlayerTurn();

    int GetEnergy() const { return energy; }
    int GetEnergyLeft() const;
    void GainEnergy(int amount);
    bool HasPlan(int hero) const { return heroes[hero].plan.choice != noChoice; }
    const PlannedSkill &GetPlan(int hero) const { return heroes[hero].plan; }
    const SkillBag &GetBag(int hero) const { return heroes[hero].bag; }
    int GetSpeed(int hero) const { return heroes[hero].speed; }
    int GetMorale(int hero) const { return heroes[hero].morale; }
    int GetHeroBlock(int hero) const { return heroes[hero].block; }
    int GetHeroCount() const { return static_cast<int>(heroes.size()); }
    bool IsLocked(int hero) const { return heroes[hero].locked > 0; }
    bool IsHeroAlive(int hero) const;
    int CountHeroesAlive() const;
    int GetMoraleLimit() const;

    bool CanClash(int enemyIndex, int slot) const;
    bool Meets(int hero, int enemyIndex, int slot) const;
    int GetClasher(int enemyIndex, int slot) const;
    bool CanTakeClash(int hero, int enemyIndex, int slot) const;
    DiceRange GetHeroDice(int hero, const Effect &effect, int enemyIndex, int bonus = 0) const;
    int GetHeroPercent(int hero, HitType hit, Heart heart) const;
    int GetEnemyPercent(int enemyIndex, HitType hit, Heart heart, bool struck = false) const;
    int GetStrikePercent(int enemyIndex, const Intent &skill, int hero, bool met) const;
    DiceRange GetEnemyDice(int enemyIndex, int slot, int hero) const;
    DiceRange GetIntentDice(int enemyIndex, const Intent &skill, int hero) const;
    int CountFollowers(int enemyIndex) const;
    int GetDieBonus(int hero, int enemyIndex, int slot, bool clashing) const;
    bool IsEndHero(int hero, bool fastest) const;
    int ModifyDamage(int source, int target, int base) const;

    const Statuses &GetStatuses(int actor) const;
    const PlayerState &GetPlayer() const { return player; }
    const std::vector<Enemy> &GetEnemies() const { return enemies; }
    bool IsEnemyAlive(int index) const;
    int GetFirstEnemyAlive() const;
    int GetEnemySlots() const { return enemySlots; }
    int GetTurn() const { return turn; }
    BattleRule GetRule() const { return rule; }
    BattleResult GetResult() const { return result; }
    bool IsOver() const { return result != BattleResult::InProgress; }
    std::vector<BattleEvent> TakeEvents();

private:
    Enemy MakeEnemy(EnemyId id);
    bool IsSameEnemy(int index, int tag) const;
    int FindSpecial(int hero, int choice) const;
    int GetPlannedCost(int except) const;
    void StaggerCopies();
    void ChooseEnemyIntents();
    int CountWantedSkills() const;
    std::vector<int> ShareSkills() const;
    int PickAim(const std::vector<int> &aimed);
    void RollSpeeds();
    void StartPlayerTurn();

    void ResolveTurn();
    void PlayHero(int hero, std::vector<bool> &played);
    void ResolveSkill(int hero, const PlannedSkill &plan, bool clashing);
    void ApplySkillEffect(const Card &card, const Effect &effect);
    void RollHeroDie(const Card &card, const Effect &effect);
    void LandHeroDie(const Card &card, int roll, bool direct, bool spent);
    int DealTyped(int source, int target, int roll, int percent, bool pierce = false);
    void RollGuardDie(const Effect &effect);
    bool FaceEnemyDie(const Effect &effect, DiceRange dice);
    void ApplyRider(const Card &card, const Effect &effect);
    void PlaceRider(const Effect &effect, int enemyIndex);
    void SpreadBurn(int from, int burn);
    void ApplyTeamEffect(const Effect &effect, int hero);
    void SpendEnemyDie();
    void EarnEnergy(int mine, int theirs);
    void Feel(int hero, int mine, int theirs);
    void WinGuard(int hero);
    void CheerTeam(int hero);

    void RunSkill(int enemyIndex, int slot, int hero);
    void PerformIntent(int enemyIndex, int slot, int hero);
    void BreakSkill(int enemyIndex, int slot);
    void LandEnemyDie(int enemyIndex, int slot, int hero, int roll);
    int HitHero(int enemyIndex, const Intent &skill, int hero, int roll);
    std::vector<int> GetStruck(int enemyIndex, const Intent &skill, int hero) const;
    void MarkHero(int enemyIndex, const Intent &skill, int hero);
    void ApplyTraitHit(int enemyIndex, int hero);
    void TwistHero(int enemyIndex, Twist twist, int hero);
    void CheerAllies(int enemyIndex, const Intent &skill);
    void UseTwist(int enemyIndex, int slot);
    void RaiseEnemies(int summoner, const Intent &skill);
    int SummonEnemy(int summoner);
    void AddArrival(BattleEventType type, int source, int slot);
    int FillSlot(int slot, const Enemy &enemy);
    void KillSummonedEnemies(int summoner);
    void SplitEnemy(int enemyIndex);
    int PlaceEnemy(int preferredSlot, EnemyId id);
    void HealEnemy(int healer, int enemyIndex, int amount);

    int GetTraitDie(int enemyIndex, const Intent &skill, int hero) const;
    int GetReach(int enemyIndex, const Intent &skill, int hero) const;
    int CountOrders(int enemyIndex) const;
    void GiveOrder(int enemyIndex, bool stopped);
    void DropPiece(int enemyIndex);
    int GetNeighbour(int hero) const;
    bool IsShielded(int enemyIndex) const;
    int PickTarget(int enemyIndex, int slot, const std::vector<int> &aimed);
    int FindMarked() const;
    int FindWeakHero(bool slowest) const;
    void HealWeakest(int healer, int amount);
    void WinEnemyClash(int enemyIndex);
    void BurnAttacker(int enemyIndex);
    bool TryRise(int enemyIndex);
    void AddNote(int source, int target, BattleNote note);
    void ApplyQuietly(int source, int target, StatusType type, int amount);
    void BurnTeam(int enemyIndex, int amount);
    void NoteClash(int enemyIndex, int hero, int mine, int theirs);
    void HeatCore(int enemyIndex, Heart heart);
    void LeaveGrave(int enemyIndex, bool crushed);
    void BreakBlocks(int enemyIndex);
    void SacrificeFollowers(int enemyIndex);
    void JudgeChallenge(int enemyIndex);
    void EndTrait(int enemyIndex);
    void BeginTrait(int enemyIndex);
    void EndTraits();
    void BeginTraits();

    void FinishTurn();
    void TakeDamageOverTime(int actor);
    void TickStatuses(Statuses &statuses, const Statuses &fresh);
    void Bleed(int actor);

    bool HasRelic(RelicId id) const;
    bool HelpsHero(RelicId id, int hero) const;
    void AddPower(Relic power);
    void ApplyOwnPower(const Relic &power);
    void ApplyHeroEffect(const Effect &effect, int hero);
    int PickRandomEnemy();
    int PickLivingHero(int preferred);
    void TriggerRelics(RelicTrigger trigger, int count = 0);
    void OnEnemyKilled(int enemyIndex);

    int RollDie(DiceRange range);
    int DealRoll(int source, int target, int amount, bool pierce = false);
    void NoteHpLoss(int target);
    void HurtAttacker(int attacker, int target);
    void GainBlock(int source, int target, int amount);
    void LoseHp(int target, int amount, bool bleed = false);
    void HealPlayer(int hero, int amount);
    void ApplyStatus(int source, int target, StatusType type, int amount);
    int &EditHp(int actor);
    int &EditBlock(int actor);
    Statuses &EditStatuses(int actor);
    void CheckResult();
    void AddEvent(BattleEventType type, int source, int target, int value, StatusType status = StatusType::Strength);

    PlayerState &player;
    std::vector<HeroFighter> heroes;
    std::vector<Enemy> enemies;
    std::vector<Statuses> enemyFresh;
    std::vector<RelicId> relics;
    std::vector<Relic> powers;

    int actor = -1;
    int duelEnemy = -1;
    int duelSlot = -1;
    int aimedSlot = -1;
    int lastTag = 0;
    int duelTag = 0;
    int duelBurn = 0;
    int dieBonus = 0;
    bool firstDie = false;
    bool landed = false;
    bool pricked = false;
    bool angered = false;
    bool scorched = false;
    bool wasHurt = false;
    bool enemyTurn = false;
    int enemySlots = 0;
    int energy = 0;
    bool charged = true;
    int attacksUsed = 0;
    int clashesWon = 0;
    bool counted = false;
    bool crushing = false;
    int turn = 1;
    bool hard = false;
    std::mt19937 rng;
    BattleRule rule = BattleRule::None;
    BattleResult result = BattleResult::InProgress;
    std::vector<BattleEvent> events;
};
