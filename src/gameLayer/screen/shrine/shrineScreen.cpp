#include <raylib.h>
#include "shrineScreen.h"
#include "characters/characterDatabase.h"
#include "characters/heroLines.h"
#include "language/language.h"
#include "run/runRules.h"
#include "screen/hallView.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"

const Rectangle giftRect{1170.0f, 459.0f, 714.0f, 318.0f};
const float shrineTextRow = 520.0f;

static std::vector<HallChoice> GetChoices(const RunState &run)
{
    HallChoice blood;
    blood.name = Tr("Offer blood");
    blood.info = TextFormat(Tr("Lose %d HP, get the gift below"), shrineHpCost);
    blood.open = CanOfferBlood(run);
    blood.note = blood.open ? "" : Tr("not enough HP");
    HallChoice leave;
    leave.name = Tr("Walk away");
    leave.info = Tr("Nothing happens");
    return {blood, leave};
}

ScreenAction UpdateShrineScreen(const RunState &run, int &selected)
{
    if (!UpdateHallChoices(GetChoices(run), selected))
    {
        return ScreenAction::None;
    }
    return selected == 0 ? ScreenAction::BloodOffered : ScreenAction::ShrineLeft;
}

static Talk GetShrineTalk(const RunState &run, int selected, bool reacting)
{
    if (reacting)
    {
        return {"Ouch! There, take it!", Mood::Hit, "The gods are pleased!", Mood::Happy};
    }
    if (selected == 1)
    {
        return {"Maybe not today.", Mood::Normal, "They will be sad...", Mood::Sad};
    }
    return {GetHeroLine(GetSpeaker(run.player), HeroMoment::EnterShrine), Mood::Normal, "What will you offer?", Mood::Normal};
}

void DrawShrineScreen(const RunState &run, int selected, bool reacting, const Assets &assets)
{
    Talk talk = GetShrineTalk(run, selected, reacting);
    std::vector<HallChoice> choices = GetChoices(run);
    DrawHall(assets, "Choices");
    DrawHallScene(assets, assets.duskField, assets.shrineProp, assets.npcFaces[static_cast<int>(NpcId::Maiden)], talk.npcMood, "Shrine");
    float y = DrawTextLinesLeft(assets.font, "The old gods take an offering and give a gift.", {hallTextLeft, shrineTextRow}, hallText, hallTextWidth, hallLine, textColor);
    y = DrawHallTalk(assets, GetNpcName(NpcId::Maiden), talk.npcLine.c_str(), y, goldColor);
    DrawHallTalk(assets, GetCharacter(GetSpeaker(run.player)).name.c_str(), talk.heroLine.c_str(), y, peachColor);
    DrawHallChoices(assets, choices, selected);
    DrawHallGift(assets, run, run.hasRewardRelic, run.rewardRelic, noRelicGold, giftRect);
    DrawHallHeroes(assets, run, {}, -1);
    DrawHallButton(assets, "Choose", !reacting && choices[selected].open);
}
