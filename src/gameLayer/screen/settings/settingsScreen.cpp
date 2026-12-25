#include <algorithm>
#include <raylib.h>
#include "settingsScreen.h"
#include "gameConfig.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float boardWidth = 924.0f;
const float boardHeight = 744.0f;
const float boardY = 185.0f;
const float firstRowY = 140.0f;
const float rowGap = 110.0f;
const float labelX = 84.0f;
const float minusX = 480.0f;
const float plusX = 690.0f;
const float stepButtonWidth = 90.0f;
const float toggleWidth = 300.0f;
const float backY = 586.0f;
const float backWidth = 270.0f;
const float creditGap = 48.0f;
const float creditLine = 44.0f;
const unsigned char settingsShade = 200;
const int musicRow = 0;
const int soundRow = 1;
const int fullscreenRow = 2;
const int languageRow = 3;

static Rectangle GetBoard()
{
    return CenteredRect(boardY, boardWidth, boardHeight);
}

static float GetRowY(int row)
{
    return boardY + firstRowY + row * rowGap;
}

static Rectangle GetMinusButton(int row)
{
    return {GetBoard().x + minusX, GetRowY(row), stepButtonWidth, buttonHeight};
}

static Rectangle GetPlusButton(int row)
{
    return {GetBoard().x + plusX, GetRowY(row), stepButtonWidth, buttonHeight};
}

static Rectangle GetToggleButton(int row)
{
    return {GetBoard().x + minusX, GetRowY(row), toggleWidth, buttonHeight};
}

static Rectangle GetBackButton()
{
    return CenteredRect(boardY + backY, backWidth, buttonHeight);
}

static bool UpdateVolume(int &volume, int row)
{
    int before = volume;
    if (IsClicked(GetMinusButton(row)))
    {
        volume = std::max(0, volume - volumeStep);
    }
    if (IsClicked(GetPlusButton(row)))
    {
        volume = std::min(maxVolume, volume + volumeStep);
    }
    return volume != before;
}

ScreenAction UpdateSettingsScreen(Settings &settings)
{
    if (IsKeyPressed(KEY_ESCAPE) || IsClicked(GetBackButton()))
    {
        return ScreenAction::BackPressed;
    }

    bool changed = UpdateVolume(settings.musicVolume, musicRow);
    changed = UpdateVolume(settings.soundVolume, soundRow) || changed;
    if (IsClicked(GetToggleButton(fullscreenRow)))
    {
        settings.fullscreen = !settings.fullscreen;
        changed = true;
    }
    if (IsClicked(GetToggleButton(languageRow)))
    {
        int next = (static_cast<int>(settings.language) + 1) % languageCount;
        settings.language = static_cast<Language>(next);
        changed = true;
    }
    return changed ? ScreenAction::SettingsChanged : ScreenAction::None;
}

static void DrawVolumeRow(const Assets &assets, const char *label, int volume, int row)
{
    Rectangle minus = GetMinusButton(row);
    Rectangle plus = GetPlusButton(row);
    float centerY = minus.y + buttonHeight / 2.0f;
    float valueX = (minus.x + minus.width + plus.x) / 2.0f;

    DrawTextLeft(assets.font, label, {GetBoard().x + labelX, centerY - bigText / 2.0f}, bigText, textColor);
    DrawButton(assets, minus, "-", false);
    DrawTextCenter(assets.font, TextFormat("%d%%", volume), {valueX, centerY}, bigText, goldColor);
    DrawButton(assets, plus, "+", false);
}

void DrawSettingsScreen(const Settings &settings, const Assets &assets)
{
    Rectangle board = GetBoard();
    DrawScreenShade(settingsShade);
    DrawBoard(assets, board, "Settings");

    DrawVolumeRow(assets, "Music", settings.musicVolume, musicRow);
    DrawVolumeRow(assets, "Sound", settings.soundVolume, soundRow);

    Rectangle toggle = GetToggleButton(fullscreenRow);
    DrawTextLeft(assets.font, "Fullscreen", {board.x + labelX, toggle.y + (buttonHeight - bigText) / 2.0f}, bigText, textColor);
    DrawButton(assets, toggle, settings.fullscreen ? "On" : "Off", false);

    Rectangle language = GetToggleButton(languageRow);
    DrawTextLeft(assets.font, "Language", {board.x + labelX, language.y + (buttonHeight - bigText) / 2.0f}, bigText, textColor);
    DrawButton(assets, language, GetLanguageName(settings.language), false);

    DrawButton(assets, GetBackButton(), "Back", true);
    float creditY = board.y + board.height + creditGap;
    DrawTextOutlined(assets.font, "Original music by Marllon Silva (xDeviruchi), Leohpaz", {screenWidth / 2.0f, creditY}, smallText, peachColor);
    DrawTextOutlined(assets.font, "Sound effects: TomMusic, Leohpaz, Margaritana, Kenney, Halfwits & Failed Crits", {screenWidth / 2.0f, creditY + creditLine}, smallText, peachColor);
}
