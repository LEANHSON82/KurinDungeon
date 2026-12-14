#pragma once
#include <random>
#include <string>
#include "event.h"

void LoadEvents(const std::string &folder);
const Event &GetEvent(EventId id);

EventId RollEvent(std::mt19937 &rng);
