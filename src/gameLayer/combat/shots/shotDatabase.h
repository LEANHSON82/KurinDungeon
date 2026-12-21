#pragma once
#include <string>
#include "shot.h"

void LoadShots(const std::string &folder);
const Shot &GetShot(ShotId id);
