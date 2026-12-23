#include <raylib.h>
#include "treasureScreen.h"
#include "characters/characterDatabase.h"
#include "characters/heroLines.h"
#include "screen/hallView.h"
#include "screen/ui/widget.h"

ScreenAction UpdateTreasureScreen()
{
    bool taken = IsKeyPressed(KEY_ENTER) || IsClicked(hallButton);
    return taken ? ScreenAction::TreasureTaken : ScreenAction::None;
}

static Talk GetTreasureTalk(CharacterId hero, bool reacting)
{
    if (reacting)
    {
        return {GetHeroLine(hero, HeroMoment::TakeTreasure), Mood::Happy, "Bring it back some day!", Mood::Happy};
    }
    return {GetHeroLine(hero, HeroMoment::FindTreasure), Mood::Normal, "Fine, take it... I only guarded it 300 years.", Mood::Sad};
}

void DrawTreasureScreen(const RunState &run, bool reacting, const Assets &assets)
{
    CharacterId hero = GetSpeaker(run.player);
    Talk talk = GetTreasureTalk(hero, reacting);
    DrawHall(assets, "Inside the chest");
    DrawHallScene(assets, assets.cave, assets.chestProp, assets.npcFaces[static_cast<int>(NpcId::Chest)], talk.npcMood, "Treasure");
    float y = DrawHallTalk(assets, GetNpcName(NpcId::Chest), talk.npcLine.c_str(), hallTitleY, goldColor);
    DrawHallTalk(assets, GetCharacter(hero).name.c_str(), talk.heroLine.c_str(), y, textColor);
    DrawHallGift(assets, run, run.hasRewardRelic, run.rewardRelic, noRelicGold, hallSide);
    DrawHallHeroes(assets, run, {}, -1);
    DrawHallButton(assets, run.hasRewardRelic ? "Take relic" : "Take gold", !reacting);
}
