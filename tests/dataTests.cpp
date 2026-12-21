#include <algorithm>
#include "testing.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "combat/enemies/enemy.h"
#include "combat/enemies/enemyDatabase.h"
#include "events/eventDatabase.h"
#include "relics/relicDatabase.h"

TEST(EveryCardHasData)
{
    for (int i = 0; i < cardCount; i++)
    {
        const Card &card = GetCard(static_cast<CardId>(i));
        CHECK(card.id == static_cast<CardId>(i));
        CHECK(!card.name.empty());
        CHECK(!card.picture.empty());
        CHECK(!card.effects.empty());
        CHECK(card.cost == costX || (card.cost >= 0 && card.cost <= 3));
        CHECK(!DescribeEffects(card).empty());
    }
}

TEST(EveryEnemyHasData)
{
    for (int i = 0; i < enemyTypeCount; i++)
    {
        const EnemyDefinition &enemy = GetEnemyDefinition(static_cast<EnemyId>(i));
        CHECK(!enemy.name.empty());
        CHECK(enemy.maxHp > 0);
        CHECK(!enemy.moves.empty());
        bool attacks = false;
        for (const Intent &move : enemy.moves)
        {
            CHECK(move.hits >= 1);
            CHECK(!move.name.empty());
            CHECK(move.value > 0 || move.type == IntentType::Charge);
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

TEST(CharactersStartWithTenCardsAndAStarterRelic)
{
    for (int i = 0; i < characterCount; i++)
    {
        const CharacterDefinition &character = GetCharacter(static_cast<CharacterId>(i));
        CHECK_EQUAL(character.startingDeck.size(), 10u);
        CHECK(character.maxHp > 0);
        CHECK(GetRelic(character.starterRelic).starter);
    }
}

TEST(CardDescriptionShowsModifiedDamage)
{
    Statuses strong;
    strong.strength = 2;
    CHECK(DescribeEffects(GetCard(CardId::Strike)) == "Damage 3-9, Damage 2-6");
    CHECK(DescribeEffects(GetCard(CardId::Strike), strong, Statuses{}) == "Damage 4-12, Damage 2-6");
}

TEST(RewardsAreDifferentAndNeverStarterCards)
{
    std::mt19937 rng(7);
    for (int round = 0; round < 200; round++)
    {
        std::vector<CardId> rewards = RollRewards(rng, 3, CardOwner::Knight);
        CHECK_EQUAL(rewards.size(), 3u);
        CHECK(rewards[0] != rewards[1] && rewards[1] != rewards[2] && rewards[0] != rewards[2]);
        for (CardId id : rewards)
        {
            CHECK(GetCard(id).rarity != CardRarity::Starter);
        }
    }
}

TEST(RareRewardsAreLessCommonThanCommonOnes)
{
    std::mt19937 rng(11);
    int common = 0;
    int rare = 0;
    for (int round = 0; round < 1000; round++)
    {
        CardRarity rarity = GetCard(RollRewards(rng, 1, CardOwner::Knight)[0]).rarity;
        common += rarity == CardRarity::Common ? 1 : 0;
        rare += rarity == CardRarity::Rare ? 1 : 0;
    }
    CHECK(common > 500 && common < 700);
    CHECK(rare > 50 && rare < 160);
}

TEST(RolledRelicIsNeverOwnedOrStarter)
{
    std::mt19937 rng(3);
    std::vector<RelicId> owned;
    RelicId relic = RelicId::OakShield;
    while (RollRelic(rng, owned, relic, CardOwner::Knight))
    {
        CHECK(!GetRelic(relic).starter);
        CHECK(GetRelic(relic).owner == CardOwner::Neutral || GetRelic(relic).owner == CardOwner::Knight);
        CHECK(std::find(owned.begin(), owned.end(), relic) == owned.end());
        owned.push_back(relic);
    }
    CHECK(!owned.empty());
}

TEST(HeroRelicsOnlyDropForTheirOwnHero)
{
    for (int i = 0; i < characterCount; i++)
    {
        CardOwner hero = GetCharacter(static_cast<CharacterId>(i)).cardOwner;
        std::mt19937 rng(11);
        std::vector<RelicId> owned;
        RelicId relic = RelicId::OakShield;
        int heroRelics = 0;
        while (RollRelic(rng, owned, relic, hero))
        {
            CardOwner owner = GetRelic(relic).owner;
            CHECK(owner == CardOwner::Neutral || owner == hero);
            if (owner == hero)
            {
                heroRelics++;
            }
            owned.push_back(relic);
        }
        CHECK_EQUAL(heroRelics, 4);
    }
}

TEST(EachHeroOnlyGetsItsOwnCardsOrNeutralOnes)
{
    for (int i = 0; i < characterCount; i++)
    {
        const CharacterDefinition &character = GetCharacter(static_cast<CharacterId>(i));
        for (CardId card : character.startingDeck)
        {
            CHECK(GetCard(card).owner == character.cardOwner);
        }
        std::mt19937 rng(static_cast<std::uint32_t>(i + 1));
        for (int roll = 0; roll < 200; roll++)
        {
            for (CardId card : RollRewards(rng, 3, character.cardOwner))
            {
                CardOwner owner = GetCard(card).owner;
                CHECK(owner == character.cardOwner || owner == CardOwner::Neutral);
            }
        }
    }
}

TEST(RewardChoicesOfferAnAttackAndANonAttack)
{
    std::mt19937 rng(5);
    for (int i = 0; i < 100; i++)
    {
        std::vector<CardId> rewards = RollRewards(rng, 3, CardOwner::Wizard);
        CHECK_EQUAL(rewards.size(), 3u);
        CHECK(GetCard(rewards[0]).kind == CardKind::Attack);
        CHECK(GetCard(rewards[1]).kind != CardKind::Attack);
    }
}

TEST(EveryCardHasAStrongerUpgrade)
{
    for (int i = 0; i < cardCount; i++)
    {
        const Card &normal = GetCard(static_cast<CardId>(i));
        const Card &upgraded = GetCard(DeckCard{static_cast<CardId>(i), true});
        bool changed = upgraded.cost != normal.cost;
        for (int e = 0; e < static_cast<int>(normal.effects.size()); e++)
        {
            changed = changed || upgraded.effects[e].value != normal.effects[e].value;
        }
        CHECK(changed || normal.cost == 0);
    }
}
