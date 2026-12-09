#include "relicDatabase.h"
#include <algorithm>

const bool starterRelic = true;
const bool normalRelic = false;

static const Relic relics[relicCount]{
    {"Healing Flask", "images/icons/base/081_minor_healing_potion.png", RelicTrigger::BattleWon, Target::Self, {EffectType::Heal, 5}, starterRelic},
    {"Magic Staff", "images/icons/base/073_lightning_staff.png", RelicTrigger::BattleStart, Target::AllEnemies, {EffectType::ApplyStatus, 6, StatusType::Burn}, starterRelic},
    {"Oak Shield", "images/icons/base/045_wooden_shield.png", RelicTrigger::BattleStart, Target::Self, {EffectType::Block, 8}},
    {"Iron Buckler", "images/icons/base/064_steel_buckler.png", RelicTrigger::TurnStart, Target::Self, {EffectType::Block, 2}},
    {"Ember Stone", "images/icons/base/096_ruby.png", RelicTrigger::BattleStart, Target::Self, {EffectType::GainEnergy, 1}},
    {"Satchel", "images/icons/base/103_satchel.png", RelicTrigger::BattleStart, Target::Self, {EffectType::DrawCards, 2}},
    {"Hex Amulet", "images/icons/base/080_ice_necklace.png", RelicTrigger::BattleStart, Target::AllEnemies, {EffectType::ApplyStatus, 1, StatusType::Vulnerable}},
    {"War Drum", "images/icons/base/293_drum_1.png", RelicTrigger::AttackPlayed, Target::Self, {EffectType::Block, 1}},
    {"Lucky Coin", "images/icons/base/272_coin_silver.png", RelicTrigger::BattleWon, Target::Self, {EffectType::GainGold, 15}},
    {"Wolf Fang", "images/icons/base/198_wolf_fang.png", RelicTrigger::BattleStart, Target::AllEnemies, {EffectType::ApplyStatus, 1, StatusType::Weak}},
    {"Red Mushroom", "images/icons/base/185_mushroom_red.png", RelicTrigger::BattleStart, Target::Self, {EffectType::Heal, 3}},
    {"Fire Ring", "images/icons/base/075_fire_ring.png", RelicTrigger::BattleStart, Target::Self, {EffectType::ApplyStatus, 1, StatusType::Strength}},
    {"Scout's Boots", "images/icons/base/057_leather_boots.png", RelicTrigger::BattleStart, Target::Self, {EffectType::DrawCards, 1}, starterRelic},
    {"Spiked Shield", "images/icons/base/065_steel_round_shield.png", RelicTrigger::BattleStart, Target::Self, {EffectType::ApplyStatus, 2, StatusType::Thorns}, normalRelic, CardOwner::Knight},
    {"Heavy Plate", "images/icons/base/053_steel_armor.png", RelicTrigger::TurnStart, Target::Self, {EffectType::Block, 3}, normalRelic, CardOwner::Knight},
    {"Poison Vial", "images/icons/base/088_green_potion.png", RelicTrigger::BattleStart, Target::AllEnemies, {EffectType::ApplyStatus, 3, StatusType::Poison}, normalRelic, CardOwner::Archer},
    {"Snake Fang", "images/icons/base/199_wolf_fang_2.png", RelicTrigger::AttackPlayed, Target::AllEnemies, {EffectType::ApplyStatus, 1, StatusType::Poison}, normalRelic, CardOwner::Archer},
    {"Tinder", "images/icons/base/111_wood_log.png", RelicTrigger::TurnStart, Target::AllEnemies, {EffectType::ApplyStatus, 2, StatusType::Burn}, normalRelic, CardOwner::Wizard},
    {"Ember Orb", "images/icons/base/258_crystal_ball.png", RelicTrigger::AttackPlayed, Target::AllEnemies, {EffectType::ApplyStatus, 1, StatusType::Burn}, normalRelic, CardOwner::Wizard},
};

const Relic &GetRelic(RelicId id)
{
    return relics[static_cast<int>(id)];
}

bool RollRelic(std::mt19937 &rng, const std::vector<RelicId> &owned, RelicId &relic, CardOwner owner)
{
    std::vector<RelicId> pool;
    for (int i = 0; i < relicCount; i++)
    {
        RelicId id = static_cast<RelicId>(i);
        bool alreadyOwned = std::find(owned.begin(), owned.end(), id) != owned.end();
        bool usable = GetRelic(id).owner == CardOwner::Neutral || GetRelic(id).owner == owner;
        if (!GetRelic(id).starter && !alreadyOwned && usable)
        {
            pool.push_back(id);
        }
    }
    if (pool.empty())
    {
        return false;
    }

    std::uniform_int_distribution<int> pick(0, static_cast<int>(pool.size()) - 1);
    relic = pool[pick(rng)];
    return true;
}
