#pragma once
#include <raylib.h>
#include <vector>
#include "cards/card.h"
#include "characters/character.h"
#include "characters/talk.h"
#include "combat/enemies/enemy.h"
#include "combat/status.h"
#include "events/event.h"
#include "map/dungeonMap.h"
#include "relics/relic.h"

const int mainFontSize = 20;
const int titleFontSize = 20;
const int spriteFrameSize = 100;

enum class MusicTrack
{
    None,
    Menu,
    Map,
    Battle,
    Boss,
};

enum class AnimationType
{
    Idle,
    Attack,
    Block,
    Hurt,
    Death,
};

struct SpriteSheet
{
    Texture2D texture{};
    Texture2D shadow{};
    int frameCount = 0;
};

struct Scene
{
    Texture2D backdrop{};
    Texture2D ground{};
};

struct BoxImage
{
    Texture2D texture{};
    Rectangle part{};
    float cornerX = 0.0f;
    float cornerY = 0.0f;
};

struct CharacterSprites
{
    SpriteSheet idle;
    SpriteSheet attack;
    SpriteSheet block;
    SpriteSheet hurt;
    SpriteSheet death;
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
    Scene heroForest;
    Scene ruinsGate;
    Scene dungeon;
    Scene graveyard;

    CharacterSprites knight;
    CharacterSprites archer;
    CharacterSprites wizard;
    CharacterSprites slime;
    CharacterSprites armoredOrc;
    CharacterSprites eliteOrc;
    CharacterSprites armoredAxeman;
    CharacterSprites necromancer;
    CharacterSprites bat;
    CharacterSprites skeleton;
    CharacterSprites werewolf;
    CharacterSprites orc;
    CharacterSprites skeletonArcher;
    CharacterSprites armoredSkeleton;
    CharacterSprites deserter;
    CharacterSprites mercenary;
    CharacterSprites orcRider;
    CharacterSprites greatswordSkeleton;
    CharacterSprites blackLancer;
    CharacterSprites werebear;

    Texture2D heartIcon{};
    Texture2D shieldIcon{};
    Texture2D starIcon{};
    Texture2D strengthIcon{};
    Texture2D swordIcon{};
    Texture2D weakIcon{};
    Texture2D vulnerableIcon{};
    Texture2D poisonIcon{};
    Texture2D burnIcon{};
    Texture2D thornsIcon{};
    Texture2D fortressIcon{};
    Texture2D pierceIcon{};
    Texture2D drainIcon{};
    Texture2D defendAllIcon{};
    Texture2D chargeIcon{};
    Texture2D summonIcon{};
    Texture2D healAllIcon{};
    Texture2D cardIcons[cardCount]{};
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
    Texture2D heroFaces[characterCount]{};
    Texture2D npcFaces[npcCount]{};
    Texture2D campfireProp{};
    Texture2D chestProp{};
    Texture2D shrineProp{};
    Texture2D scrollProp{};
    Texture2D waterProp{};
    Texture2D swordProp{};
    Texture2D targetArrow{};
    Texture2D cursor{};
    Texture2D divider{};
    Texture2D orbEmpty{};
    Texture2D orbHealth{};
    Texture2D orbGold{};
    Texture2D leftOrbFrame{};
    Texture2D rightOrbFrame{};

    BoxImage windowBox;
    BoxImage tooltipBox;
    BoxImage rowBox;
    BoxImage boardBox;
    BoxImage tileBox;
    BoxImage openTileBox;
    BoxImage ribbonBox;
    BoxImage buttonNormal;
    BoxImage buttonHover;
    BoxImage buttonPressed;
    BoxImage mainButtonNormal;
    BoxImage mainButtonHover;
    BoxImage mainButtonPressed;
    BoxImage healthFrame;
    BoxImage healthFill;
    BoxImage selectFrame;
    BoxImage speechBox;
    Texture2D speechTail{};
    Texture2D costSlot{};
    Texture2D costSlotLocked{};
    Texture2D energyFull{};
    Texture2D energyEmpty{};
    Texture2D attackFrame{};
    Texture2D skillFrame{};
    Texture2D powerFrame{};
    Texture2D redBar{};
    Texture2D tealBar{};
    Texture2D orangeBar{};

    Sound playCard{};
    Sound hit{};
    Sound block{};
    Sound victory{};
    Sound defeat{};
    Sound click{};
    Sound hover{};
    Sound coin{};
    Sound heal{};
    Sound relic{};

    Music menuMusic{};
    Music mapMusic{};
    Music battleMusic{};
    Music bossMusic{};

    std::vector<Texture2D> textures;
};

void LoadAssets(Assets &assets);
void UnloadAssets(Assets &assets);

const CharacterSprites &GetHeroSprites(const Assets &assets, CharacterId id);
const CharacterSprites &GetEnemySprites(const Assets &assets, EnemyId id);
const SpriteSheet &GetAnimation(const CharacterSprites &sprites, AnimationType type);
Texture2D GetStatusIcon(const Assets &assets, StatusType type);
Texture2D GetRoomIcon(const Assets &assets, RoomType type);
const Scene &GetEventScene(const Assets &assets, EventId id);
Texture2D GetEventProp(const Assets &assets, EventId id);
const Scene &GetRoomScene(const Assets &assets, const Room &room, int tower);

void PlayGameSound(const Sound &sound);
void SetSoundLevel(const Assets &assets, int percent);
void SetMusicLevel(const Assets &assets, int percent);
void StartMusic(const Assets &assets, MusicTrack track);
void StopMusic(const Assets &assets, MusicTrack track);
void UpdateMusic(const Assets &assets, MusicTrack track);
