#pragma once
#include <cstdint>

// ============================================================
//  Zula (acknex.dll) Offsets — UPDATE AFTER EACH GAME PATCH
// ============================================================
//  All "Module" offsets are relative to the acknex.dll base
//  address (RVA). Entity offsets are relative to the entity
//  pointer itself.
//
//  How to get the RVA from IDA:
//      RVA = IDA address - image base   (image base is
//      usually 0x10000000 for acknex.dll, check in IDA:
//      Options -> General -> Loading segment base)
//
//  How to get the RVA from Cheat Engine:
//      RVA = absolute address - module base address
//      (module base = the address of acknex.dll in the
//      module list, e.g. in Process Hacker / Task Manager)
//
//  Last verified: (fill in the date / game version here)
// ============================================================

namespace Offsets
{
	// ---------- Module-relative:  baseAddr + X ----------
	// Pointer to the view-projection D3DXMATRIX (WorldToScreen)
	constexpr uintptr_t ViewMatrixPtr  = 0x243F8C;
	// Head of the entity linked list
	constexpr uintptr_t EntityListHead = 0x265E6C;

	// ---------- Entity-relative:  pEntity + X ----------
	// Next entity in the linked list
	constexpr uintptr_t EntityNext     = 0x4;
	// char* model name, e.g. "CHAR_HALIL_MESH.MDL"
	constexpr uintptr_t EntityHandle   = 0xC;
	// Vector position (x, z, y order in this cheat)
	constexpr uintptr_t EntityPosition = 0x3DC;
}
