#include "testing.h"
#include "testHelpers.h"
#include "cards/cardDatabase.h"
#include "combat/autoPlan.h"
#include "combat/clash.h"
#include "run/runRules.h"

static EnergyPool MakePool(int physical, int fire)
{
    EnergyPool pool;
    AddEnergy(pool, DamageType::Physical, physical);
    AddEnergy(pool, DamageType::Fire, fire);
    return pool;
}

TEST(EnergyStopsAtTheLimit)
{
    CHECK_EQUAL(GetEnergy(MakePool(energyLimit + 5, 0), DamageType::Physical), energyLimit);
}

TEST(HigherTiersCostMore)
{
    CHECK_EQUAL(GetEnergyCost(GetCard(CardId::Strike)), 0);
    CHECK_EQUAL(GetEnergyCost(GetCard(CardId::ShieldCharge)), 3);
    CHECK_EQUAL(GetEnergyCost(GetCard(CardId::GuardianBlade)), 5);
    CHECK_EQUAL(GetEnergyCost(GetCard(CardId::Execute)), 8);
}

TEST(PayingNeedsTheRightElementAndTheFullCost)
{
    EnergyPool noFire = MakePool(9, 0);
    CHECK(!PayEnergy(noFire, {CardId::IceLance}));
    CHECK_EQUAL(CountEnergy(noFire), 9);
    EnergyPool tooFew = MakePool(1, 1);
    CHECK(!PayEnergy(tooFew, {CardId::IceLance}));
    EnergyPool enough = MakePool(4, 1);
    CHECK(PayEnergy(enough, {CardId::IceLance}));
    CHECK_EQUAL(GetEnergy(enough, DamageType::Physical), 2);
    CHECK_EQUAL(GetEnergy(enough, DamageType::Fire), 0);
}

TEST(TwoCardsShareOnePool)
{
    EnergyPool pool = MakePool(4, 1);
    CHECK(!PayEnergy(pool, {CardId::IceLance, CardId::ShieldCharge}));
    AddEnergy(pool, DamageType::Fire, 1);
    CHECK(PayEnergy(pool, {CardId::IceLance, CardId::ShieldCharge}));
    CHECK_EQUAL(CountEnergy(pool), 0);
}

TEST(BasicAttacksGiveEnergyAndGuardsDoNot)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(200, {CharacterId::Knight, CharacterId::Wizard});
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    CHECK_EQUAL(CountEnergy(battle.GetEnergyPool()), 0);
    CHECK(battle.Choose(0, 0, 0, 0));
    CHECK(battle.Choose(1, guardChoice, 0, 0));
    battle.EndPlayerTurn();
    CHECK_EQUAL(GetEnergy(battle.GetEnergyPool(), DamageType::Physical), 1);
    CHECK_EQUAL(CountEnergy(battle.GetEnergyPool()), 1);
}

TEST(ASpecialSkillIsPaidOnceAndKeepsTheBag)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(200, {CharacterId::Knight, CharacterId::Duelist});
    LearnSpecial(player.heroes[0], CardId::ShieldCharge);
    LearnSpecial(player.heroes[1], CardId::HeavyStrike);
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    CHECK(battle.HasChoice(0, firstSpecial));
    CHECK(!battle.HasChoice(0, firstSpecial + 1));
    CHECK(!battle.CanUse(0, firstSpecial));
    battle.GainEnergy(DamageType::Physical, 4);
    CHECK(battle.CanUse(1, firstSpecial));
    CHECK(battle.Choose(0, firstSpecial, 0, 0));
    CHECK(battle.CanUse(0, firstSpecial));
    CHECK(!battle.CanUse(1, firstSpecial));
    CHECK_EQUAL(CountEnergy(battle.GetEnergyLeft()), 1);
    CHECK_EQUAL(CountEnergy(battle.GetEnergyPool()), 4);
    std::vector<DeckCard> offer = battle.GetBag(0).GetOffer();
    battle.EndPlayerTurn();
    CHECK(battle.GetBag(0).GetOffer() == offer);
    CHECK_EQUAL(CountEnergy(battle.GetEnergyPool()), 1);
}

TEST(AutoPlanUsesASpecialSkillWhenItCanPay)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(200, {CharacterId::Knight});
    LearnSpecial(player.heroes[0], CardId::Execute);
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    PlanTurn(battle);
    CHECK(battle.GetPlan(0).choice < firstSpecial);
    battle.GainEnergy(DamageType::Physical, 8);
    PlanTurn(battle);
    CHECK_EQUAL(battle.GetPlan(0).choice, firstSpecial + highestTier - 1);
}

TEST(LastStandHasAnExtraDieBelowHalfHp)
{
    PlayerState player = MakeTeam(100, {CharacterId::Berserker});
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    const Effect &extra = GetCard(CardId::LastStand).effects.back();
    CHECK_EQUAL(battle.GetHeroDice(0, extra, 0).high, 0);
    player.heroes[0].hp = 40;
    CHECK(battle.GetHeroDice(0, extra, 0).high > 0);
}
