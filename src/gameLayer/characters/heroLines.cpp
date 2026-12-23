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

static std::vector<std::string> GetBardLines(HeroMoment moment)
{
    switch (moment)
    {
    case HeroMoment::Hurt:
        return {"Ow!", "Off key!", "That hurt!"};
    case HeroMoment::BadlyHurt:
        return {"My strings!", "That was a terrible solo!"};
    case HeroMoment::LowHp:
        return {"The song is not over...", "One last verse..."};
    case HeroMoment::EnterShop:
        return {"Do you take songs as payment?"};
    case HeroMoment::SitByFire:
        return {"Fire, friends and a lute. Perfect."};
    case HeroMoment::Healed:
        return {"My voice is back! Any requests?"};
    case HeroMoment::FindTreasure:
        return {"Oh! This deserves a ballad!"};
    case HeroMoment::TakeTreasure:
        return {"I will write a verse about this!"};
    case HeroMoment::EnterShrine:
        return {"Even the echo sings along here."};
    case HeroMoment::Count:
        break;
    }
    return {};
}

static std::vector<std::string> GetBerserkerLines(HeroMoment moment)
{
    switch (moment)
    {
    case HeroMoment::Hurt:
        return {"Hah!", "That tickles!", "Harder!"};
    case HeroMoment::BadlyHurt:
        return {"Now I am angry!", "Good hit! My turn!"};
    case HeroMoment::LowHp:
        return {"Finally, a real fight!", "I am just warming up!"};
    case HeroMoment::EnterShop:
        return {"Got anything heavier?"};
    case HeroMoment::SitByFire:
        return {"Meat. Fire. Good."};
    case HeroMoment::Healed:
        return {"I could eat a whole boar!"};
    case HeroMoment::FindTreasure:
        return {"Stand back. I will open it with the axe."};
    case HeroMoment::TakeTreasure:
        return {"Mine! Fight me for it!"};
    case HeroMoment::EnterShrine:
        return {"I will not kneel. I will nod."};
    case HeroMoment::Count:
        break;
    }
    return {};
}

static std::vector<std::string> GetHexerLines(HeroMoment moment)
{
    switch (moment)
    {
    case HeroMoment::Hurt:
        return {"Ouch...", "How rude!", "That hurt!"};
    case HeroMoment::BadlyHurt:
        return {"You will be haunted for that!", "My lantern!"};
    case HeroMoment::LowHp:
        return {"The spirits are calling me...", "Not my turn to be a ghost..."};
    case HeroMoment::EnterShop:
        return {"Do you sell candles? Black ones?"};
    case HeroMoment::SitByFire:
        return {"The spirits like the warmth too."};
    case HeroMoment::Healed:
        return {"They kept watch while I slept."};
    case HeroMoment::FindTreasure:
        return {"Someone died for this. They told me."};
    case HeroMoment::TakeTreasure:
        return {"The old owner says you can keep it."};
    case HeroMoment::EnterShrine:
        return {"Oh, hello. You are very old."};
    case HeroMoment::Count:
        break;
    }
    return {};
}

static std::vector<std::string> GetMonkLines(HeroMoment moment)
{
    switch (moment)
    {
    case HeroMoment::Hurt:
        return {"Hm!", "I felt that!", "That hurt!"};
    case HeroMoment::BadlyHurt:
        return {"My stance broke!", "A strong fist!"};
    case HeroMoment::LowHp:
        return {"Breathe... just breathe.", "Fall seven times, stand up eight."};
    case HeroMoment::EnterShop:
        return {"I only need a pair of straps."};
    case HeroMoment::SitByFire:
        return {"A calm fire, a calm mind."};
    case HeroMoment::Healed:
        return {"Body light, fists heavy."};
    case HeroMoment::FindTreasure:
        return {"Patience. Then we open it."};
    case HeroMoment::TakeTreasure:
        return {"I will carry it with care."};
    case HeroMoment::EnterShrine:
        return {"A quiet place. I like it."};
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
    case CharacterId::Bard:
        return GetBardLines(moment);
    case CharacterId::Berserker:
        return GetBerserkerLines(moment);
    case CharacterId::Hexer:
        return GetHexerLines(moment);
    case CharacterId::Monk:
        return GetMonkLines(moment);
    case CharacterId::Count:
        break;
    }
    return {};
}

std::string GetHeroLine(CharacterId hero, HeroMoment moment)
{
    return GetHeroLines(hero, moment).front();
}
