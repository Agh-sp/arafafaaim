# arafafaaim

Zula (acknex.dll) external ESP / aimbot overlay.

## Updating offsets after a game patch

All cheat-specific offsets live in **`offsets.h`** — nothing else needs to be edited.

| Constant | Base | Meaning |
|---|---|---|
| `Offsets::ViewMatrixPtr` | `baseAddr + X` | pointer to the view-projection `D3DXMATRIX` (WorldToScreen) |
| `Offsets::EntityListHead` | `baseAddr + X` | head of the entity linked list |
| `Offsets::EntityNext` | `pEntity + X` | next entity in the list |
| `Offsets::EntityHandle` | `pEntity + X` | `char*` model name, e.g. `CHAR_HALIL_MESH.MDL` |
| `Offsets::EntityPosition` | `pEntity + X` | `Vector` position |

Rule: IDA address `0x10243F8C` with image base `0x10000000` becomes `0x243F8C`.
In Cheat Engine: `RVA = address - module base of acknex.dll`.
