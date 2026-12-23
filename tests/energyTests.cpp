#include "testing.h"
#include "testHelpers.h"
#include "cards/cardDatabase.h"
#include "combat/autoPlan.h"
#include "combat/clash.h"
#include "run/runRules.h"

TEST(EnergyStopsAtTheLimit)
{
    CHECK_EQUAL(AddEnergy(energyLimit - 1, 5), energyLimit);
}

TEST(HigherTiersCostMore)
{
    CHECK_EQUAL(GetEnergyCost(GetCard(CardId::Strike)), 0);
    CHECK_EQUAL(GetEnergyCost(GetCard(CardId::ShieldCharge)), 3);
    CHECK_EQUAL(GetEnergyCost(GetCard(CardId::GuardianBlade)), 5);
    CHECK_EQUAL(GetEnergyCost(GetCard(CardId::Execute)), 8);
}

TEST(EveryTurnGivesEnergy)
{
    PlayerState player = MakeTeam(200, {CharacterId::Knight});
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    CHECK_EQUAL(battle.GetEnergy(), turnEnergy);
}

TEST(OnlyASkillThatWinsAClashEarnsEnergyOnce)
{
    for (int choice : {0, 1, guardChoice})
    {
        for (std::uint32_t seed = 1; seed <= 20; seed++)
        {
            PlayerState player = MakeTeam(200, {CharacterId::Knight});
            Battle battle(player, {EnemyId::Brute}, {}, seed);
            CHECK(battle.Choose(0, choice, 0, 0));
            battle.EndPlayerTurn();
            int won = 0;
            int earned = 0;
            for (const BattleEvent &event : battle.TakeEvents())
            {
                bool clash = event.type == BattleEventType::Clash || event.type == BattleEventType::Guard;
                won += clash && event.value > event.otherRoll ? 1 : 0;
                earned += event.energy;
            }
            CHECK_EQUAL(earned, won > 0 ? clashEnergy : 0);
            CHECK_EQUAL(battle.GetEnergy(), turnEnergy * 2 + earned);
        }
    }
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
    battle.GainEnergy(2);
    CHECK(battle.CanUse(1, firstSpecial));
    CHECK(battle.Choose(0, firstSpecial, 0, 0));
    CHECK(battle.CanUse(0, firstSpecial));
    CHECK(!battle.CanUse(1, firstSpecial));
    CHECK_EQUAL(battle.GetEnergyLeft(), 1);
    CHECK_EQUAL(battle.GetEnergy(), 4);
    std::vector<DeckCard> offer = battle.GetBag(0).GetOffer();
    battle.EndPlayerTurn();
    CHECK(battle.GetBag(0).GetOffer() == offer);
    CHECK_EQUAL(battle.GetEnergy(), 1 + turnEnergy);
    CHECK(player.heroes[0].specials.empty());
    CHECK(!battle.HasChoice(0, firstSpecial));
    CHECK(battle.HasChoice(1, firstSpecial));
}

TEST(AutoPlanUsesASpecialSkillWhenItCanPay)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(200, {CharacterId::Knight});
    LearnSpecial(player.heroes[0], CardId::Execute);
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    PlanTurn(battle, true);
    CHECK(battle.GetPlan(0).choice < firstSpecial);
    battle.GainEnergy(6);
    PlanTurn(battle);
    CHECK(battle.GetPlan(0).choice < firstSpecial);
    PlanTurn(battle, true);
    CHECK_EQUAL(battle.GetPlan(0).choice, firstSpecial + highestTier - 1);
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
