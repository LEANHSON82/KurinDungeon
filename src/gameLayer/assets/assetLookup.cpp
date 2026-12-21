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
    return assets.enemies[static_cast<int>(id)];
}

const SpriteSheet &GetAnimation(const CharacterSprites &sprites, AnimationType type, int attack)
{
    const SpriteSheet *sheet = &sprites.idle;
    switch (type)
    {
    case AnimationType::Idle:
        break;
    case AnimationType::Walk:
        sheet = &sprites.walk;
        break;
    case AnimationType::Attack:
        sheet = attack < static_cast<int>(sprites.attacks.size()) ? &sprites.attacks[attack] : &sprites.attacks[0];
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
    case AnimationType::Appear:
        sheet = &sprites.appear;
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
    case StatusType::ToxicTips:
        return assets.toxicTipsIcon;
    case StatusType::Smolder:
        return assets.smolderIcon;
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
    case EventId::WanderingSmith:
        return assets.desert;
    case EventId::ForgettingPool:
        return assets.lagoon;
    case EventId::Crossroads:
        return assets.duskField;
    case EventId::Ambush:
        return assets.autumnForest;
    case EventId::DemonContract:
        return assets.hell;
    case EventId::RuinedLibrary:
        return assets.cave;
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
    case EventId::WanderingSmith:
        return assets.anvilProp;
    case EventId::ForgettingPool:
        return assets.lilyProp;
    case EventId::Crossroads:
        return assets.diceProp;
    case EventId::Ambush:
        return assets.bannerProp;
    case EventId::DemonContract:
        return assets.contractProp;
    case EventId::RuinedLibrary:
        return assets.candleProp;
    case EventId::Count:
        break;
    }
    return assets.eventRoom;
}
