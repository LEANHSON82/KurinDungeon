#pragma once
#include <raylib.h>

const float worldScale = 6.0f;
const float uiScale = 6.0f;
const float plateScale = 3.0f;
const float goldIconScale = 3.0f;

const float smallText = 40.0f;
const float bigText = 60.0f;
const float titleText = 80.0f;

const float headingText = 60.0f;
const float bannerText = 140.0f;
const float logoText = 240.0f;

const float buttonHeight = 72.0f;
const float buttonText = 46.0f;
const float headerY = 100.0f;
const float boardTitleY = 12.0f;

const Color inkColor{18, 14, 16, 255};
const Color edgeColor{62, 46, 58, 255};
const Color shadeColor{18, 14, 16, 255};
const Color textColor{251, 241, 220, 255};
const Color peachColor{234, 211, 176, 255};
const Color goldColor{236, 203, 132, 255};
const Color redColor{216, 76, 72, 255};
const Color warnColor{240, 112, 96, 255};
const Color tealColor{115, 190, 211, 255};
const Color debuffColor{223, 132, 165, 255};
const Color unplayableTint{150, 134, 142, 255};

Color GetEdgeColor(Color color);
