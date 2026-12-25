#include "assets.h"

const int autumnFloor = 3;

const CharacterSprites &GetHeroSprites(const Assets &assets, CharacterId id)
{
    return assets.heroes[static_cast<int>(id)];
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
    case StatusType::Bleed:
        return assets.bleedIcon;
    case StatusType::Momentum:
        return assets.momentumIcon;
    case StatusType::Count:
        break;
    }
    return assets.strengthIcon;
}

Texture2D GetKeywordIcon(const Assets &assets, Keyword keyword)
{
    switch (keyword)
    {
    case Keyword::Guard:
        return assets.relicArt[static_cast<int>(RelicId::OakShield)];
    case Keyword::Clash:
        return assets.swordIcon;
    case Keyword::Burn:
        return assets.burnIcon;
    case Keyword::Poison:
        return assets.poisonIcon;
    case Keyword::Bleed:
        return assets.bleedIcon;
    case Keyword::Healing:
        return assets.heartIcon;
    case Keyword::Curse:
        return assets.relicArt[static_cast<int>(RelicId::StrawDoll)];
    case Keyword::None:
    case Keyword::Count:
        break;
    }
    return assets.swordIcon;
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

const Scene &GetMapScene(const Assets &assets, ThemeId theme)
{
    switch (theme)
    {
    case ThemeId::OldForest:
        return assets.autumnForest;
    case ThemeId::BoneCave:
        return assets.cave;
    case ThemeId::MercenaryCamp:
        return assets.desert;
    case ThemeId::BeastMoor:
        return assets.duskField;
    case ThemeId::BloodPit:
    case ThemeId::BurningThrone:
        return assets.hell;
    case ThemeId::Count:
        break;
    }
    return assets.cave;
}

static const Scene &GetFightScene(const Assets &assets, const Room &room, ThemeId theme)
{
    bool hard = room.type != RoomType::Combat;
    bool late = hard || room.floor >= autumnFloor;
    switch (theme)
    {
    case ThemeId::OldForest:
        return late ? assets.autumnForest : assets.forest;
    case ThemeId::BoneCave:
        return assets.cave;
    case ThemeId::MercenaryCamp:
        return hard ? assets.duskField : assets.desert;
    case ThemeId::BeastMoor:
        return late ? assets.duskField : assets.lagoon;
    default:
        return assets.hell;
    }
}

const Scene &GetRoomScene(const Assets &assets, const Room &room, ThemeId theme)
{
    if (IsFightRoom(room.type))
    {
        return GetFightScene(assets, room, theme);
    }
    switch (room.type)
    {
    case RoomType::Rest:
    case RoomType::Event:
        return assets.lagoon;
    case RoomType::Shop:
        return assets.desert;
    case RoomType::Treasure:
    case RoomType::Forge:
        return assets.cave;
    case RoomType::Shrine:
        return assets.duskField;
    default:
        return assets.forest;
    }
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
        return assets.forest;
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
    case EventId::GhostFerry:
        return assets.lagoon;
    case EventId::MagpieNest:
        return assets.autumnForest;
    case EventId::ArmWrestling:
        return assets.desert;
    case EventId::BigEgg:
        return assets.forest;
    case EventId::LanternNight:
        return assets.duskField;
    case EventId::TrollBridge:
        return assets.autumnForest;
    case EventId::ShadowMirror:
        return assets.cave;
    case EventId::DemonKitchen:
        return assets.hell;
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
    case EventId::GhostFerry:
        return assets.ferryProp;
    case EventId::MagpieNest:
        return assets.nestProp;
    case EventId::ArmWrestling:
        return assets.barrelProp;
    case EventId::BigEgg:
        return assets.eggProp;
    case EventId::LanternNight:
        return assets.lanternProp;
    case EventId::TrollBridge:
        return assets.bridgeProp;
    case EventId::ShadowMirror:
        return assets.mirrorProp;
    case EventId::DemonKitchen:
        return assets.cauldronProp;
    case EventId::Count:
        break;
    }
    return assets.eventRoom;
}
