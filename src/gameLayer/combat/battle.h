#pragma once
#include <cstdint>
#include <random>
#include <vector>
#include "cards/deck.h"
#include "combat/battleEvent.h"
#include "combat/battleRule.h"
#include "combat/clash.h"
#include "combat/enemies/enemy.h"
#include "relics/relic.h"
#include "run/player.h"

enum class BattleResult
{
    InProgress,
    Won,
    Lost,
};

struct HeldDie
{
    bool attack = false;
    int base = 0;
};

struct TurnAct
{
    int speed = 0;
    int card = -1;
    int enemy = -1;
    int slot = 0;
    EnemyId id = EnemyId::Slime;
};

struct PlannedCard
{
    DeckCard card;
    int target = -1;
    int paid = 0;
    int repeats = 1;
    bool locked = false;
    std::vector<int> slots;
    int heroSlot = -1;
    int hero = 0;
};

class Battle
{
public:
    static constexpr int startingEnergy = 3;
    static constexpr int handSize = 3;
    static constexpr int maxEnemies = 3;
    static constexpr int skillsPerTurn = 3;
    static constexpr int drawPerTurn = 1;
    static constexpr int speedSlots = 3;
    static constexpr int maxSpeedSlots = 6;
    static constexpr int emotionDieLevel = 3;
    static constexpr int emotionOffer = 3;
    static constexpr int speedLow = 1;
    static constexpr int speedHigh = 6;
    static constexpr int enemySpeedHigh = 5;
    static constexpr int slowSpeedHigh = 2;
    static constexpr int lightRegen = 1;
    static constexpr int maxLight = 5;
    static constexpr int emotionPerRegen = 2;
    static constexpr int maxEmotion = 5;
    static constexpr int maxHand = 6;
    static constexpr int maxRepeats = 3;

    static constexpr int strongEnemyStrength = 3;
    static constexpr int rhythmAttacks = 2;
    static constexpr int anchorBlock = 8;
    static constexpr int anchorDice = 1;
    static constexpr int batteryEnergy = 1;
    static constexpr int hardEnemyHpPercent = 108;
    static constexpr int soloEnemyHpPercent = 30;
    static constexpr int pairEnemyHpPercent = 87;
    static constexpr int trioEnemyHpPercent = 100;
    static constexpr int hardBossHpPercent = 108;
    static constexpr int hardBossStrength = 1;

    Battle(PlayerState &playerState, const std::vector<EnemyId> &enemyIds, const std::vector<RelicId> &relicIds, std::uint32_t seed,
           BattleRule battleRule = BattleRule::None, bool hardMode = false);

    bool CanPlayCard(int handIndex, int targetIndex, int slot = 0, int heroSlot = -1) const;
    bool PlayCard(int handIndex, int targetIndex, int slot = 0, int heroSlot = -1);
    const std::vector<int> &GetHeroSpeeds() const { return heroSpeeds; }
    int GetSlotHero(int slot) const;
    const std::vector<int> &GetSlotHeroes() const { return slotHeroes; }
    int CountHeroDice(int hero) const;
    int GetFreeHeroSlot(int hero) const;
    bool IsHeroSlotFree(int heroSlot) const;
    int PickHeroSlot(const Card &card, int enemyIndex, int slot) const;
    bool CanUseHero(const Card &card, int heroSlot) const;
    int GetHeroCount() const { return static_cast<int>(player.heroes.size()); }
    bool IsHeroAlive(int hero) const;
    int GetSkillHero(int enemyIndex, int slot) const;
    bool Meets(int heroSlot, int enemyIndex, int slot) const;
    bool WillClash(int enemyIndex, int slot) const;
    int GetClasher(int enemyIndex, int slot) const;
    bool CanTakeClash(int heroSlot, int enemyIndex, int slot) const;
    int GetAimedSkill(int heroSlot, int enemyIndex) const;
    int GetMaxEnergy() const { return GetMaxEnergy(handHero); }
    int GetMaxEnergy(int hero) const;
    int GetEmotion() const { return GetEmotion(handHero); }
    int GetEmotion(int hero) const { return heroEmotion[hero]; }
    int GetEnergyRegen(int hero) const;
    int GetEmotionPoints(int hero) const { return heroFeel[hero]; }
    int GetEmotionNeed(int hero) const;
    bool IsChoosingEmotion() const { return !emotionChoices.empty(); }
    int GetEmotionHero() const { return emotionQueue.empty() ? -1 : emotionQueue.front(); }
    const std::vector<int> &GetEmotionChoices() const { return emotionChoices; }
    const std::vector<int> &GetHeroPages(int hero) const { return heroPages[hero]; }
    bool ChooseEmotion(int index);
    bool TakeBack(int planIndex);
    void EndPlayerTurn();

    int ModifyDamage(int source, int target, int base) const;
    bool CanClash(int enemyIndex, int slot = 0) const;
    bool HasDuel(int enemyIndex, int slot = 0) const;
    int GetFreeSlot(int enemyIndex) const;
    bool TakesSkill(const Card &card) const;
    bool IsFree(const Card &card, int enemyIndex, int slot = 0) const;
    DiceRange GetPlayerDice(int enemyIndex, int base, int hero = -1) const;
    DiceRange GetEnemyDice(int enemyIndex, int slot = 0) const;
    const Statuses &GetStatuses(int actor) const;

    const PlayerState &GetPlayer() const { return player; }
    const std::vector<Enemy> &GetEnemies() const { return enemies; }
    const std::vector<RelicId> &GetRelics() const { return relics; }
    bool IsEnemyAlive(int index) const;
    const Deck &GetDeck() const { return decks[handHero]; }
    const Deck &GetDeck(int hero) const { return decks[hero]; }
    int GetEnergy() const { return energy[handHero]; }
    int GetEnergy(int hero) const { return energy[hero]; }
    int GetHandHero() const { return handHero; }
    bool SelectHero(int hero);
    int GetHeroBlock(int hero) const { return heroBlock[hero]; }
    const std::vector<HeldDie> &GetHeldDice() const { return heldDice; }
    const std::vector<PlannedCard> &GetPlan() const { return plan; }
    int GetOpposedDice(int enemyIndex, int slot = 0) const;
    int GetPlannedDamage(int enemyIndex) const;
    int GetPlannedStatus(int enemyIndex, StatusType type) const;
    int GetTurn() const { return turn; }
    int GetAttacksThisTurn() const { return attacksThisTurn; }
    int GetEnemySlots() const { return enemySlots; }
    BattleRule GetRule() const { return rule; }
    BattleResult GetResult() const { return result; }
    bool IsOver() const { return result != BattleResult::InProgress; }

    std::vector<BattleEvent> TakeEvents();

private:
    Enemy MakeEnemy(EnemyId id) const;
    void TriggerRadiance();
    void TriggerRhythm();
    void TriggerCinders();
    void TriggerSmolder();
    void StartPlayerTurn();
    void ChooseEnemyIntents();
    bool HasRelic(RelicId id) const;
    int PickRandomEnemy();
    void StaggerCopies();
    void TriggerRelics(RelicTrigger trigger, int count = 0);
    void DrawCards(int hero, int count);
    void OnPlayerHurt(int hero);
    void OnEnemyKilled(int enemyIndex);
    void PerformIntent(int enemyIndex, int slot);
    void TakeDamageOverTime(int actor);
    void TickStatuses(Statuses &statuses, const Statuses &hadAtStart);
    int PayForCard(const Card &card);
    std::vector<int> GetTargets(const Card &card, int targetIndex) const;
    void ApplyCardEffects(const Card &card, const std::vector<int> &targets, int repeats);
    void TriggerCardRelics(const Card &card);
    void ApplyEffectToPlayer(const Effect &effect, Target target);
    void ApplyStatusToHeroes(StatusType type, int amount);
    int GetTeamStatus(StatusType type) const;
    int GetActor() const;
    bool IsFaster(int heroSlot, int other) const;
    bool IsEndSlot(bool fastest) const;
    void ApplyEffectToEnemy(const Effect &effect, int enemyIndex);
    int DealDamage(int source, int target, int amount, bool pierce = false);
    int DealRoll(int source, int target, int amount, bool pierce = false);
    int HitPlayer(int enemyIndex, int amount, bool pierce = false);
    void HitEnemy(int enemyIndex, int amount);
    bool WinClash(int enemyIndex, int slot, int mine);
    void LandEnemyDie(int enemyIndex, int slot, int roll);
    bool GuardDie(int enemyIndex, int slot, int amount);
    void ResolveTurn();
    void PlayPlanned(const std::vector<PlannedCard> &planned, std::vector<bool> &played, int index);
    void RunSkill(int enemyIndex, int slot);
    void FinishEnemies();
    int GetFirstEnemyAlive() const;
    bool UseFlowEffects(const Card &card, int repeats);
    void ResolveCard(DeckCard played, int targetIndex, int repeats, const std::vector<int> &slots);
    int GetDuelSlot(int enemyIndex) const;
    bool HasLanded(int enemyIndex) const;
    void SetLanded(int enemyIndex, bool hit);
    bool MarkOnce(std::vector<bool> &marks, int enemyIndex);
    int GetTurnDraw(int hero) const;
    int GetGiftHero(bool cards) const;
    void GiveEnergy(int amount);
    int BreakGuard(int enemyIndex, int slot, int mine);
    void RollBlock(int amount);
    void RollEvade(int amount);
    bool EvadeDice(int enemyIndex, int slot, int amount);
    void StoreDie(bool attack, int amount);
    int FaceHeldDice(int enemyIndex, int roll);
    std::vector<int> GetGuardTargets() const;
    void WinGuard();
    void Feel(int hero, int mine, int theirs);
    void RaiseEmotion();
    void OfferEmotion();
    void RollSpeeds();
    int CountSpeedSlots() const;
    int RollDie(DiceRange range);
    void SpreadBurn(int enemyIndex);
    void SummonEnemy(int summoner);
    void KillSummonedEnemies(int summoner);
    void SplitEnemy(int enemyIndex);
    int PlaceEnemy(int preferredSlot, EnemyId id);
    void HealEnemy(int healer, int enemyIndex, int amount);
    void HurtAttacker(int attacker, int target);
    void GainBlock(int source, int target, int amount);
    void LoseHp(int target, int amount);
    void HealPlayer(int hero, int amount);
    void ApplyStatus(int source, int target, StatusType type, int amount);
    int &EditHp(int actor);
    int &EditBlock(int actor);
    Statuses &EditStatuses(int actor);
    void CheckResult();
    void AddEvent(BattleEventType type, int source, int target, int value, StatusType status = StatusType::Strength);

    PlayerState &player;
    std::vector<Statuses> heroStatus;
    std::vector<Statuses> enemyGave;
    std::vector<Statuses> playerGave;

    std::vector<Enemy> enemies;
    std::vector<RelicId> relics;
    std::vector<Deck> decks;
    std::vector<int> energy;
    int handHero = 0;
    std::vector<int> heroBlock;
    int actingHero = -1;
    int targetHero = -1;
    bool relicEffect = false;
    std::vector<HeldDie> heldDice;
    std::vector<int> heroSpeeds;
    std::vector<int> slotHeroes;
    std::vector<int> heroEmotion;
    std::vector<int> heroFeel;
    std::vector<bool> refill;
    std::vector<int> emotionQueue;
    std::vector<int> emotionChoices;
    std::vector<std::vector<int>> heroPages;
    int teamSize = 1;
    std::vector<PlannedCard> plan;
    std::vector<std::vector<DeckCard>> nextCards;
    int planTarget = -1;
    int guardedThisTurn = 0;
    int guardWins = 0;
    int dieBonus = 0;
    int playingSlot = -1;
    bool wonClash = false;
    int rollBonus = 0;
    std::vector<int> nextDraw;
    std::vector<int> nextEnergy;
    bool resolving = false;
    int turn = 1;
    int enemySlots = 0;
    int attacksThisTurn = 0;
    int skillsThisTurn = 0;
    int attacksThisBattle = 0;
    int skillsThisBattle = 0;
    int dieIndex = 0;
    std::vector<bool> angered;
    std::vector<bool> pricked;
    bool wasHurt = false;
    bool enemyTurn = false;
    bool playingAttack = false;
    bool playingCard = false;
    std::vector<int> duelSlots;
    std::vector<bool> landed;
    bool hard = false;
    std::mt19937 rng;
    BattleRule rule = BattleRule::None;
    BattleResult result = BattleResult::InProgress;
    std::vector<BattleEvent> events;
};
