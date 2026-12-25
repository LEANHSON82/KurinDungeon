#include "testing.h"
#include "testHelpers.h"
#include "cards/cardDatabase.h"
#include "cards/technique.h"
#include "run/runRules.h"

static int CountEffects(const Card &card, EffectType type)
{
    int count = 0;
    for (const Effect &effect : card.effects)
    {
        count += effect.type == type ? 1 : 0;
    }
    return count;
}

TEST(EveryTechniqueFitsSomeSkillAndChangesIt)
{
    for (int i = 1; i < techniqueCount; i++)
    {
        TechniqueId id = static_cast<TechniqueId>(i);
        int fits = 0;
        for (int card = 0; card < cardCount; card++)
        {
            const Card &plain = GetCard(static_cast<CardId>(card));
            if (!FitsTechnique(plain, id))
            {
                continue;
            }
            fits++;
            const Card &taught = GetCard(DeckCard{plain.id, false, id});
            CHECK(taught.id == plain.id);
            CHECK(taught.technique == id);
            CHECK(DescribeEffects(taught) != DescribeEffects(plain));
        }
        CHECK(fits > 0);
    }
}

TEST(BigBlowTurnsEveryHitIntoOneDie)
{
    const Card &plain = GetCard(CardId::Strike);
    const Card &taught = GetCard(DeckCard{CardId::Strike, false, TechniqueId::BigBlow});
    int total = 0;
    for (const Effect &effect : plain.effects)
    {
        total += effect.type == EffectType::Damage ? effect.value : 0;
    }
    CHECK_EQUAL(CountEffects(taught, EffectType::Damage), 1);
    int percent = GetTechnique(TechniqueId::BigBlow).dicePercent;
    CHECK_EQUAL(taught.effects.back().value, (total * percent + 50) / 100);
    CHECK(!FitsTechnique(GetCard(CardId::ShieldBash), TechniqueId::BigBlow));
}

TEST(WideSwingHitsEveryEnemy)
{
    UseEvenDice(true);
    PlayerState player = MakeSolo(500, CharacterId::Knight, CardId::Strike);
    for (DeckCard &skill : player.heroes[0].skills)
    {
        skill.technique = TechniqueId::WideSwing;
    }
    Battle battle(player, {EnemyId::Slime, EnemyId::Slime}, {}, 1);
    int before = battle.GetEnemies()[1].hp;
    UseSkill(battle, 0, CardId::Strike, 0);
    battle.EndPlayerTurn();
    CHECK(battle.GetEnemies()[1].hp < before);
}

TEST(ASkillTakesOnlyOneTechniqueAndKeepsItsUpgrade)
{
    RunState run;
    StartTeamRun(run, 100);
    CardId skill = run.player.heroes[0].skills[0].id;
    CHECK(UpgradeSkill(run, 0, 0));
    CHECK(TakeOffer(run, {0, skill, false, TechniqueId::Embers}));
    CHECK(run.player.heroes[0].skills[0].upgraded);
    CHECK(run.player.heroes[0].skills[0].technique == TechniqueId::Embers);
    CHECK(!TakeOffer(run, {0, skill, false, TechniqueId::Toxin}));
    CHECK(!TakeOffer(run, {0, run.player.heroes[0].guard.id, false, TechniqueId::Embers}));
    CHECK(TakeOffer(run, {0, run.player.heroes[0].guard.id, false, TechniqueId::HitBack}));
}
