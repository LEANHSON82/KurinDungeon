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
    case HeroMoment::EnterShop:
        return {"A real knight never haggles. Maybe once."};
    case HeroMoment::SitByFire:
        return {"Armor off. Finally!"};
    case HeroMoment::Healed:
        return {"Good as new! Who is next?"};
    case HeroMoment::FindTreasure:
        return {"A chest! Stand back, I go first!"};
    case HeroMoment::TakeTreasure:
        return {"For honor! And a little for me."};
    case HeroMoment::EnterShrine:
        return {"I bow to no one. Well... just this once."};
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
    case HeroMoment::EnterShop:
        return {"What if I just... look?"};
    case HeroMoment::SitByFire:
        return {"Dibs on the warm side!"};
    case HeroMoment::Healed:
        return {"Ten more minutes... please?"};
    case HeroMoment::FindTreasure:
        return {"Shiny! Nobody saw this, right?"};
    case HeroMoment::TakeTreasure:
        return {"Finders keepers!"};
    case HeroMoment::EnterShrine:
        return {"Do gods take arrows?"};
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
    case HeroMoment::EnterShop:
        return {"Do you sell books? No? Pity."};
    case HeroMoment::SitByFire:
        return {"Fire without a spell. How quaint."};
    case HeroMoment::Healed:
        return {"Page 42: naps fix everything."};
    case HeroMoment::FindTreasure:
        return {"Statistically, this one bites."};
    case HeroMoment::TakeTreasure:
        return {"I will study this all night!"};
    case HeroMoment::EnterShrine:
        return {"Fascinating. And a bit creepy."};
    case HeroMoment::Count:
        break;
    }
    return {};
}

static std::vector<std::string> GetDuelistLines(HeroMoment moment)
{
    switch (moment)
    {
    case HeroMoment::Hurt:
        return {"Ow!", "Lucky cut!", "That hurt!"};
    case HeroMoment::BadlyHurt:
        return {"Argh! Well struck!", "My sword arm!"};
    case HeroMoment::LowHp:
        return {"One more round... just one.", "I do not lose. Not here."};
    case HeroMoment::EnterShop:
        return {"Is that blade for sale? Asking for me."};
    case HeroMoment::SitByFire:
        return {"Even swords need a rest."};
    case HeroMoment::Healed:
        return {"My feet are light again!"};
    case HeroMoment::FindTreasure:
        return {"A chest? I will duel you for it."};
    case HeroMoment::TakeTreasure:
        return {"Winner takes all!"};
    case HeroMoment::EnterShrine:
        return {"I came to fight, not to pray."};
    case HeroMoment::Count:
        break;
    }
    return {};
}

static std::vector<std::string> GetAssassinLines(HeroMoment moment)
{
    switch (moment)
    {
    case HeroMoment::Hurt:
        return {"Tch!", "You saw me?", "That hurt!"};
    case HeroMoment::BadlyHurt:
        return {"Too slow... me!", "Not the cloak!"};
    case HeroMoment::LowHp:
        return {"Shadows... hide me.", "I will not end here."};
    case HeroMoment::EnterShop:
        return {"Good knives. Bad locks."};
    case HeroMoment::SitByFire:
        return {"Sit with your back to the wall. Trust me."};
    case HeroMoment::Healed:
        return {"Quiet hands, quiet heart."};
    case HeroMoment::FindTreasure:
        return {"No traps. I checked twice."};
    case HeroMoment::TakeTreasure:
        return {"It was never here."};
    case HeroMoment::EnterShrine:
        return {"Something here is watching. I like it."};
    case HeroMoment::Count:
        break;
    }
    return {};
}

static std::vector<std::string> GetAlchemistLines(HeroMoment moment)
{
    switch (moment)
    {
    case HeroMoment::Hurt:
        return {"Ow!", "My flasks!", "That hurt!"};
    case HeroMoment::BadlyHurt:
        return {"That one will leave a mark!", "Careful! These explode!"};
    case HeroMoment::LowHp:
        return {"I need... the green bottle...", "Is that my blood? Interesting."};
    case HeroMoment::EnterShop:
        return {"Any rare herbs? Any legal ones?"};
    case HeroMoment::SitByFire:
        return {"Nobody drink from the blue pot."};
    case HeroMoment::Healed:
        return {"A perfect dose, if I may say so."};
    case HeroMoment::FindTreasure:
        return {"Please be reagents. Please be reagents."};
    case HeroMoment::TakeTreasure:
        return {"I know just the recipe for this!"};
    case HeroMoment::EnterShrine:
        return {"Do gods react with acid?"};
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
    case CharacterId::Duelist:
        return GetDuelistLines(moment);
    case CharacterId::Assassin:
        return GetAssassinLines(moment);
    case CharacterId::Alchemist:
        return GetAlchemistLines(moment);
    case CharacterId::Count:
        break;
    }
    return {};
}

std::string GetHeroLine(CharacterId hero, HeroMoment moment)
{
    return GetHeroLines(hero, moment).front();
}
