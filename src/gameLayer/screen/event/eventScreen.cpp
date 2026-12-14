#include <raylib.h>
#include "eventScreen.h"
#include "gameConfig.h"
#include "language/language.h"
#include "events/eventDatabase.h"
#include "screen/cardView.h"
#include "screen/relicView.h"
#include "screen/stage.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/widget.h"

const Vector2 propCenter{960.0f, 500.0f};
const float propScale = 12.0f;
const float giftWidth = 860.0f;
const float giftY = 280.0f;

ScreenAction UpdateEventScreen(const EventScreenState &state, EventId id, int &chosenIndex)
{
    if (state.chosen != -1)
    {
        bool done = IsKeyPressed(KEY_ENTER) || IsClicked(GetAnswerButton(0, 1));
        return done ? ScreenAction::EventLeft : ScreenAction::None;
    }

    int count = static_cast<int>(GetEvent(id).choices.size());
    for (int i = 0; i < count; i++)
    {
        if (IsKeyPressed(KEY_ONE + i) || IsClicked(GetAnswerButton(i, count)))
        {
            chosenIndex = i;
            return ScreenAction::EventChoiceMade;
        }
    }
    return ScreenAction::None;
}

static void DrawChoices(const Event &event, const Assets &assets)
{
    int count = static_cast<int>(event.choices.size());
    for (int i = 0; i < count; i++)
    {
        DrawButton(assets, GetAnswerButton(i, count), TextFormat("%d. %s", i + 1, Tr(event.choices[i].label.c_str())), i == 0);
    }
}

static void DrawGift(const EventScreenState &state, const RunState &run, const Assets &assets)
{
    Rectangle row = CenteredRect(giftY, giftWidth, rowHeight);
    if (state.gotRelic)
    {
        DrawRelicRow(assets, run.relics.back(), row);
    }
    else if (state.gotCard)
    {
        DrawCardRow(assets, run.player.masterDeck.back(), row);
    }
}

void DrawEventScreen(const EventScreenState &state, const RunState &run, const Assets &assets)
{
    const Event &event = GetEvent(run.event);
    DrawStageScene(GetEventScene(assets, event.id));
    if (!state.gotRelic && !state.gotCard)
    {
        DrawIcon(GetEventProp(assets, event.id), propCenter, propScale, WHITE);
    }
    DrawStageBar(assets);
    DrawRibbon(assets, event.name.c_str(), {screenWidth / 2.0f, headerY});

    if (state.chosen == -1)
    {
        DrawStageText(assets, event.text.c_str());
        DrawTalk(assets, run.player, event.npc, event.talk);
        DrawChoices(event, assets);
        return;
    }

    const EventChoice &choice = event.choices[state.chosen];
    DrawStageText(assets, choice.label.c_str());
    DrawGift(state, run, assets);
    DrawTalk(assets, run.player, event.npc, choice.talk);
    DrawButton(assets, GetAnswerButton(0, 1), "Continue", true);
}
