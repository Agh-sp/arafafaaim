#pragma once
#include <Windows.h>
#include <d3d9.h>
#include <d3dx9.h>
#include "W2S.h"

class Renderer
{
public:
    static void SetDevice(LPDIRECT3DDEVICE9 pDevice);
    static LPDIRECT3DDEVICE9 GetDevice();

    static void BeginScene();
    static void EndScene();
    static void DrawESP();
    static void DrawCrosshair();
    static void DrawSkeletonESP();
    static void DrawLookDirection();
    static void DrawESPBox3D();
    static void DrawBox(int x, int y, int w, int h, D3DCOLOR color);
    static void DrawLine(float x1, float y1, float x2, float y2, D3DCOLOR color);

private:
    static LPDIRECT3DDEVICE9 s_pDevice;
    static LPD3DXLINE        s_pLine;
};