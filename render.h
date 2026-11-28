#pragma once

#include "stdafx.h"

static float vColorBlack[4] = { 0, 0, 0, 1 };
static float vColorWhite[4] = { 1, 1, 1, 1 };

typedef void(*RE_SetColor_t)(const float *rgba);
extern RE_SetColor_t RE_SetColor;

typedef void (QDECL *SCR_DrawString_t)(float x, float y, int font, float scale, float* color, const char* text, float spacing, int limit, int flags);
extern SCR_DrawString_t SCR_DrawString;
