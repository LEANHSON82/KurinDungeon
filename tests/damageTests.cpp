#include "testing.h"
#include "combat/damage.h"

TEST(StrengthAddsToDamage)
{
    Statuses source;
    source.strength = 3;
    CHECK_EQUAL(ModifyDamage(6, source, Statuses{}), 9);
}

TEST(WeakReducesDamageByQuarter)
{
    Statuses source;
    source.weak = 1;
    CHECK_EQUAL(ModifyDamage(8, source, Statuses{}), 6);
}

TEST(VulnerableRaisesDamageByHalf)
{
    Statuses target;
    target.vulnerable = 2;
    CHECK_EQUAL(ModifyDamage(8, Statuses{}, target), 12);
}

TEST(WeakAndVulnerableCombine)
{
    Statuses source;
    source.weak = 1;
    Statuses target;
    target.vulnerable = 1;
    CHECK_EQUAL(ModifyDamage(8, source, target), 9);
}

TEST(BlockAbsorbsDamageFirst)
{
    int hp = 20;
    int block = 5;
    ApplyDamage(8, hp, block);
    CHECK_EQUAL(block, 0);
    CHECK_EQUAL(hp, 17);
}

TEST(DamageNeverDropsHpBelowZero)
{
    int hp = 4;
    int block = 0;
    ApplyDamage(50, hp, block);
    CHECK_EQUAL(hp, 0);
}
