#include "cardDatabase.h"
#include <algorithm>

const bool exhausts = true;
const int commonWeight = 60;
const int uncommonWeight = 30;
const int rareWeight = 10;
const int valueUpgrade = 3;
const int statusUpgrade = 1;
const int statusUpgradeBig = 2;
const int rewardChoiceGroups = 3;

static const Card cards[cardCount]{
    {CardOwner::Knight, "Strike", "images/icons/spells/199_power_strike.png", CardKind::Attack, CardRarity::Starter, 1, Target::SingleEnemy, {{EffectType::Damage, 6}}},
    {CardOwner::Knight, "Defend", "images/icons/spells/112_holy_shield.png", CardKind::Skill, CardRarity::Starter, 1, Target::Self, {{EffectType::Block, 5}}},
    {CardOwner::Knight, "Shield Bash", "images/icons/spells/119_guardian_s_aura.png", CardKind::Attack, CardRarity::Starter, 1, Target::SingleEnemy, {{EffectType::DamageFromBlock, 0}}},
    {CardOwner::Knight, "Heavy Strike", "images/icons/spells/208_finishing_blow.png", CardKind::Attack, CardRarity::Common, 2, Target::SingleEnemy, {{EffectType::Damage, 12}}},
    {CardOwner::Knight, "Cleave", "images/icons/spells/200_whirlwind.png", CardKind::Attack, CardRarity::Common, 1, Target::AllEnemies, {{EffectType::Damage, 8}}},
    {CardOwner::Knight, "Guarded Strike", "images/icons/spells/206_parry.png", CardKind::Attack, CardRarity::Common, 1, Target::SingleEnemy, {{EffectType::Damage, 5}, {EffectType::Block, 5}}},
    {CardOwner::Knight, "Brace", "images/icons/spells/118_light_s_blessing.png", CardKind::Skill, CardRarity::Common, 1, Target::Self, {{EffectType::Block, 7}, {EffectType::DrawCards, 1}}},
    {CardOwner::Knight, "Taunt", "images/icons/spells/202_counterattack.png", CardKind::Skill, CardRarity::Common, 1, Target::SingleEnemy, {{EffectType::Block, 6}, {EffectType::ApplyStatus, 1, StatusType::Weak}}},
    {CardOwner::Knight, "Iron Wall", "images/icons/spells/114_circle_of_protection.png", CardKind::Skill, CardRarity::Uncommon, 2, Target::Self, {{EffectType::Block, 13}}},
    {CardOwner::Knight, "Crushing Blow", "images/icons/spells/201_hardened_fist.png", CardKind::Attack, CardRarity::Uncommon, 2, Target::SingleEnemy, {{EffectType::Damage, 8}, {EffectType::ApplyStatus, 2, StatusType::Vulnerable}}},
    {CardOwner::Knight, "Reckless Blow", "images/icons/spells/207_berserker_s_rage.png", CardKind::Attack, CardRarity::Uncommon, 1, Target::SingleEnemy, {{EffectType::LoseHp, 3}, {EffectType::Damage, 15}}},
    {CardOwner::Knight, "Sweep", "images/icons/spells/203_shocking_wave.png", CardKind::Attack, CardRarity::Uncommon, 2, Target::AllEnemies, {{EffectType::Damage, 12}}},
    {CardOwner::Knight, "Spiked Armor", "images/icons/spells/116_purge_evil.png", CardKind::Power, CardRarity::Uncommon, 1, Target::Self, {{EffectType::ApplyStatus, 3, StatusType::Thorns}}},
    {CardOwner::Knight, "Shield Charge", "images/icons/spells/113_divine_smite.png", CardKind::Attack, CardRarity::Uncommon, 2, Target::SingleEnemy, {{EffectType::Block, 8}, {EffectType::DamageFromBlock, 0}}},
    {CardOwner::Knight, "Menace", "images/icons/spells/205_magic_weapon.png", CardKind::Skill, CardRarity::Uncommon, 1, Target::AllEnemies, {{EffectType::ApplyStatus, 1, StatusType::Weak}}},
    {CardOwner::Knight, "Execute", "images/icons/spells/115_sacred_flames.png", CardKind::Attack, CardRarity::Rare, 2, Target::SingleEnemy, {{EffectType::Damage, 22}}, exhausts},
    {CardOwner::Knight, "Battle Cry", "images/icons/spells/204_battlecry.png", CardKind::Power, CardRarity::Rare, 1, Target::Self, {{EffectType::ApplyStatus, 2, StatusType::Strength}}},
    {CardOwner::Knight, "Bulwark", "images/icons/spells/120_resurrection.png", CardKind::Skill, CardRarity::Rare, 2, Target::Self, {{EffectType::Block, 18}}},
    {CardOwner::Knight, "Fortress", "images/icons/spells/117_angelic_wings.png", CardKind::Power, CardRarity::Rare, 2, Target::Self, {{EffectType::ApplyStatus, 1, StatusType::Fortress}}},
    {CardOwner::Knight, "Barbed Shield", "images/icons/spells/111_healing_light.png", CardKind::Skill, CardRarity::Common, 1, Target::Self, {{EffectType::Block, 6}, {EffectType::ApplyStatus, 1, StatusType::Thorns}}},
    {CardOwner::Knight, "Ground Slam", "images/icons/spells/068_earthquake.png", CardKind::Attack, CardRarity::Uncommon, costX, Target::AllEnemies, {{EffectType::Damage, 5}}},
    {CardOwner::Archer, "Shoot", "images/icons/spells/045_lightning_bolt.png", CardKind::Attack, CardRarity::Starter, 1, Target::SingleEnemy, {{EffectType::Damage, 6}}},
    {CardOwner::Archer, "Dodge", "images/icons/spells/048_fly.png", CardKind::Skill, CardRarity::Starter, 1, Target::Self, {{EffectType::Block, 5}}},
    {CardOwner::Archer, "Poison Arrow", "images/icons/spells/076_poison_arrow.png", CardKind::Attack, CardRarity::Starter, 1, Target::SingleEnemy, {{EffectType::Damage, 4}, {EffectType::ApplyStatus, 3, StatusType::Poison}}},
    {CardOwner::Archer, "Quick Shot", "images/icons/spells/049_wind_slash.png", CardKind::Attack, CardRarity::Common, 0, Target::SingleEnemy, {{EffectType::Damage, 3}}},
    {CardOwner::Archer, "Double Shot", "images/icons/spells/046_thunderstorm.png", CardKind::Attack, CardRarity::Common, 1, Target::SingleEnemy, {{EffectType::Damage, 4}, {EffectType::Damage, 4}}},
    {CardOwner::Archer, "Leg Shot", "images/icons/spells/070_thorn_whip.png", CardKind::Attack, CardRarity::Common, 1, Target::SingleEnemy, {{EffectType::Damage, 5}, {EffectType::ApplyStatus, 1, StatusType::Weak}}},
    {CardOwner::Archer, "Hit and Run", "images/icons/spells/047_tornado.png", CardKind::Attack, CardRarity::Common, 1, Target::SingleEnemy, {{EffectType::Damage, 5}, {EffectType::DrawCards, 1}}},
    {CardOwner::Archer, "Snipe", "images/icons/spells/054_sonic_wave.png", CardKind::Attack, CardRarity::Common, 2, Target::SingleEnemy, {{EffectType::Damage, 14}}},
    {CardOwner::Archer, "Warning Shot", "images/icons/spells/052_electric_cage.png", CardKind::Skill, CardRarity::Common, 1, Target::SingleEnemy, {{EffectType::ApplyStatus, 2, StatusType::Weak}}},
    {CardOwner::Archer, "Piercing Arrow", "images/icons/spells/051_chain_lightning.png", CardKind::Attack, CardRarity::Common, 1, Target::SingleEnemy, {{EffectType::Damage, 4}, {EffectType::ApplyStatus, 1, StatusType::Vulnerable}}},
    {CardOwner::Archer, "Toxic Cloud", "images/icons/spells/073_poison_spray.png", CardKind::Skill, CardRarity::Uncommon, 1, Target::AllEnemies, {{EffectType::ApplyStatus, 3, StatusType::Poison}}},
    {CardOwner::Archer, "Venom", "images/icons/spells/075_cure_wounds.png", CardKind::Skill, CardRarity::Uncommon, 1, Target::SingleEnemy, {{EffectType::ApplyStatus, 7, StatusType::Poison}}},
    {CardOwner::Archer, "Triple Shot", "images/icons/spells/050_thunderclap.png", CardKind::Attack, CardRarity::Uncommon, 2, Target::SingleEnemy, {{EffectType::Damage, 5}, {EffectType::Damage, 5}, {EffectType::Damage, 5}}},
    {CardOwner::Archer, "Smoke Bomb", "images/icons/spells/071_quicksand.png", CardKind::Skill, CardRarity::Uncommon, 1, Target::AllEnemies, {{EffectType::Block, 8}, {EffectType::ApplyStatus, 1, StatusType::Weak}}},
    {CardOwner::Archer, "Focus", "images/icons/spells/069_stone_armor.png", CardKind::Power, CardRarity::Uncommon, 1, Target::Self, {{EffectType::ApplyStatus, 1, StatusType::Strength}}},
    {CardOwner::Archer, "Arrow Rain", "images/icons/spells/053_thunder_smash.png", CardKind::Attack, CardRarity::Rare, 2, Target::AllEnemies, {{EffectType::Damage, 7}, {EffectType::Damage, 7}}},
    {CardOwner::Archer, "Deadly Poison", "images/icons/spells/072_spiked_barricade.png", CardKind::Skill, CardRarity::Rare, 1, Target::SingleEnemy, {{EffectType::DoublePoison, 0}}, exhausts},
    {CardOwner::Archer, "Volley", "images/icons/spells/067_rock_throw.png", CardKind::Attack, CardRarity::Uncommon, costX, Target::SingleEnemy, {{EffectType::Damage, 3}, {EffectType::Damage, 3}}},
    {CardOwner::Archer, "Refill Quiver", "images/icons/spells/074_root_grasp.png", CardKind::Skill, CardRarity::Common, 1, Target::Self, {{EffectType::AddCard, 2, StatusType::Strength, CardId::QuickShot}}},
    {CardOwner::Wizard, "Spark", "images/icons/spells/005_fire_whip.png", CardKind::Attack, CardRarity::Starter, 1, Target::SingleEnemy, {{EffectType::Damage, 7}}},
    {CardOwner::Wizard, "Ice Shield", "images/icons/spells/025_ice_wall.png", CardKind::Skill, CardRarity::Starter, 1, Target::Self, {{EffectType::Block, 5}}},
    {CardOwner::Wizard, "Ignite", "images/icons/spells/004_enchant_fire.png", CardKind::Skill, CardRarity::Starter, 1, Target::SingleEnemy, {{EffectType::ApplyStatus, 7, StatusType::Burn}}},
    {CardOwner::Wizard, "Fireball", "images/icons/spells/001_fireball.png", CardKind::Attack, CardRarity::Common, 2, Target::SingleEnemy, {{EffectType::Damage, 10}, {EffectType::ApplyStatus, 3, StatusType::Burn}}},
    {CardOwner::Wizard, "Arcane Bolt", "images/icons/spells/089_magic_missile.png", CardKind::Attack, CardRarity::Common, 1, Target::SingleEnemy, {{EffectType::Damage, 9}}},
    {CardOwner::Wizard, "Frost Armor", "images/icons/spells/027_frost_armor.png", CardKind::Skill, CardRarity::Common, 1, Target::Self, {{EffectType::Block, 6}, {EffectType::DrawCards, 1}}},
    {CardOwner::Wizard, "Hex", "images/icons/spells/093_charm_person.png", CardKind::Skill, CardRarity::Common, 1, Target::SingleEnemy, {{EffectType::ApplyStatus, 2, StatusType::Vulnerable}, {EffectType::ApplyStatus, 2, StatusType::Burn}}},
    {CardOwner::Wizard, "Flame Wave", "images/icons/spells/002_flamethrower.png", CardKind::Attack, CardRarity::Common, 2, Target::AllEnemies, {{EffectType::Damage, 5}, {EffectType::ApplyStatus, 3, StatusType::Burn}}},
    {CardOwner::Wizard, "Mana Burst", "images/icons/spells/092_mana_explosion.png", CardKind::Attack, CardRarity::Uncommon, 2, Target::AllEnemies, {{EffectType::Damage, 8}, {EffectType::ApplyStatus, 1, StatusType::Vulnerable}}},
    {CardOwner::Wizard, "Blizzard", "images/icons/spells/026_blizzard.png", CardKind::Attack, CardRarity::Uncommon, 2, Target::AllEnemies, {{EffectType::Damage, 6}, {EffectType::ApplyStatus, 1, StatusType::Weak}}},
    {CardOwner::Wizard, "Fire Wall", "images/icons/spells/003_fire_wall.png", CardKind::Skill, CardRarity::Uncommon, 2, Target::AllEnemies, {{EffectType::Block, 12}, {EffectType::ApplyStatus, 2, StatusType::Burn}}},
    {CardOwner::Wizard, "Curse", "images/icons/spells/097_major_illusion.png", CardKind::Skill, CardRarity::Uncommon, 1, Target::AllEnemies, {{EffectType::ApplyStatus, 1, StatusType::Vulnerable}}},
    {CardOwner::Wizard, "Arcane Power", "images/icons/spells/095_hypnotic_pattern.png", CardKind::Power, CardRarity::Uncommon, 1, Target::Self, {{EffectType::ApplyStatus, 1, StatusType::Strength}}},
    {CardOwner::Wizard, "Inferno", "images/icons/spells/007_infernal_chains.png", CardKind::Skill, CardRarity::Rare, 2, Target::AllEnemies, {{EffectType::ApplyStatus, 8, StatusType::Burn}}, exhausts},
    {CardOwner::Wizard, "Meteor", "images/icons/spells/010_armageddon.png", CardKind::Attack, CardRarity::Rare, 3, Target::SingleEnemy, {{EffectType::Damage, 28}}, exhausts},
    {CardOwner::Wizard, "Detonate", "images/icons/spells/098_disintegrate.png", CardKind::Attack, CardRarity::Uncommon, 1, Target::SingleEnemy, {{EffectType::DamageFromBurn, 0}}},
    {CardOwner::Wizard, "Channel", "images/icons/spells/096_mage_hand.png", CardKind::Skill, CardRarity::Common, 0, Target::Self, {{EffectType::LoseHp, 2}, {EffectType::GainEnergy, 2}}},
    {CardOwner::Wizard, "Firestorm", "images/icons/spells/008_blaze_step.png", CardKind::Skill, CardRarity::Rare, costX, Target::AllEnemies, {{EffectType::ApplyStatus, 4, StatusType::Burn}}},
    {CardOwner::Wizard, "Kindle", "images/icons/spells/009_phoenix_rebirth.png", CardKind::Skill, CardRarity::Common, 1, Target::SingleEnemy, {{EffectType::ApplyStatus, 3, StatusType::Burn}, {EffectType::AddCard, 1, StatusType::Strength, CardId::Ignite}}},
    {CardOwner::Neutral, "Bandage", "images/icons/spells/141_spirit_bond.png", CardKind::Skill, CardRarity::Common, 1, Target::Self, {{EffectType::Heal, 4}}, exhausts},
    {CardOwner::Neutral, "Steady", "images/icons/spells/134_totemic_protection.png", CardKind::Skill, CardRarity::Common, 0, Target::Self, {{EffectType::Block, 3}}},
    {CardOwner::Neutral, "Battle Plan", "images/icons/spells/159_reverse_fate.png", CardKind::Skill, CardRarity::Uncommon, 1, Target::Self, {{EffectType::DrawCards, 2}}},
    {CardOwner::Neutral, "Surge", "images/icons/spells/160_haste.png", CardKind::Skill, CardRarity::Uncommon, 0, Target::Self, {{EffectType::GainEnergy, 2}}, exhausts},
    {CardOwner::Neutral, "Second Wind", "images/icons/spells/135_ancestral_guidance.png", CardKind::Skill, CardRarity::Uncommon, 1, Target::Self, {{EffectType::Heal, 7}}, exhausts},
    {CardOwner::Neutral, "Leech Strike", "images/icons/spells/181_life_drain.png", CardKind::Attack, CardRarity::Uncommon, 1, Target::SingleEnemy, {{EffectType::Damage, 7}, {EffectType::Heal, 2}}},
    {CardOwner::Neutral, "Dark Pact", "images/icons/spells/178_blood_pact.png", CardKind::Skill, CardRarity::Rare, 0, Target::Self, {{EffectType::LoseHp, 4}, {EffectType::DrawCards, 3}}, exhausts},
    {CardOwner::Neutral, "Adrenaline", "images/icons/spells/163_blink.png", CardKind::Skill, CardRarity::Rare, 0, Target::Self, {{EffectType::GainEnergy, 1}, {EffectType::DrawCards, 2}}, exhausts},
};

const Card &GetCard(CardId id)
{
    return cards[static_cast<int>(id)];
}

static int GetStatusUpgrade(StatusType status)
{
    if (status == StatusType::Poison || status == StatusType::Burn)
    {
        return statusUpgradeBig;
    }
    if (status == StatusType::Fortress)
    {
        return 0;
    }
    return statusUpgrade;
}

static Card UpgradeCard(Card card)
{
    bool improved = false;
    for (Effect &effect : card.effects)
    {
        if (effect.type == EffectType::Damage || effect.type == EffectType::Block || effect.type == EffectType::Heal)
        {
            effect.value += valueUpgrade;
            improved = true;
        }
        else if (effect.type == EffectType::ApplyStatus && GetStatusUpgrade(effect.status) > 0)
        {
            effect.value += GetStatusUpgrade(effect.status);
            improved = true;
        }
    }
    for (Effect &effect : card.effects)
    {
        if (!improved && (effect.type == EffectType::DrawCards || effect.type == EffectType::GainEnergy))
        {
            effect.value++;
            improved = true;
        }
    }
    if (!improved && card.cost > 0)
    {
        card.cost--;
    }
    card.upgraded = true;
    return card;
}

const Card &GetCard(DeckCard card)
{
    static std::vector<Card> upgradedCards;
    if (upgradedCards.empty())
    {
        for (int i = 0; i < cardCount; i++)
        {
            upgradedCards.push_back(UpgradeCard(cards[i]));
        }
    }
    if (card.upgraded)
    {
        return upgradedCards[static_cast<int>(card.id)];
    }
    return GetCard(card.id);
}

std::vector<DeckCard> MakeDeck(const std::vector<CardId> &ids)
{
    std::vector<DeckCard> deck;
    for (CardId id : ids)
    {
        deck.push_back({id, false});
    }
    return deck;
}

static CardRarity RollRarity(std::mt19937 &rng)
{
    std::uniform_int_distribution<int> roll(1, commonWeight + uncommonWeight + rareWeight);
    int value = roll(rng);
    if (value <= commonWeight)
    {
        return CardRarity::Common;
    }
    if (value <= commonWeight + uncommonWeight)
    {
        return CardRarity::Uncommon;
    }
    return CardRarity::Rare;
}

static bool IsWantedKind(const Card &card, int choiceIndex, int count)
{
    if (count < rewardChoiceGroups)
    {
        return true;
    }
    if (choiceIndex == 0)
    {
        return card.kind == CardKind::Attack;
    }
    if (choiceIndex == 1)
    {
        return card.kind != CardKind::Attack;
    }
    return true;
}

static std::vector<CardId> GetCardsOfRarity(CardRarity rarity, CardOwner owner, const std::vector<CardId> &taken, int choiceIndex, int count)
{
    std::vector<CardId> pool;
    for (int i = 0; i < cardCount; i++)
    {
        CardId id = static_cast<CardId>(i);
        const Card &card = GetCard(id);
        bool alreadyTaken = std::find(taken.begin(), taken.end(), id) != taken.end();
        bool usable = card.owner == owner || card.owner == CardOwner::Neutral;
        if (card.rarity == rarity && usable && !alreadyTaken && IsWantedKind(card, choiceIndex, count))
        {
            pool.push_back(id);
        }
    }
    return pool;
}

std::vector<CardId> RollRewards(std::mt19937 &rng, int count, CardOwner owner)
{
    std::vector<CardId> choices;
    for (int i = 0; i < count; i++)
    {
        std::vector<CardId> pool = GetCardsOfRarity(RollRarity(rng), owner, choices, i, count);
        if (pool.empty())
        {
            pool = GetCardsOfRarity(CardRarity::Common, owner, choices, i, count);
        }
        if (pool.empty())
        {
            pool = GetCardsOfRarity(CardRarity::Common, owner, choices, i, 1);
        }
        if (pool.empty())
        {
            break;
        }

        std::uniform_int_distribution<int> pick(0, static_cast<int>(pool.size()) - 1);
        choices.push_back(pool[pick(rng)]);
    }

    return choices;
}

int GetCardPrice(CardId id)
{
    switch (GetCard(id).rarity)
    {
    case CardRarity::Starter:
    case CardRarity::Common:
        return 50;
    case CardRarity::Uncommon:
        return 75;
    case CardRarity::Rare:
        return 140;
    }
    return 50;
}
