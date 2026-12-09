#include "settings.h"
#include <filesystem>
#include <fstream>
#include <raylib.h>

static std::string GetSettingsFolder()
{
    return std::string(GetApplicationDirectory()) + "saves/";
}

static std::string GetSettingsPath()
{
    return GetSettingsFolder() + "settings.txt";
}

static bool ReadValue(std::ifstream &file, const char *key, int &value)
{
    std::string word;
    file >> word >> value;
    return file && word == key;
}

static bool IsValidVolume(int volume)
{
    return volume >= 0 && volume <= maxVolume;
}

bool ReadSettings(Settings &settings, const std::string &path)
{
    std::ifstream file(path);
    if (!file)
    {
        return false;
    }

    int music = 0;
    int sound = 0;
    int fullscreen = 0;
    if (!ReadValue(file, "music", music) || !ReadValue(file, "sound", sound) || !ReadValue(file, "fullscreen", fullscreen))
    {
        return false;
    }
    if (!IsValidVolume(music) || !IsValidVolume(sound) || fullscreen < 0 || fullscreen > 1)
    {
        return false;
    }

    settings.musicVolume = music;
    settings.soundVolume = sound;
    settings.fullscreen = fullscreen == 1;

    int language = 0;
    if (ReadValue(file, "language", language) && language >= 0 && language < languageCount)
    {
        settings.language = static_cast<Language>(language);
    }
    return true;
}

bool WriteSettings(const Settings &settings, const std::string &path)
{
    std::ofstream file(path);
    if (!file)
    {
        return false;
    }

    file << "music " << settings.musicVolume << "\n";
    file << "sound " << settings.soundVolume << "\n";
    file << "fullscreen " << (settings.fullscreen ? 1 : 0) << "\n";
    file << "language " << static_cast<int>(settings.language) << "\n";
    return static_cast<bool>(file);
}

Settings LoadSettings()
{
    Settings settings;
    if (std::filesystem::exists(GetSettingsPath()) && !ReadSettings(settings, GetSettingsPath()))
    {
        TraceLog(LOG_WARNING, "Settings file %s is damaged, using defaults", GetSettingsPath().c_str());
    }
    return settings;
}

void SaveSettings(const Settings &settings)
{
    std::error_code error;
    std::filesystem::create_directories(GetSettingsFolder(), error);
    if (!WriteSettings(settings, GetSettingsPath()))
    {
        TraceLog(LOG_WARNING, "Cannot write settings file %s", GetSettingsPath().c_str());
    }
}
