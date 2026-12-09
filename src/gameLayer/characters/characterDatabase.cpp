#include "characterDatabase.h"

static const CharacterDefinition characters[characterCount]{
    {"Knight", CardOwner::Knight, 86,
     {CardId::Strike, CardId::Strike, CardId::Strike, CardId::Strike, CardId::Strike,
      CardId::Defend, CardId::Defend, CardId::Defend, CardId::Defend,
      CardId::ShieldBash},
     RelicId::FieldBandage},
    {"Archer", CardOwner::Archer, 82,
     {CardId::Shoot, CardId::Shoot, CardId::Shoot, CardId::Shoot,
      CardId::Dodge, CardId::Dodge, CardId::Dodge, CardId::Dodge,
      CardId::PoisonArrow, CardId::PoisonArrow},
     RelicId::ScoutBoots},
    {"Wizard", CardOwner::Wizard, 82,
     {CardId::Spark, CardId::Spark, CardId::Spark, CardId::Spark,
      CardId::IceShield, CardId::IceShield, CardId::IceShield, CardId::IceShield,
      CardId::Ignite, CardId::Ignite},
     RelicId::MagicStaff},
};

const CharacterDefinition &GetCharacter(CharacterId id)
{
    return characters[static_cast<int>(id)];
}
