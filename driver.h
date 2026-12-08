#pragma once
#include <Windows.h>
#include <cstdint>
#include <iostream>

// ============================================================================
// لایه کاربری برای درایور livaexternal.sys (از پوشه اموزش — drv.cpp)
// ارتباط از طریق DeviceIoControl — خواندن/نوشتن حافظه فیزیکی (Bypass آنتی‌چیت)
//
// نکته مهم: درایور (frw در drv.cpp) یک درخواست را فقط تا «انتهای صفحه ۴KB»
// می‌خواند؛ بنابراین هر درخواست باید داخل یک صفحه بماند. read_buffer همین
// تقسیم‌بندی را انجام می‌دهد تا خواندن‌های بزرگ (ماتریس ۶۴ بایتی، اسم مدل
// ۱۲۷ بایتی و...) سالم برسند و دیگر داده ناقص/خراب در تست‌لاگ دیده نشود.
// ============================================================================

#define DRIVER_DEVICE L"\\\\.\\livaexternal"

#define CTL_CODE_RW   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x75, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#define CTL_CODE_BA   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x76, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#define CTL_CODE_ALLOC CTL_CODE(FILE_DEVICE_UNKNOWN, 0x77, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#define CTL_CODE_MB    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x78, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#define CTL_CODE_EXEC  CTL_CODE(FILE_DEVICE_UNKNOWN, 0x79, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
// C6: پرسش وضعیت ثبت unwind از درایور (drv.sys قدیمی این را ندارد)
#define CTL_CODE_UNWIND CTL_CODE(FILE_DEVICE_UNKNOWN, 0x7A, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#define CODE_SECURITY 0x85b3e12
// کد خطای سفارشی: درایورِ قدیمی (بدون IOCTLهای جدید) صفر بایت برمی‌گرداند
#define KMI_ERROR_OLD_DRIVER 0xE0000001u

typedef struct _RW_REQUEST {
    INT32  security;
    INT32  process_id;
    ULONGLONG address;
    ULONGLONG buffer;
    ULONGLONG size;
    BOOLEAN write;
} RW_REQUEST, *PRW_REQUEST;

// توجه: فیلد address باید «مقدار» ULONGLONG باشد نه «اشاره‌گر»؛
// اندازه‌ی اشاره‌گر بین Win32 (۴ بایت) و کرنل x64 (۸ بایت) فرق دارد و باعث
// می‌شد InputBufferLength برابر ۱۲ بیاید در حالی که کرنل ۱۶ انتظار دارد
// (STATUS_INFO_LENGTH_MISMATCH و شکست همیشگی find_image).
// با ULONGLONG، اندازه‌ی ساختار در هر دو بیت دقیقاً ۱۶ بایت می‌شود.
typedef struct _BA_REQUEST {
    INT32  security;
    INT32  process_id;
    ULONGLONG address; // آدرس بافر مقصد (بدون اشاره‌گر — layout ثابت)
} BA_REQUEST, *PBA_REQUEST;

// تخصیص حافظه در پروسهٔ هدف — معادل VirtualAllocEx از داخل کرنل
// (BE تخصیص کاربری رو با gle=5 رد می‌کرد؛ این مسیر از آن عبور می‌کند)
typedef struct _ALLOC_REQUEST {
    INT32  security;
    INT32  process_id;
    ULONGLONG size;    // ورودی
    ULONGLONG address; // خروجی
} ALLOC_REQUEST, *PALLOC_REQUEST;

// پیدا کردن پایهٔ ماژول (مثلاً kernel32.dll) داخل پروسهٔ هدف
typedef struct _MB_REQUEST {
    INT32  security;
    INT32  process_id;
    ULONGLONG base;    // خروجی
    WCHAR  name[64];   // ورودی
} MB_REQUEST, *PMB_REQUEST;

// گارد سازگاری با کرنل x64: درایور InputBufferLength را دقیقاً با sizeof ساختار خودش
// مقایسه می‌کند (وگرنه STATUS_INFO_LENGTH_MISMATCH و شکست بی‌صدا). این static_assertها
// هر تغییری در layout را همان موقع بیلد متوقف می‌کنند.
static_assert(sizeof(RW_REQUEST) == 40, "RW_REQUEST must be 40 bytes to match kernel _rw");
static_assert(sizeof(BA_REQUEST) == 16, "BA_REQUEST must be 16 bytes to match kernel _ba");
static_assert(sizeof(ALLOC_REQUEST) == 24, "ALLOC_REQUEST must be 24 bytes to match kernel _alloc");
static_assert(sizeof(MB_REQUEST) == 144, "MB_REQUEST must be 144 bytes to match kernel _mb");

// ساخت ترد کاربری در بازی از داخل کرنل (BE ساخت ترد کاربری رو رد می‌کنه)
typedef struct _EXEC_REQUEST {
    INT32     security;
    INT32     process_id;
    ULONGLONG start;   // آدرس تابع هدف (مثلاً LoadLibraryW)
    ULONGLONG arg;     // پارامتر اول تابع
} EXEC_REQUEST, *PEXEC_REQUEST;
static_assert(sizeof(EXEC_REQUEST) == 24, "EXEC_REQUEST must be24 bytes to match kernel _exec");

// وضعیت ثبت unwind (C6) — خروجی IOCTL CTL_CODE_UNWIND از drv.sys
typedef struct _UW_REQUEST {
    INT32  security;
    INT32  status;      // خروجی: STATUS_SUCCESS (0) = mode 0 یا mode 3
    ULONGLONG entries;  // خروجی: تعداد RUNTIME_FUNCTION؛ 0+status=0 → mode 3 (fault-free)
} UW_REQUEST, *PUW_REQUEST;
static_assert(sizeof(UW_REQUEST) == 16, "UW_REQUEST must be 16 bytes to match kernel _uw");

namespace driver {

extern HANDLE driver_handle;
extern uint32_t process_id;

// آیا هندل درایور باز و وصل است؟
bool is_connected();

// آیا درایورِ وصل‌شده IOCTLهای جدید (alloc/mb) را دارد؟
// نسخهٔ قدیمی device را باز می‌کند ولی دستور ناشناخته را SUCCESS+0 بایت
// برمی‌گرداند؛ این probe با pid=0 آن را تشخیص می‌دهد.
inline bool is_new_driver() {
    if (!is_connected()) return false;
    MB_REQUEST req = { 0 };
    req.security = CODE_SECURITY; // pid=0 → درایور جدید رد می‌کند (FALSE)
    DWORD bytes = 0;
    BOOL ok = DeviceIoControl(driver_handle, CTL_CODE_MB, &req, sizeof(req), &req, sizeof(req), &bytes, nullptr);
    if (ok && bytes < sizeof(MB_REQUEST)) return false; // قدیمی: ناشناخته → TRUE +0
    return true;
}

// C6: آیا درایور قابل استفاده است؟
// mode 0 = جدول unwind ثبت شده (drvهای قدیمی‌تر C6)
// mode 3 = fault-free (درایور #98: بدون registration — هیچ مسیری exception نمی‌دهد)
// 1 = drv خیلی قدیمی (بدون این IOCTL) | 2 = FAILED
inline int unwind_status(int32_t* status_out, unsigned long long* entries_out) {
    if (!is_connected()) return 2;
    UW_REQUEST req = { 0 };
    req.security = CODE_SECURITY;
    DWORD bytes = 0;
    BOOL ok = DeviceIoControl(driver_handle, CTL_CODE_UNWIND, &req, sizeof(req), &req, sizeof(req), &bytes, nullptr);
    if (!ok || bytes < sizeof(UW_REQUEST)) return 1; // قدیمی: ناشناخته → TRUE +0
    if (status_out) *status_out = req.status;
    if (entries_out) *entries_out = req.entries;
    if (req.status != 0) return 2;
    return (req.entries > 0) ? 0 : 3; // entries=0 + status=0 → mode 3 fault-free
}

// باز کردن هندل به درایور (باید درایور livaexternal.sys لود شده باشد)
bool find_driver();

// خواندن امن بافر بزرگ: تقسیم به تکه‌های داخل-صفحه‌ای (هر درخواست DeviceIoControl
// فقط تا مرز صفحه ۴KB)؛ در صورت شکست false برمی‌گرداند (LastError تنظیم می‌شود)
bool read_buffer(uintptr_t address, void* buffer, DWORD size);

// خواندن یک مقدار از طریق درایور (بدون ReadProcessMemory)
template <typename T>
T read(uintptr_t address) {
    T buffer{};
    read_buffer(address, &buffer, (DWORD)sizeof(T));
    return buffer;
}

// نوشتن به حافظه هدف از طریق درایور (این پروژه فقط-خواندنی است؛ برای کامل بودن API)
template <typename T>
bool write(uintptr_t address, const T& value) {
    if (!is_connected())
        return false;

    RW_REQUEST req = { 0 };
    req.security   = CODE_SECURITY;
    req.process_id = process_id;
    req.address    = (ULONGLONG)address;
    req.buffer     = (ULONGLONG)&value;
    req.size       = sizeof(T);
    req.write      = TRUE;

    DWORD bytes = 0;
    return DeviceIoControl(driver_handle, CTL_CODE_RW, &req, sizeof(req), nullptr, 0, &bytes, nullptr) != FALSE;
}

// دریافت آدرس پایه تصویر اصلی پروسه (zula.exe) از طریق درایور
// (PsGetProcessSectionBaseAddress در کرنل — بدون ReadProcessMemory/PEB)
uintptr_t find_image(uint32_t pid);

// تخصیص حافظه در پروسهٔ هدف از داخل کرنل (جایگزین VirtualAllocEx مسدودشده)
// در صورت موفقیت آدرس در پروسهٔ هدف برمی‌گردد
bool alloc_memory(uint32_t pid, uint64_t size, uintptr_t* out_address);

// نوشتن بافر در پروسهٔ هدف از طریق درایور — تقسیم‌بندی شده تا هر درخواست
// داخل یک صفحهٔ ۴KB بماند (محدودیت frw). از process_id سراسری استفاده می‌کند.
bool write_buffer(uintptr_t address, const void* data, DWORD size);

// ساخت ترد در بازی از طریق کرنل (ZwCreateThreadEx) — جایگزین CreateRemoteThread
bool create_thread(uint32_t pid, uintptr_t start, uintptr_t arg);

// پایهٔ یک ماژول (مثل L"kernel32.dll") داخل پروسهٔ هدف — صفر اگر پیدا نشود
uintptr_t module_base(uint32_t pid, const wchar_t* name);

} // namespace driver
