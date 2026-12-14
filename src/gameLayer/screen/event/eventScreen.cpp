#include <raylib.h>
#include "eventScreen.h"
#include "gameConfig.h"
#include "language/language.h"
#include "events/eventDatabase.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float boardWidth = 1300.0f;
const float boardHeight = 800.0f;
const float boardY = 140.0f;
const float npcFeetY = 440.0f;
const float textY = 500.0f;
const float choiceWidth = 1000.0f;
const float firstChoiceY = 570.0f;
const float choiceGap = 100.0f;

static Rectangle GetBoard()
{
    return CenteredRect(boardY, boardWidth, boardHeight);
}

static Rectangle GetChoiceButton(int index)
{
    return CenteredRect(boardY + firstChoiceY + index * choiceGap, choiceWidth, buttonHeight);
}

ScreenAction UpdateEventScreen(EventId id, int &chosenIndex)
{
    const Event &event = GetEvent(id);
    for (int i = 0; i < static_cast<int>(event.choices.size()); i++)
    {
        if (IsKeyPressed(KEY_ONE + i) || IsClicked(GetChoiceButton(i)))
        {
            chosenIndex = i;
            return ScreenAction::EventChoiceMade;
        }
    }
    return ScreenAction::None;
}

void DrawEventScreen(EventId id, const Assets &assets)
{
    const Event &event = GetEvent(id);
    Rectangle board = GetBoard();
    float centerX = screenWidth / 2.0f;

    DrawSceneBackdrop(assets, assets.lagoon, 130);
    DrawBoard(assets, board, event.name.c_str());
    DrawPortrait(assets.eventNpc, GetLoopFrame(assets.eventNpc, static_cast<float>(GetTime())), {centerX, board.y + npcFeetY}, false);
    DrawTextCenter(assets.font, event.text.c_str(), {centerX, board.y + textY}, smallText, textColor);

    for (int i = 0; i < static_cast<int>(event.choices.size()); i++)
    {
        DrawButton(assets, GetChoiceButton(i), TextFormat("%d. %s", i + 1, Tr(event.choices[i].label.c_str())), i == 0);
    }
}
