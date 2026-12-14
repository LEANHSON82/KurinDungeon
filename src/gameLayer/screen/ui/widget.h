#pragma once
#include <raylib.h>
#include "assets/assets.h"
#include "style.h"

Rectangle CenteredRect(float y, float width, float height);
void SetHoverEnabled(bool enabled);
bool IsHovered(Rectangle rect);
bool IsClicked(Rectangle rect);
float UpdateHover(const Assets &assets, Rectangle rect);
float MoveToward(float value, float goal, float step);

void DrawButton(const Assets &assets, Rectangle rect, const char *label, bool main);
void DrawStoneButton(const Assets &assets, Rectangle rect, const char *label);
void DrawLockedButton(const Assets &assets, Rectangle rect, const char *label);
void DrawCornerIcon(const Assets &assets, Rectangle rect, Texture2D icon, const char *label);
void DrawSelection(const Assets &assets, Rectangle rect);
void DrawPanel(const Assets &assets, Rectangle rect);
void DrawTooltipPanel(const Assets &assets, Rectangle rect);
void DrawRibbon(const Assets &assets, const char *title, Vector2 center);
void DrawBoard(const Assets &assets, Rectangle board, const char *title);
void DrawPlants(Texture2D plants);
void DrawFireflies(const Assets &assets);
void DrawIntentIcon(const Assets &assets, Texture2D icon, const char *text, Vector2 center);
void DrawLogo(const Assets &assets, Vector2 center, float maxWidth, float maxHeight, float alpha);
void DrawSpeech(const Assets &assets, const char *english, Vector2 tip, bool onRight);

Rectangle GetPageButton(float y, int index);
bool UpdatePageButtons(float y, int &page, int pageCount);
void DrawPageButtons(const Assets &assets, float y, int page, int pageCount, const char *backLabel);

void DrawScreenShade(unsigned char alpha);
void DrawSceneBackdrop(const Assets &assets, const Scene &scene, unsigned char shade, const char *title = nullptr, float titleY = headerY);
