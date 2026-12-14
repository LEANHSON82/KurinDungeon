#include <algorithm>
#include <raylib.h>
#include "logoScreen.h"
#include "gameConfig.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"

const float logoTime = 3.0f;
const float splashScale = 10.0f;
const float fadeInTime = 0.65f;
const float fadeOutTime = 0.35f;

ScreenAction UpdateLogoScreen(LogoScreenState &state, float deltaTime)
{
    state.elapsed += deltaTime;
    if (state.elapsed >= logoTime || IsKeyPressed(KEY_ENTER) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        return ScreenAction::LogoFinished;
    }

    return ScreenAction::None;
}

void DrawLogoScreen(const LogoScreenState &state, const Assets &assets)
{
    float fadeIn = std::clamp(state.elapsed / fadeInTime, 0.0f, 1.0f);
    float fadeOut = std::clamp((logoTime - state.elapsed) / fadeOutTime, 0.0f, 1.0f);
    float alpha = std::min(fadeIn, fadeOut);

    ClearBackground(shadeColor);
    DrawIcon(assets.splash, {screenWidth / 2.0f, screenHeight / 2.0f}, splashScale, Fade(WHITE, alpha));
}
