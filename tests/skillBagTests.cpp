#include "testing.h"
#include "cards/skillBag.h"

static const std::vector<DeckCard> threeSkills{{CardId::Strike, false}, {CardId::ShieldBash, false}, {CardId::ShieldCharge, false}};

TEST(BagHoldsSixSkills)
{
    int total = 0;
    for (int slot = 0; slot < baseSkillCount; slot++)
    {
        CHECK(GetSkillCopies(slot) > 0);
        total += GetSkillCopies(slot);
    }
    CHECK_EQUAL(total, bagSize);
    CHECK_EQUAL(GetSkillCopies(baseSkillCount), 0);
}

TEST(FirstSkillComesUpMoreOftenThanTheLast)
{
    CHECK(GetSkillCopies(0) > GetSkillCopies(baseSkillCount - 1));
}

TEST(OneBagGivesEverySkillItsCopies)
{
    SkillBag bag;
    bag.Init(threeSkills, 4);
    int seen[3] = {};
    for (int i = 0; i < bagSize; i++)
    {
        for (int skill = 0; skill < 3; skill++)
        {
            seen[skill] += bag.GetOffer()[0] == threeSkills[skill] ? 1 : 0;
        }
        bag.Use(0);
        bag.Fill();
        CHECK_EQUAL(static_cast<int>(bag.GetOffer().size()), offerSize);
    }
    CHECK_EQUAL(seen[0] + seen[1] + seen[2], bagSize);
    CHECK(seen[0] >= 2);
}

TEST(SkillThatIsNotUsedStaysInTheOffer)
{
    SkillBag bag;
    bag.Init(threeSkills, 9);
    DeckCard kept = bag.GetOffer()[1];
    bag.Use(0);
    bag.Fill();
    CHECK(bag.GetOffer()[0] == kept);
}

TEST(SameSeedGivesTheSameBag)
{
    SkillBag first;
    SkillBag second;
    first.Init(threeSkills, 12);
    second.Init(threeSkills, 12);
    CHECK(first.GetOffer() == second.GetOffer());
    CHECK(first.GetLeft() == second.GetLeft());
}
