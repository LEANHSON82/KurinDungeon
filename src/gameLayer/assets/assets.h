#pragma once
#include <raylib.h>
#include "combat/skillTone.h"
#include <vector>
#include "audio.h"
#include "cards/card.h"
#include "characters/character.h"
#include "characters/talk.h"
#include "combat/enemies/enemy.h"
#include "combat/shots/shot.h"
#include "combat/status.h"
#include "events/event.h"
#include "map/dungeonMap.h"
#include "map/theme.h"
#include "relics/relic.h"

const int mainFontSize = 20;
const int titleFontSize = 20;
const float feetPart = 0.57f;

enum class AnimationType
{
    Idle,
    Attack,
    Block,
    Hurt,
    Death,
    Appear,
};

struct SpriteSheet
{
    Texture2D texture{};
    Texture2D shadow{};
    int frameCount = 0;
    float scale = 6.0f;
};

struct Scene
{
    Texture2D backdrop{};
    Texture2D ground{};
    float drop = 0.0f;
};

struct BoxImage
{
    Texture2D texture{};
    Rectangle part{};
    float cornerX = 0.0f;
    float cornerY = 0.0f;
    float scale = 6.0f;
};

struct CharacterSprites
{
    SpriteSheet idle;
    SpriteSheet walk;
    std::vector<SpriteSheet> attacks;
    SpriteSheet block;
    SpriteSheet hurt;
    SpriteSheet death;
    SpriteSheet appear;
    float headLift = 0.0f;
};

struct Assets
{
    Font font{};
    Font titleFont{};
    Texture2D logo{};
    Texture2D splash{};

    Scene forest;
    Scene autumnForest;
    Scene duskField;
    Scene desert;
    Scene cave;
    Scene lagoon;
    Scene hell;
    Texture2D menuSky{};
    Texture2D menuCastle{};
    Texture2D menuCloud{};
    Texture2D menuGround{};

    CharacterSprites heroes[characterCount];
    CharacterSprites enemies[enemyTypeCount];
    SpriteSheet shots[shotCount];
    std::vector<Texture2D> skills[enemyTypeCount];

    Texture2D heartIcon{};
    Texture2D strengthIcon{};
    Texture2D swordIcon{};
    Texture2D weakIcon{};
    Texture2D vulnerableIcon{};
    Texture2D poisonIcon{};
    Texture2D burnIcon{};
    Texture2D thornsIcon{};
    Texture2D bleedIcon{};
    Texture2D momentumIcon{};
    Texture2D chargeIcon{};
    Texture2D slashIcon{};
    Texture2D dieHero{};
    Texture2D speedHero{};
    Texture2D speedEnemy{};
    Texture2D dieEnemy{};
    Texture2D dieBlock{};
    Texture2D dieHeroPips{};
    Texture2D dieEnemyPips{};
    Texture2D dieBlockPips{};
    Texture2D dieEvade{};
    Texture2D dieEvadePips{};
    Texture2D dieCounter{};
    Texture2D dieCounterPips{};
    Texture2D dieBroken{};
    Texture2D cardPictures[cardCount]{};
    Texture2D relicArt[relicCount]{};
    Texture2D goldIcon{};

    Texture2D startRoom{};
    Texture2D combatRoom{};
    Texture2D eliteRoom{};
    Texture2D shopRoom{};
    Texture2D eventRoom{};
    Texture2D treasureRoom{};
    Texture2D restRoom{};
    Texture2D bossRoom{};
    Texture2D forgeRoom{};
    Texture2D shrineRoom{};
    Texture2D arenaRoom{};
    Texture2D mapHero{};
    Texture2D mapWagon{};
    Texture2D heroEmblems[characterCount]{};
    Texture2D stallProp{};
    Texture2D campfireProp{};
    Texture2D chestProp{};
    Texture2D shrineProp{};
    Texture2D scrollProp{};
    Texture2D waterProp{};
    Texture2D swordProp{};
    Texture2D anvilProp{};
    Texture2D lilyProp{};
    Texture2D diceProp{};
    Texture2D bannerProp{};
    Texture2D contractProp{};
    Texture2D candleProp{};
    Texture2D ferryProp{};
    Texture2D nestProp{};
    Texture2D barrelProp{};
    Texture2D eggProp{};
    Texture2D lanternProp{};
    Texture2D bridgeProp{};
    Texture2D mirrorProp{};
    Texture2D cauldronProp{};
    Texture2D oldShrineProp{};
    Texture2D campProp{};
    Texture2D cursedChestProp{};
    Texture2D targetArrow{};
    Texture2D cursor{};

    Texture2D lockedMoon{};
    Texture2D bigMoon{};
    Texture2D firefly{};
    BoxImage panelBox;
    BoxImage selectFrame;
    Texture2D hallBack{};
    Texture2D hallClasp{};
    BoxImage hallPanel;
    BoxImage hallTitle;
    BoxImage hallTile;
    BoxImage hallTileLit;
    Texture2D giftGlow{};
    BoxImage boardBox;
    Texture2D bossGate{};
    Texture2D openBossGate{};
    BoxImage buttonNormal;
    BoxImage buttonHover;
    BoxImage buttonPressed;
    BoxImage mainNormal;
    BoxImage mainHover;
    BoxImage mainPressed;
    BoxImage titleBox;
    BoxImage healthFrame;
    BoxImage healthFill;
    BoxImage healthChange;
    BoxImage speechBox;
    Texture2D speechTail{};
    Texture2D blockBadge{};
    Texture2D menuIcon{};
    Texture2D deckIcon{};
    Texture2D teamIcon{};
    Texture2D autoIcon{};
    Texture2D checkIcon{};
    Texture2D defenceCard{};
    Texture2D guardStyle{};
    Texture2D clashStyle{};
    Texture2D healingStyle{};
    Texture2D curseStyle{};
    Texture2D relicGuide{};
    Texture2D stylesGuide{};
    Texture2D setGuide{};
    Texture2D fuseGuide{};
    Texture2D placeGuide{};
    Texture2D fallenGuide{};
    Texture2D lineupGuide{};
    Texture2D lostGuide{};
    Texture2D bookGuide{};

    GameAudio audio;

    std::vector<Texture2D> textures;
};

const char *ResourcePath(const char *file);
void LoadAssets(Assets &assets);
void UnloadAssets(Assets &assets);

const CharacterSprites &GetHeroSprites(const Assets &assets, CharacterId id);
const CharacterSprites &GetEnemySprites(const Assets &assets, EnemyId id);
const SpriteSheet &GetAnimation(const CharacterSprites &sprites, AnimationType type, int attack = 0);
Texture2D GetStatusIcon(const Assets &assets, StatusType type);
Texture2D GetKeywordIcon(const Assets &assets, Keyword keyword);
Texture2D GetRoomIcon(const Assets &assets, RoomType type);
const Scene &GetEventScene(const Assets &assets, EventId id);
Texture2D GetEventProp(const Assets &assets, EventId id);
const Scene &GetRoomScene(const Assets &assets, const Room &room, ThemeId theme);
const Scene &GetMapScene(const Assets &assets, ThemeId theme);
