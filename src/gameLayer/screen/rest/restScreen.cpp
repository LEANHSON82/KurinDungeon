#include <raylib.h>
#include "restScreen.h"
#include "characters/characterDatabase.h"
#include "characters/heroLines.h"
#include "language/language.h"
#include "run/runRules.h"
#include "screen/hallView.h"
#include "screen/ui/style.h"

const float shoreRise = 20.0f;

static std::vector<HallChoice> GetChoices(const RunState &run)
{
    HallChoice sleep;
    sleep.name = Tr("Sleep");
    sleep.info = TextFormat(Tr("Each hero heals %d%% HP"), GetRestHeal(run));
    HallChoice train;
    train.name = Tr("Train");
    train.info = Tr("Upgrade a skill");
    return {sleep, train};
}

ScreenAction UpdateRestScreen(const RunState &run, int &selected)
{
    if (!UpdateHallChoices(GetChoices(run), selected))
    {
        return ScreenAction::None;
    }
    return selected == 0 ? ScreenAction::RestTaken : ScreenAction::UpgradeChosen;
}

static Talk GetRestTalk(CharacterId hero, int selected, bool reacting)
{
    if (reacting)
    {
        return {GetHeroLine(hero, HeroMoment::Healed), "Told you. The fire fixes everything.", Mood::Happy};
    }
    if (selected == 1)
    {
        return {"I will sleep later. Hold this log.", "Aim for the log. The LOG!", Mood::Happy};
    }
    return {GetHeroLine(hero, HeroMoment::SitByFire), "Sit, sit! The potatoes are almost done!", Mood::Normal};
}

void DrawRestScreen(const RunState &run, int selected, bool reacting, const Assets &assets)
{
    CharacterId hero = GetSpeaker(run.player);
    Talk talk = GetRestTalk(hero, selected, reacting);
    DrawHall(assets, "Choices");
    DrawHallScene(assets, assets.lagoon, assets.campfireProp, "Rest", shoreRise);
    float y = DrawHallTalk(assets, GetNpcName(NpcId::Traveler), talk.npcLine.c_str(), hallTitleY, goldColor);
    DrawHallTalk(assets, GetCharacter(hero).name.c_str(), talk.heroLine.c_str(), y, textColor);
    DrawHallChoices(assets, GetChoices(run), selected);
    DrawHallHeroes(assets, run, {}, -1);
    DrawHallButton(assets, "Choose", !reacting);
}
