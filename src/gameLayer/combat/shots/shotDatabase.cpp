#include "shotDatabase.h"
#include <vector>
#include "data/shotLoader.h"

static std::vector<Shot> shots;

void LoadShots(const std::string &folder)
{
    shots = ReadShots(folder + "shots.json");
}

const Shot &GetShot(ShotId id)
{
    return shots[static_cast<int>(id)];
}
