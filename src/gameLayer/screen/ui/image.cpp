#include "image.h"
#include <algorithm>
#include "gameConfig.h"
#include "style.h"

const float animationFrameTime = 0.1f;
const float usualIconSize = 16.0f;
const Color shadowTint{34, 26, 32, 120};

void DrawPart(Texture2D texture, Rectangle fromImage, Rectangle toScreen, Color tint)
{
    DrawTexturePro(texture, fromImage, toScreen, {0.0f, 0.0f}, 0.0f, tint);
}

void DrawEvenIcon(Texture2D texture, Vector2 center, float scale, Color tint)
{
    DrawIcon(texture, center, scale * usualIconSize / texture.width, tint);
}

void DrawIcon(Texture2D texture, Vector2 center, float scale, Color tint)
{
    float width = texture.width * scale;
    float height = texture.height * scale;
    Rectangle whole{0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height)};
    Rectangle onScreen{center.x - width / 2.0f, center.y - height / 2.0f, width, height};
    DrawPart(texture, whole, onScreen, tint);
}

void DrawLayer(Texture2D texture, float bottom)
{
    if (texture.id == 0)
    {
        return;
    }
    float width = texture.width * worldScale;
    float height = texture.height * worldScale;
    Rectangle whole{0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height)};
    Rectangle onScreen{(screenWidth - width) / 2.0f, bottom - height, width, height};
    DrawPart(texture, whole, onScreen, WHITE);
}

void DrawScene(const Scene &scene)
{
    DrawLayer(scene.backdrop, screenHeight);
    DrawLayer(scene.ground, screenHeight);
}

static void DrawFrame(Texture2D texture, int frame, Vector2 feet, float scale, bool flip, Color tint)
{
    float frameSize = static_cast<float>(texture.height);
    Rectangle fromImage{frame * frameSize, 0.0f, flip ? -frameSize : frameSize, frameSize};
    float size = frameSize * scale;
    Rectangle toScreen{feet.x - size / 2.0f, feet.y - size * feetPart, size, size};
    DrawPart(texture, fromImage, toScreen, tint);
}

void DrawSprite(const SpriteSheet &sheet, int frame, Vector2 feet, bool flip, Color tint)
{
    DrawFrame(sheet.shadow, frame, feet, sheet.scale, flip, shadowTint);
    DrawFrame(sheet.texture, frame, feet, sheet.scale, flip, tint);
}

static void DrawTiled(Texture2D texture, Rectangle fromImage, Rectangle toScreen, float scale, Color tint)
{
    float tileWidth = fromImage.width * scale;
    float tileHeight = fromImage.height * scale;
    if (tileWidth <= 0.0f || tileHeight <= 0.0f)
    {
        return;
    }
    for (float y = 0.0f; y < toScreen.height; y += tileHeight)
    {
        for (float x = 0.0f; x < toScreen.width; x += tileWidth)
        {
            float width = std::min(tileWidth, toScreen.width - x);
            float height = std::min(tileHeight, toScreen.height - y);
            Rectangle from{fromImage.x, fromImage.y, width / scale, height / scale};
            DrawPart(texture, from, {toScreen.x + x, toScreen.y + y, width, height}, tint);
        }
    }
}

void DrawBox(const BoxImage &image, Rectangle box, Color tint)
{
    Rectangle part = image.part;
    float cornerWidth = image.cornerX * image.scale;
    float cornerHeight = image.cornerY * image.scale;

    float fromX[3] = {part.x, part.x + image.cornerX, part.x + part.width - image.cornerX};
    float fromWidth[3] = {image.cornerX, part.width - image.cornerX * 2, image.cornerX};
    float toX[3] = {box.x, box.x + cornerWidth, box.x + box.width - cornerWidth};
    float toWidth[3] = {cornerWidth, box.width - cornerWidth * 2, cornerWidth};

    float fromY[3] = {part.y, part.y + image.cornerY, part.y + part.height - image.cornerY};
    float fromHeight[3] = {image.cornerY, part.height - image.cornerY * 2, image.cornerY};
    float toY[3] = {box.y, box.y + cornerHeight, box.y + box.height - cornerHeight};
    float toHeight[3] = {cornerHeight, box.height - cornerHeight * 2, cornerHeight};

    for (int row = 0; row < 3; row++)
    {
        for (int column = 0; column < 3; column++)
        {
            Rectangle fromImage{fromX[column], fromY[row], fromWidth[column], fromHeight[row]};
            Rectangle toScreen{toX[column], toY[row], toWidth[column], toHeight[row]};
            DrawTiled(image.texture, fromImage, toScreen, image.scale, tint);
        }
    }
}

int GetLoopFrame(const SpriteSheet &sheet, float time)
{
    if (sheet.frameCount <= 0)
    {
        return 0;
    }
    return static_cast<int>(time / animationFrameTime) % sheet.frameCount;
}
