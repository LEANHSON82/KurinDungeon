#include "testing.h"
#include "testHelpers.h"
#include "cards/cardDatabase.h"
#include "combat/autoPlan.h"
#include "characters/characterDatabase.h"
#include "combat/skillTone.h"

static const std::vector<CharacterId> fullTeam{CharacterId::Knight, CharacterId::Archer, CharacterId::Wizard, CharacterId::Duelist, CharacterId::Assassin};

TEST(DiceRollFromHalfToOneAndAHalfOfTheDamage)
{
    CHECK_EQUAL(GetDiceRange(10).low, 5);
    CHECK_EQUAL(GetDiceRange(10).high, 15);
    CHECK_EQUAL(GetDiceRange(1).low, 1);
    CHECK_EQUAL(GetDiceRange(0).high, 0);
}

TEST(WinPercentCountsOnlyHigherRolls)
{
    CHECK_EQUAL(GetWinPercent({1, 2}, {1, 2}), 25);
    CHECK_EQUAL(GetWinPercent({5, 6}, {1, 2}), 100);
}

TEST(EveryHeroHasTwoSkillsAndAGuardToChooseFrom)
{
    PlayerState player = MakeTeam(100, fullTeam);
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    for (int hero = 0; hero < battle.GetHeroCount(); hero++)
    {
        for (int choice = 0; choice <= guardChoice; choice++)
        {
            CHECK(battle.CanUse(hero, choice));
        }
        CHECK(!battle.CanUse(hero, firstSpecial));
        CHECK(GetCard(battle.GetChoice(hero, guardChoice)).kind == CardKind::Guard);
    }
    CHECK(!battle.CanUse(0, choiceCount));
}

TEST(ASkillNeedsALivingEnemyAndARealSlot)
{
    PlayerState player = MakeSolo(100, CharacterId::Knight, CardId::Strike);
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    CHECK(!battle.Choose(0, 0, 1, 0));
    CHECK(!battle.Choose(0, 0, -1, 0));
    CHECK(!battle.Choose(0, 0, 0, 7));
    CHECK(!battle.HasPlan(0));
    CHECK(battle.Choose(0, 0, 0, 0));
    CHECK(battle.HasPlan(0));
    battle.ClearChoice(0);
    CHECK(!battle.HasPlan(0));
}

TEST(NothingHappensUntilTheTurnEnds)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(200, CharacterId::Wizard, CardId::Meteor);
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    int hp = battle.GetEnemies()[0].hp;
    CHECK(UseSkill(battle, 0, CardId::Meteor, 0));
    CHECK_EQUAL(battle.GetEnemies()[0].hp, hp);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, hp - 28);
    CHECK_EQUAL(battle.GetTurn(), 2);
    CHECK(!battle.HasPlan(0));
}

TEST(LosingAClashHurtsTheHeroAndTheNextDieHitsFreely)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(200, CharacterId::Knight, CardId::Strike);
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    int hp = battle.GetEnemies()[0].hp;
    UseSkill(battle, 0, CardId::Strike, 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(player.heroes[0].hp, 200 - 9 - 9);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, hp - 6);
    CHECK_EQUAL(battle.GetMorale(0), -1);
}

TEST(WinningAClashStopsTheEnemySkillAndRaisesMorale)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(200, CharacterId::Wizard, CardId::Meteor);
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    UseSkill(battle, 0, CardId::Meteor, 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(player.heroes[0].hp, 200 - 3);
    CHECK_EQUAL(battle.GetMorale(0), 1);
    CHECK_EQUAL(battle.GetHeroDice(0, {EffectType::Damage, 10}, 0).low, 6);
}

TEST(BlockDieTakesItsRollOffTheHitAndExtraGuardDiceBecomeBlock)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(200, CharacterId::Knight, CardId::Strike);
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    int hp = battle.GetEnemies()[0].hp;
    UseSkill(battle, 0, CardId::Defend, 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(player.heroes[0].hp, 196);
    CHECK_EQUAL(battle.GetEnemies()[0].hp, hp - Battle::counterHurt);
    CHECK_EQUAL(battle.GetHeroBlock(0), 0);
}

TEST(EvadeDieThatWinsFacesTheNextHitToo)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(200, CharacterId::Archer, CardId::Shoot);
    Battle battle(player, {EnemyId::Bat}, {}, 1);
    CHECK_EQUAL(GetSkill(battle.GetEnemies()[0], 0).hits, 2);
    UseSkill(battle, 0, CardId::Dodge, 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(CountEvents(battle.TakeEvents(), BattleEventType::Guard), 2);
    CHECK_EQUAL(player.heroes[0].hp, 198);
}

TEST(CounterDieThatWinsHitsBack)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(200, CharacterId::Knight, CardId::ShieldCharge);
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    int hp = battle.GetEnemies()[0].hp;
    UseSkill(battle, 0, CardId::ShieldCharge, 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, hp - 8 - Battle::counterHurt - 8 / 2 - 10 / 2);
    CHECK_EQUAL(player.heroes[0].hp, 191);
}

TEST(BeatingAGuardDieBreaksTheEnemySkill)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(200, CharacterId::Knight, CardId::Execute);
    Battle battle(player, {EnemyId::Skeleton}, {}, 1);
    int hp = battle.GetEnemies()[0].hp;
    UseSkill(battle, 0, CardId::Execute, 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, hp - 12 - 13 - 13);
    CHECK_EQUAL(CountEvents(battle.TakeEvents(), BattleEventType::Block), 0);
}

TEST(TieAgainstAGuardDieLetsTheSkillHappen)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(200, CharacterId::Knight, CardId::Strike);
    Battle battle(player, {EnemyId::Skeleton}, {}, 1);
    int hp = battle.GetEnemies()[0].hp;
    UseSkill(battle, 0, CardId::Strike, 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(battle.GetEnemies()[0].hp, hp - 5);
    CHECK_EQUAL(CountEvents(battle.TakeEvents(), BattleEventType::Block), 1);
}

TEST(OnlyAFasterHeroCanStopASkillAimedAtAFriend)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(200, fullTeam);
    Battle battle(player, {EnemyId::Bat, EnemyId::Bat, EnemyId::Bat}, {}, 1);
    int blocked = 0;
    for (int enemy = 0; enemy < 3; enemy++)
    {
        for (int slot = 0; slot < CountSkills(battle.GetEnemies()[enemy]); slot++)
        {
            int aim = GetSkill(battle.GetEnemies()[enemy], slot).aim;
            CHECK(battle.Meets(0, enemy, slot));
            CHECK(battle.Meets(aim, enemy, slot));
            CHECK_EQUAL(battle.Meets(4, enemy, slot), aim == 4);
            blocked += aim == 4 ? 0 : 1;
        }
    }
    CHECK(blocked > 0);
}

TEST(OnlyTheFastestHeroClashesAndTheOthersHitFreely)
{
    UseEvenDice(true);
    PlayerState player = MakeTeam(200, {CharacterId::Knight, CharacterId::Knight, CharacterId::Knight});
    for (HeroState &hero : player.heroes)
    {
        hero.skills = {{CardId::Execute, false}};
    }
    Battle battle(player, {EnemyId::Brute}, {}, 1);
    for (int hero = 0; hero < 3; hero++)
    {
        CHECK(UseSkill(battle, hero, CardId::Execute, 0));
    }
    CHECK_EQUAL(battle.GetClasher(0, 0), 0);
    battle.EndPlayerTurn();
    CHECK_EQUAL(CountEvents(battle.TakeEvents(), BattleEventType::Clash), 2);
}

TEST(AiPlansAValidSkillForEveryLivingHero)
{
    for (std::uint32_t seed = 1; seed <= 50; seed++)
    {
        PlayerState player = MakeTeam(100, fullTeam);
        player.heroes[2].hp = 0;
        Battle battle(player, {EnemyId::Slime, EnemyId::Bat, EnemyId::Skeleton}, {}, seed);
        PlanTurn(battle);
        for (int hero = 0; hero < battle.GetHeroCount(); hero++)
        {
            const PlannedSkill &plan = battle.GetPlan(hero);
            CHECK_EQUAL(battle.HasPlan(hero), hero != 2);
            CHECK(hero == 2 || battle.CanChoose(hero, plan.choice, plan.target, plan.slot));
        }
    }
}

TEST(SkillColourFollowsItsDamage)
{
    CHECK(GetSkillTone(GetCard(CardId::Strike)) == SkillTone::Physical);
    CHECK(GetSkillTone(GetCard(CardId::Fireball)) == SkillTone::Fire);
    CHECK(GetSkillTone(GetCard(CardId::PoisonArrow)) == SkillTone::Poison);
    CHECK(GetSkillTone(GetCard(CardId::SoulBolt)) == SkillTone::Magic);
    CHECK(GetSkillTone(GetCard(CardId::Defend)) == SkillTone::Guard);
}

TEST(HitTypeAndElementAddUp)
{
    CHECK_EQUAL(GetTypePercent(EnemyId::LavaSlime, HitType::Pierce, DamageType::Physical), 100);
    CHECK_EQUAL(GetTypePercent(EnemyId::LavaSlime, HitType::Slash, DamageType::Physical), 150);
    CHECK_EQUAL(GetTypePercent(EnemyId::LavaSlime, HitType::Slash, DamageType::Magic), 200);
    CHECK_EQUAL(GetTypePercent(EnemyId::LavaSlime, HitType::Slash, DamageType::Fire), 100);
    CHECK_EQUAL(GetTypePercent(EnemyId::LavaSlime, HitType::Blunt, DamageType::Physical), 50);
    CHECK_EQUAL(GetTypePercent(EnemyId::LavaSlime, HitType::Blunt, DamageType::Fire), lowestPercent);
}

TEST(HeroesHaveAWeakHitToo)
{
    PlayerState player = MakeTeam(100, fullTeam);
    Battle battle(player, {EnemyId::Slime}, {}, 1);
    CHECK_EQUAL(battle.GetHeroPercent(0, HitType::Blunt), 150);
    CHECK_EQUAL(battle.GetHeroPercent(0, HitType::Slash), 50);
    CHECK_EQUAL(battle.GetHeroPercent(0, HitType::Pierce), 100);
}

TEST(EveryHeroHasAStrongerThirdSkill)
{
    for (int i = 0; i < characterCount; i++)
    {
        const CharacterDefinition &hero = GetCharacter(static_cast<CharacterId>(i));
        int totals[baseSkillCount] = {};
        for (int skill = 0; skill < baseSkillCount; skill++)
        {
            for (const Effect &effect : GetCard(hero.skills[skill]).effects)
            {
                totals[skill] += IsHit(effect.type) || IsGuard(effect.type) ? effect.value : 0;
            }
        }
        CHECK(totals[2] > totals[0] && totals[2] > totals[1]);
    }
}
