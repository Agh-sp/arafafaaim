#pragma once
#include <ntifs.h>
#include <windef.h>
uintptr_t virtualaddy;

UNICODE_STRING name, link;

typedef struct _SYSTEM_BIGPOOL_ENTRY
{
	union {
		PVOID VirtualAddress;
		ULONG_PTR NonPaged : 1;
	};
	ULONG_PTR SizeInBytes;
	union {
		UCHAR Tag[4];
		ULONG TagUlong;
	};
} SYSTEM_BIGPOOL_ENTRY, * PSYSTEM_BIGPOOL_ENTRY;

typedef struct _SYSTEM_BIGPOOL_INFORMATION {
	ULONG Count;
	SYSTEM_BIGPOOL_ENTRY AllocatedInfo[ANYSIZE_ARRAY];
} SYSTEM_BIGPOOL_INFORMATION, * PSYSTEM_BIGPOOL_INFORMATION;

typedef enum _SYSTEM_INFORMATION_CLASS {
	SystemBigPoolInformation = 0x42
} SYSTEM_INFORMATION_CLASS;

extern "C" NTSTATUS NTAPI IoCreateDriver(PUNICODE_STRING DriverName, PDRIVER_INITIALIZE InitializationFunction);
extern "C" PVOID NTAPI PsGetProcessSectionBaseAddress(PEPROCESS Process);
extern "C" NTSTATUS NTAPI ZwQuerySystemInformation(SYSTEM_INFORMATION_CLASS systemInformationClass, PVOID systemInformation, ULONG systemInformationLength, PULONG returnLength);

// ---- C6 fix: register our .pdata so SEH/unwind actually works ----------
// kdmapper maps us outside PsLoadedModuleList and by default strips the PE
// headers (destroyHeader), so the kernel can never find our unwind info.
// Without it every __try/__except below is dead: an exception raised in our
// frames (or in nt code called by us) makes the unwinder treat our frame as
// a leaf, pop a garbage return address (0x7fffffff0000 = that garbage, the
// param1 of every crash we had) and jump -> BSOD 0x0A inside
// nt!RtlpxVirtualUnwind. Requires kdmapper --copy-header, which keeps the
// headers so this function can locate the exception directory. The km headers
// do not expose IMAGE_*/RUNTIME_FUNCTION, so register_unwind() parses the PE
// headers by raw offset and resolves RtlLookupFunctionEntry at runtime
// (rule 8: MmGetSystemRoutineAddress, never a hard extern).
// RtlAddFunctionTable is usermode-only and NOT exported by ntoskrnl (#95) -
// phase B registers unwind via the kernel's dynamic function table instead.
typedef PVOID (*fnLookupFunctionEntry)(unsigned long long ControlPc,
	unsigned long long* ImageBase, void* HistoryTable);
extern "C" BYTE __ImageBase; // linker label at the image base

#include <intrin.h> // __readcr0/__writecr0/_disable — برای نوشتن صفحههای ReadOnly

#define code_rw CTL_CODE(FILE_DEVICE_UNKNOWN, 0x75, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#define code_ba CTL_CODE(FILE_DEVICE_UNKNOWN, 0x76, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#define code_alloc CTL_CODE(FILE_DEVICE_UNKNOWN, 0x77, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#define code_mb CTL_CODE(FILE_DEVICE_UNKNOWN, 0x78, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
// ساخت ترد کاربری در بازی از داخل کرنل (CreateRemoteThread کاربری رو BE با
// ACCESS_DENIED رد می‌کنه؛ ساخت ترد در کرنل از handle کاربری عبور نمی‌کنه)
#define code_exec CTL_CODE(FILE_DEVICE_UNKNOWN, 0x79, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
// C6: kminject با این IOCTL می‌پرسد unwind ثبت شده یا نه (لاگ واضح در kminject.log)
#define code_unwind CTL_CODE(FILE_DEVICE_UNKNOWN, 0x7A, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)

// بعضی WDKهای حالت کرنل اینها رو بیرون نمیارن
#ifndef MEM_IMAGE
#define MEM_IMAGE 0x1000000
#endif
#define code_security 0x85b3e12
#define win_1803 17134
#define win_1809 17763
#define win_1903 18362
#define win_1909 18363
#define win_2004 19041
#define win_20H2 19569
#define win_21H1 20180

#define PAGE_OFFSET_SIZE 12
static const UINT64 PMASK = (~0xfull << 8) & 0xfffffffffull;

typedef struct _rw {
	INT32 security;
	INT32 process_id;
	ULONGLONG address;
	ULONGLONG buffer;
	ULONGLONG size;
	BOOLEAN write;
} rw, * prw;

typedef struct _ba {
	INT32 security;
	INT32 process_id;
	ULONGLONG* address;
} ba, * pba;

typedef struct _ga {
	INT32 security;
	ULONGLONG* address;
} ga, * pga;

// تخصیص حافظه در پروسهٔ هدف (کرنل — بدون VirtualAllocEx کاربری)
typedef struct _alloc {
	INT32 security;
	INT32 process_id;
	ULONGLONG size;     // ورودی: اندازه
	ULONGLONG address;  // خروجی: آدرس در پروسهٔ هدف
} alloc, * palloc;

// پیدا کردن پایهٔ یک ماژول داخل پروسهٔ هدف (پیمایش VA + نام فایل تصویر)
typedef struct _mb {
	INT32 security;
	INT32 process_id;
	ULONGLONG base;     // خروجی
	WCHAR name[64];     // ورودی: مثل L"kernel32.dll"
} mb, * pmb;

// وضعیت ثبت unwind (C6) — خروجی IOCTL code_unwind
typedef struct _uw {
	INT32 security;
	INT32 status;       // خروجی: STATUS_SUCCESS فقط وقتی جدول ثبت شده
	ULONGLONG entries;  // خروجی: تعداد ورودی‌های RUNTIME_FUNCTION
} uw, * puw;

// وضعیت ثبت unwind (C6) — باید قبل از fuw تعریف شود (ترتیب تعریف در C++)
static ULONG g_unwind_entries = 0;
static NTSTATUS g_unwind_status = STATUS_UNSUCCESSFUL;

// ---- anti-BSOD validation ------------------------------------------------
// الگو از: UC thread "Determining if a memory location in a process is valid"
// (unknowncheats t=415565) + juniorjacob/readwrite-kernel-stable:
// هر اشاره‌گری که از کاربر می‌آید باید قبل از دست زدن داخل نیمهٔ user
// فضای آدرس باشد. آدرس kernel → PAGE_FAULT_IN_NONPAGED_AREA، آدرس null →
// نوشتن روی صفحهٔ صفر، overflow → مرز نامعتبر. MmHighestUserAddress
// (مقدار 0x00007FFFFFFEFFFF روی x64) مرز رسمی نیمهٔ کاربری است.
static BOOLEAN user_range_ok(ULONG64 addr, SIZE_T size) {
	if (!size)
		return FALSE;
	if (addr < 0x10000ull)
		return FALSE;
	if ((addr + (ULONG64)size) < addr)
		return FALSE;
	if ((addr + (ULONG64)size - 1) > (ULONG64)(ULONG_PTR)MmHighestUserAddress)
		return FALSE;
	return TRUE;
}

NTSTATUS read(PVOID target_address, PVOID buffer, SIZE_T size, SIZE_T* bytes_read) {
	MM_COPY_ADDRESS to_read = { 0 };
	to_read.PhysicalAddress.QuadPart = (LONGLONG)target_address;
	return MmCopyMemory(buffer, to_read, size, MM_COPY_MEMORY_PHYSICAL, bytes_read);
}

NTSTATUS write(PVOID target_address, PVOID buffer, SIZE_T size, SIZE_T* bytes_read)
{
	if (!target_address)
		return STATUS_UNSUCCESSFUL;

	PHYSICAL_ADDRESS AddrToWrite = { 0 };
	AddrToWrite.QuadPart = LONGLONG(target_address);

	PVOID pmapped_mem = MmMapIoSpaceEx(AddrToWrite, size, PAGE_READWRITE);

	if (!pmapped_mem)
		return STATUS_UNSUCCESSFUL;

	memcpy(pmapped_mem, buffer, size);

	*bytes_read = size;
	MmUnmapIoSpace(pmapped_mem, size);
	return STATUS_SUCCESS;
}

INT32 get_winver() {
	RTL_OSVERSIONINFOW ver = { 0 };
	RtlGetVersion(&ver);
	switch (ver.dwBuildNumber)
	{
	case win_1803:
		return 0x0278;
		break;
	case win_1809:
		return 0x0278;
		break;
	case win_1903:
		return 0x0280;
		break;
	case win_1909:
		return 0x0280;
		break;
	case win_2004:
		return 0x0388;
		break;
	case win_20H2:
		return 0x0388;
		break;
	case win_21H1:
		return 0x0388;
		break;
	default:
		return 0x0388;
	}
}

UINT64 get_process_cr3(const PEPROCESS pProcess) {
	PUCHAR process = (PUCHAR)pProcess;
	ULONG_PTR process_dirbase = *(PULONG_PTR)(process + 0x28);
	if (process_dirbase == 0)
	{
		INT32 UserDirOffset = get_winver();
		ULONG_PTR process_userdirbase = *(PULONG_PTR)(process + UserDirOffset);
		return process_userdirbase;
	}
	return process_dirbase;
}

UINT64 translate_linear(UINT64 directoryTableBase, UINT64 virtualAddress) {
	directoryTableBase &= ~0xf;

	UINT64 pageOffset = virtualAddress & ~(~0ul << PAGE_OFFSET_SIZE);
	UINT64 pte = ((virtualAddress >> 12) & (0x1ffll));
	UINT64 pt = ((virtualAddress >> 21) & (0x1ffll));
	UINT64 pd = ((virtualAddress >> 30) & (0x1ffll));
	UINT64 pdp = ((virtualAddress >> 39) & (0x1ffll));

	SIZE_T readsize = 0;
	UINT64 pdpe = 0;
	read(PVOID(directoryTableBase + 8 * pdp), &pdpe, sizeof(pdpe), &readsize);
	if (~pdpe & 1)
		return 0;

	UINT64 pde = 0;
	read(PVOID((pdpe & PMASK) + 8 * pd), &pde, sizeof(pde), &readsize);
	if (~pde & 1)
		return 0;

	/* 1GB large page, use pde's 12-34 bits */
	if (pde & 0x80)
		return (pde & (~0ull << 42 >> 12)) + (virtualAddress & ~(~0ull << 30));

	UINT64 pteAddr = 0;
	read(PVOID((pde & PMASK) + 8 * pt), &pteAddr, sizeof(pteAddr), &readsize);
	if (~pteAddr & 1)
		return 0;

	/* 2MB large page */
	if (pteAddr & 0x80)
		return (pteAddr & PMASK) + (virtualAddress & ~(~0ull << 21));

	virtualAddress = 0;
	read(PVOID((pteAddr & PMASK) + 8 * pte), &virtualAddress, sizeof(virtualAddress), &readsize);
	virtualAddress &= PMASK;

	if (!virtualAddress)
		return 0;

	return virtualAddress + pageOffset;
}

ULONG64 find_min(INT32 g, SIZE_T f) {
	INT32 h = (INT32)f;
	ULONG64 result = 0;

	result = (((g) < (h)) ? (g) : (h));

	return result;
}

NTSTATUS frw(prw x) {
	if (x->security != code_security)
		return STATUS_UNSUCCESSFUL;

	if (!x->process_id)
		return STATUS_UNSUCCESSFUL;

	PEPROCESS process = NULL;
	PsLookupProcessByProcessId((HANDLE)x->process_id, &process);
	if (!process)
		return STATUS_UNSUCCESSFUL;

	// نوشتن: MmMapIoSpaceEx روی RAM معمولی از Win10 1803 به بعد NULL
	// برمی‌گرداند (write قبلی عملاً هیچ‌کاری نمی‌کرد و نتیجه‌اش نادیده
	// گرفته می‌شد!) → مستقیم از آدرس مجازی خود پروسه با attach می‌نویسیم؛
	// منبع اول به بافر کرنل می‌آید چون بعد از attach آدرس کلاینت نامعتبر است.
	if (x->write) {
		if (!x->size || x->size > PAGE_SIZE) {
			ObDereferenceObject(process);
			return STATUS_INVALID_PARAMETER;
		}

		// هدف و منبع هر دو باید کاربری باشند — هدف kernel با CR0.WP خاموش
		// = خرابی بی‌صدای حافظهٔ کرنل (بدون fault، بدون __except)
		if (!user_range_ok(x->address, (SIZE_T)x->size) ||
			!user_range_ok(x->buffer, (SIZE_T)x->size)) {
			ObDereferenceObject(process);
			return STATUS_INVALID_ADDRESS;
		}

		PVOID tmp = ExAllocatePool2(POOL_FLAG_NON_PAGED, x->size, 'wirF');
		if (!tmp) {
			ObDereferenceObject(process);
			return STATUS_INSUFFICIENT_RESOURCES;
		}
		__try {
			RtlCopyMemory(tmp, (PVOID)(ULONG_PTR)x->buffer, (SIZE_T)x->size);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			ExFreePool(tmp);
			ObDereferenceObject(process);
			return STATUS_ACCESS_VIOLATION;
		}

		KAPC_STATE wapc;
		KeStackAttachProcess(process, &wapc);
		NTSTATUS wst = STATUS_SUCCESS;
		// CR0.WP موقتاً خاموش تا صفحههای ReadOnly (IAT/.rdata) هم قابل
		// نوشتن بشن — بدون این، پچ کردن IAT بازی #PF می‌خورد
		__try {
			_disable();
			ULONG64 cr0 = __readcr0();
			__writecr0(cr0 & ~0x10000ull);
			__try {
				RtlCopyMemory((PVOID)(ULONG_PTR)x->address, tmp, (SIZE_T)x->size);
			}
			__finally {
				__writecr0(cr0);
				_enable();
			}
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			wst = STATUS_ACCESS_VIOLATION;
		}
		KeUnstackDetachProcess(&wapc);

		ExFreePool(tmp);
		ObDereferenceObject(process);
		return wst;
	}

	// خواندن: روش تست‌شدهٔ اکسترنال — ترجمهٔ صفحه + MmCopyMemory فیزیکال
	if (!user_range_ok(x->address, (SIZE_T)(x->size ? x->size : 1)) ||
		!user_range_ok(x->buffer, (SIZE_T)(x->size ? x->size : 1))) {
		ObDereferenceObject(process);
		return STATUS_INVALID_ADDRESS;
	}
	ULONGLONG process_base = get_process_cr3(process);
	ObDereferenceObject(process);

	SIZE_T this_offset = NULL;
	SIZE_T total_size = x->size;

	INT64 physical_address = translate_linear(process_base, (ULONG64)x->address + this_offset);
	if (!physical_address)
		return STATUS_UNSUCCESSFUL;

	ULONG64 final_size = find_min(PAGE_SIZE - (physical_address & 0xFFF), total_size);
	SIZE_T bytes_trough = NULL;

	__try {
		read(PVOID(physical_address), (PVOID)((ULONG64)x->buffer + this_offset), final_size, &bytes_trough);
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		return STATUS_ACCESS_VIOLATION;
	}

	return STATUS_SUCCESS;
}

NTSTATUS fba(pba x) {
	if (x->security != code_security)
		return STATUS_UNSUCCESSFUL;

	if (!x->process_id)
		return STATUS_UNSUCCESSFUL;

	PEPROCESS process = NULL;
	PsLookupProcessByProcessId((HANDLE)x->process_id, &process);
	if (!process)
		return STATUS_UNSUCCESSFUL;

	// خروجی باید اشاره‌گر معتبر کاربری کلاینت باشد (قبلاً RtlCopyMemory
	// روی هرچه کلاینت فرستاده بود = کرش کرنل روی اشاره‌گر خراب)
	if (!user_range_ok((ULONG64)(ULONG_PTR)x->address, sizeof(ULONGLONG))) {
		ObDereferenceObject(process);
		return STATUS_INVALID_ADDRESS;
	}

	ULONGLONG image_base = (ULONGLONG)PsGetProcessSectionBaseAddress(process);
	if (!image_base) {
		ObDereferenceObject(process); // refcount leak fix
		return STATUS_UNSUCCESSFUL;
	}

	__try {
		RtlCopyMemory(x->address, &image_base, sizeof(image_base));
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		ObDereferenceObject(process);
		return STATUS_ACCESS_VIOLATION;
	}
	ObDereferenceObject(process);

	return STATUS_SUCCESS;
}

NTSTATUS falloc(palloc x) {
	if (x->security != code_security)
		return STATUS_UNSUCCESSFUL;

	if (!x->process_id || !x->size || x->size > 0x40000000ull)
		return STATUS_UNSUCCESSFUL;

	PEPROCESS process = NULL;
	NTSTATUS pst = PsLookupProcessByProcessId((HANDLE)x->process_id, &process);
	if (!NT_SUCCESS(pst) || !process)
		return STATUS_UNSUCCESSFUL;

	KAPC_STATE apc;
	KeStackAttachProcess(process, &apc);

	PVOID base = NULL;
	SIZE_T size = (SIZE_T)x->size;
	NTSTATUS st = ZwAllocateVirtualMemory(NtCurrentProcess(), &base, 0, &size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);

	// fault-in کردن صفحه‌ها: PTEهای demand-zero هنوز present نیستن و
	// translate_linear صفر برمی‌گردونه → frw شکست → GLE=31 روی اولین write
	if (NT_SUCCESS(st) && base) {
		for (SIZE_T off = 0; off < size; off += PAGE_SIZE) {
			__try {
				*(volatile UCHAR*)((ULONG_PTR)base + off) = 0;
			}
			__except (EXCEPTION_EXECUTE_HANDLER) {
			}
		}
	}

	KeUnstackDetachProcess(&apc);
	ObDereferenceObject(process);

	if (!NT_SUCCESS(st) || !base)
		return STATUS_UNSUCCESSFUL;

	x->address = (ULONGLONG)base;
	return STATUS_SUCCESS;
}

// آیا us به suffix ختم می‌شده؟ (بدون در نظر گرفتن حروف بزرگ/کوچک + مرز "\")
static BOOLEAN ends_with_i(PUNICODE_STRING us, PUNICODE_STRING suffix) {
	if (us->Length < suffix->Length || !us->Buffer)
		return FALSE;

	USHORT off = us->Length - suffix->Length;
	if (off > 0) {
		WCHAR prev = us->Buffer[(off / sizeof(WCHAR)) - 1];
		if (prev != L'\\' && prev != L'/')
			return FALSE;
	}

	UNICODE_STRING tail;
	tail.Buffer = us->Buffer + (off / sizeof(WCHAR));
	tail.Length = suffix->Length;
	tail.MaximumLength = suffix->Length;
	return RtlEqualUnicodeString(&tail, suffix, TRUE);
}

NTSTATUS fmb(pmb x) {
	if (x->security != code_security)
		return STATUS_UNSUCCESSFUL;

	if (!x->process_id || !x->name[0])
		return STATUS_UNSUCCESSFUL;

	PEPROCESS process = NULL;
	NTSTATUS pst = PsLookupProcessByProcessId((HANDLE)x->process_id, &process);
	if (!NT_SUCCESS(pst) || !process)
		return STATUS_UNSUCCESSFUL;

	// WALK-FREE (BSOD fix): the old VA walk (ZwQueryVirtualMemory across the
	// whole target space) faulted inside ntoskrnl on loading/BattlEye-protected
	// games (0xA, param1=0x7fffffff0000, ntoskrnl+0x230919 == fmb+0x919).
	// Guards/SEH cannot catch a fault raised inside the query itself, so we
	// never walk. Answer only the main image from EPROCESS fields - safe in
	// any process state, no attach, no user-memory reads.
	PVOID base = PsGetProcessSectionBaseAddress(process);

	typedef UCHAR* (NTAPI* fnImgFn)(PEPROCESS);
	static fnImgFn pImgFn = NULL;
	if (!pImgFn) {
		UNICODE_STRING u;
		RtlInitUnicodeString(&u, L"PsGetProcessImageFileName");
		pImgFn = (fnImgFn)MmGetSystemRoutineAddress(&u);
	}

	ULONGLONG found = 0;
	if (base && pImgFn) {
		UCHAR* img = pImgFn(process); // ANSI, max 15 chars, e.g. "zula.exe"
		const WCHAR* want = x->name;
		bool match = true;
		for (ULONG i = 0; i < 64; i++) {
			WCHAR a = want[i];
			WCHAR b = img[i] ? (WCHAR)img[i] : 0;
			if (a >= L'A' && a <= L'Z') a = (WCHAR)(a + 32);
			if (b >= L'A' && b <= L'Z') b = (WCHAR)(b + 32);
			if (a != b) { match = false; break; }
			if (!a) break; // both ended
		}
		if (match)
			found = (ULONGLONG)base;
	}

	ObDereferenceObject(process);

	if (!found)
		return STATUS_NOT_FOUND;

	x->base = found;
	return STATUS_SUCCESS;
}

// EXEC_REQUEST: start = آدرس تابع هدف (مثلاً LoadLibraryW در بازی)، arg = پارامتر اولش
typedef struct _exec {
	INT32 security;
	INT32 process_id;
	ULONGLONG start;
	ULONGLONG arg;
} exec, *pexec;

// ntddk/WDF هم ZwCreateThreadEx را declare نمی‌کند و هم ntoskrnl.lib این
// نماد را ندارد (LNK2019) → داینامیک resolve می‌کنیم: اول Zw (PreviousMode
// درست)، بعد Nt (بعضی کیتها فقط Nt را export کرده‌اند)
typedef NTSTATUS(NTAPI* fnCreateThreadEx)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES,
	HANDLE, PVOID, PVOID, ULONG, SIZE_T, SIZE_T, SIZE_T, PVOID);
static fnCreateThreadEx pCreateThreadEx = NULL;

// API قدیمی ZwCreateThread (قبل از Ex) — بعضی سیستم‌ها هنوز export دارند
// (تایپ start routine inline تعریف می‌شود چون PTHREAD_START_ROUTINE در
// WDKهای جدید ممکنه نباشد)
typedef ULONG_PTR(NTAPI* fnThreadStart)(PVOID);
typedef NTSTATUS(NTAPI* fnCreateThread)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES,
	HANDLE, fnThreadStart, PVOID);
static fnCreateThread pCreateThreadOld = NULL;

static NTSTATUS resolve_create_thread_ex(void) {
	if (pCreateThreadEx || pCreateThreadOld)
		return STATUS_SUCCESS;

	UNICODE_STRING u;
	RtlInitUnicodeString(&u, L"ZwCreateThreadEx");
	pCreateThreadEx = (fnCreateThreadEx)MmGetSystemRoutineAddress(&u);
	if (!pCreateThreadEx) {
		RtlInitUnicodeString(&u, L"NtCreateThreadEx");
		pCreateThreadEx = (fnCreateThreadEx)MmGetSystemRoutineAddress(&u);
	}
	if (!pCreateThreadEx) {
		RtlInitUnicodeString(&u, L"ZwCreateThread");
		pCreateThreadOld = (fnCreateThread)MmGetSystemRoutineAddress(&u);
	}
	if (!pCreateThreadEx && !pCreateThreadOld) {
		RtlInitUnicodeString(&u, L"NtCreateThread");
		pCreateThreadOld = (fnCreateThread)MmGetSystemRoutineAddress(&u);
	}

	return (pCreateThreadEx || pCreateThreadOld) ? STATUS_SUCCESS : STATUS_PROCEDURE_NOT_FOUND;
}

NTSTATUS fexec(pexec x) {
	if (x->security != code_security)
		return STATUS_UNSUCCESSFUL;

	if (!x->process_id || !x->start)
		return STATUS_UNSUCCESSFUL;

	// start = RIP ترد جدید در بازی — باید آدرس کاربری بازی باشد؛
	// آدرس کهربایی = ترد با RIP خراب → کرش بی‌جهت بازی
	if (!user_range_ok(x->start, 1))
		return STATUS_INVALID_ADDRESS;

	NTSTATUS rst = resolve_create_thread_ex();
	if (!NT_SUCCESS(rst))
		return rst;

	PEPROCESS process = NULL;
	NTSTATUS pst = PsLookupProcessByProcessId((HANDLE)x->process_id, &process);
	if (!NT_SUCCESS(pst) || !process)
		return STATUS_UNSUCCESSFUL;

	KAPC_STATE apc;
	KeStackAttachProcess(process, &apc);

	HANDLE thread = NULL;
	// ساخت ترد مستقیم در فضای آدرس بازی؛ handle کاربری در کار نیست (BE رد نمی‌کنه)
	// start در بازیهای WOW64 آدرس32بیتیه و کرنل مثل CreateThread معمولی
	// با آن شروع می‌کند (ترد اول هر برنامهٔ x86 هم همین مسیر را طی می‌کند)
	NTSTATUS st = STATUS_PROCEDURE_NOT_FOUND;
	if (pCreateThreadEx) {
		st = pCreateThreadEx(&thread, THREAD_ALL_ACCESS, NULL, NtCurrentProcess(),
			(PVOID)x->start, (PVOID)x->arg, FALSE, 0, 0, 0, NULL);
	}
	else if (pCreateThreadOld) {
		st = pCreateThreadOld(&thread, THREAD_ALL_ACCESS, NULL, NtCurrentProcess(),
			(fnThreadStart)(ULONG_PTR)x->start, (PVOID)x->arg);
	}

	if (NT_SUCCESS(st) && thread)
		ZwClose(thread); // بستن handle خراب نمی‌کنه؛ ترد تا اتمام کارش ادامه میده

	KeUnstackDetachProcess(&apc);
	ObDereferenceObject(process);

	return st; // مثلاً STATUS_ACCESS_DENIED از BE رو مستقیم به کلاینت برمی‌گردون
}

// گزارش وضعیت C6 به kminject: آیا unwind واقعاً ثبت شده؟ (لاگ در kminject.log)
NTSTATUS fuw(puw x) {
	if (x->security != code_security)
		return STATUS_UNSUCCESSFUL;
	x->status = g_unwind_status;
	x->entries = (ULONGLONG)g_unwind_entries;
	return STATUS_SUCCESS;
}

NTSTATUS io_controller(PDEVICE_OBJECT device_obj, PIRP irp) {
	UNREFERENCED_PARAMETER(device_obj);

	NTSTATUS status = { };
	ULONG bytes = { };
	PIO_STACK_LOCATION stack = IoGetCurrentIrpStackLocation(irp);

	ULONG code = stack->Parameters.DeviceIoControl.IoControlCode;
	ULONG size = stack->Parameters.DeviceIoControl.InputBufferLength;

	if (code == code_rw) {
		if (size == sizeof(_rw)) {
			prw req = (prw)(irp->AssociatedIrp.SystemBuffer);

			status = frw(req);
			bytes = sizeof(_rw);
		}
		else
		{
			status = STATUS_INFO_LENGTH_MISMATCH;
			bytes = 0;
		}
	}
	else if (code == code_ba) {
		if (size == sizeof(_ba)) {
			pba req = (pba)(irp->AssociatedIrp.SystemBuffer);

			status = fba(req);
			bytes = sizeof(_ba);
		}
		else
		{
			status = STATUS_INFO_LENGTH_MISMATCH;
			bytes = 0;
		}
	}
	else if (code == code_alloc) {
		if (size == sizeof(_alloc)) {
			palloc req = (palloc)(irp->AssociatedIrp.SystemBuffer);

			status = falloc(req);
			bytes = sizeof(_alloc);
		}
		else
		{
			status = STATUS_INFO_LENGTH_MISMATCH;
			bytes = 0;
		}
	}
	else if (code == code_mb) {
		if (size == sizeof(_mb)) {
			pmb req = (pmb)(irp->AssociatedIrp.SystemBuffer);

			status = fmb(req);
			bytes = sizeof(_mb);
		}
		else
		{
			status = STATUS_INFO_LENGTH_MISMATCH;
			bytes = 0;
		}
	}
	else if (code == code_exec) {
		if (size == sizeof(_exec)) {
			pexec req = (pexec)(irp->AssociatedIrp.SystemBuffer);

			status = fexec(req);
			bytes = sizeof(_exec);
		}
		else
		{
			status = STATUS_INFO_LENGTH_MISMATCH;
			bytes = 0;
		}
	}
	else if (code == code_unwind) {
		if (size == sizeof(_uw)) {
			puw req = (puw)(irp->AssociatedIrp.SystemBuffer);

			status = fuw(req);
			bytes = sizeof(_uw);
		}
		else
		{
			status = STATUS_INFO_LENGTH_MISMATCH;
			bytes = 0;
		}
	}

	irp->IoStatus.Status = status;
	irp->IoStatus.Information = bytes;
	IoCompleteRequest(irp, IO_NO_INCREMENT);

	return status;
}

NTSTATUS unsupported_dispatch(PDEVICE_OBJECT device_obj, PIRP irp) {
	UNREFERENCED_PARAMETER(device_obj);

	irp->IoStatus.Status = STATUS_NOT_SUPPORTED;
	IoCompleteRequest(irp, IO_NO_INCREMENT);

	return irp->IoStatus.Status;
}

NTSTATUS dispatch_handler(PDEVICE_OBJECT device_obj, PIRP irp) {
	UNREFERENCED_PARAMETER(device_obj);

	PIO_STACK_LOCATION stack = IoGetCurrentIrpStackLocation(irp);

	switch (stack->MajorFunction) {
	case IRP_MJ_CREATE:
		break;
	case IRP_MJ_CLOSE:
		break;
	default:
		break;
	}

	IoCompleteRequest(irp, IO_NO_INCREMENT);
	return irp->IoStatus.Status;
}

void unload_drv(PDRIVER_OBJECT drv_obj) {
	NTSTATUS status = { };

	status = IoDeleteSymbolicLink(&link);

	if (!NT_SUCCESS(status))
		return;

	IoDeleteDevice(drv_obj->DeviceObject);
}

NTSTATUS initialize_driver(PDRIVER_OBJECT drv_obj, PUNICODE_STRING path) {
	UNREFERENCED_PARAMETER(path);

	NTSTATUS status = { };
	PDEVICE_OBJECT device_obj = { };

	// نسل‌های قبلی ممکنه هنوز لود باشن (بدون reboot) → اولین اسم آزاد رو بگیر
	// تا آخرین نسخهٔ درایور همیشه قابل دسترس باشه
	const wchar_t* dev_names[] = {
		L"\\Device\\livaexternal",
		L"\\Device\\livaexternal2",
		L"\\Device\\livaexternal3",
		L"\\Device\\livaexternal4"
	};
	const wchar_t* sym_names[] = {
		L"\\DosDevices\\livaexternal",
		L"\\DosDevices\\livaexternal2",
		L"\\DosDevices\\livaexternal3",
		L"\\DosDevices\\livaexternal4"
	};

	status = STATUS_OBJECT_NAME_COLLISION;
	for (int i = 0; i < 4; i++) {
		RtlInitUnicodeString(&name, dev_names[i]);
		RtlInitUnicodeString(&link, sym_names[i]);
		status = IoCreateDevice(drv_obj, 0, &name, FILE_DEVICE_UNKNOWN, FILE_DEVICE_SECURE_OPEN, FALSE, &device_obj);
		if (NT_SUCCESS(status)) {
			status = IoCreateSymbolicLink(&link, &name);
			break;
		}
	}

	if (!NT_SUCCESS(status))
		return status;

	for (int i = 0; i <= IRP_MJ_MAXIMUM_FUNCTION; i++)
		drv_obj->MajorFunction[i] = &unsupported_dispatch;

	device_obj->Flags |= DO_BUFFERED_IO;

	drv_obj->MajorFunction[IRP_MJ_CREATE] = &dispatch_handler;
	drv_obj->MajorFunction[IRP_MJ_CLOSE] = &dispatch_handler;
	drv_obj->MajorFunction[IRP_MJ_DEVICE_CONTROL] = &io_controller;
	drv_obj->DriverUnload = &unload_drv;

	device_obj->Flags &= ~DO_DEVICE_INITIALIZING;

	return status;
}

// با ثبت .pdata نزد هسته، unwind و SEH قاب‌های این درایور دستی‌شده کار
// می‌کنند (درس C6). فقط وقتی هدر PE سر جایش هست ممکن است - یعنی kdmapper
// باید با --copy-header (یا پیش‌فرض جدید patch_kdmapper) اجرا شده باشد.
// اگر ثبت نشود STATUS برمی‌گرداند و DriverEntry از لود شدن امتناع می‌کند
// (fail-fast): درایورِ بدون SEH فعال یعنی BSOD تضمینی بعداً در بازی.
// (g_unwind_entries/g_unwind_status بالای فایل، بعد از struct _uw تعریف شده‌اند)
// ======================= C6 phase B: dynamic function table =======================
// (#95 research): RtlAddFunctionTable is usermode-only - ntoskrnl does NOT
// export it. The kernel's RtlLookupFunctionEntry falls back to an internal
// dynamic-function-table list; we insert one entry for our image (layout from
// the user's symbolized Win11 22621 dump: 0x88 bytes) and MUST verify with the
// exported RtlLookupFunctionEntry before the driver may load.
// NO hardcoded addresses: the list head is discovered by scanning rip-relative
// LEA/MOV operands inside RtlLookupFunctionEntry (and its direct call/jmp
// targets) - targets must sit in a WRITABLE ntoskrnl section and be a
// self-referential (empty) LIST_ENTRY, or a bounded-walkable list of
// DYNAMIC_FUNCTION_TABLE-shaped entries. Anything ambiguous -> fail-fast.
// Locking: append-only, empty-list-gated, published with
// InterlockedExchangePointer (x64 store ordering keeps Flink-walkers
// consistent); concurrent kernel inserters into this list do not exist on a
// stock system (that is exactly why the list is empty). Verification is the
// final gate: if the kernel's own lookup cannot see us, we unlink and refuse
// to load. PatchGuard: none of PG's enumerated 0x109 structures are touched
// (no PsLoadedModuleList / PsInvertedFunctionTable / kernel text / SSDT /
// callbacks) - see KERNEL_LESSONS C6.

typedef struct _C6_DFT {
	LIST_ENTRY ListEntry;               // +0x00
	void* FunctionTable;                // +0x10  our .pdata
	LARGE_INTEGER TimeStamp;            // +0x18
	unsigned long long MinimumAddress;  // +0x20  absolute = base + min(BeginAddress)
	unsigned long long MaximumAddress;  // +0x28  absolute = base + max(EndAddress)
	unsigned long long BaseAddress;     // +0x30  our image base
	void* Callback;                     // +0x38  MUST stay NULL (else walker calls it)
	void* Context;                      // +0x40
	void* OutOfProcessCallbackDll;      // +0x48
	unsigned long Type;                 // +0x50  RF_SORTED = 0 (linker sorts .pdata)
	unsigned long EntryCount;           // +0x54
	unsigned long long TreeNodeMin[3];  // +0x58  _RTL_BALANCED_NODE (0x18) - left zeroed
	unsigned long long TreeNodeMax[3];  // +0x70  _RTL_BALANCED_NODE (0x18) - left zeroed
} C6_DFT;                              // 0x88: dt nt!_DYNAMIC_FUNCTION_TABLE (22621)
static_assert(sizeof(C6_DFT) == 0x88, "C6_DFT layout must match nt!_DYNAMIC_FUNCTION_TABLE");

#define C6_MAX_CAND 64
#define C6_MAX_WIN 16
static unsigned long long g_c6_cand[C6_MAX_CAND];
static int g_c6_ncand;
static unsigned long long g_c6_win[C6_MAX_WIN];
static int g_c6_nwin;
static PBYTE g_c6_nt;                   // discovered ntoskrnl base
static ULONG g_c6_ntsz;                 // its SizeOfImage
static int g_c6_empties;                // empty self-ref list candidates (code-ref)
static int g_c6_shaped;                 // DFT-shaped list candidates
static int g_c6_channel;                // 0=code-ref 1=brute-force 2=failed both

// step ids packed into failure statuses (kminject decodes):
//   0xE0000000 | (step<<19) | (min(cand,255)<<11) | (channel<<8)
//             | (min(empties,15)<<4) | min(shaped,15)
// (failure diagnostics must travel through kdmapper's "DriverEntry returned
//  0x..." line - on the fail path no device exists, so the IOCTL is silent)
#define C6_STEP_BASE_SCAN   1
#define C6_STEP_DISC_NONE   2
#define C6_STEP_DISC_AMBIG  3
#define C6_STEP_MINMAX      4

// characteristics of the ntoskrnl section containing addr (0 = none)
static ULONG c6_nt_sect_chars(unsigned long long addr) {
	if (!g_c6_nt || addr < (unsigned long long)g_c6_nt ||
		addr >= (unsigned long long)g_c6_nt + g_c6_ntsz)
		return 0;
	LONG lf = *(LONG*)(g_c6_nt + 0x3C);
	PBYTE nt = g_c6_nt + lf;
	USHORT nsec = *(USHORT*)(nt + 6);        // FileHeader.NumberOfSections
	USHORT optsz = *(USHORT*)(nt + 20);      // SizeOfOptionalHeader
	PBYTE sh = nt + 24 + optsz;
	ULONG rva = (ULONG)(addr - (unsigned long long)g_c6_nt);
	for (USHORT i = 0; i < nsec; i++) {
		PBYTE s = sh + (ULONG)i * 40;
		ULONG va = *(ULONG*)(s + 12);        // VirtualAddress
		ULONG vsz = *(ULONG*)(s + 8);        // VirtualSize
		ULONG rsz = *(ULONG*)(s + 16);       // SizeOfRawData
		ULONG sz = vsz > rsz ? vsz : rsz;
		if (rva >= va && rva < va + sz)
			return *(ULONG*)(s + 36);        // Characteristics
	}
	return 0;
}

static int c6_sect_writable(unsigned long long a) {
	ULONG c = c6_nt_sect_chars(a);
	return c != 0 && (c & 0x80000000u) != 0; // IMAGE_SCN_MEM_WRITE
}
static int c6_sect_exec(unsigned long long a) {
	ULONG c = c6_nt_sect_chars(a);
	return c != 0 && (c & 0x20000000u) != 0; // IMAGE_SCN_MEM_EXECUTE
}

// walk down from an address inside ntoskrnl to its MZ/PE header; validates the
// address really lies inside that image (so a lower module's MZ can't win).
static PBYTE c6_nt_base_from(void* addr, ULONG* outSize) {
	PBYTE p = (PBYTE)((ULONG_PTR)addr & ~(ULONG_PTR)0xFFF);
	for (int i = 0; i < 0x4000; i++, p -= 0x1000) {
		if (!MmIsAddressValid(p) || *(USHORT*)p != 0x5A4D)
			continue;
		LONG lf = *(LONG*)(p + 0x3C);
		if (lf < 0x40 || lf > 0x400 || !MmIsAddressValid(p + lf + 6))
			continue;
		if (*(ULONG*)(p + lf) != 0x00004550)   // 'PE\0\0'
			continue;
		if (*(USHORT*)(p + lf + 24) != 0x20B)  // PE32+
			continue;
		ULONG sz = *(ULONG*)(p + lf + 24 + 56); // Optional.SizeOfImage
		if (sz < 0x10000 || sz > 0x4000000)
			continue;
		if ((ULONG_PTR)addr < (ULONG_PTR)p || (ULONG_PTR)addr >= (ULONG_PTR)p + sz)
			continue;
		*outSize = sz;
		return p;
	}
	return NULL;
}

static void c6_cand_add(unsigned long long t) {
	if (!c6_sect_writable(t))
		return;
	for (int i = 0; i < g_c6_ncand; i++)
		if (g_c6_cand[i] == t)
			return;
	if (g_c6_ncand < C6_MAX_CAND)
		g_c6_cand[g_c6_ncand++] = t;
}

// Scan one code window: (1) rip-relative LEA(8D)/MOV(8B/89) operands whose
// ModRM is mod=00 rm=101 (that encoding is exclusively [rip+disp32]) and whose
// target lands in a writable ntoskrnl section -> candidates; (2) direct
// call/jmp rel32 into ntoskrnl .text -> extra windows (depth grows via
// g_c6_nwin, capped by caller).
static void c6_scan_window(unsigned long long w, unsigned long wlen) {
	if (wlen < 8 || !MmIsAddressValid((PVOID)w))
		return;
	PBYTE b = (PBYTE)w;
	// (1a) rip-relative operands: any ModRM op that can take [rip+d32]
	for (unsigned long p = 3; p + 4 <= wlen; p++) {
		if ((b[p - 1] & 0xC7) != 0x05)         // ModRM: mod=00 rm=101
			continue;
		unsigned char op = b[p - 2];
		if (op != 0x8D && op != 0x8B && op != 0x89 && op != 0x8A &&
			op != 0x88 && op != 0xC6 && op != 0xC7 && op != 0x81 &&
			op != 0x83 && op != 0x80 && op != 0xF6 && op != 0xF7)
			continue;
		long disp = *(long*)(b + p);
		unsigned long long tgt = w + p + 4 + (long long)disp;
		c6_cand_add(tgt);
	}
	// (1b) direct call/jmp rel32 -> follow into ntoskrnl .text
	for (unsigned long p = 0; p + 5 <= wlen; p++) {
		if (b[p] != 0xE8 && b[p] != 0xE9)      // call rel32 / jmp rel32
			continue;
		long disp = *(long*)(b + p + 1);
		unsigned long long tgt = w + p + 5 + (long long)disp;
		if (!c6_sect_exec(tgt))
			continue;
		int seen = 0;
		for (int i = 0; i < g_c6_nwin; i++)
			if (g_c6_win[i] == tgt) { seen = 1; break; }
		if (!seen && g_c6_nwin < C6_MAX_WIN)
			g_c6_win[g_c6_nwin++] = tgt;
	}
	// (1c) indirect call/jmp [rip+disp32] (FF 15 / FF 25): dereference the
	// pointer slot and follow it if it lands in ntoskrnl .text
	for (unsigned long p = 0; p + 6 <= wlen; p++) {
		if (b[p] != 0xFF || (b[p + 1] != 0x15 && b[p + 1] != 0x25))
			continue;
		long disp = *(long*)(b + p + 2);
		unsigned long long slot = w + p + 6 + (long long)disp;
		if (!MmIsAddressValid((PVOID)slot))
			continue;
		unsigned long long tgt = *(unsigned long long*)slot;
		if (!c6_sect_exec(tgt))
			continue;
		int seen = 0;
		for (int i = 0; i < g_c6_nwin; i++)
			if (g_c6_win[i] == tgt) { seen = 1; break; }
		if (!seen && g_c6_nwin < C6_MAX_WIN)
			g_c6_win[g_c6_nwin++] = tgt;
	}
}

// Walk a candidate list head and require every entry to look like a
// DYNAMIC_FUNCTION_TABLE, closing back at the head within `limit` steps.
// PsLoadedModuleList fails this (hundreds of entries / different shape).
static int c6_list_is_dft(unsigned long long head, int limit) {
	unsigned long long e = *(unsigned long long*)head;
	int n = 0;
	while (e != head) {
		if (++n > limit)
			return 0;
		if (e < 0xFFFF000000000000ULL || !MmIsAddressValid((PVOID)e) ||
			!MmIsAddressValid((PVOID)(e + 0x58)))
			return 0;
		unsigned long long ftab = *(unsigned long long*)(e + 0x10);
		unsigned long long mn = *(unsigned long long*)(e + 0x20);
		unsigned long long mx = *(unsigned long long*)(e + 0x28);
		unsigned long long ba = *(unsigned long long*)(e + 0x30);
		unsigned long typ = *(unsigned long*)(e + 0x50);
		unsigned long cnt = *(unsigned long*)(e + 0x54);
		if (ftab < 0xFFFF000000000000ULL || ba < 0xFFFF000000000000ULL)
			return 0;
		if (mn >= mx || typ > 3 || cnt == 0 || cnt > 0x10000)
			return 0;
		e = *(unsigned long long*)e;           // Flink
	}
	return n >= 1;
}

// Fallback channel: the code-ref scan can miss the list (clipped windows,
// exotic call forms). Scan ALL writable ntoskrnl sections for a NON-EMPTY
// list whose every entry parses as DYNAMIC_FUNCTION_TABLE and closes back at
// the head within `limit` steps (PsLoadedModuleList and pointer tables fail
// both). Empty lists cannot be told apart from the dozens of other empty
// lists by data alone - those still require the code-ref channel.
static unsigned long long c6_brute_dft_list(const char** step, int* stepId) {
	LONG lf = *(LONG*)(g_c6_nt + 0x3C);
	PBYTE nt = g_c6_nt + lf;
	USHORT nsec = *(USHORT*)(nt + 6);
	USHORT optsz = *(USHORT*)(nt + 20);
	PBYTE sh = nt + 24 + optsz;
	int found = 0;
	unsigned long long res = 0;
	for (USHORT i = 0; i < nsec && found < 2; i++) {
		PBYTE s = sh + (ULONG)i * 40;
		if ((*(ULONG*)(s + 36) & 0x80000000u) == 0)
			continue;                           // not writable
		ULONG va = *(ULONG*)(s + 12);
		ULONG vsz = *(ULONG*)(s + 8);
		ULONG rsz = *(ULONG*)(s + 16);
		ULONG sz = vsz > rsz ? vsz : rsz;
		unsigned long long a = ((unsigned long long)g_c6_nt + va + 7) & ~7ULL;
		unsigned long long end = (unsigned long long)g_c6_nt + va + sz;
		for (; a + 16 <= end; a += 8) {
			unsigned long long f = *(unsigned long long*)a;
			if (f < 0xFFFF000000000000ULL || f == a)
				continue;                       // empty / user / junk
			if (!MmIsAddressValid((PVOID)f))
				continue;
			if (c6_list_is_dft(a, 32)) {
				found++;
				res = a;
			}
		}
	}
	g_c6_shaped = found;
	if (found == 1)
		return res;
	if (found > 1) {
		*step = "discover_list_ambiguous";
		*stepId = C6_STEP_DISC_AMBIG;
	}
	else {
		*step = "discover_list_none";
		*stepId = C6_STEP_DISC_NONE;
	}
	return 0;
}

// Discover the kernel dynamic-function-table list head. Sets *step/*stepId
// for c6_failp. Returns 0 on failure.
static unsigned long long c6_discover_list(void* fn, const char** step, int* stepId) {
	g_c6_ncand = 0;
	g_c6_nwin = 0;
	g_c6_empties = 0;
	g_c6_shaped = 0;
	g_c6_channel = 2;
	*step = "ntoskrnl_base_scan";
	*stepId = C6_STEP_BASE_SCAN;
	g_c6_nt = c6_nt_base_from(fn, &g_c6_ntsz);
	if (!g_c6_nt)
		return 0;
	*step = "scan_lookup_windows";
	g_c6_win[g_c6_nwin++] = (unsigned long long)fn;
	for (int i = 0; i < g_c6_nwin; i++)       // windows may grow while scanning
		c6_scan_window(g_c6_win[i], i == 0 ? 0x800 : 0x400);
	*step = "discover_list_none";
	*stepId = C6_STEP_DISC_NONE;
	g_c6_channel = 0;
	// preferred: an EMPTY self-referential list (the dynamic list on stock
	// systems; PsLoadedModuleList is never empty)
	int empties = 0;
	unsigned long long found = 0;
	for (int i = 0; i < g_c6_ncand; i++) {
		unsigned long long t = g_c6_cand[i];
		if (!MmIsAddressValid((PVOID)(t + 8)))
			continue;
		if (*(unsigned long long*)t == t && *(unsigned long long*)(t + 8) == t) {
			empties++;
			found = t;
		}
	}
	g_c6_empties = empties;
	if (empties == 1)
		return found;
	if (empties > 1) {
		*step = "discover_list_ambiguous";
		*stepId = C6_STEP_DISC_AMBIG;
		return 0;
	}
	// code-ref candidates that are non-empty lists of DFT-shaped entries
	int shaped = 0;
	found = 0;
	for (int i = 0; i < g_c6_ncand; i++) {
		unsigned long long t = g_c6_cand[i];
		if (!MmIsAddressValid((PVOID)t))
			continue;
		if (c6_list_is_dft(t, 32)) {
			shaped++;
			found = t;
		}
	}
	g_c6_shaped = shaped;
	if (shaped == 1)
		return found;
	if (shaped > 1) {
		*step = "discover_list_ambiguous";
		*stepId = C6_STEP_DISC_AMBIG;
		return 0;
	}
	// channel 1: brute-force the writable sections (covers missed code-refs)
	g_c6_channel = 1;
	return c6_brute_dft_list(step, stepId);
}

// هر شکست با نام مرحله + STATUS جداگانه لاگ می‌شود (کانال اصلی دیدنِ status:
// kdmapper output "DriverEntry returned 0x..." و IOCTL code_unwind در kminject.log)
static NTSTATUS c6_fail(const char* step, NTSTATUS st) {
	DbgPrint("faststep: C6 register_unwind FAILED at step=%s status=0x%08X\n", step, (unsigned)st);
	return st;
}

// شکست‌های discovery با status بسته‌بندی‌شده برمی‌گردند چون در مسیر شکست
// دستگاه IOCTL ساخته نمی‌شود — kdmapper تنها کانال چاپ است و kminject آن را
// decode می‌کند: 0xE0000000 | (step<<19) | (min(cand,255)<<11) |
// (channel<<8) | (min(empties,15)<<4) | min(shaped,15)
static NTSTATUS c6_failp(int step, const char* name) {
	unsigned cand = (unsigned)(g_c6_ncand > 255 ? 255 : g_c6_ncand);
	unsigned ch = (unsigned)(g_c6_channel & 7);
	unsigned emp = (unsigned)(g_c6_empties > 15 ? 15 : g_c6_empties);
	unsigned shp = (unsigned)(g_c6_shaped > 15 ? 15 : g_c6_shaped);
	NTSTATUS st = (NTSTATUS)(0xE0000000u | ((unsigned)step << 19) |
		(cand << 11) | (ch << 8) | (emp << 4) | shp);
	DbgPrint("faststep: C6 FAILED step=%s id=%d cand=%d empties=%d shaped=%d channel=%d status=0x%08X\n",
		name, step, g_c6_ncand, g_c6_empties, g_c6_shaped, g_c6_channel, (unsigned)st);
	return st;
}

static NTSTATUS register_unwind(void);      // defined below (used for its address in verify)

// Phase B: fill one DYNAMIC_FUNCTION_TABLE for our image, append it to the
// discovered list, then verify with the kernel's own RtlLookupFunctionEntry.
// Any failure unlinks/frees what we touched and returns a distinct status.
static NTSTATUS c6_register_dynamic(PBYTE base, ULONG dirRva, ULONG entries, ULONG* outEntries) {
	const char* step = "";
	UNICODE_STRING uLookup;
	RtlInitUnicodeString(&uLookup, L"RtlLookupFunctionEntry");
	fnLookupFunctionEntry pLookup =
		(fnLookupFunctionEntry)MmGetSystemRoutineAddress(&uLookup);
	if (!pLookup)
		return c6_fail("resolve_RtlLookupFunctionEntry", STATUS_PROCEDURE_NOT_FOUND);

	int stepId = 0;
	unsigned long long head = c6_discover_list((void*)pLookup, &step, &stepId);
	if (!head)
		return c6_failp(stepId, step);        // packed 0xE00000xx (see c6_failp)
	DbgPrint("faststep: C6 discovered dynamic list head=%p (cand=%d win=%d)\n",
		(void*)head, g_c6_ncand, g_c6_nwin);

	// min/max over our .pdata entries (absolute addresses)
	unsigned long long mn = ~0ULL, mx = 0;
	PBYTE pd = base + dirRva;
	for (ULONG i = 0; i < entries; i++) {
		ULONG b0 = *(ULONG*)(pd + (ULONG)i * 12);
		ULONG e0 = *(ULONG*)(pd + (ULONG)i * 12 + 4);
		if (b0 < mn) mn = b0;
		if (e0 > mx) mx = e0;
	}
	if (mn >= mx)
		return c6_failp(C6_STEP_MINMAX, "pdata_minmax");

	C6_DFT* d = (C6_DFT*)ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(C6_DFT), 'C6wf');
	if (!d)
		return c6_fail("alloc_dft", STATUS_INSUFFICIENT_RESOURCES);
	RtlZeroMemory(d, sizeof(*d));           // Callback/Context/TimeStamp/TreeNode* stay 0
	d->FunctionTable = pd;
	d->MinimumAddress = (unsigned long long)base + mn;
	d->MaximumAddress = (unsigned long long)base + mx;
	d->BaseAddress = (unsigned long long)base;
	d->Type = 0;                            // RF_SORTED
	d->EntryCount = entries;

	// Append at tail (empty-list-gated design - see block comment above).
	// Publish with interlocked stores: field writes above are ordered before
	// the link becomes visible to Flink-walkers on x64.
	PLIST_ENTRY headE = (PLIST_ENTRY)head;
	PLIST_ENTRY tail = headE->Blink;        // empty => tail == head
	d->ListEntry.Flink = headE;
	d->ListEntry.Blink = tail;
	InterlockedExchangePointer((PVOID volatile*)&tail->Flink, &d->ListEntry);
	InterlockedExchangePointer((PVOID volatile*)&headE->Blink, &d->ListEntry);

	// ---- the gate: the kernel's own lookup must see us ----
	unsigned long long imgBase = 0;
	void* found = pLookup((unsigned long long)(ULONG_PTR)&register_unwind, &imgBase, NULL);
	if (!found || imgBase != (unsigned long long)base) {
		PLIST_ENTRY f = d->ListEntry.Flink;
		PLIST_ENTRY b = d->ListEntry.Blink;
		b->Flink = f;                       // RemoveEntryList - nobody else modifies
		f->Blink = b;                       // this list while we are the only entry
		ExFreePool(d);
		return c6_fail("verify_RtlLookupFunctionEntry (kernel lookup does not see dynamic entries)",
			STATUS_NOT_SUPPORTED);
	}
	*outEntries = entries;
	DbgPrint("faststep: C6 dynamic entry dft=%p verified by RtlLookupFunctionEntry (entries=%lu)\n",
		d, entries);
	return STATUS_SUCCESS;
}

static NTSTATUS register_unwind(void) {
	PBYTE base = (PBYTE)&__ImageBase;
	if (!MmIsAddressValid(base))
		return c6_fail("valid_base (headers stripped - no --copy-header)", STATUS_INVALID_IMAGE_FORMAT);
	if (*(USHORT*)base != 0x5A4D)               // 'MZ'
		return c6_fail("mz_magic", STATUS_INVALID_IMAGE_FORMAT);
	LONG lfanew = *(LONG*)(base + 0x3C);
	if (lfanew < 0x40 || lfanew > 0x1000)
		return c6_fail("e_lfanew_range", STATUS_INVALID_IMAGE_FORMAT);
	PBYTE nt = base + lfanew;
	// 'PE\0\0' + make sure the optional header + DataDirectory[3] are readable
	if (!MmIsAddressValid(nt + 24 + 144) || *(ULONG*)nt != 0x00004550)
		return c6_fail("pe_signature_or_dir3_unreadable", STATUS_INVALID_IMAGE_FORMAT);
	PBYTE opt = nt + 24;
	if (*(USHORT*)opt != 0x20B)                  // PE32+ only
		return c6_fail("optional_magic_not_pe32plus", STATUS_INVALID_IMAGE_FORMAT);
	if (*(ULONG*)(opt + 108) < 4)                // NumberOfRvaAndSizes
		return c6_fail("num_rva_and_sizes", STATUS_INVALID_IMAGE_FORMAT);
	ULONG dirRva = *(ULONG*)(opt + 112 + 3 * 8); // EXCEPTION = index 3
	ULONG dirSize = *(ULONG*)(opt + 112 + 3 * 8 + 4);
	if (!dirRva || dirSize < 12)
		return c6_fail("exception_directory_empty", STATUS_NOT_FOUND); // no/broken .pdata
	if (!MmIsAddressValid(base + dirRva))
		return c6_fail("pdata_not_mapped", STATUS_INVALID_IMAGE_FORMAT);
	ULONG entries = dirSize / 12;                 // RUNTIME_FUNCTION = 12 bytes (x64)
	if (entries == 0 || entries > 0x10000)
		return c6_fail("entries_range", STATUS_INVALID_IMAGE_FORMAT);
	// فاز B: مسیر RtlAddFunctionTable کنار رفت (export نیست، #95) - درج در
	// لیست dynamic function table هسته + تأیید اجباری با RtlLookupFunctionEntry
	ULONG got = 0;
	NTSTATUS st = c6_register_dynamic(base, dirRva, entries, &got);
	if (!NT_SUCCESS(st))
		return st;                               // distinct status per step (see c6_fail log)
	g_unwind_entries = got;
	g_unwind_status = STATUS_SUCCESS;
	DbgPrint("faststep: C6 unwind registered (%lu entries) via dynamic function table\n", got);
	return STATUS_SUCCESS;
}

// C6 fail-fast control (سوییچ موقت تشخیصی - پیش‌فرض ON):
//   1 = اگر ثبت unwind شکست بخورد درایور لود نمی‌شود (امن؛ هیچ نیمه‌شکستی نمی‌ماند)
//   0 = لود با لاگِ صرف (فقط برای دیباگ - SEH مرده است و C6 BSOD می‌تواند برگردد)
#define C6_FAIL_FAST 1

NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath) {
	UNREFERENCED_PARAMETER(DriverObject);
	UNREFERENCED_PARAMETER(RegistryPath);

	// C6 fail-fast: بدون جدول unwind، هر __try/__except مرده است و اولین
	// exception در بازی = BSOD 0xA (RtlpxVirtualUnwind). پس یا درست لود
	// می‌شود یا اصلاً لود نمی‌شود — هرگز نیمه‌فعال نه.
	NTSTATUS u = register_unwind();
	if (!NT_SUCCESS(u)) {
		g_unwind_status = u;
		DbgPrint("faststep: C6 unwind NOT registered (0x%08X) - C6_FAIL_FAST=%d\n", u, C6_FAIL_FAST);
#if C6_FAIL_FAST
		return u;                               // kdmapper: DriverEntry returned 0x...
#else
		// فقط دیباگ: درایور لود می‌شود ولی kminject باز هم status!=0 را FAIL می‌کند
		return IoCreateDriver(NULL, &initialize_driver);
#endif
	}
	return IoCreateDriver(NULL, &initialize_driver);
}
