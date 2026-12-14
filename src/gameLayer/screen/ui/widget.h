#pragma once
#include <raylib.h>
#include "assets/assets.h"
#include "style.h"

Rectangle CenteredRect(float y, float width, float height);
bool IsHovered(Rectangle rect);
bool IsClicked(Rectangle rect);

void DrawButton(const Assets &assets, Rectangle rect, const char *label, bool main);
void DrawSelection(const Assets &assets, Rectangle rect);
void DrawPanel(const Assets &assets, Rectangle rect);
void DrawTooltipPanel(const Assets &assets, Rectangle rect);
void DrawRowPanel(const Assets &assets, Rectangle rect);
void DrawBoardPanel(const Assets &assets, Rectangle rect);
void DrawRibbon(const Assets &assets, const char *title, Vector2 center);
void DrawBoard(const Assets &assets, Rectangle board, const char *title);
void DrawDivider(const Assets &assets, Vector2 center);
void DrawLogo(const Assets &assets, Vector2 center, float maxWidth, float maxHeight, float alpha);
void DrawOrb(const Assets &assets, Vector2 center, Texture2D fill, bool frameOnRight, float full, const char *label);
void DrawSpeech(const Assets &assets, const char *text, Vector2 tip, bool onRight);
void DrawHealthBar(const Assets &assets, Vector2 center, float width, int hp, int maxHp);

Rectangle GetPageButton(float y, int index);
bool UpdatePageButtons(float y, int &page, int pageCount);
void DrawPageButtons(const Assets &assets, float y, int page, int pageCount, const char *backLabel);

void DrawScreenShade(unsigned char alpha);
void DrawSceneBackdrop(const Assets &assets, const Scene &scene, unsigned char shade, const char *title = nullptr, float titleY = headerY);
