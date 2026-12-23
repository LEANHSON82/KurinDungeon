#pragma once
#include <string>
#include <vector>
#include "assets/assets.h"
#include "combat/battle.h"
#include "screen/screenAction.h"
#include "screen/ui/healthBar.h"

const int noActor = -100;

enum class ClashMode
{
    Both,
    HeroAttacks,
    EnemyAttacks,
};

struct ActorView
{
    AnimationType animation = AnimationType::Idle;
    int attack = 0;
    float time = 0.0f;
    bool dead = false;
    int hp = 0;
    int block = 0;
    HealthBar bar;
    Statuses status;
    Intent intent;
    std::vector<Intent> skills;
    std::vector<int> broken;
    int active = 0;
};

struct FlyingShot
{
    ShotId id = ShotId::None;
    int shooter = playerActor;
    int target = playerActor;
    float time = 0.0f;
};

struct FloatingText
{
    std::string text;
    Vector2 position{};
    Color color = WHITE;
    float time = 0.0f;
};

struct HandCard
{
    Vector2 position{};
    float delay = 0.0f;
};

struct FlyingCard
{
    DeckCard card;
    Vector2 from{};
    Vector2 goal{};
    float time = 0.0f;
};

struct BattleScreenState
{
    Scene scene;
    int selectedCard = -1;
    int target = 0;
    int targetSlot = 0;
    int chosenSlot = -1;
    std::vector<int> shownSpeeds;
    std::vector<int> shownSlotHeroes;

    std::vector<BattleEvent> pending;
    float eventTimer = 0.0f;
    bool attackStarted = false;
    bool shotFired = false;
    int lastAttacker = noActor;
    int lastVictim = noActor;
    bool finished = false;
    int turn = 1;
    int energy = 0;
    int drawCount = 0;
    int discardCount = 0;
    int exhaustCount = 0;
    int reshuffles = 0;
    float shakeTime = 0.0f;
    int diceTurn = 0;
    int clashEnemy = noActor;
    int clashHero = playerActor;
    int activeEnemy = noActor;
    float clashTime = 0.0f;
    float clashPull = 0.0f;
    float clashStay = 0.0f;
    bool clashOver = false;
    int clashMine = 0;
    int clashTheirs = 0;
    bool clashLanded = false;
    bool clashStruck = false;
    bool clashEvade = false;
    ClashMode clashMode = ClashMode::Both;
    std::vector<PlannedCard> shownPlan;
    int activePlan = -1;
    std::vector<bool> shownDone;
    std::string heroLine;
    int talker = 0;
    float lineTime = 0.0f;
    Mood heroMood = Mood::Normal;
    float moodTime = 0.0f;
    std::vector<HandCard> hand;
    std::vector<FlyingCard> flying;
    int refusedCard = -1;
    float refuseTime = 0.0f;
    float tiredTime = 0.0f;
    std::vector<ActorView> heroes;
    std::vector<ActorView> enemies;
    std::vector<FlyingShot> shots;
    std::vector<FloatingText> texts;
};

void PrepareBattleView(BattleScreenState &state, const Battle &battle);

ScreenAction UpdateBattleScreen(BattleScreenState &state, Battle &battle, const Assets &assets, float deltaTime);

void DrawBattleScreen(const BattleScreenState &state, const Battle &battle, const Assets &assets);
