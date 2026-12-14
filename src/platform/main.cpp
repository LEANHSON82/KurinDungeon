#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <raylib.h>
#include "gameConfig.h"
#include "game.h"
#include "data/gameData.h"

static Rectangle GetViewport()
{
    float scale = std::min(GetScreenWidth() / static_cast<float>(screenWidth),
                           GetScreenHeight() / static_cast<float>(screenHeight));
    float width = screenWidth * scale;
    float height = screenHeight * scale;
    return {(GetScreenWidth() - width) / 2.0f, (GetScreenHeight() - height) / 2.0f, width, height};
}

static bool ReadSeed(int argc, char **argv, std::uint32_t &seed)
{
    for (int i = 1; i + 1 < argc; i++)
    {
        if (std::string(argv[i]) == "--seed")
        {
            seed = static_cast<std::uint32_t>(std::strtoul(argv[i + 1], nullptr, 10));
            return true;
        }
    }
    return false;
}

int main(int argc, char **argv)
{
    std::uint32_t seed = 0;
    bool hasSeed = ReadSeed(argc, argv, seed);

    if (!LoadGameData())
    {
        return 1;
    }

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(screenWidth, screenHeight, "Kurin");
    MaximizeWindow();
    InitAudioDevice();
    SetExitKey(KEY_NULL);
    SetTargetFPS(framesPerSecond);

    RenderTexture2D canvas = LoadRenderTexture(screenWidth, screenHeight);
    int canvasFilter = -1;
    {
        Game game(hasSeed, seed);
        while (!WindowShouldClose() && !game.ShouldQuit())
        {
            Rectangle viewport = GetViewport();
            float scale = viewport.width / screenWidth;
            SetMouseOffset(static_cast<int>(-viewport.x), static_cast<int>(-viewport.y));
            SetMouseScale(1.0f / scale, 1.0f / scale);

            int filter = scale >= 1.0f ? TEXTURE_FILTER_POINT : TEXTURE_FILTER_BILINEAR;
            if (filter != canvasFilter)
            {
                SetTextureFilter(canvas.texture, filter);
                canvasFilter = filter;
            }

            game.Update(std::min(GetFrameTime(), 0.1f));

            BeginTextureMode(canvas);
            ClearBackground(BLACK);
            game.Draw();
            EndTextureMode();

            BeginDrawing();
            ClearBackground(BLACK);
            Rectangle source{0.0f, 0.0f, static_cast<float>(screenWidth), -static_cast<float>(screenHeight)};
            BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
            DrawTexturePro(canvas.texture, source, viewport, {0.0f, 0.0f}, 0.0f, WHITE);
            EndBlendMode();
            EndDrawing();
        }
    }
    UnloadRenderTexture(canvas);

    CloseAudioDevice();
    CloseWindow();
    return 0;
}
