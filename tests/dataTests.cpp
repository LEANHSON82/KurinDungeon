#include "testing.h"
#include "cards/cardDatabase.h"
#include "cards/skillBag.h"
#include "characters/characterDatabase.h"
#include "combat/enemies/enemy.h"
#include "combat/enemies/enemyDatabase.h"
#include "events/eventDatabase.h"
#include "relics/relicDatabase.h"

TEST(EveryCardHasDataAndAStrongerUpgrade)
{
    for (int i = 0; i < cardCount; i++)
    {
        const Card &card = GetCard(static_cast<CardId>(i));
        const Card &upgraded = GetCard(DeckCard{card.id, true});
        CHECK(card.id == static_cast<CardId>(i));
        CHECK(!card.name.empty() && !card.picture.empty() && !card.effects.empty());
        CHECK(!DescribeEffects(card).empty());
        CHECK(GetCardPrice(card.id) > 0);
        bool stronger = false;
        for (std::size_t e = 0; e < card.effects.size(); e++)
        {
            stronger = stronger || upgraded.effects[e].value > card.effects[e].value;
        }
        CHECK(stronger);
        CHECK(upgraded.upgraded);
    }
}

TEST(EveryHeroHasOneGuardThreeSkillsAndThreeSpecials)
{
    for (int i = 0; i < characterCount; i++)
    {
        const CharacterDefinition &hero = GetCharacter(static_cast<CharacterId>(i));
        CHECK(hero.maxHp > 0);
        CHECK(hero.speedLow <= hero.speedHigh);
        CHECK(GetCard(hero.guard).kind == CardKind::Guard);
        CHECK(GetCard(hero.guard).owner == hero.cardOwner);
        CHECK_EQUAL(static_cast<int>(hero.skills.size()), baseSkillCount);
        for (CardId skill : hero.skills)
        {
            CHECK(GetCard(skill).owner == hero.cardOwner);
            CHECK(GetCard(skill).tier == 0);
        }
        std::vector<CardId> specials = GetSpecialSkills(hero.cardOwner);
        CHECK_EQUAL(static_cast<int>(specials.size()), highestTier);
        for (int tier = 1; tier <= highestTier; tier++)
        {
            const Card &special = GetCard(specials[tier - 1]);
            bool canMake = false;
            for (CardId skill : hero.skills)
            {
                canMake = canMake || GetCard(skill).damage == special.need;
            }
            CHECK_EQUAL(special.tier, tier);
            CHECK(special.kind == CardKind::Attack);
            CHECK(canMake);
        }
        CHECK(!hero.passiveName.empty() && !hero.passiveText.empty() && !hero.role.empty());
    }
}

TEST(NoTwoHeroesShareAPassiveOrARole)
{
    for (int i = 0; i < characterCount; i++)
    {
        for (int other = 0; other < i; other++)
        {
            const CharacterDefinition &a = GetCharacter(static_cast<CharacterId>(i));
            const CharacterDefinition &b = GetCharacter(static_cast<CharacterId>(other));
            CHECK(a.passiveName != b.passiveName);
            CHECK(a.role != b.role);
            CHECK(a.folder != b.folder);
        }
    }
}

TEST(EveryEnemyHasData)
{
    for (int i = 0; i < enemyTypeCount; i++)
    {
        const EnemyDefinition &enemy = GetEnemyDefinition(static_cast<EnemyId>(i));
        CHECK(!enemy.name.empty());
        CHECK(enemy.maxHp > 0 && enemy.skills > 0);
        CHECK(enemy.speedLow <= enemy.speedHigh);
        bool attacks = false;
        for (const Intent &move : enemy.moves)
        {
            CHECK(move.hits >= 1);
            CHECK(!move.name.empty());
            CHECK(move.value > 0 || move.type == IntentType::Charge);
            CHECK(GetDieBase(move) > 0);
            attacks = attacks || IsAttack(move.type);
        }
        CHECK(attacks);
    }
}

TEST(EveryRelicAndEventHasData)
{
    for (int i = 0; i < relicCount; i++)
    {
        const Relic &relic = GetRelic(static_cast<RelicId>(i));
        CHECK(!relic.name.empty());
        CHECK(relic.trigger == RelicTrigger::Passive || relic.effect.value > 0);
        CHECK(!DescribeRelic(relic).empty());
    }
    for (int i = 0; i < eventCount; i++)
    {
        const Event &event = GetEvent(static_cast<EventId>(i));
        CHECK(!event.name.empty());
        CHECK(event.choices.size() >= 2);
    }
}

TEST(CardDescriptionShowsTheRealDice)
{
    Statuses strong;
    strong.strength = 2;
    std::string plain = DescribeEffects(GetCard(CardId::Meteor));
    std::string raised = DescribeEffects(GetCard(CardId::Meteor), strong, Statuses{});
    CHECK(plain.find("14-42") != std::string::npos);
    CHECK(raised.find("15-45") != std::string::npos);
}
