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
#define CODE_SECURITY 0x85b3e12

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

// گارد سازگاری با کرنل x64: درایور InputBufferLength را دقیقاً با sizeof ساختار خودش
// مقایسه می‌کند (وگرنه STATUS_INFO_LENGTH_MISMATCH و شکست بی‌صدا). این static_assertها
// هر تغییری در layout را همان موقع بیلد متوقف می‌کنند.
static_assert(sizeof(RW_REQUEST) == 40, "RW_REQUEST must be 40 bytes to match kernel _rw");
static_assert(sizeof(BA_REQUEST) == 16, "BA_REQUEST must be 16 bytes to match kernel _ba");

namespace driver {

extern HANDLE driver_handle;
extern uint32_t process_id;

// آیا هندل درایور باز و وصل است؟
bool is_connected();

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

} // namespace driver
