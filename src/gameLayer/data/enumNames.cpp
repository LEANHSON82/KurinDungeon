#include "enumNames.h"

const std::map<std::string, CardId> cardIdNames{
    {"Strike", CardId::Strike},
    {"Defend", CardId::Defend},
    {"ShieldBash", CardId::ShieldBash},
    {"HeavyStrike", CardId::HeavyStrike},
    {"Cleave", CardId::Cleave},
    {"GuardedStrike", CardId::GuardedStrike},
    {"Brace", CardId::Brace},
    {"Taunt", CardId::Taunt},
    {"IronWall", CardId::IronWall},
    {"CrushingBlow", CardId::CrushingBlow},
    {"RecklessBlow", CardId::RecklessBlow},
    {"Sweep", CardId::Sweep},
    {"SpikedArmor", CardId::SpikedArmor},
    {"ShieldCharge", CardId::ShieldCharge},
    {"Menace", CardId::Menace},
    {"Execute", CardId::Execute},
    {"BattleCry", CardId::BattleCry},
    {"Bulwark", CardId::Bulwark},
    {"Fortress", CardId::Fortress},
    {"BarbedShield", CardId::BarbedShield},
    {"GroundSlam", CardId::GroundSlam},
    {"Shoot", CardId::Shoot},
    {"Dodge", CardId::Dodge},
    {"PoisonArrow", CardId::PoisonArrow},
    {"QuickShot", CardId::QuickShot},
    {"DoubleShot", CardId::DoubleShot},
    {"LegShot", CardId::LegShot},
    {"HitAndRun", CardId::HitAndRun},
    {"Snipe", CardId::Snipe},
    {"WarningShot", CardId::WarningShot},
    {"PiercingArrow", CardId::PiercingArrow},
    {"ToxicCloud", CardId::ToxicCloud},
    {"Venom", CardId::Venom},
    {"TripleShot", CardId::TripleShot},
    {"SmokeBomb", CardId::SmokeBomb},
    {"Focus", CardId::Focus},
    {"ArrowRain", CardId::ArrowRain},
    {"DeadlyPoison", CardId::DeadlyPoison},
    {"Volley", CardId::Volley},
    {"RefillQuiver", CardId::RefillQuiver},
    {"Spark", CardId::Spark},
    {"IceShield", CardId::IceShield},
    {"Ignite", CardId::Ignite},
    {"Fireball", CardId::Fireball},
    {"ArcaneBolt", CardId::ArcaneBolt},
    {"FrostArmor", CardId::FrostArmor},
    {"Hex", CardId::Hex},
    {"FlameWave", CardId::FlameWave},
    {"ManaBurst", CardId::ManaBurst},
    {"Blizzard", CardId::Blizzard},
    {"FireWall", CardId::FireWall},
    {"Curse", CardId::Curse},
    {"ArcanePower", CardId::ArcanePower},
    {"Inferno", CardId::Inferno},
    {"Meteor", CardId::Meteor},
    {"Detonate", CardId::Detonate},
    {"Channel", CardId::Channel},
    {"Firestorm", CardId::Firestorm},
    {"Kindle", CardId::Kindle},
    {"Bandage", CardId::Bandage},
    {"Steady", CardId::Steady},
    {"BattlePlan", CardId::BattlePlan},
    {"Surge", CardId::Surge},
    {"SecondWind", CardId::SecondWind},
    {"LeechStrike", CardId::LeechStrike},
    {"DarkPact", CardId::DarkPact},
    {"Adrenaline", CardId::Adrenaline},
};

const std::map<std::string, CardOwner> cardOwnerNames{
    {"Neutral", CardOwner::Neutral},
    {"Knight", CardOwner::Knight},
    {"Archer", CardOwner::Archer},
    {"Wizard", CardOwner::Wizard},
};

const std::map<std::string, CardKind> cardKindNames{
    {"Attack", CardKind::Attack},
    {"Skill", CardKind::Skill},
    {"Power", CardKind::Power},
};

const std::map<std::string, CardRarity> cardRarityNames{
    {"Starter", CardRarity::Starter},
    {"Common", CardRarity::Common},
    {"Uncommon", CardRarity::Uncommon},
    {"Rare", CardRarity::Rare},
};

const std::map<std::string, Target> targetNames{
    {"Self", Target::Self},
    {"SingleEnemy", Target::SingleEnemy},
    {"AllEnemies", Target::AllEnemies},
};

const std::map<std::string, EffectType> effectTypeNames{
    {"Damage", EffectType::Damage},
    {"Block", EffectType::Block},
    {"DrawCards", EffectType::DrawCards},
    {"GainEnergy", EffectType::GainEnergy},
    {"LoseHp", EffectType::LoseHp},
    {"ApplyStatus", EffectType::ApplyStatus},
    {"Heal", EffectType::Heal},
    {"GainGold", EffectType::GainGold},
    {"DamageFromBlock", EffectType::DamageFromBlock},
    {"DamageFromBurn", EffectType::DamageFromBurn},
    {"AddCard", EffectType::AddCard},
    {"DoublePoison", EffectType::DoublePoison},
};

const std::map<std::string, StatusType> statusNames{
    {"Strength", StatusType::Strength},
    {"Weak", StatusType::Weak},
    {"Vulnerable", StatusType::Vulnerable},
    {"Poison", StatusType::Poison},
    {"Burn", StatusType::Burn},
    {"Thorns", StatusType::Thorns},
    {"Fortress", StatusType::Fortress},
};

const std::map<std::string, EnemyId> enemyIdNames{
    {"Slime", EnemyId::Slime},
    {"Guardian", EnemyId::Guardian},
    {"Brute", EnemyId::Brute},
    {"Axeman", EnemyId::Axeman},
    {"Warden", EnemyId::Warden},
    {"Bat", EnemyId::Bat},
    {"Skeleton", EnemyId::Skeleton},
    {"Werewolf", EnemyId::Werewolf},
    {"Orc", EnemyId::Orc},
    {"SkeletonArcher", EnemyId::SkeletonArcher},
    {"ArmoredSkeleton", EnemyId::ArmoredSkeleton},
    {"Deserter", EnemyId::Deserter},
    {"Mercenary", EnemyId::Mercenary},
    {"OrcRider", EnemyId::OrcRider},
    {"GreatswordSkeleton", EnemyId::GreatswordSkeleton},
    {"BlackLancer", EnemyId::BlackLancer},
    {"Werebear", EnemyId::Werebear},
    {"SmallSlime", EnemyId::SmallSlime},
};

const std::map<std::string, IntentType> intentTypeNames{
    {"Attack", IntentType::Attack},
    {"Pierce", IntentType::Pierce},
    {"Drain", IntentType::Drain},
    {"Defend", IntentType::Defend},
    {"DefendAll", IntentType::DefendAll},
    {"HealAll", IntentType::HealAll},
    {"Buff", IntentType::Buff},
    {"Debuff", IntentType::Debuff},
    {"Charge", IntentType::Charge},
    {"Summon", IntentType::Summon},
};

const std::map<std::string, RelicId> relicIdNames{
    {"FieldBandage", RelicId::FieldBandage},
    {"MagicStaff", RelicId::MagicStaff},
    {"OakShield", RelicId::OakShield},
    {"IronBuckler", RelicId::IronBuckler},
    {"EmberStone", RelicId::EmberStone},
    {"Satchel", RelicId::Satchel},
    {"HexAmulet", RelicId::HexAmulet},
    {"WarDrum", RelicId::WarDrum},
    {"LuckyCoin", RelicId::LuckyCoin},
    {"WolfFang", RelicId::WolfFang},
    {"RedMushroom", RelicId::RedMushroom},
    {"FireRing", RelicId::FireRing},
    {"ScoutBoots", RelicId::ScoutBoots},
    {"SpikedShield", RelicId::SpikedShield},
    {"HeavyPlate", RelicId::HeavyPlate},
    {"PoisonVial", RelicId::PoisonVial},
    {"SnakeFang", RelicId::SnakeFang},
    {"Tinder", RelicId::Tinder},
    {"EmberOrb", RelicId::EmberOrb},
};

const std::map<std::string, RelicTrigger> relicTriggerNames{
    {"BattleStart", RelicTrigger::BattleStart},
    {"TurnStart", RelicTrigger::TurnStart},
    {"AttackPlayed", RelicTrigger::AttackPlayed},
    {"BattleWon", RelicTrigger::BattleWon},
};

const std::map<std::string, EventId> eventIdNames{
    {"OldShrine", EventId::OldShrine},
    {"AbandonedCamp", EventId::AbandonedCamp},
    {"LostScroll", EventId::LostScroll},
    {"HiddenSpring", EventId::HiddenSpring},
    {"CursedChest", EventId::CursedChest},
    {"OldVeteran", EventId::OldVeteran},
};

const std::map<std::string, OutcomeType> outcomeTypeNames{
    {"LoseHp", OutcomeType::LoseHp},
    {"Heal", OutcomeType::Heal},
    {"GainGold", OutcomeType::GainGold},
    {"GainRelic", OutcomeType::GainRelic},
    {"GainCard", OutcomeType::GainCard},
    {"GainMaxHp", OutcomeType::GainMaxHp},
};

const std::map<std::string, NpcId> npcIdNames{
    {"Shopkeeper", NpcId::Shopkeeper},
    {"Maiden", NpcId::Maiden},
    {"Traveler", NpcId::Traveler},
    {"Scholar", NpcId::Scholar},
    {"Spring", NpcId::Spring},
    {"Chest", NpcId::Chest},
    {"Veteran", NpcId::Veteran},
};

const std::map<std::string, Mood> moodNames{
    {"Normal", Mood::Normal},
    {"Tired", Mood::Tired},
    {"Hit", Mood::Hit},
    {"Panic", Mood::Panic},
    {"Happy", Mood::Happy},
    {"Fallen", Mood::Fallen},
    {"Talking", Mood::Talking},
    {"Sad", Mood::Sad},
};

const std::map<std::string, CharacterId> characterIdNames{
    {"Knight", CharacterId::Knight},
    {"Archer", CharacterId::Archer},
    {"Wizard", CharacterId::Wizard},
};
