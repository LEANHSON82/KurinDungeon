#include "keyword.h"

const char *GetKeywordName(Keyword keyword)
{
    switch (keyword)
    {
    case Keyword::Burn:
        return "Burn";
    case Keyword::Poison:
        return "Poison";
    case Keyword::Bleed:
        return "Bleed";
    case Keyword::Guard:
        return "Guard";
    case Keyword::Clash:
        return "Clash";
    case Keyword::Healing:
        return "Healing";
    case Keyword::Curse:
        return "Curse";
    case Keyword::None:
    case Keyword::Count:
        break;
    }
    return "";
}
