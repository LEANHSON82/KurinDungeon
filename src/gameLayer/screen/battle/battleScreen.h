#pragma once
#include <string>
#include <vector>
#include "assets/assets.h"
#include "combat/battle.h"
#include "screen/screenAction.h"
#include "screen/ui/healthBar.h"

const int noActor = -100;
const float guardHoldTime = 0.4f;
const float infoHoldTime = 0.25f;
const float specialFadeTime = 0.3f;

enum class ClashMode
{
    Both,
    HeroAttacks,
    EnemyAttacks,
};

enum class DuelRange
{
    Near,
    Middle,
    Far,
};

struct ActorView
{
    EnemyId enemy = EnemyId::Slime;
    int maxHp = 0;
    AnimationType animation = AnimationType::Idle;
    int attack = 0;
    float time = 0.0f;
    bool dead = false;
    bool placed = false;
    Vector2 spot{};
    Vector2 speed{};
    Vector2 post{};
    bool inArea = false;
    float shade = 0.0f;
    float walked = 0.0f;
    int hp = 0;
    int block = 0;
    HealthBar bar;
    Statuses status;
    Intent intent;
    std::vector<Intent> skills;
    std::vector<int> broken;
    int active = 0;
};

struct BattleCamera
{
    float x = 960.0f;
    float speed = 0.0f;
    float zoom = 1.0f;
    float zoomSpeed = 0.0f;
};

struct AreaShow
{
    float time = -1.0f;
    float length = 0.0f;
    int left = 0;
    Vector2 from{};
    Vector2 center{};
    std::vector<Vector2> spots;
    std::vector<Vector2> path;
    std::vector<float> hits;
};

struct HeroPanel
{
    std::vector<DeckCard> choices;
    std::vector<bool> known;
    std::vector<bool> usable;
    PlannedSkill plan;
    int guardSlot = 0;
    int speed = 0;
    int morale = 0;
};

struct Impact
{
    StrikeStyle style = StrikeStyle::None;
    int target = noActor;
    int source = noActor;
    float time = 0.0f;
    bool strong = false;
};

struct FlyingShot
{
    ShotId id = ShotId::None;
    int shooter = playerActor;
    int target = playerActor;
    float time = 0.0f;
    float reach = 1.0f;
};

struct FloatingText
{
    std::string text;
    int actor = noActor;
    float height = 0.0f;
    Color color = WHITE;
    float time = 0.0f;
};

struct BattleScreenState
{
    Scene scene;
    int selectedHero = -1;
    int selectedChoice = -1;
    int selectedTile = 0;
    int target = 0;
    int targetSlot = 0;
    int holdHero = -1;
    int holdTile = 0;
    int holdChoice = noChoice;
    float holdTime = 0.0f;
    bool dragging = false;
    int holdActor = noActor;
    float holdActorTime = 0.0f;
    bool holdFace = false;
    int specialHero = -1;
    float specialShow = 0.0f;
    std::vector<HeroPanel> panels;
    int energy = 0;
    int energyLeft = 0;
    int energyWon = 0;
    int activeHero = -1;

    std::vector<BattleEvent> pending;
    float eventTimer = 0.0f;
    bool attackStarted = false;
    bool rushing = false;
    int duelHero = noActor;
    int duelEnemy = noActor;
    DuelRange duelRange = DuelRange::Near;
    float duelHeroX = 0.0f;
    float duelEnemyX = 0.0f;
    float duelY = 0.0f;
    float duelSpace = 0.0f;
    float duelEnemyY = 0.0f;
    AreaStyle area = AreaStyle::None;
    float areaRight = 0.0f;
    AreaShow show;
    BattleCamera camera;
    bool clashDashed = false;
    bool duelReached = false;
    bool shotFired = false;
    int lastAttacker = noActor;
    int lastVictim = noActor;
    bool finished = false;
    int turn = 1;
    int diceTurn = 0;
    int clashEnemy = noActor;
    int clashHero = playerActor;
    int activeEnemy = noActor;
    float clashTime = 0.0f;
    float clashPull = 0.0f;
    float clashStay = 0.0f;
    float plateShow = 0.0f;
    bool clashOver = false;
    int clashMine = 0;
    int clashTheirs = 0;
    bool clashLanded = false;
    bool clashStruck = false;
    bool shotsMet = false;
    bool clashEvade = false;
    bool clashTieLost = false;
    bool clashCounter = false;
    ClashMode clashMode = ClashMode::Both;
    std::string heroLine;
    int talker = 0;
    float lineTime = 0.0f;
    bool hurtLine = false;
    std::vector<ActorView> heroes;
    std::vector<ActorView> enemies;
    std::vector<FlyingShot> shots;
    std::vector<Impact> impacts;
    std::vector<FloatingText> texts;
};

struct Focus
{
    int hero = -1;
    int choice = noChoice;
    int enemy = -1;
    int slot = 0;
    bool choosing = false;
    bool onEnemy = false;
};

void PrepareBattleView(BattleScreenState &state, const Battle &battle);

ScreenAction UpdateBattleScreen(BattleScreenState &state, Battle &battle, const Assets &assets, float deltaTime);

void DrawBattleScreen(const BattleScreenState &state, const Battle &battle, const Assets &assets);
