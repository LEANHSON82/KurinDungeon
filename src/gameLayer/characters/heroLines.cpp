#include "heroLines.h"

static std::vector<std::string> GetKnightLines(HeroMoment moment)
{
    switch (moment)
    {
    case HeroMoment::Hurt:
        return {"Hey, I just polished that!", "Is that your best?", "My shield arm is still fine!"};
    case HeroMoment::BadlyHurt:
        return {"Oof... that one counts.", "There goes my armor!"};
    case HeroMoment::LowHp:
        return {"Behind me! I can take one more.", "Knights never sit down..."};
    case HeroMoment::EnterShop:
        return {"A real knight never haggles. Maybe once."};
    case HeroMoment::SitByFire:
        return {"Armor off. I can feel my feet again!"};
    case HeroMoment::Healed:
        return {"Good as new! Who is next?"};
    case HeroMoment::FindTreasure:
        return {"Stand back! If it bites, it bites me."};
    case HeroMoment::TakeTreasure:
        return {"For honor! And for my rent."};
    case HeroMoment::EnterShrine:
        return {"Do I kneel? The armor will not bend."};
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
        return {"Anything but the hat!", "Rude! I was aiming!", "You will pay for that. In gold."};
    case HeroMoment::BadlyHurt:
        return {"Too close, too close!", "Who let that one through?"};
    case HeroMoment::LowHp:
        return {"I want to go home now...", "Can we run now? Please?"};
    case HeroMoment::EnterShop:
        return {"Just looking! My hands are in my pockets."};
    case HeroMoment::SitByFire:
        return {"Dibs on the warm side!"};
    case HeroMoment::Healed:
        return {"Five more minutes... or ten..."};
    case HeroMoment::FindTreasure:
        return {"Shiny! Nobody saw this, right?"};
    case HeroMoment::TakeTreasure:
        return {"Finders keepers!"};
    case HeroMoment::EnterShrine:
        return {"If I take one coin, will they notice?"};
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
        return {"This robe is hand wash only!", "Excuse me, I was reading!", "Noted. It hurts."};
    case HeroMoment::BadlyHurt:
        return {"The book said you were nice!", "Stars... why are there stars?"};
    case HeroMoment::LowHp:
        return {"I skipped this chapter...", "Someone hold my book. Please."};
    case HeroMoment::EnterShop:
        return {"Any books? No? Then what do you sell?"};
    case HeroMoment::SitByFire:
        return {"Fire without a spell. How quaint!"};
    case HeroMoment::Healed:
        return {"Page 42: naps fix everything."};
    case HeroMoment::FindTreasure:
        return {"Six chests in ten bite. Just saying."};
    case HeroMoment::TakeTreasure:
        return {"I will not sleep until I know what it does!"};
    case HeroMoment::EnterShrine:
        return {"Older than any book I own. Wow."};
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
        return {"Luck. Nothing more.", "You hit like a beginner.", "Do that again. I dare you."};
    case HeroMoment::BadlyHurt:
        return {"Well struck. I mean it.", "Tch. My sword arm."};
    case HeroMoment::LowHp:
        return {"One more round. Just one.", "If I can stand, I have not lost."};
    case HeroMoment::EnterShop:
        return {"That blade on the wall. How much?"};
    case HeroMoment::SitByFire:
        return {"Wake me if someone wants a duel."};
    case HeroMoment::Healed:
        return {"My feet are light again. Good."};
    case HeroMoment::FindTreasure:
        return {"No guard? How disappointing."};
    case HeroMoment::TakeTreasure:
        return {"Won fairly. More or less."};
    case HeroMoment::EnterShrine:
        return {"I ask gods for nothing. I practise."};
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
        return {"Hm. You can see me.", "I will remember your face.", "Not the tail... the cloak."};
    case HeroMoment::BadlyHurt:
        return {"Too slow. Me, I mean.", "Eight lives left."};
    case HeroMoment::LowHp:
        return {"Do not look at me. Look at them.", "Shadows... a little closer."};
    case HeroMoment::EnterShop:
        return {"Good knives. Terrible locks."};
    case HeroMoment::SitByFire:
        return {"Backs to the wall. Then we sleep."};
    case HeroMoment::Healed:
        return {"I was not asleep. I was listening."};
    case HeroMoment::FindTreasure:
        return {"Two traps. Now there are none."};
    case HeroMoment::TakeTreasure:
        return {"What chest? I saw no chest."};
    case HeroMoment::EnterShrine:
        return {"Something is watching. I like it."};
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
        return {"That bottle has no label!", "Ooh, what a pretty bruise.", "The flasks! Mind the flasks!"};
    case HeroMoment::BadlyHurt:
        return {"Oh no. The green one leaks.", "Is that my blood? Fascinating!"};
    case HeroMoment::LowHp:
        return {"Drink the blue... or the red...", "Somebody take notes..."};
    case HeroMoment::EnterShop:
        return {"Any rare herbs? Any legal ones?"};
    case HeroMoment::SitByFire:
        return {"Do not eat from the blue pot. Trust me."};
    case HeroMoment::Healed:
        return {"See? Only one of my ears is ringing!"};
    case HeroMoment::FindTreasure:
        return {"Please be mushrooms. Please be mushrooms."};
    case HeroMoment::TakeTreasure:
        return {"I know exactly what to pour on this!"};
    case HeroMoment::EnterShrine:
        return {"Would it mind if I took a sample?"};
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
        return {"Hey, you cut off my chorus!", "Ow! That was an F sharp.", "Everyone is a critic."};
    case HeroMoment::BadlyHurt:
        return {"My strings! They are not cheap!", "Worst audience of my life!"};
    case HeroMoment::LowHp:
        return {"No encore... one minute...", "This is not my last song..."};
    case HeroMoment::EnterShop:
        return {"I pay in songs. No? Two songs?"};
    case HeroMoment::SitByFire:
        return {"Fire, friends and a lute. Any requests?"};
    case HeroMoment::Healed:
        return {"My voice is back! Sorry, everyone."};
    case HeroMoment::FindTreasure:
        return {"Wait, this needs a drum roll!"};
    case HeroMoment::TakeTreasure:
        return {"That is a whole new verse!"};
    case HeroMoment::EnterShrine:
        return {"Oh, the echo in here! La la la!"};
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
        return {"Ha! That tickles!", "Put your back into it!", "Again! Harder!"};
    case HeroMoment::BadlyHurt:
        return {"Now you have made me angry!", "Good one! My turn!"};
    case HeroMoment::LowHp:
        return {"Finally, a real fight!", "Sit down? I am only warming up!"};
    case HeroMoment::EnterShop:
        return {"Got a bigger axe? No, bigger."};
    case HeroMoment::SitByFire:
        return {"Meat. Fire. Shh."};
    case HeroMoment::Healed:
        return {"I could eat a whole boar! Is there boar?"};
    case HeroMoment::FindTreasure:
        return {"Key? I have an axe."};
    case HeroMoment::TakeTreasure:
        return {"Mine! Unless you want to wrestle for it!"};
    case HeroMoment::EnterShrine:
        return {"I do not kneel. I can nod."};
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
        return {"How rude. They all saw that.", "Now you will have bad dreams.", "Grandmother did not like that."};
    case HeroMoment::BadlyHurt:
        return {"Somebody lives in that lantern!", "It is so cold all of a sudden..."};
    case HeroMoment::LowHp:
        return {"They are saving me a seat...", "Not yet, Grandmother. Not yet."};
    case HeroMoment::EnterShop:
        return {"One black candle, please. For a friend."};
    case HeroMoment::SitByFire:
        return {"Leave a space. They get cold too."};
    case HeroMoment::Healed:
        return {"They sang to me all night. So sweet."};
    case HeroMoment::FindTreasure:
        return {"Its owner is right behind you."};
    case HeroMoment::TakeTreasure:
        return {"He says you may keep it. He is crying."};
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
        return {"Good. Now I am awake.", "My master hits harder.", "A leaf falls. So what?"};
    case HeroMoment::BadlyHurt:
        return {"My stance! That is rare.", "I will feel that at breakfast."};
    case HeroMoment::LowHp:
        return {"Breathe in... ow... breathe out...", "Fall seven times, stand up eight."};
    case HeroMoment::EnterShop:
        return {"Do you have dumplings?"};
    case HeroMoment::SitByFire:
        return {"Quiet. The soup is thinking."};
    case HeroMoment::Healed:
        return {"Body light. Stomach empty."};
    case HeroMoment::FindTreasure:
        return {"Patience opens every lock. So does a kick."};
    case HeroMoment::TakeTreasure:
        return {"I hoped it was food."};
    case HeroMoment::EnterShrine:
        return {"A good place to do nothing."};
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
