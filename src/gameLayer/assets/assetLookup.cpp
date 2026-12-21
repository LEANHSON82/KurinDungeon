#include "assets.h"

const int autumnFloor = 3;

const CharacterSprites &GetHeroSprites(const Assets &assets, CharacterId id)
{
    switch (id)
    {
    case CharacterId::Knight:
        return assets.knight;
    case CharacterId::Archer:
        return assets.archer;
    case CharacterId::Wizard:
        return assets.wizard;
    case CharacterId::Count:
        break;
    }
    return assets.knight;
}

const CharacterSprites &GetEnemySprites(const Assets &assets, EnemyId id)
{
    switch (id)
    {
    case EnemyId::Slime:
    case EnemyId::SmallSlime:
        return assets.slime;
    case EnemyId::Guardian:
        return assets.armoredOrc;
    case EnemyId::Brute:
        return assets.eliteOrc;
    case EnemyId::Axeman:
        return assets.armoredAxeman;
    case EnemyId::Warden:
        return assets.necromancer;
    case EnemyId::Bat:
        return assets.bat;
    case EnemyId::Skeleton:
        return assets.skeleton;
    case EnemyId::Werewolf:
        return assets.werewolf;
    case EnemyId::Orc:
        return assets.orc;
    case EnemyId::SkeletonArcher:
        return assets.skeletonArcher;
    case EnemyId::ArmoredSkeleton:
        return assets.armoredSkeleton;
    case EnemyId::Deserter:
        return assets.deserter;
    case EnemyId::Mercenary:
        return assets.mercenary;
    case EnemyId::OrcRider:
        return assets.orcRider;
    case EnemyId::GreatswordSkeleton:
        return assets.greatswordSkeleton;
    case EnemyId::BlackLancer:
        return assets.blackLancer;
    case EnemyId::Werebear:
        return assets.werebear;
    case EnemyId::Hellbat:
        return assets.hellbat;
    case EnemyId::LavaSlime:
        return assets.lavaSlime;
    case EnemyId::EvilEye:
        return assets.evilEye;
    case EnemyId::Imp:
        return assets.imp;
    case EnemyId::Hellhound:
        return assets.hellhound;
    case EnemyId::DemonArcher:
        return assets.demonArcher;
    case EnemyId::BloodFiend:
        return assets.bloodFiend;
    case EnemyId::Ghostfire:
        return assets.ghostfire;
    case EnemyId::DarkSpearman:
        return assets.darkSpearman;
    case EnemyId::HellGuard:
        return assets.hellGuard;
    case EnemyId::Minotaur:
        return assets.minotaur;
    case EnemyId::FlameGolem:
        return assets.flameGolem;
    case EnemyId::Demoness:
        return assets.demoness;
    case EnemyId::Warlock:
        return assets.warlock;
    case EnemyId::DemonLord:
        return assets.demonLord;
    case EnemyId::Count:
        break;
    }
    return assets.slime;
}

const SpriteSheet &GetAnimation(const CharacterSprites &sprites, AnimationType type)
{
    const SpriteSheet *sheet = &sprites.idle;
    switch (type)
    {
    case AnimationType::Idle:
        break;
    case AnimationType::Attack:
        sheet = &sprites.attack;
        break;
    case AnimationType::Block:
        sheet = &sprites.block;
        break;
    case AnimationType::Hurt:
        sheet = &sprites.hurt;
        break;
    case AnimationType::Death:
        sheet = &sprites.death;
        break;
    }
    return sheet->frameCount > 0 ? *sheet : sprites.idle;
}

Texture2D GetStatusIcon(const Assets &assets, StatusType type)
{
    switch (type)
    {
    case StatusType::Strength:
        return assets.strengthIcon;
    case StatusType::Weak:
        return assets.weakIcon;
    case StatusType::Vulnerable:
        return assets.vulnerableIcon;
    case StatusType::Poison:
        return assets.poisonIcon;
    case StatusType::Burn:
        return assets.burnIcon;
    case StatusType::Thorns:
        return assets.thornsIcon;
    case StatusType::Fortress:
        return assets.fortressIcon;
    case StatusType::Radiance:
        return assets.radianceIcon;
    case StatusType::Rhythm:
        return assets.rhythmIcon;
    case StatusType::Cinders:
        return assets.cindersIcon;
    case StatusType::Count:
        break;
    }
    return assets.strengthIcon;
}

Texture2D GetRoomIcon(const Assets &assets, RoomType type)
{
    switch (type)
    {
    case RoomType::Start:
        return assets.startRoom;
    case RoomType::Combat:
        return assets.combatRoom;
    case RoomType::Elite:
        return assets.eliteRoom;
    case RoomType::Rest:
        return assets.restRoom;
    case RoomType::Shop:
        return assets.shopRoom;
    case RoomType::Event:
        return assets.eventRoom;
    case RoomType::Treasure:
        return assets.treasureRoom;
    case RoomType::Boss:
        return assets.bossRoom;
    case RoomType::Forge:
        return assets.forgeRoom;
    case RoomType::Shrine:
        return assets.shrineRoom;
    case RoomType::Arena:
        return assets.arenaRoom;
    }
    return assets.combatRoom;
}

static const Scene &GetSecondTowerScene(const Assets &assets, const Room &room)
{
    switch (room.type)
    {
    case RoomType::Combat:
        if (room.floor < autumnFloor)
        {
            return assets.desert;
        }
        return assets.cave;
    case RoomType::Elite:
    case RoomType::Arena:
    case RoomType::Boss:
        return assets.duskField;
    case RoomType::Start:
    case RoomType::Rest:
    case RoomType::Shop:
    case RoomType::Event:
    case RoomType::Treasure:
    case RoomType::Forge:
    case RoomType::Shrine:
        break;
    }
    return assets.desert;
}

const Scene &GetMapScene(const Assets &assets, int tower)
{
    switch (tower)
    {
    case 0:
        return assets.cave;
    case 1:
        return assets.duskField;
    default:
        return assets.hell;
    }
}

const Scene &GetRoomScene(const Assets &assets, const Room &room, int tower)
{
    if (tower > 1 && IsFightRoom(room.type))
    {
        return assets.hell;
    }
    if (tower > 0 && IsFightRoom(room.type))
    {
        return GetSecondTowerScene(assets, room);
    }
    switch (room.type)
    {
    case RoomType::Start:
        return assets.forest;
    case RoomType::Combat:
        if (room.floor < autumnFloor)
        {
            return assets.forest;
        }
        return assets.autumnForest;
    case RoomType::Elite:
        return assets.cave;
    case RoomType::Rest:
        return assets.lagoon;
    case RoomType::Shop:
        return assets.desert;
    case RoomType::Event:
        return assets.lagoon;
    case RoomType::Treasure:
    case RoomType::Forge:
        return assets.cave;
    case RoomType::Shrine:
    case RoomType::Arena:
    case RoomType::Boss:
        return assets.duskField;
    }
    return assets.forest;
}

const Scene &GetEventScene(const Assets &assets, EventId id)
{
    switch (id)
    {
    case EventId::OldShrine:
        return assets.duskField;
    case EventId::AbandonedCamp:
        return assets.forest;
    case EventId::LostScroll:
        return assets.cave;
    case EventId::HiddenSpring:
        return assets.lagoon;
    case EventId::CursedChest:
        return assets.cave;
    case EventId::OldVeteran:
        return assets.autumnForest;
    case EventId::Count:
        break;
    }
    return assets.forest;
}

Texture2D GetEventProp(const Assets &assets, EventId id)
{
    switch (id)
    {
    case EventId::OldShrine:
        return assets.shrineProp;
    case EventId::AbandonedCamp:
        return assets.campfireProp;
    case EventId::LostScroll:
        return assets.scrollProp;
    case EventId::HiddenSpring:
        return assets.waterProp;
    case EventId::CursedChest:
        return assets.chestProp;
    case EventId::OldVeteran:
        return assets.swordProp;
    case EventId::Count:
        break;
    }
    return assets.eventRoom;
}
