#pragma once
#include <cstdint>
#include <random>
#include <vector>
#include "card.h"

const int offerSize = 2;
const int bagSize = 6;
const int baseSkillCount = 3;
const int maxSkillCount = 5;

int GetSkillCopies(int index, int skillCount);

class SkillBag
{
public:
    void Init(const std::vector<DeckCard> &skills, std::uint32_t seed);
    void Fill();
    void Use(int index);

    const std::vector<DeckCard> &GetOffer() const { return offer; }
    const std::vector<DeckCard> &GetLeft() const { return left; }

private:
    void Refill();

    std::vector<DeckCard> all;
    std::vector<DeckCard> left;
    std::vector<DeckCard> offer;
    std::mt19937 rng;
};
