#pragma once
#define _CRT_SECURE_NO_WARNINGS

// بازی و همه‌ی آفست‌ها/کد PEB سی‌ودوبیتی‌اند؛ بیلد x64 ساکت خراب می‌شود (baseAddr همیشه ۰ می‌ماند).
// اگر اشتباهی x64 بیلد گرفته شود، همین‌جا با پیام واضح متوقفش کن.
#ifdef _WIN64
#error "WRONG PLATFORM: build Release|Win32 (32-bit) only. x64 build cannot read the 32-bit game (offsets, PEB32 and module enumeration all fail)."
#endif

#include <Windows.h>
#include <Process.h>
#include <iostream>
#include <math.h>
#include <map>
#include <TlHelp32.h>
#include <vector>
#include <thread>
#include <chrono>
#include <array>
#include <fstream>
#include <NetCon.h>
#include <strsafe.h>
#include <random>
#include <tchar.h>
#include <string.h>
#include <wchar.h>

#include <Userenv.h>
#pragma comment(lib,"Userenv")

#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")

#include <Psapi.h>
#pragma comment(lib,"psapi")

#include <d3d9.h>
#include <d3dx9.h>
//#include "C:/Program Files (x86)/Microsoft DirectX SDK (June 2010)/Include/d3dx9.h"

#pragma comment(lib, "d3d9.lib")
#pragma comment(lib, "d3dx9.lib")

#include "ImGui/imgui.h"
#include "ImGui/imgui_internal.h"
#include "ImGui/imgui_impl_dx9.h"
#include "ImGui/imgui_impl_win32.h"