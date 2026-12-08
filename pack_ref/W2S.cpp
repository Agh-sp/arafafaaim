#include "W2S.h"
#include "Offsets.h"
#include "Renderer.h"

#pragma comment(lib, "d3dx9.lib")

struct Vector3 { float x, y, z; };

std::vector<ScreenPlayer> W2S::s_players;

std::vector<ScreenPlayer>& W2S::GetPlayers()
{
    return s_players;
}

void W2S::UpdatePlayers(LPDIRECT3DDEVICE9 pDevice)
{
    s_players.clear();
    if (!pDevice) return;

    HMODULE hAcknex = GetModuleHandleA("acknex.dll");
    if (!hAcknex) return;

    DWORD moduleBase = (DWORD)hAcknex;

    // Read entity list pointer: acknex.dll + 0x265E6C (confirmed by UnknownCheats post)
    DWORD entityList = *(DWORD*)(moduleBase + Offsets::EntityBase);
    if (!entityList) return;

    D3DVIEWPORT9 vp;
    pDevice->GetViewport(&vp);

    D3DXMATRIX projection, view, world;
    pDevice->GetTransform(D3DTS_PROJECTION, &projection);
    pDevice->GetTransform(D3DTS_VIEW, &view);
    pDevice->GetTransform(D3DTS_WORLD, &world);

    DWORD current = entityList;
    int maxEnt = 512;
    while (current && maxEnt-- > 0)
    {
        current = *(DWORD*)(current + Offsets::EntityNext);
        if (!current) continue;

        DWORD namePtr = *(DWORD*)(current + Offsets::EntityNamePtr);
        if (!namePtr) continue;

        char name[64] = { 0 };
        memcpy(name, (void*)namePtr, sizeof(name) - 1);

        // Team check
        bool isZula = false;
        bool isGladio = false;

        const char* zulaTeams[] = { "CHAR_HALIL","CHAR_CEMAL","CHAR_AZAD","CHAR_DAYI","CHAR_TAHIR",
            "CHAR_CETIN","CHAR_OSMAN","CHAR_SAMIL","CHAR_CUMALI","CHAR_POKADIN",
            "CHAR_BAHRAM","CHAR_LEYLA","CHAR_ALMANCI" };
        const char* gladioTeams[] = { "CHAR_AZER","CHAR_PIERRE","CHAR_BOB","CHAR_AVI",
            "CHAR_EDWARD","CHAR_GEORGE","CHAR_IVAN","CHAR_JACK","CHAR_ROSA","CHAR_PABLO",
            "CHAR_MILLA","CHAR_SALAH","CHAR_XENO","CHAR_KIERA","CHAR_ASYALI" };

        for (int i = 0; i < 13; i++)
        {
            if (strstr(name, zulaTeams[i])) isZula = true;
            if (strstr(name, gladioTeams[i])) isGladio = true;
        }

        if (!isZula && !isGladio) continue;

        bool isLocal = strstr(name, "FPS_") != nullptr;
        if (isLocal) continue;

        if (!strstr(name, "CHAR_") || !strstr(name, "_MESH.MDL")) continue;

        Vector3 worldPos = *(Vector3*)(current + Offsets::EntityPos);

        // Project to screen
        D3DXVECTOR3 out;
        D3DXVECTOR3 in(worldPos.x, worldPos.y, worldPos.z);
        D3DXVec3Project(&out, &in, &vp, &projection, &view, &world);

        if (out.z < 1.0f) continue;

        ScreenPlayer sp;
        sp.pos = worldPos;
        sp.screen = D3DXVECTOR2(out.x, out.y);
        sp.visible = true;
        sp.isZula = isZula;
        s_players.push_back(sp);
    }
}