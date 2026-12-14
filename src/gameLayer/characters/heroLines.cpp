#include "heroLines.h"

static std::vector<std::string> GetKnightLines(HeroMoment moment)
{
    switch (moment)
    {
    case HeroMoment::Hurt:
        return {"Ow!", "Just a scratch!", "That hurt!"};
    case HeroMoment::BadlyHurt:
        return {"Argh! So strong!", "My armor!"};
    case HeroMoment::LowHp:
        return {"I can still stand...", "Not yet... not yet!"};
    case HeroMoment::Count:
        break;
    }
    return {};
}

static std::vector<std::string> GetArcherLines(HeroMoment moment)
{
    switch (moment)
    {
    case HeroMoment::Hurt:
        return {"Ow!", "Hey! Not the hat!", "That hurt!"};
    case HeroMoment::BadlyHurt:
        return {"Ouch! Too close!", "I did not see that!"};
    case HeroMoment::LowHp:
        return {"This is getting bad...", "I need some distance!"};
    case HeroMoment::Count:
        break;
    }
    return {};
}

static std::vector<std::string> GetWizardLines(HeroMoment moment)
{
    switch (moment)
    {
    case HeroMoment::Hurt:
        return {"Ow!", "My robe!", "That hurt!"};
    case HeroMoment::BadlyHurt:
        return {"Eek! That was not in the book!", "My head is spinning!"};
    case HeroMoment::LowHp:
        return {"I should have studied more...", "Someone help..."};
    case HeroMoment::Count:
        break;
    }
    return {};
}

std::vector<std::string> GetHeroLines(CharacterId hero, HeroMoment moment)
{
    switch (hero)
    {
    case CharacterId::Knight:
        return GetKnightLines(moment);
    case CharacterId::Archer:
        return GetArcherLines(moment);
    case CharacterId::Wizard:
        return GetWizardLines(moment);
    default:
        return {};
    }
}
