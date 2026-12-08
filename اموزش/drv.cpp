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
// headers by raw offset and resolves RtlAddFunctionTable at runtime
// (rule 8: MmGetSystemRoutineAddress, never a hard extern).
typedef BOOLEAN (NTAPI* fnAddFunctionTable)(void* FunctionTable, ULONG EntryCount, ULONG64 BaseAddress);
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
// هر شکست با نام مرحله + STATUS جداگانه لاگ می‌شود (کانال اصلی دیدنِ status:
// kdmapper output "DriverEntry returned 0x..." و IOCTL code_unwind در kminject.log)
static NTSTATUS c6_fail(const char* step, NTSTATUS st) {
	DbgPrint("faststep: C6 register_unwind FAILED at step=%s status=0x%08X\n", step, (unsigned)st);
	return st;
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
	static fnAddFunctionTable pAdd = NULL;
	if (!pAdd) {
		UNICODE_STRING u;
		RtlInitUnicodeString(&u, L"RtlAddFunctionTable");
		pAdd = (fnAddFunctionTable)MmGetSystemRoutineAddress(&u);
	}
	if (!pAdd)
		// تحقیق (OSR2024 + export enumeration ntoskrnl + MS docs): این API
		// فقط در ntdll/kernel32 کاربری وجود دارد و ntoskrnl export نمی‌کند.
		return c6_fail("resolve_RtlAddFunctionTable (NOT exported by ntoskrnl)", STATUS_PROCEDURE_NOT_FOUND);
	ULONG entries = dirSize / 12;                 // RUNTIME_FUNCTION = 12 bytes (x64)
	if (!pAdd(base + dirRva, entries, (ULONG64)base))
		return c6_fail("call_RtlAddFunctionTable_returned_FALSE", STATUS_UNSUCCESSFUL);
	g_unwind_entries = entries;
	g_unwind_status = STATUS_SUCCESS;
	DbgPrint("faststep: C6 unwind registered (%lu entries) base=%p\n", entries, base);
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
