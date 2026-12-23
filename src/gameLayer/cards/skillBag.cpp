#include "skillBag.h"
#include <algorithm>

int GetSkillCopies(int slot)
{
    const int copies[baseSkillCount] = {3, 2, 1};
    return slot >= 0 && slot < baseSkillCount ? copies[slot] : 0;
}

void SkillBag::Init(const std::vector<DeckCard> &skills, std::uint32_t seed)
{
    rng.seed(seed);
    all.clear();
    left.clear();
    offer.clear();
    int count = static_cast<int>(skills.size());
    for (int i = 0; i < count; i++)
    {
        for (int copy = 0; copy < GetSkillCopies(i); copy++)
        {
            all.push_back(skills[i]);
        }
    }
    Fill();
}

void SkillBag::Refill()
{
    left = all;
    for (const DeckCard &held : offer)
    {
        std::vector<DeckCard>::iterator found = std::find(left.begin(), left.end(), held);
        if (found != left.end())
        {
            left.erase(found);
        }
    }
    std::shuffle(left.begin(), left.end(), rng);
}

void SkillBag::Fill()
{
    while (!all.empty() && static_cast<int>(offer.size()) < offerSize)
    {
        if (left.empty())
        {
            Refill();
        }
        offer.push_back(left.back());
        left.pop_back();
    }
}

void SkillBag::Use(int index)
{
    if (index >= 0 && index < static_cast<int>(offer.size()))
    {
        offer.erase(offer.begin() + index);
    }
}
