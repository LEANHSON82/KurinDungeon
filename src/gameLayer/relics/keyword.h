#pragma once

enum class Keyword
{
    None,
    Burn,
    Poison,
    Bleed,
    Guard,
    Clash,
    Healing,
    Curse,
    Count,
};

const int keywordCount = static_cast<int>(Keyword::Count);

const char *GetKeywordName(Keyword keyword);
