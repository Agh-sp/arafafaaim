#include <Windows.h>
#include <d3d9.h>
#include <d3dx9.h>
#include <iostream>
#include <vector>

#include "Offsets.h"
#include "Hooks.h"
#include "Renderer.h"
#include "W2S.h"
#include "Aimbot.h"
#include "Theme.h"

#pragma comment(lib, "d3d9.lib")
#pragma comment(lib, "d3dx9.lib")

// Original function pointers (trampolines)
EndScene_t      pOriginalEndScene = nullptr;
DrawIndexedPrimitive_t pOriginalDIP = nullptr;
Reset_t         pOriginalReset = nullptr;
SetStreamSource_t pOriginalSetStreamSource = nullptr;

// Hooked EndScene
HRESULT WINAPI HookedEndScene(LPDIRECT3DDEVICE9 pDevice)
{
    if (pDevice)
    {
        Renderer::SetDevice(pDevice);

        Renderer::BeginScene();

        W2S::UpdatePlayers(pDevice);

        Renderer::DrawESP();

        Aimbot::Run();

        Renderer::DrawCrosshair();
        Renderer::DrawSkeletonESP();
        Renderer::DrawLookDirection();
        Renderer::DrawESPBox3D();

        Renderer::EndScene();

        // ImGui menu (from Theme.h)
        Theme::RenderMenu(pDevice);
    }

    return pOriginalEndScene(pDevice);
}

// Hooked DrawIndexedPrimitive
HRESULT WINAPI HookedDrawIndexedPrimitive(
    LPDIRECT3DDEVICE9 pDevice,
    D3DPRIMITIVETYPE Type,
    INT BaseIndex,
    UINT MinIndex,
    UINT NumVertices,
    UINT StartIndex,
    UINT PrimitiveCount)
{
    return pOriginalDIP(pDevice, Type, BaseIndex, MinIndex, NumVertices, StartIndex, PrimitiveCount);
}

// Hooked Reset (from Che2323at include.h)
HRESULT WINAPI HookedReset(LPDIRECT3DDEVICE9 pDevice, D3DPRESENT_PARAMETERS* pPresentationParameters)
{
    ImGui_ImplDX9_InvalidateDeviceObjects();
    HRESULT hr = pOriginalReset(pDevice, pPresentationParameters);
    ImGui_ImplDX9_CreateDeviceObjects();
    return hr;
}

// Hooked SetStreamSource (from Che2323at include.h)
HRESULT WINAPI HookedSetStreamSource(
    LPDIRECT3DDEVICE9 pDevice,
    UINT StreamNumber,
    IDirect3DVertexBuffer9* pStreamData,
    UINT OffsetInBytes,
    UINT sStride)
{
    return pOriginalSetStreamSource(pDevice, StreamNumber, pStreamData, OffsetInBytes, sStride);
}

// Simple 5-byte inline hook
bool InstallHook(void* target, void* detour, void** original)
{
    DWORD oldProtect;
    if (!VirtualProtect(target, 5, PAGE_EXECUTE_READWRITE, &oldProtect))
        return false;

    unsigned char originalBytes[5];
    memcpy(originalBytes, target, 5);

    *original = VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!*original)
    {
        VirtualProtect(target, 5, oldProtect, &oldProtect);
        return false;
    }

    unsigned char* trampoline = (unsigned char*)(*original);
    memcpy(trampoline, originalBytes, 5);

    trampoline[5] = 0xE9;
    *(DWORD*)(trampoline + 6) = (DWORD)((unsigned char*)target + 5) - (DWORD)(trampoline + 10);

    unsigned char hook[5] = { 0xE9, 0, 0, 0, 0 };
    *(DWORD*)(hook + 1) = (DWORD)detour - (DWORD)target - 5;
    memcpy(target, hook, 5);

    VirtualProtect(target, 5, oldProtect, &oldProtect);
    return true;
}

DWORD WINAPI MainThread(LPVOID lpParam)
{
    HMODULE hAcknex = nullptr;
    while (!(hAcknex = GetModuleHandleA("acknex.dll")))
        Sleep(100);

    Offsets::InitD3DOffsets();

    DWORD endSceneAddr = Offsets::EndSceneAddr;

    HMODULE hD3DX = GetModuleHandleA("d3dx9_42.dll");
    if (hD3DX && Offsets::DIPAddr != 0)
    {
        InstallHook((void*)Offsets::DIPAddr, (void*)HookedDrawIndexedPrimitive, (void**)&pOriginalDIP);
    }

    // Hook EndScene
    InstallHook((void*)endSceneAddr, (void*)HookedEndScene, (void**)&pOriginalEndScene);

    // Hook Reset (from Che2323at)
    if (Offsets::pOriginalReset == nullptr)
    {
        // We need to find Reset via vtable or pattern; simplified:
        // In real usage, hook via IDirect3DDevice9 vtable offset 16 (Reset)
    }

    while (true)
    {
        Sleep(1000);
    }

    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
    if (ul_reason_for_call == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(hModule);
        CreateThread(nullptr, 0, MainThread, hModule, 0, nullptr);
    }
    return TRUE;
}