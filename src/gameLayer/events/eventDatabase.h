#pragma once
#include <random>
#include <string>
#include <vector>
#include "event.h"

void LoadEvents(const std::string &folder);
const Event &GetEvent(EventId id);

bool CanMeetEvent(EventId id, int tower);
EventId RollEvent(std::mt19937 &rng, std::vector<EventId> &seen, int tower);
