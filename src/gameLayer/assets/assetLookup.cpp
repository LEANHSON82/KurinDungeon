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
        return assets.starIcon;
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
    case StatusType::Count:
        break;
    }
    return assets.starIcon;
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
            return assets.ruinsGate;
        }
        return assets.dungeon;
    case RoomType::Elite:
    case RoomType::Arena:
        return assets.dungeon;
    case RoomType::Boss:
        return assets.graveyard;
    case RoomType::Start:
    case RoomType::Rest:
    case RoomType::Shop:
    case RoomType::Event:
    case RoomType::Treasure:
    case RoomType::Forge:
    case RoomType::Shrine:
        break;
    }
    return assets.ruinsGate;
}

const Scene &GetRoomScene(const Assets &assets, const Room &room, int tower)
{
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
