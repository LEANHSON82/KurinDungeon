#include "emotion.h"
#include "data/emotionLoader.h"

static std::vector<EmotionPage> pages;

void LoadEmotions(const std::string &folder)
{
    pages = ReadEmotions(folder + "emotions.json");
}

int CountEmotionPages()
{
    return static_cast<int>(pages.size());
}

const EmotionPage &GetEmotionPage(int index)
{
    return pages[index];
}

std::string DescribeEmotionPage(const EmotionPage &page)
{
    Statuses none;
    return DescribeEffect(page.effect, Target::Self, none, none);
}
