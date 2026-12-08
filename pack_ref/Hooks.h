#pragma once
#include <Windows.h>
#include <d3d9.h>

// Forward declarations used by dllmain.cpp
typedef HRESULT(WINAPI* EndScene_t)(LPDIRECT3DDEVICE9);
typedef HRESULT(WINAPI* DrawIndexedPrimitive_t)(LPDIRECT3DDEVICE9, D3DPRIMITIVETYPE, INT, UINT, UINT, UINT);
typedef HRESULT(WINAPI* Reset_t)(LPDIRECT3DDEVICE9, D3DPRESENT_PARAMETERS*);
typedef HRESULT(WINAPI* SetStreamSource_t)(LPDIRECT3DDEVICE9, UINT, IDirect3DVertexBuffer9*, UINT, UINT);

extern EndScene_t      pOriginalEndScene;
extern DrawIndexedPrimitive_t pOriginalDIP;
extern Reset_t         pOriginalReset;
extern SetStreamSource_t pOriginalSetStreamSource;

HRESULT WINAPI HookedEndScene(LPDIRECT3DDEVICE9 pDevice);
HRESULT WINAPI HookedDrawIndexedPrimitive(
    LPDIRECT3DDEVICE9 pDevice,
    D3DPRIMITIVETYPE Type,
    INT BaseIndex,
    UINT MinIndex,
    UINT NumVertices,
    UINT StartIndex,
    UINT PrimitiveCount);
HRESULT WINAPI HookedReset(LPDIRECT3DDEVICE9 pDevice, D3DPRESENT_PARAMETERS* pPresentationParameters);
HRESULT WINAPI HookedSetStreamSource(LPDIRECT3DDEVICE9 pDevice, UINT StreamNumber, IDirect3DVertexBuffer9* pStreamData, UINT OffsetInBytes, UINT sStride);

bool InstallHook(void* target, void* detour, void** original);