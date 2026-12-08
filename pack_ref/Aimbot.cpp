#include "Aimbot.h"
#include "Renderer.h"
#include "Theme.h"
#include <cmath>

float Aimbot::GetDistance(float x1, float y1, float x2, float y2)
{
    return sqrtf((y2 - y1) * (y2 - y1) + (x2 - x1) * (x2 - x1));
}

void Aimbot::Run()
{
    if (!Aimbot)
        return;

    // Aim key check
    bool keyDown = false;
    switch (selectedItem)
    {
    case 0: keyDown = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0; break;
    case 1: keyDown = (GetAsyncKeyState(VK_CAPITAL) & 0x8000) != 0; break;
    case 2: keyDown = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0; break;
    case 3: keyDown = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0; break;
    case 4: keyDown = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0; break;
    case 5: keyDown = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0; break;
    default: keyDown = (GetAsyncKeyState(VK_CAPITAL) & 0x8000) != 0; break;
    }

    if (!keyDown)
        return;

    LPDIRECT3DDEVICE9 pDevice = Renderer::GetDevice();
    if (!pDevice) return;

    D3DVIEWPORT9 vp;
    pDevice->GetViewport(&vp);

    float screenCenterX = vp.Width / 2.0f;
    float screenCenterY = vp.Height / 2.0f;

    auto& players = W2S::GetPlayers();
    if (players.empty()) return;

    int bestTarget = -1;
    float closestDist = 99999.0f;

    float radiusX = aimfov * (screenCenterX / 100.0f);
    float radiusY = aimfov * (screenCenterY / 100.0f);

    for (size_t i = 0; i < players.size(); i++)
    {
        float dist = GetDistance(players[i].screen.x, players[i].screen.y, screenCenterX, screenCenterY);

        if (players[i].screen.x >= screenCenterX - radiusX &&
            players[i].screen.x <= screenCenterX + radiusX &&
            players[i].screen.y >= screenCenterY - radiusY &&
            players[i].screen.y <= screenCenterY + radiusY)
        {
            if (dist < closestDist)
            {
                closestDist = dist;
                bestTarget = (int)i;
            }
        }
    }

    if (bestTarget != -1)
    {
        // Apply aimbone Z-offset (from Che2323at)
        float zOffset = 0.0f;
        switch (aimbone)
        {
        case 0: zOffset = 5.0f;   // Head
            break;
        case 1: zOffset = 13.0f;  // Chest/Neck
            break;
        case 2: zOffset = -21.0f; // Legs/Body
            break;
        }

        double distX = (double)players[bestTarget].screen.x - screenCenterX;
        double distY = (double)players[bestTarget].screen.y - screenCenterY;

        float smoothX = (float)(distX / aimsmooth);
        float smoothY = (float)(distY / aimsmooth);

        mouse_event(MOUSEEVENTF_MOVE, (int)smoothX, (int)smoothY, 0, 0);
    }
}