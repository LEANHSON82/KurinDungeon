#pragma once
#include <string>
#include "language/language.h"

const int maxVolume = 100;
const int volumeStep = 10;

struct Settings
{
    int musicVolume = 50;
    int soundVolume = 80;
    bool fullscreen = false;
    Language language = Language::Vietnamese;
};

bool ReadSettings(Settings &settings, const std::string &path);
bool WriteSettings(const Settings &settings, const std::string &path);
Settings LoadSettings();
void SaveSettings(const Settings &settings);
