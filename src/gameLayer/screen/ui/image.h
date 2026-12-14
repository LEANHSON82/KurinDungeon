#pragma once
#include <raylib.h>
#include "assets/assets.h"

void DrawPart(Texture2D texture, Rectangle fromImage, Rectangle toScreen, Color tint);
void DrawIcon(Texture2D texture, Vector2 center, float scale, Color tint);
void DrawLayer(Texture2D texture, float bottom);
void DrawScene(const Scene &scene);
void DrawSprite(const SpriteSheet &sheet, int frame, Vector2 feet, bool flip, Color tint);
void DrawPortrait(const SpriteSheet &sheet, int frame, Vector2 feet, bool flip);
void DrawBar(Texture2D bar, Rectangle toScreen, Color tint);
void DrawBarDown(Texture2D bar, Vector2 topCenter, float length, float width, Color tint);
void DrawBox(const BoxImage &image, Rectangle box, Color tint);
int GetLoopFrame(const SpriteSheet &sheet, float time);
