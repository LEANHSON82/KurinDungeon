#pragma once
#include <string>
#include <vector>
#include "cards/card.h"

struct EmotionPage
{
    std::string name;
    CardOwner owner = CardOwner::Neutral;
    Effect effect;
};

void LoadEmotions(const std::string &folder);
int CountEmotionPages();
const EmotionPage &GetEmotionPage(int index);
std::string DescribeEmotionPage(const EmotionPage &page);
