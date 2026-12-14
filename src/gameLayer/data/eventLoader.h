#pragma once
#include <string>
#include <vector>
#include "events/event.h"

std::vector<Event> ReadEvents(const std::string &path);
