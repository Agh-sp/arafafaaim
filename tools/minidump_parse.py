#!/usr/bin/env python3
"""minidump_parse.py - precise crash diagnosis from a Windows .dmp (no WinDbg).

Usage: python3 tools/minidump_parse.py <file.dmp>

Prints: exception code/address (resolved to module+RVA), faulting thread
context (EIP/RIP/ESP/RBP), all modules, every thread's context, and a
poor-man's backtrace of the faulting thread (return addresses resolved
against module ranges).
"""
import struct, sys, datetime

STREAM = {3: "ThreadList", 4: "ModuleList", 5: "MemoryList", 6: "Exception",
          7: "SystemInfo", 8: "ThreadExList", 9: "Memory64List",
          15: "MiscInfo", 16: "MemoryInfoList"}

EXC = {0xC0000005: "ACCESS_VIOLATION", 0xC00000FD: "STACK_OVERFLOW",
       0xC0000094: "INT_DIVIDE_BY_ZERO", 0xC0000096: "INVALID_INSTRUCTION",
       0xC0000409: "STACK_BUFFER_OVERRUN (GS fail)", 0xC0000374: "HEAP_CORRUPTION",
       0x80000003: "BREAKPOINT", 0x80000004: "SINGLE_STEP",
       0xC000013A: "CTRL_C_EXIT", 0xE06D7363: "C++ exception",
       0xC0000025: "NONCONTINUABLE_EXCEPTION", 0xC0000008: "INVALID_HANDLE"}


class Reader:
    def __init__(self, data):
        self.d = data

    def u16(self, o): return struct.unpack_from("<H", self.d, o)[0]
    def u32(self, o): return struct.unpack_from("<I", self.d, o)[0]
    def u64(self, o): return struct.unpack_from("<Q", self.d, o)[0]
    def i32(self, o): return struct.unpack_from("<i", self.d, o)[0]
    def bytes(self, o, n): return self.d[o:o + n]
    def wstr(self, o):
        n = self.u32(o)
        return self.d[o + 4:o + 4 + n].decode("utf-16-le", "replace").rstrip("\x00")


def main(path):
    r = Reader(open(path, "rb").read())
    if r.bytes(0, 4) != b"MDMP":
        print("NOT a minidump (bad signature)"); return 1
    nstreams = r.u32(8)
    dir_rva = r.u32(12)
    ts = r.u32(12 + 4 + 4)  # TimeDateStamp at header offset 12? -> header: sig(0) ver(4) num(8) dir(12) cksum(16) ts(20) flags(24)
    ts = r.u32(20)
    print("=" * 70)
    print("DUMP: %s" % path)
    print("time : %s  streams=%d" % (datetime.datetime.utcfromtimestamp(ts).isoformat(), nstreams))

    streams = {}
    for i in range(nstreams):
        o = dir_rva + i * 12  # directory entry = StreamType(4) + DataSize(4) + Rva(4)
        stype, size, rva = r.u32(o), r.u32(o + 4), r.u32(o + 8)
        streams[stype] = (rva, size)

    # ---- SystemInfo (arch)
    arch_name = "?"
    arch = 0
    if 7 in streams:
        rva, _ = streams[7]
        arch = r.u16(rva + 0)  # ProcessorArchitecture (USHORT)
        level = r.u16(rva + 2)
        arch_name = {0: "x86 (32-bit)", 5: "ARM", 9: "AMD64 (64-bit)", 12: "ARM64"}.get(arch, str(arch))
        print("arch : %s  (level=%d)" % (arch_name, level))

    # ---- Modules
    mods = []
    if 4 in streams:
        rva, _ = streams[4]
        cnt = r.u32(rva)
        p = rva + 4
        for _ in range(cnt):
            base = r.u64(p)
            size = r.u32(p + 8)
            name_rva = r.u32(p + 20)  # Base8+Size4+Sum4+Time4+NameRva4 -> nameRva @20
            name = r.wstr(name_rva) if name_rva else "?"
            mods.append((base, size, name))
            p += 100
    mods.sort()

    def resolve(addr):
        for base, size, name in mods:
            if base <= addr < base + size:
                return "%s+0x%X" % (name.split("\\")[-1], addr - base)
        return "unmapped"

    print("-" * 70)
    print("MODULES (%d):" % len(mods))
    for base, size, name in mods:
        print("  %016X  %8X  %s" % (base, size, name.split("\\")[-1]))

    # ---- Exception
    exc_tid, exc_code, exc_addr, nparams = None, None, None, 0
    params = []
    if 6 in streams:
        rva, _ = streams[6]
        exc_tid = r.u32(rva + 0)
        er = rva + 8  # MINIDUMP_EXCEPTION_RECORD
        exc_code = r.u32(er + 0)
        exc_addr = r.u64(er + 16)
        nparams = r.u32(er + 24)
        params = [r.u64(er + 32 + i * 8) for i in range(min(nparams, 15))]
        print("-" * 70)
        print("EXCEPTION: code=%08X (%s)" % (exc_code, EXC.get(exc_code, "?")))
        print("  address = %016X  -> %s" % (exc_addr, resolve(exc_addr)))
        if exc_code == 0xC0000005 and len(params) >= 2:
            kind = {0: "READ", 1: "WRITE", 8: "DEP/execute"}.get(params[0], params[0])
            print("  access  = %s of %016X -> %s" % (kind, params[1], resolve(params[1])))
        if params:
            print("  params  = " + ", ".join("%016X" % x for x in params))
        print("  thread  = %d (0x%X)" % (exc_tid, exc_tid))

    # ---- Threads
    threads = []
    if 3 in streams:
        rva, _ = streams[3]
        cnt = r.u32(rva)
        p = rva + 4
        for _ in range(cnt):
            # MINIDUMP_THREAD: Tid0 Sus4 PrioClass8 Prio12 Teb16(8) Stack{start24,size32,rva36} Ctx{size40,rva44}
            tid = r.u32(p)
            stack_start = r.u64(p + 24)
            stack_size = r.u32(p + 32)
            stack_rva = r.u32(p + 36)
            ctx_size = r.u32(p + 40)
            ctx_rva = r.u32(p + 44)
            threads.append(dict(tid=tid, sstart=stack_start, ssize=stack_size,
                                srva=stack_rva, ctx=(ctx_size, ctx_rva)))
            p += 48

    def ctx_reg(ctx, off32, off64):
        size, rva = ctx
        if arch == 9 and size >= 0x100:
            return r.u64(rva + off64)
        if size >= 200:
            return r.u32(rva + off32)
        return None

    print("-" * 70)
    print("THREADS (%d):" % len(threads))
    for t in threads:
        size, rva = t["ctx"]
        if arch == 9:  # AMD64: Rip@0xF8 Rsp@0x98 Rbp@0x78
            rip, rsp, rbp = ctx_reg(t["ctx"], 0, 0xF8), ctx_reg(t["ctx"], 0, 0x98), ctx_reg(t["ctx"], 0, 0x78)
        else:          # x86: Eip@184(0xB8) Esp@196(0xC4) Ebp@180(0xB4)
            rip = r.u32(rva + 0xB8) if size >= 200 else None
            rsp = r.u32(rva + 0xC4) if size >= 204 else None
            rbp = r.u32(rva + 0xB4) if size >= 200 else None
        mark = " <== FAULTING" if t["tid"] == exc_tid else ""
        print("  tid=%-6d EIP/RIP=%016X -> %-28s ESP/RSP=%016X EBP/RBP=%016X%s"
              % (t["tid"], rip or 0, resolve(rip or 0), rsp or 0, rbp or 0, mark))

    # ---- faulting thread backtrace (scan stack bytes for addrs in modules)
    if exc_tid is not None:
        ft = next((t for t in threads if t["tid"] == exc_tid), None)
        if ft and ft["ssize"] and ft["srva"]:
            stack = r.bytes(ft["srva"], min(ft["ssize"], 8192))
            print("-" * 70)
            print("FAULTING THREAD STACK (return-address scan, first hits):")
            hits = 0
            for off in range(0, len(stack) - 3, 4):
                v = struct.unpack_from("<I", stack, off)[0]
                res = resolve(v)
                if "unmapped" not in res and "0x0+" not in res:
                    print("  [sp+%04X] %08X  %s" % (off, v, res))
                    hits += 1
                    if hits >= 16:
                        break
            if not hits:
                print("  (no module pointers found in stack window)")

        # instruction bytes at faulting EIP (via Memory64List/MemoryList)
        mem = None
        for sid in (9, 5):
            if sid in streams:
                rva, _ = streams[sid]
                if sid == 9:
                    n = r.u64(rva)
                    base_rva = r.u64(rva + 8)
                    p = rva + 16
                    cursor = base_rva
                    for _ in range(n):
                        start = r.u64(p)
                        sz = r.u64(p + 8)
                        if exc_addr is not None and start <= exc_addr < start + sz:
                            fo = cursor + (exc_addr - start)
                            mem = (fo, min(16, sz - (exc_addr - start)))
                            break
                        cursor += sz
                        p += 16
                else:
                    n = r.u32(rva)
                    p = rva + 4
                    for _ in range(n):
                        start = r.u64(p)
                        sz = r.u32(p + 8)
                        frva = r.u32(p + 12)
                        if exc_addr is not None and start <= exc_addr < start + sz:
                            mem = (frva + (exc_addr - start), min(16, sz - (exc_addr - start)))
                            break
                        p += 16
                if mem:
                    break
        if mem and exc_addr is not None:
            b = r.bytes(mem[0], mem[1])
            print("-" * 70)
            print("BYTES at faulting address %016X (%s):" % (exc_addr, resolve(exc_addr)))
            print("  " + " ".join("%02X" % x for x in b))
    print("=" * 70)
    return 0


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(__doc__); sys.exit(1)
    sys.exit(main(sys.argv[1]))
