#pragma once
#include <Windows.h>
#include "Scanner.h"

namespace Offsets
{
    // === EndScene (Internal Hook) ===
    // acknex.dll + 0x3A74A | Pattern: 8B 08 8B 91 A8 ?? ?? ??
    inline DWORD EndSceneAddr = 0x3A74A;
    inline DWORD EndSceneRet = 0x3A74A + 0x8;

    // === DrawIndexedPrimitive (Internal Hook) ===
    // Pattern scan in d3dx9_42.dll: \x33\xDB\x6B\xD2\x03\x52
    inline DWORD DIPAddr = 0;
    inline DWORD DIPRet = 0;

    // === Memory Base ===
    inline DWORD MemBaseAddr = 0x215580; // acknex.dll + 0x215580
    inline DWORD ANetBase = 0x307EC;     // ANet.dll + 0x307EC

    // === Entity offsets (from existing external project) ===
    inline DWORD EntityBase = 0x265E6C;  // entity list start
    inline DWORD EntityNext = 0x4;       // next entity ptr
    inline DWORD EntityNamePtr = 0xC;    // char* handle name
    inline DWORD EntityPos = 0x3DC;      // Vector root pos
    inline DWORD EntityViewAngle = 0x3E8;// Vector view angles

    // === Bone offsets ===
    inline DWORD BoneOffset_Head = 0;   // filled via vec_for_bone
    inline DWORD BoneOffset_Spine2 = 0;
    inline DWORD BoneOffset_Spine = 0;
    inline DWORD BoneOffset_Pelvis = 0;

    // === D3D function pointers (from Che2323at include.h) ===
    typedef HRESULT(APIENTRY* EndScene_t)(IDirect3DDevice9*);
    typedef HRESULT(APIENTRY* Reset_t)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
    typedef HRESULT(APIENTRY* DrawIndexedPrimitive_t)(IDirect3DDevice9*, D3DPRIMITIVETYPE, INT, UINT, UINT, UINT, UINT);
    typedef HRESULT(APIENTRY* SetStreamSource_t)(IDirect3DDevice9*, UINT, IDirect3DVertexBuffer9*, UINT, UINT);

    inline EndScene_t      pOriginalEndScene = nullptr;
    inline Reset_t         pOriginalReset = nullptr;
    inline DrawIndexedPrimitive_t pOriginalDIP = nullptr;
    inline SetStreamSource_t pOriginalSetStreamSource = nullptr;

    // Initialize D3D hooks via pattern scan
    inline void InitD3DOffsets()
    {
        HMODULE hAcknex = GetModuleHandleA("acknex.dll");
        if (hAcknex)
        {
            EndSceneAddr = (DWORD)hAcknex + 0x3A74A;
            EndSceneRet = EndSceneAddr + 0x8;
        }

        HMODULE hD3DX = GetModuleHandleA("d3dx9_42.dll");
        if (hD3DX)
        {
            const unsigned char pattern[] = { 0x33, 0xDB, 0x6B, 0xD2, 0x03, 0x52 };
            MODULEINFO modInfo = { 0 };
            GetModuleInformation(GetCurrentProcess(), hD3DX, &modInfo, sizeof(MODULEINFO));

            unsigned char* base = (unsigned char*)modInfo.lpBaseOfDll;
            unsigned char* end = base + modInfo.SizeOfImage - sizeof(pattern);

            for (unsigned char* p = base; p < end; ++p)
            {
                if (memcmp(p, pattern, sizeof(pattern)) == 0)
                {
                    DIPAddr = (DWORD)p;
                    DIPRet = DIPAddr + 0x5;
                    break;
                }
            }
        }
    }
}