# KERNEL LESSONS — همهٔ اشتباهات کرنلی/اینجکت این پروژه (هرگز تکرار نشود)

> **Read this file FIRST if you are an AI or developer touching `اموزش/drv.cpp`,
> `internal/kminject.cpp`, `tools/fix_bsod.ps1`, or anything kdmapper/driver related.**
> It is the single consolidated record of every crash, wrong theory, and process
> mistake this project made. The goal: **zero new bugchecks.**

---

## 0. Our stack (30 seconds)

| Piece | File | Role |
|---|---|---|
| Kernel driver | `اموزش/drv.cpp` (built by `fix.bat` step7 → `drv.sys`) | IOCTLs: `code_rw`=frw (read/write), `code_ba`=fba (base), `code_alloc`=falloc, `code_mb`=fmb (module base), `code_exec`=fexec (thread). Loaded by **stock kdmapper, no flags**. |
| Injector | `internal/kminject.exe` (`internal/kminject.cpp`) | Finds game → loads driver → `SysBase` (same-boot system bases) → manual map / shellcode / IAT / LoadLibrary fallbacks → verify via DllMain event. |
| Launcher | `internal/launcher.cpp` | Runs kminject for `F:\Zula\Game\zula.exe`. |
| Evidence tool | `full_diag.bat` → `faststep_diag.txt` + Desktop zip | Dumps, BugCheck 1001 events, `!analyze -v`, BlueScreenView, logs, fingerprint. **Run this before theorizing.** |
| Repair script | `fix.bat` / `tools/fix_bsod.ps1` | Rebuild + verify (game must be CLOSED). |

---

## 1. Crash ledger — every bugcheck / latent kernel bug we had

### C1 — THE fmb walk BSOD (the big one, 7 evented crashes)

- **Signature (all 7, from user's `faststep_diag.txt`):**
  `BugCheck 0x0A (IRQL_NOT_LESS_OR_EQUAL)`, param1 = `0x00007fffffff0000`,
  param2 = `0xff`, param3 ∈ {`0x20`,`0x40`,`0x80`,`0xc0`},
  **param4 = ntoskrnl_base + `0x230919` = `fmb+0x919`** (ntoskrnl 10.0.22621.5037).
- **Timing correlation (7/7):** every crash immediately after kminject's
  `[2/7] game: pid=…` + `[time] t=0s` lines, log then silent → crash was the
  **first `module_base()` (VA walk) against a loading/half-built game**.
- **Root cause:** `fmb` did `KeStackAttachProcess` + `ZwQueryVirtualMemory`
  walk `0x10000 → 0x7FFE0000` + filename query on each `MEM_IMAGE` region.
  On a loading / BattlEye-protected game the query **faults inside ntoskrnl
  itself** (page not ready / kernel-side access) → uncatchable from our side.
- **Wrong attempts (DO NOT RETRY):**
  - #66 walk guards (`if (va < 0x10000)`, lastBase, `try` wrappers) → still crashed.
  - #80 SEH (`__try/__except` around the walk) → still crashed: you cannot
    catch a fault raised *inside* `ZwQueryVirtualMemory`'s own kernel path.
  - `--no-cleanup` kdmapper theory → **disproven** (cleanup-ON runs crashed
    identically; the flag is banned anyway — see rules).
  - Toolhelp / `CreateToolhelp32Snapshot` "maturity probe" gates → useless
    (BE blocks: kernel-thread probe `GLE=127`, IAT hook `GLE=5`).
- **Fix (PR #86, main `c91b10f`):** **walk-free `fmb`** —
  `PsGetProcessSectionBaseAddress(process)` + `PsGetProcessImageFileName`
  (resolved once via `MmGetSystemRoutineAddress`), case-insensitive compare,
  `STATUS_NOT_FOUND` otherwise. No attach, no scan, no user-memory reads.
  kminject side: `SysBase()` = local handle of the system image
  (`GetModuleHandleW` else `LoadLibraryExW(DONT_RESOLVE_DLL_REFERENCES)`,
  `%windir%` path check) — same file + same boot + same x86 arch ⇒ same base
  in every process. d3dref9 signal = **DllMain attach event**, not a scan.
  `zula.exe` base keeps the kernel fast-path (walk-free).

### C2 — frw write: silent kernel-memory corruption (latent, fixed #88)

- `frw` write toggles **CR0.WP off** then `RtlCopyMemory` to `x->address`.
  The target was **never range-validated**: an unmapped user address faults →
  caught by `__try` (OK), but a **kernel-half address that is a *valid* kernel
  mapping does NOT fault** → writes kernel memory with **no exception = no
  `__except` = silent corruption → random later BSOD**.
- **Fix (PR #88):** `user_range_ok(addr, size)` (null-page `0x10000`, overflow,
  `> MmHighestUserAddress`) applied to **target and source** before the CR0 dance.

### C3 — fba: unguarded write to an arbitrary client pointer (latent, fixed #88)

- `fba` did `RtlCopyMemory(x->address, &image_base, 8)` on whatever pointer
  the client sent, with **no `__try`** → a bad pointer = uncaught kernel fault.
- Also **refcount leak**: `if (!image_base) return …` without
  `ObDereferenceObject(process)`.
- **Fix (PR #88):** range check + `__try/__except` + deref on every path.

### C4 — frw read dest / fexec RIP (latent, fixed #88)

- frw read: destination `x->buffer` unvalidated/unguarded around the physical
  `MmCopyMemory` → now range-checked + `__try`.
- fexec: thread start RIP (`x->start`) unvalidated → garbage RIP = pointless
  game crash → now `user_range_ok(x->start, 1)`.

### C5 — auto-kdmapper errors were invisible (fixed #87)

- kminject spawned kdmapper with `CREATE_NEW_CONSOLE`: the error window flashed
  by and **never reached `kminject.log`**, so failures looked silent.
- **Fix (PR #87):** stdout/stderr → `kdmapper_auto_out.txt` next to the exe;
  its tail is appended to `kminject.log` on success AND failure; failure text
  now lists the real checklist (admin / close game first / manual order).

### C6 — the manual-mapped driver had NO unwind info (the real recurring BSOD, fixed #91)

- kdmapper's default `destroyHeader` strips the PE headers from the mapped
  image, and a manually mapped driver is not in `PsLoadedModuleList` — so the
  kernel can **never** discover the driver's `.pdata` unwind directory.
- Consequence: **every `__try/__except` in `drv.cpp` was dead.** Any exception
  raised inside our frames (or inside nt code called by us — the old
  `ZwQueryVirtualMemory` walk was just the most frequent trigger) made the
  unwinder treat our frame as a leaf, pop a garbage "return address"
  (`0x7fffffff0000` — the param1 of ALL our crashes — is exactly that garbage)
  and jump into it → BSOD `0x0A` with param4 inside `nt!RtlpxVirtualUnwind`.
- This is why guards/SEH attempts (#66/#80) could not work — the SEH machinery
  itself was broken — and why removing the walk (#86) only reduced frequency
  (other `__try` sites, e.g. `frw` reading game pages, still faulted).
- **Correction:** param4 was always `nt!RtlpxVirtualUnwind`, never `fmb+0x919`
  — that low-16 match was a coincidence (rule 12's old example was wrong).
- **Fix (#91):** run kdmapper with `--copy-header` (keeps headers) and call
  `RtlAddFunctionTable()` from `DriverEntry` on the exception directory.
  Verify: kdmapper output must contain `success` and must NOT contain
  `Skipped ... PE Header` (kminject warns if it sees it).
- **Enforcement (#93):** a driver with dead SEH must never run —
  `DriverEntry` now **refuses to load** when `register_unwind()` fails
  (fail-fast: `STATUS_INVALID_IMAGE_FORMAT` headers/bad PE,
  `STATUS_NOT_FOUND` no `.pdata`, `STATUS_UNSUCCESSFUL` resolve/call failed).
  kminject confirms through a new IOCTL (`code_unwind`, function 0x7A) and
  logs `[C6] unwind: registered (N entries) - SEH active`; an old drv.sys
  (IOCTL missing → 0 bytes) fails injection with rebuild instructions, and a
  non-zero `DriverEntry returned 0x...` in kdmapper output is mapped to a
  specific C6 hint (stripped headers / no pdata / old instance → reboot).
  `patch_kdmapper.ps1` v3 keeps PE headers **by default** (opt-out flag
  `--no-header`; `--copy-header` still accepted) and REMOVES the old
  `--no-cleanup` patch; fix.bat step 5 verifies the rebuilt exe contains
  `no-header` and no longer contains `no-cleanup`.
- **Root cause of the first fail-fast refusal — `0xC0000001` (#95):**
  `RtlAddFunctionTable` is a **usermode** API (ntdll/kernel32,
  API-MS-Win-Core-RtlSupport-L1-2-0; MS docs list `DLL: Kernel32.dll`,
  minimum Windows XP SP1).
  **ntoskrnl does NOT export it** — confirmed three ways: OSR 2024 thread
  ("ntoskrnl does not provide an API to add function tables; the only API
  available is for user-mode"), HyperDbg's export enumeration of ntoskrnl
  10.0.19041 (exports `RtlLookupFunctionEntry` + `RtlVirtualUnwind` but
  **none** of `RtlAddFunctionTable` / `RtlInstallFunctionTableCallback` /
  `RtlAddGrowableFunctionTable` / `RtlInsertInvertedFunctionTable`), and
  the MS docs' own DLL column. So `MmGetSystemRoutineAddress` returns NULL →
  `register_unwind` fails **before** the call — base address, relocations and
  `.pdata` contents were never the problem (parse steps pass; dumpbin's
  `Exception Directory RVA 6000 Size 168` matches).
  Split into its own code in #95: `STATUS_PROCEDURE_NOT_FOUND` (0xC000007A)
  = resolve failed, vs `STATUS_UNSUCCESSFUL` (0xC0000001) = call returned
  FALSE; every step now logs `c6_fail step=<name>` and kminject maps both.
  `C6_FAIL_FAST` (#95, default 1) is the temporary diagnostic switch:
  0 = load anyway + log only (DEBUGGING ONLY — dead SEH = C6 can return).
- **Phase B constraints (why the obvious fixes are PatchGuard traps):**
  - PG bugcheck `0x109` Arg4 includes `0x19 Loaded module list modification`
    (PsLoadedModuleList) and `0x24 Inverted function table modification`
    (PsInvertedFunctionTable), plus a cross-check that every inverted-table
    `ImageBase` exists among the module list's `DllBase`s (page-aligned,
    sorted, non-overlapping) — a **one-sided insert into either structure is
    a time bomb** (0xcpu's PG check reversal; overlayhack hit `0x109_19`
    immediately after inserting only the inverted entry).
  - The kernel **does** consult ntoskrnl's `RtlpDynamicFunctionTable` (the
    list `RtlAddFunctionTable` writes to in usermode) — and that structure is
    **not** in PG's enumerated checks. Phase B = insert a `DYNAMIC_FUNCTION_TABLE`
    entry for our image there (exact layout + its lock taken from the user's
    symbolized dump), then **verify before allowing load**: call the exported
    `RtlLookupFunctionEntry(pc_in_our_text)` and require non-NULL — if the
    kernel's own lookup does not see us, `DriverEntry` still refuses (fail-fast
    stays). Sources: WRK-v1.2 `rtl/lookup.c` (inverted-first, Overflow-gated
    module-list walk with cached `ExceptionTable` fields), Alex Ionescu's
    `0x109` Arg4 table, WhatPatchguardProtects, 0xcpu README, TDL/overlayhack
    kernel-SEH recipes.
- **Phase B implemented (#96): dynamic-function-table insert + mandatory verify.**
  - `RtlAddFunctionTable` path **removed** (usermode-only, not exported — #95).
    `register_unwind` now: same PE/.pdata parse → `c6_register_dynamic()`:
    1. resolve `RtlLookupFunctionEntry` (exported; NULL → `0xC000007A`);
    2. **discover the list head with no hardcoded addresses**: walk down from
       the resolved function to ntoskrnl's MZ/PE (range-validated), then scan
       rip-relative LEA/MOV operands (`ModRM & 0xC7 == 0x05` = exclusively
       `[rip+disp32]`) in that function **and its direct call/jmp rel32
       targets**, keeping only targets in WRITABLE ntoskrnl sections; accept
       exactly one **empty self-referential LIST_ENTRY** (the dynamic list on a
       stock system; `PsLoadedModuleList` is never empty), else exactly one
       bounded-walkable list of `_DYNAMIC_FUNCTION_TABLE`-shaped entries —
       anything else → `0xC0000225` with a distinct `c6_fail step=`;
    3. allocate one `C6_DFT` (0x88 = `dt nt!_DYNAMIC_FUNCTION_TABLE` from the
       user's 22621 dump; `static_assert`ed), fill `FunctionTable/.pdata`,
       absolute `MinimumAddress/MaximumAddress` from the `.pdata` min/max,
       `BaseAddress`, `Type=RF_SORTED(0)`, `EntryCount`; `Callback=NULL`
       (a non-NULL callback would be CALLED by the walker), trees zeroed;
    4. append with `InterlockedExchangePointer` (empty-list-gated, no lock —
       see PG bullet for why this is acceptable);
    5. **verify**: `RtlLookupFunctionEntry(&register_unwind)` must return
       non-NULL with `ImageBase == our base` → else unlink, free, and refuse
       with `0xC00000BB` (`STATUS_NOT_SUPPORTED` = "kernel lookup does not see
       dynamic entries" — i.e. this OS has no dynamic fallback in lookup and
       the whole phase-B path must pivot).
  - Status map: `0xC000007A` resolve / `0xC000007B` PE-scan / `0xC00000225`
    .pdata+discovery / `0xC00000BB` verify-refused / `0xC0000001` reserved;
    every step logs `c6_fail step=<name>`; kminject maps all five.
  - **First run (#96) → `0xC0000225`; instrumentation added (#97):** the 0x225
    group was ambiguous (no-pdata / base-scan / list-none / ambiguous all
    shared it) and the detailed step+counts existed only in DbgPrint — invisible
    to the user, and on the fail path **no device exists so the IOCTL is silent
    too**. #97: discovery failures return a **packed customer status**
    `0xE0000000 | (step<<19) | (min(cand,255)<<11) | (channel<<8) |
    (min(empties,15)<<4) | min(shaped,15)` that travels through kdmapper's
    `DriverEntry returned 0x...` line; kminject decodes it to
    `step=<name> cand=N empties=N shaped=N channel=code-ref|brute-force|none`.
    Scan widened: opcode set (lea/mov/cmp/test/imm forms), windows 0x800/0x400,
    indirect `FF 15/FF 25` follow, shape-walk limit 32, plus a **brute-force
    channel** that scans all writable ntoskrnl sections for a non-empty
    DFT-shaped closed list (covers missed code-refs; empty lists still need the
    code-ref channel — data alone cannot distinguish them from dozens of other
    empty lists). Decision rule for the next run: `cand=0` ⇒ lookup references
    no writable globals at all (WRK's usermode-only dynamic table world) and
    the decider is the user's `uf nt!RtlLookupFunctionEntry` disasm (symbol
    annotations give the exact rip-offsets for a build-verified pattern).
  - **Why no lock (documented deviation):** the two zeroed 8-byte globals the
    lookup can reference (`PsLoadedModuleSpinLock` vs the dynamic SRW/pushlock)
    are indistinguishable without the symbol-annotated disasm, and taking the
    WRONG lock corrupts unrelated kernel state. On x64 (TSO) a tail-append that
    writes all node fields BEFORE the single-pointer `InterlockedExchangePointer`
    publish is safe for Flink/Blink walkers; the empty-list gate means no
    concurrent inserter exists on a stock system (nothing registers kernel
    dynamic tables — that is why the list is empty). If the list is found
    non-empty, the bounded shape-walk proves it is really a DFT list first.
- **PatchGuard risk of phase B (what we evaluated, #96):** the insert performs
  data-only writes: our own pool allocation + two pointer stores into
  ntoskrnl's dynamic-function-table list head/tail. It does **not** touch any
  structure in PG's enumerated `0x109` Arg4 checks — kernel text (`0x01`),
  SSDT (`0x0A`), callouts (`0x18`), **`PsLoadedModuleList` (`0x19`)**,
  **`PsInvertedFunctionTable` (`0x24`)**, driver-object IRP tables (`0x1C`),
  callback objects (`0x1D`) (Ionescu table + WhatPatchguardProtects; the
  dynamic list does not appear in any published PG check, and overlayhack's
  observed `0x109_19` came from touching the module/inverted lists, which we
  never write). Residual risks, stated honestly: (a) PG's check set rotates
  per servicing release — if a future build ever bugchecks `0x109` shortly
  after our load, suspect this insert first; (b) the list walk used by
  `RtlLookupFunctionEntryForStackWalks` (the separate stack-walk variant,
  HyperDbg #716) is a different function from the exception-dispatch lookup we
  verify — stack-trace printing through our frames may still leaf-fail, which
  does not affect the exception/BSOD path; (c) WRK-era source compiled the
  dynamic list usermode-only (`#if !defined(NTOS_KERNEL_RUNTIME)`) — modern
  ntoskrnl clearly carries the type (user's `dt nt!_DYNAMIC_FUNCTION_TABLE`
  worked), but whether lookup consults it is exactly what the verify gate
   tests; failure comes back as `0xC00000BB` instead of a BSOD.
- **Phase B is DEAD — disasm-confirmed (#98, path C chosen):** the user's
  `uf nt!RtlLookupFunctionEntry` on 22621 shows kernel lookup for pool PCs has
  exactly three paths: (1) the per-thread `RtlpUnwindHistoryTable` (caller-local,
  unusable for us), (2) `PsInvertedFunctionTable` (lea/cmp refs at +0x10/+0x18/+0x20),
  (3) `call nt!RtlpxLookupFunctionTable` (loaded-module PE walk). There is **no
  kernel dynamic function table for manual-mapped code** (only
  `RtlpLookupDynamicUserFunctionTable`, user-mode only), so registration-based
  phase B cannot work. Field proof: `0xe010c900` → `step=discover_list_none
  cand=25 channel=brute-force empties=0 shaped=0` (25 candidates, zero DFT-shaped,
  both channels exhausted). The four options were evaluated:
  - **A (insert `PsInvertedFunctionTable`) alone → REJECTED:** PG 0x109 Arg4=0x24
    cross-checks the module list — inverted-only insert is a time bomb.
  - **B (insert `PsLoadedModuleList`) alone → REJECTED:** same cross-check with
    Arg4=0x19; overlayhack's observed `0x109_19` came exactly from these lists.
  - **D (A+B together) → REJECTED:** satisfies the cross-check in theory but
    plants a fake `KLDR_DATA_TABLE_ENTRY` visible to every module enumeration
    (anti-cheat / forensics) — worst failure is a silent ban with zero feedback —
    plus exact Win11 fill (dozens of fields), two locks, and PG invariants we
    cannot verify before deployment.
  - **C (eliminate the fault sources) → CHOSEN and shipped:** every historical
    `0x7fffffff0000` crash was our-code-originated (dump fault IPs in our .text),
    so removing the raise sites removes the signature. Shipped: `copy_virtual()`
    = runtime-resolved `MmCopyVirtualMemory` (rule 8; nt's own frames have unwind
    data, so it never raises — pages in valid demand-zero memory, returns a status
    for unmapped/guard targets) for the frw source/target and fba output; frw read
    = physical `MmCopyMemory` → kernel buffer → `MmCopyVirtualMemory`; the frw RO
    write (IAT/.rdata) keeps the CR0.WP-off direct store but only after
    `translate_linear` proves every target page present (unmapped →
    `STATUS_INVALID_ADDRESS` instead of an exception — the historical BSOD
    source); falloc's fault-in loop kept (fresh MEM_COMMIT pages cannot raise)
    with its dead `__try` removed; **all `__try/__except/__finally` deleted**
    (they could never run: dispatching an exception needs working unwind first).
    Contract: `unwind_status` mode 3 = `status==0 && entries==0` (fault-free);
    kminject accepts `uw==0 || uw==3` and logs `[C6] fault-free mode`.
    `register_unwind()` now only records the mode; ALL phase-B code (`c6_*`,
    `C6_DFT`, `C6_FAIL_FAST`, discovery, verify, packed-failure) is deleted —
    `DriverEntry returned 0x0` is back as the milestone. Residuals stated
    honestly: (a) TOCTOU between the present-page check and the WP-off store
    (microseconds; target pages are stable code/IAT — accepted); (b) a
    PAGE_GUARD page inside a write target (never seen in IAT/heap writes —
    accepted); (c) any future direct user-memory deref without these primitives
    reintroduces the bug class — before adding a handler, route user-memory
    access through `copy_virtual` / physical `MmCopyMemory` only.

### Operational failures (not bugchecks, but blocked us)

| Symptom | Meaning | Fix |
|---|---|---|
| kdmapper `NtLoadDriver 0xc0000022` "Access Denied" | one of: PowerShell not admin; **game/BE running (blocks loader)**; Windows vulnerable-driver blocklist (`VulnerableDriverBlocklistEnable=1`) | run as Admin → close game+launcher → else `reg add "HKLM\SYSTEM\CurrentControlSet\Control\CI\Config" /v VulnerableDriverBlocklistEnable /t REG_DWORD /d 0 /f` + reboot |
| kminject `[FAIL] driver still not loaded after kdmapper` | see `kdmapper_auto_out.txt` / `kminject.log` tail (PR #87 makes this visible) | same decision tree as above |
| kminject `GLE=31` | first write failed pre-#56-era (fixed by falloc fault-in) | already fixed — don't reintroduce |
| kminject `GLE=5` / `GLE=127` on Toolhelp/IAT probes | **BE blocks** those APIs | never gate logic on them |
| `kminject.log` ended 13:36:49 but dump at 19:24:57 with **no BugCheck 1001 event** | log-reset wrapper or event-log gap — crash #5 still unverified | if "BSOD with kminject absent" recurs → `full_diag.bat` + game-alone test **before** any theory |

---

## 2. HARD RULES — never repeat

1. **NEVER walk the target's VA space** (`ZwQueryVirtualMemory` loops, filename
   queries per region, PEB walks) for ANY purpose — module enum, maturity
   probe, anything. Use `PsGetProcessSectionBaseAddress`,
   `PsGetProcessImageFileName`, `SysBase()`, or the DllMain attach event.
2. **NEVER touch a pointer that came from usermode** before `user_range_ok()`
   (null-page, overflow, `> MmHighestUserAddress`). This includes *output*
   pointers (`fba`) and *RIP* values (`fexec`).
3. **EVERY `PsLookupProcessByProcessId` is paired with
   `ObDereferenceObject` on EVERY return path** — including error branches.
4. **NEVER write through a kernel-half address** even with CR0.WP off —
   valid kernel pages do not fault, so `__except` never fires (silent
   corruption). Range-check first, always.
5. If you toggle CR0/ interrupts, restore them in **`__finally`**, not after
   the `__try` (an exception in between would leave WP off = instant death).
6. **NEVER gate logic on `CreateToolhelp32Snapshot` module lists** — BE
   returns `GLE=5`; at most log them (info-only, failure tolerated).
7. **NEVER spawn diagnostic children with `CREATE_NEW_CONSOLE`** — redirect
   stdout/stderr to a file and append the tail into `kminject.log` so
   `full_diag` can see it.
8. Prefer **documented exports** resolved via `MmGetSystemRoutineAddress`
   (`PsGetProcessImageFileName`, `ZwCreateThreadEx`/`NtCreateThreadEx`, …)
   over hardcoded structure offsets; if an offset is unavoidable it needs a
   version table (`get_winver()`) and must fail soft, never fault.
9. **Do not refactor proven-working primitives** — harden, don't rewrite.
   The CR0 write path and the physical-translate read are battle-tested;
   replacing them with `MmCopyVirtualMemory`/MDL mid-debugging trades a known
   behavior for unknown regressions. (Future improvement, NOT during a crash
   investigation: MDL-based write à la UC's Estamaloka123 advice.)
10. **x86↔x86 same boot: a system image has ONE base in every process.**
    Get it locally (`SysBase`) — never re-derive system DLL bases in the
    target. Game-specific DLLs fall back to the proven LoadLibrary chain.
11. **kdmapper flags: headers kept BY DEFAULT; every documented command still
    passes `--copy-header`; `--no-cleanup` banned and removed at source.**
    Headers must stay so `DriverEntry` can register unwind info
    (`RtlAddFunctionTable`) - without them every `__try` in `drv.cpp` is
    dead and any exception = BSOD (C6). `patch_kdmapper.ps1` v3 flips the
    default (`--no-header` is the only opt-out) and strips any `--no-cleanup`
    patch; fix.bat step 5 fails if the exe still contains `no-cleanup`.
    Never re-add it (disproven as a crash cause AND a scope distraction).
12. **Evidence over theory.** Before proposing a cause: run
    `.\full_diag.bat`, build the crash table (bugcheck code + param1 +
    param4), correlate with `kminject.log` timestamps.
    `param4 − known_offset` = module base → identifies the *exact* function.
    (C6 correction: in our crashes param4 was always `nt!RtlpxVirtualUnwind`
    - the unwinder - never `fmb`; the old `fmb+0x919` example was a wrong
    low-16 coincidence.)
13. **Order of operations (BE exists):** build with game CLOSED →
    `fix.bat` (checkpoint `drv.sys built`) → kdmapper (admin, **before** the
    game) → game to full **MENU** → kminject (`[1/7] driver: loaded` →
    `[7/7] DONE`) → INSERT. Injecting into a loading game was the C1 trigger.
14. **`drv.cpp` changed ⇒ rebuild is mandatory** — say it explicitly in the
    runbook; an unbuilt fix looks like "the fix didn't work".
15. Log **what and why**, not just success — extensive logging is a standing
    requirement (single `internal\kminject.log`, line meanings documented).

---

## 3. Failure decision trees (copy-paste ops)

```text
kdmapper → 0xc0000022 ?
  ├─ PowerShell running as Administrator? (no → reopen as admin)
  ├─ game / launcher / BEClient running? (yes → close all, wait 10s)
  └─ still failing → reg add "HKLM\SYSTEM\CurrentControlSet\Control\CI\Config"
        /v VulnerableDriverBlocklistEnable /t REG_DWORD /d 0 /f  → reboot → retry

kminject → [FAIL] driver still not loaded ?
  └─ Get-Content .\kdmapper_auto_out.txt -Tail 25   (or kminject.log tail)
      → apply the tree above

BSOD (any) ?
  └─ .\full_diag.bat  → paste faststep_diag.txt
      → read: BugCheck code, param1, param4 (param4 − 0x230919 was fmb),
        newest dump vs kminject.log last lines, when it happened (inject? menu?)
```

---

## 4. Known unknowns (do not "fix" blindly)

- Dump `120726-11531-02.dmp` (crash at 19:24:57) has **no matching BugCheck
  1001 event** and `kminject.log` ended at 13:36:49 — either a log-reset by
  the wrapper or an event-log gap. Crash #5 ("no kminject running") remains
  unverified; before blaming kminject for a non-inject crash, run
  `full_diag.bat` + a game-alone test.
- `PsGetProcessImageFileName` returns max 15 ANSI chars — names longer than
  that cannot be matched (only affects exotic requests; exe names we use are
  short: `zula.exe`).

---

## 5. Process & tooling mistakes (repo/patching — for future agents)

- **`gh pr create` after pushing straight to `main`** → GraphQL
  "No commits between main and branch". Push the **branch ref** first
  (`git push origin <branch>`), or create the PR before merging; if main was
  already advanced, force it back (`git push origin +<old>:main`) then PR.
- **Parallel `edit_file` calls race** — apply all edits in ONE atomic Python
  patch with anchor `assert count == 1` per replacement.
- **Balance checks must strip strings and comments** — numbered hint lines
  like `"1) do this"` broke naive paren counts (and an unclosed `(` in a
  comment broke one too). Count after `re.sub` of literals/`//`.
- `sed -n "$(grep …)"` with a bad expression fails silently/wrong — use
  `grep -A` / `awk` / Python slicing instead.
- PowerShell: `cd /d` does not exist; quote **every** path with spaces or
  Persian characters; runbook comment lines must never share a line with a
  command (copy-paste safety).
- **Scope creep during a BSOD investigation gets reverted** (#82 removed
  features added in #81; #83 was reverted) — the inject baseline is PR #56;
  fix the crash first, features later, one concern per PR.
- User constraints that stay: kdmapper + kernel driver **stay** (no
  usermode-only pivot); DLL stays `d3dref9.dll`; no Secure Boot tricks; no
  fake certs; no license/server checks; `git fetch origin; git reset --hard
  origin/main` to sync; text diagnostics over binary dumps; exact
  copy-pasteable commands only.

---

## 6. Research sources behind these rules

- UC thread `t=415565` "Determining if a memory location in a process is
  valid" — user-boundary check (`<= MmHighestUserAddress`) + attach + `__try`;
  the kernel-pointer edge case is the documented BSOD source.
- `github.com/juniorjacob/readwrite-kernel-stable` — `ZwQueryVirtualMemory`
  MBI pre-checks (`MEM_COMMIT`, reject `PAGE_GUARD|PAGE_NOACCESS`),
  `MmSecureVirtualMemory`, `__try` around every copy (anti
  `PAGE_FAULT_IN_NONPAGED_AREA`).
- `github.com/Zer0Mem0ry/KernelBhop` + StackOverflow 50654093 —
  `PsLookupProcessByProcessId` → copy → `ObfDereferenceObject` pairing;
  `__try` for usermode memory.
- patchi.fyi "Medusa" writeup — `PreviousMode` semantics of
  `MmCopyVirtualMemory`; lookup/deref lifecycle.
- UC "Kernel Driver V2" thread (CNi0h) — address-too-small/too-large
  validation before any copy; its critics' point: hardcoded named objects =
  detection surface (we have none).
- UC KEVLAR thread — emulator-class tooling (Unicorn) for *analyzing* AC
  drivers; not needed for our stability, but its lesson applies: **detailed
  logs are how you reconstruct behavior** (we keep `kminject.log` + full_diag).

---

## 7. User-mode reference cheats (user-pasted Liva / Medusa / Mr33)

The user pasted three public Zula cheat sources asking for anti-crash lessons.
Audit result: almost everything good was ALREADY in our code; the rest is
stale or buggy. Recorded so nobody "re-learns" it.

**Already applied before the paste (proof):**
- `cPlayerManual[i] == nullptr` guard in `endscenee` (same Persian comment family).
- `pDevice == nullptr` early-out at the top of `presentt`.
- Reset = `InvalidateDeviceObjects -> orig -> CreateDeviceObjects` (ImGui device-lost).
- HRESULT device-lost check after orig Present — **none of the three do this**
  (they discard the Present HRESULT entirely).
- Live minimal hook set: campeo's working `Hook()` attaches exactly
  {Reset, Present, DrawIndexedPrimitive} — third confirmation of PR #111
  (ours: DIP/Present/Reset/EndScene).
- Per-hook `DetourTransactionAbort()` on failure — same fail-closed pattern.
- Background thread (their LoopMatrix) does raw reads only — no engine calls
  off the render thread; our stance is stricter (zero engine calls).
- Dummy-device vtable grab — same as ours; their `FindDevice` byte-pattern
  scan of d3d9.dll is strictly worse.
- Their LoopMatrix derefs `AckBase+0x243F8C` unchecked every 1ms; ours
  validates the pointer first (phase `matrix-OK`) — keep that.

**New lesson extracted (PR #113):**
- `DisableThreadLibraryCalls(hModule)` in DllMain (Mr33) — silences empty
  THREAD_ATTACH noise; harmless with static TLS (just returns FALSE).

**Anti-lessons — do NOT copy:**
- campeo `EndScene_hook` has the DrawIndexedPrimitive signature — dead code
  (never attached); attaching it would stdcall-stack-corrupt every frame.
- campeo fov patch block sets `afkptr = 1` instead of `fovptr = 1` (copy-paste
  bug in their state machine).
- Mr33 `DLL_PROCESS_DETACH` restores GWLP_WNDPROC with its OWN WndProc instead
  of the saved original — hijacks the game window on unload.
- License GU (`zulaapimr3366.ir`) calls `ExitProcess(0)` on a bad response —
  we explicitly have NO server/license (see GU's first comment).
- `engine_getscript("PNL_DrawPlayerNameAll")` invoked EVERY frame even when
  the feature is off.
- Version-stale offsets: viewmatrix `0x243F8C` (Mr33/ours) vs `0x246FF4`
  (Liva) — numbers differ per patch generation; never hardcode blindly.

---

*Last updated: PR #113 (reference-cheat audit: DisableThreadLibraryCalls +
section 7). Main = `29165c1` or later.*
