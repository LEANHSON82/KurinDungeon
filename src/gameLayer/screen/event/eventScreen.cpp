#include <raylib.h>
#include "eventScreen.h"
#include "gameConfig.h"
#include "language/language.h"
#include "events/eventDatabase.h"
#include "run/runRules.h"
#include "screen/cardView.h"
#include "screen/relicView.h"
#include "screen/stage.h"
#include "screen/ui/style.h"
#include "screen/ui/widget.h"

const Vector2 giftCenter{960.0f, 490.0f};

ScreenAction UpdateEventScreen(const EventScreenState &state, const RunState &run, int &chosenIndex)
{
    if (state.chosen != -1)
    {
        bool done = IsKeyPressed(KEY_ENTER) || IsClicked(GetShortAnswerButton(0, 1));
        return done ? ScreenAction::EventLeft : ScreenAction::None;
    }

    int count = static_cast<int>(GetEvent(run.event).choices.size());
    for (int i = 0; i < count; i++)
    {
        if (CanChooseEvent(run, i) && (IsKeyPressed(KEY_ONE + i) || IsClicked(GetAnswerButton(i, count))))
        {
            chosenIndex = i;
            return ScreenAction::EventChoiceMade;
        }
    }
    return ScreenAction::None;
}

static void DrawChoices(const RunState &run, const Assets &assets)
{
    const Event &event = GetEvent(run.event);
    int count = static_cast<int>(event.choices.size());
    for (int i = 0; i < count; i++)
    {
        Rectangle button = GetAnswerButton(i, count);
        const char *label = TextFormat("%d. %s", i + 1, Tr(event.choices[i].label.c_str()));
        if (CanChooseEvent(run, i))
        {
            DrawButton(assets, button, label, i == 0);
        }
        else
        {
            DrawLockedButton(assets, button, TextFormat("%s (%s)", label, Tr(GetEventBlock(run, i))));
        }
    }
}

static void DrawGift(const EventScreenState &state, const RunState &run, const Assets &assets)
{
    if (state.gotRelic)
    {
        DrawGiftStone(assets);
        DrawRelicGift(assets, run.relics.back(), giftCenter);
    }
    else if (state.gotCard)
    {
        DrawCardGift(assets, run.player.masterDeck.back());
    }
}

void DrawEventScreen(const EventScreenState &state, const RunState &run, const Assets &assets)
{
    const Event &event = GetEvent(run.event);
    const Scene &scene = GetEventScene(assets, event.id);
    DrawStageScene(scene);
    if (!state.gotRelic && !state.gotCard)
    {
        DrawProp(GetEventProp(assets, event.id), scene.propDrop);
    }
    DrawStageBar(assets.screenPlants);
    DrawFireflies(assets);
    DrawRibbon(assets, event.name.c_str(), {screenWidth / 2.0f, headerY});
    DrawRunStatus(assets, run);

    if (state.chosen == -1)
    {
        DrawStageText(assets, event.text.c_str());
        DrawTalk(assets, run.player, event.npc, event.talk);
        DrawChoices(run, assets);
        return;
    }

    const EventChoice &choice = event.choices[state.chosen];
    DrawStageText(assets, choice.label.c_str());
    DrawGift(state, run, assets);
    DrawTalk(assets, run.player, event.npc, state.lucky ? choice.talk : choice.loseTalk);
    DrawButton(assets, GetShortAnswerButton(0, 1), "Continue", true);
}
