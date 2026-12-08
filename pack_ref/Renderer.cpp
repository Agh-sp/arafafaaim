#include "Renderer.h"
#include "Theme.h"
#include <d3dx9.h>

#pragma comment(lib, "d3dx9.lib")

LPDIRECT3DDEVICE9 Renderer::s_pDevice = nullptr;
LPD3DXLINE        Renderer::s_pLine = nullptr;

void Renderer::SetDevice(LPDIRECT3DDEVICE9 pDevice)
{
    s_pDevice = pDevice;
    if (s_pDevice && !s_pLine)
    {
        D3DXCreateLine(s_pDevice, &s_pLine);
    }
}

LPDIRECT3DDEVICE9 Renderer::GetDevice()
{
    return s_pDevice;
}

void Renderer::BeginScene()
{
    if (s_pDevice)
        s_pDevice->BeginScene();
}

void Renderer::EndScene()
{
    if (s_pDevice)
        s_pDevice->EndScene();
}

void Renderer::DrawBox(int x, int y, int w, int h, D3DCOLOR color)
{
    if (!s_pLine) return;

    D3DXVECTOR2 pts[5] = {
        {(float)x, (float)y},
        {(float)(x + w), (float)y},
        {(float)(x + w), (float)(y + h)},
        {(float)x, (float)(y + h)},
        {(float)x, (float)y}
    };

    s_pLine->Begin();
    s_pLine->Draw(pts, 5, color);
    s_pLine->End();
}

void Renderer::DrawLine(float x1, float y1, float x2, float y2, D3DCOLOR color)
{
    if (!s_pLine) return;

    D3DXVECTOR2 pts[2] = { {x1, y1}, {x2, y2} };
    s_pLine->Begin();
    s_pLine->Draw(pts, 2, color);
    s_pLine->End();
}

void Renderer::DrawCrosshair()
{
    if (!s_pDevice) return;

    D3DVIEWPORT9 vp;
    s_pDevice->GetViewport(&vp);

    float cx = vp.Width / 2.0f;
    float cy = vp.Height / 2.0f;

    DrawLine(cx - 10, cy, cx + 10, cy, D3DCOLOR_XRGB(0, 255, 0));
    DrawLine(cx, cy - 10, cx, cy + 10, D3DCOLOR_XRGB(0, 255, 0));
}

void Renderer::DrawESP()
{
    DrawCrosshair();

    auto& players = W2S::GetPlayers();
    for (auto& p : players)
    {
        D3DCOLOR col = p.isZula ?
            D3DCOLOR_XRGB((int)(esprenk.x * 255), (int)(esprenk.y * 255), (int)(esprenk.z * 255)) :
            D3DCOLOR_XRGB((int)(esprenkg.x * 255), (int)(esprenkg.y * 255), (int)(esprenkg.z * 255));

        if (EspBox2D)
        {
            int boxW = 40, boxH = 80;
            int x = (int)p.screen.x - boxW / 2;
            int y = (int)p.screen.y - boxH;
            DrawBox(x, y, boxW, boxH, col);
        }

        if (espline)
        {
            D3DVIEWPORT9 vp;
            s_pDevice->GetViewport(&vp);
            DrawLine(vp.Width / 2.0f, (float)vp.Height, p.screen.x, p.screen.y, col);
        }
    }
}

void Renderer::DrawSkeletonESP()
{
    if (!espskeleton || !s_pDevice) return;

    auto& players = W2S::GetPlayers();
    // Note: Full skeleton requires bone positions from vec_for_bone (acknex.dll export).
    // This placeholder draws a simple box skeleton around screen position.
    for (auto& p : players)
    {
        D3DCOLOR col = p.isZula ?
            D3DCOLOR_XRGB((int)(skeletonrenk.x * 255), (int)(skeletonrenk.y * 255), (int)(skeletonrenk.z * 255)) :
            D3DCOLOR_XRGB((int)(skeletonrenkg.x * 255), (int)(skeletonrenkg.y * 255), (int)(skeletonrenkg.z * 255));

        float x = p.screen.x, y = p.screen.y;
        DrawLine(x - 10, y - 40, x + 10, y - 40, col);  // head width
        DrawLine(x, y - 40, x, y - 10, col);            // spine
        DrawLine(x, y - 25, x - 15, y - 15, col);       // left arm
        DrawLine(x, y - 25, x + 15, y - 15, col);       // right arm
        DrawLine(x, y - 10, x - 10, y, col);            // left leg
        DrawLine(x, y - 10, x + 10, y, col);            // right leg
    }
}

void Renderer::DrawLookDirection()
{
    if (!lookdirection || !s_pDevice) return;

    // Look direction requires view angles from entity (offset 0x3E8).
    // This is a placeholder; full implementation reads view angles per entity
    // and projects head + forward vector to screen.
}

void Renderer::DrawESPBox3D()
{
    if (!EspBox2D || !s_pDevice) return;

    // 3D box placeholder — full version uses Box3D logic from external project
    // with 8 corner points projected via WorldToScreen.
}