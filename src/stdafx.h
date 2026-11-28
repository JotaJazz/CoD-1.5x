// stdafx.h : common includes and helpers shared by every source file

#pragma once

#include "targetver.h"
#define __TITLE "Call of Duty Extended"

#define WIN32_LEAN_AND_MEAN             // Exclude rarely-used stuff from Windows headers
#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <cstdint>
#include <ctime>

#include "mem_util.h"

#define QDECL __cdecl
typedef unsigned char byte;

#define DLL_EXPORT __declspec(dllexport)
