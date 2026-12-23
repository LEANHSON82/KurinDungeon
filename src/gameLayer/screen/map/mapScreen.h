#pragma once
#include "assets/assets.h"
#include "map/dungeonMap.h"
#include "run/runState.h"
#include "screen/screenAction.h"

struct MapScreenState
{
    float look = 0.0f;
    float camera = 0.0f;
    bool moving = false;
};

void OpenMapView(MapScreenState &view, const DungeonMap &map, int currentRoom);
ScreenAction UpdateMapScreen(MapScreenState &view, const DungeonMap &map, int currentRoom, int &chosenRoom, float deltaTime);

void DrawMapScreen(const MapScreenState &view, const RunState &run, const Assets &assets);
