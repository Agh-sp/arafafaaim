#pragma once
#include <Windows.h>
#include <d3d9.h>
#include <d3dx9.h>
#include <iostream>
#include <string>
#include <vector>
#include <mmsystem.h>

#pragma comment(lib, "winmm.lib")

// ImGui includes
#include "ImGui/imgui.h"
#include "ImGui/imgui_internal.h"
#include "ImGui/imgui_impl_dx9.h"
#include "ImGui/imgui_impl_win32.h"

#pragma comment(lib, "ImGui/imgui.lib")

// ========== Colors (from Che2323at Theme.h) ==========
extern ImVec4 esprenk;      // Zula ESP color
extern ImVec4 esprenkg;     // Gladio ESP color
extern ImVec4 skeletonrenk; // Zula skeleton
extern ImVec4 skeletonrenkg;// Gladio skeleton
extern ImVec4 esplinerenk;  // Zula line
extern ImVec4 esplinerenkg; // Gladio line

// ========== Feature flags ==========
extern bool EspBox2D;
extern bool espskeleton;
extern bool espline;
extern bool espdistance;
extern bool lookdirection;
extern bool EspAntenna;
extern bool bombesp;
extern bool radar;
extern bool Aimbot;
extern bool Zula;
extern bool Gladyo;

// ========== Aimbot settings ==========
extern int aimbone;         // 0=Head, 1=Chest, 2=Legs
extern float aimfov;
extern float aimsmooth;
extern int selectedItem;    // aim key index
extern const char* aimkey[];
extern const char* bones[];

// ========== Hotkey system (from Che2323at Theme.h) ==========
struct FeatureHotkey {
    bool* featurePtr;
    bool waitingForKey;
    int key;
};

extern FeatureHotkey hotkeysTab4[];
void HandleHotkeysTab4();

// ========== Theme ==========
void Tema();
void RenderMenu(LPDIRECT3DDEVICE9 pDevice);