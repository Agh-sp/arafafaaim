#include "driver.h"
#include <iostream>
#include <wchar.h>

namespace driver {

HANDLE driver_handle = INVALID_HANDLE_VALUE;
uint32_t process_id = 0;

bool is_connected() {
    return driver_handle && driver_handle != INVALID_HANDLE_VALUE;
}

bool create_thread(uint32_t pid, uintptr_t start, uintptr_t arg)
{
    if (!is_connected() || !pid || !start) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }

    EXEC_REQUEST req = { 0 };
    req.security = CODE_SECURITY;
    req.process_id = (INT32)pid;
    req.start = (ULONGLONG)start;
    req.arg = (ULONGLONG)arg;

    DWORD bytes = 0;
    if (!DeviceIoControl(driver_handle, CTL_CODE_EXEC, &req, sizeof(req), &req, sizeof(req), &bytes, nullptr)) {
        return false; // GLE مستقیم از status کرنل (مثلاً5 = BE رد کرد)
    }
    if (bytes < sizeof(EXEC_REQUEST)) {
        SetLastError(KMI_ERROR_OLD_DRIVER);
        return false;
    }
    return true;
}

bool find_driver() {
    // بستن هندل قبلی (در صورت فراخوانی دوباره)
    if (is_connected()) {
        CloseHandle(driver_handle);
        driver_handle = INVALID_HANDLE_VALUE;
    }

    // جدیدترین نسخه اول: هر rebuild در حالی که نسل‌های قبل لودن، اسم جدید
    // می‌گیرد (livaexternal → livaexternal2 → livaexternal3)
    const wchar_t* devices[] = { L"\\\\.\\livaexternal4", L"\\\\.\\livaexternal3", L"\\\\.\\livaexternal2", DRIVER_DEVICE };
    for (int i = 0; i < 4; i++) {
        HANDLE h = CreateFileW(
            devices[i],
            GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr,
            OPEN_EXISTING,
            0,
            nullptr
        );
        if (h != INVALID_HANDLE_VALUE && h) {
            driver_handle = h;
            std::cout << "[driver] opened " << (i == 0 ? "livaexternal4" : i == 1 ? "livaexternal3" : i == 2 ? "livaexternal2" : "livaexternal") << std::endl;
            return true;
        }
    }

    // خطا اینجا پرینت نمی‌شود تا هر ۳ ثانیه در کنسول اسپم نشود؛
    // kminject/zulaext یک‌بار با GetLastError لاگ می‌کنند
    driver_handle = INVALID_HANDLE_VALUE;
    return false;
}

bool read_buffer(uintptr_t address, void* buffer, DWORD size)
{
    if (!buffer || size == 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }
    if (!is_connected()) {
        SetLastError(ERROR_INVALID_HANDLE);
        return false;
    }
    if (!process_id) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }

    uint8_t* dst = (uint8_t*)buffer;
    DWORD done = 0;
    while (done < size)
    {
        uintptr_t cur = address + done;
        // هر درخواست نباید از مرز صفحه ۴KB عبور کند (محدودیت frw در drv.cpp)
        DWORD pageLeft = 0x1000u - (DWORD)(cur & 0xFFFu);
        DWORD chunk = size - done;
        if (chunk > pageLeft)
            chunk = pageLeft;

        RW_REQUEST req = { 0 };
        req.security   = CODE_SECURITY;
        req.process_id = (INT32)process_id;
        req.address    = (ULONGLONG)cur;
        req.buffer     = (ULONGLONG)(dst + done);
        req.size       = chunk;
        req.write      = FALSE;

        DWORD bytes = 0;
        if (!DeviceIoControl(driver_handle, CTL_CODE_RW, &req, sizeof(req), nullptr, 0, &bytes, nullptr))
            return false; // DeviceIoControl آخرین خطا را ست کرده است

        done += chunk;
    }
    return true;
}

uintptr_t find_image(uint32_t pid) {
    if (!is_connected())
        return 0;

    // کرنل همیشه ۸ بایت (ULONGLONG) می‌نویسد؛ در بیلد Win32 اندازه uintptr_t
    // برابر ۴ بایت است، پس بافر باید ۸ بایت باشد وگرنه استک خراب می‌شود.
    ULONGLONG image_address = 0;

    BA_REQUEST req = { 0 };
    req.security   = CODE_SECURITY;
    req.process_id = (INT32)pid;
    req.address    = (ULONGLONG)(uintptr_t)&image_address; // مقدارِ اشاره‌گر، نه خودِ اشاره‌گر

    DWORD bytes = 0;
    if (!DeviceIoControl(driver_handle, CTL_CODE_BA, &req, sizeof(req), nullptr, 0, &bytes, nullptr)) {
        std::cerr << "[driver] find_image DeviceIoControl failed, GLE=" << GetLastError() << std::endl;
        return 0;
    }
    return (uintptr_t)image_address;
}

bool alloc_memory(uint32_t pid, uint64_t size, uintptr_t* out_address)
{
    if (!out_address || size == 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }
    if (!is_connected()) {
        SetLastError(ERROR_INVALID_HANDLE);
        return false;
    }

    ALLOC_REQUEST req = { 0 };
    req.security   = CODE_SECURITY;
    req.process_id = (INT32)pid;
    req.size       = size;
    req.address    = 0;

    DWORD bytes = 0;
    // هم ورودی هم خروجی: کرنل آدرس را در همین بافر برمی‌گرداند
    if (!DeviceIoControl(driver_handle, CTL_CODE_ALLOC, &req, sizeof(req), &req, sizeof(req), &bytes, nullptr))
        return false;

    // درایور قدیمی: IOCTL رو نمی‌شناسه → موفق برمی‌گرده ولی0 بایت کپی می‌کنه
    if (bytes < sizeof(ALLOC_REQUEST)) {
        SetLastError(KMI_ERROR_OLD_DRIVER);
        return false;
    }

    *out_address = (uintptr_t)req.address;
    return *out_address != 0;
}

bool write_buffer(uintptr_t address, const void* data, DWORD size)
{
    if (!data || size == 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }
    if (!is_connected()) {
        SetLastError(ERROR_INVALID_HANDLE);
        return false;
    }
    if (!process_id) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }

    const uint8_t* src = (const uint8_t*)data;
    DWORD done = 0;
    while (done < size)
    {
        uintptr_t cur = address + done;
        // هر درخواست نباید از مرز صفحه ۴KB عبور کند (محدودیت frw در drv.cpp)
        DWORD pageLeft = 0x1000u - (DWORD)(cur & 0xFFFu);
        DWORD chunk = size - done;
        if (chunk > pageLeft)
            chunk = pageLeft;

        RW_REQUEST req = { 0 };
        req.security   = CODE_SECURITY;
        req.process_id = (INT32)process_id;
        req.address    = (ULONGLONG)cur;
        req.buffer     = (ULONGLONG)(uintptr_t)(src + done);
        req.size       = chunk;
        req.write      = TRUE;

        DWORD bytes = 0;
        if (!DeviceIoControl(driver_handle, CTL_CODE_RW, &req, sizeof(req), nullptr, 0, &bytes, nullptr))
            return false;

        done += chunk;
    }
    return true;
}

uintptr_t module_base(uint32_t pid, const wchar_t* name)
{
    if (!is_connected() || !name || !name[0])
        return 0;

    MB_REQUEST req = { 0 };
    req.security   = CODE_SECURITY;
    req.process_id = (INT32)pid;
    req.base       = 0;
    wcsncpy_s(req.name, name, _TRUNCATE);

    DWORD bytes = 0;
    if (!DeviceIoControl(driver_handle, CTL_CODE_MB, &req, sizeof(req), &req, sizeof(req), &bytes, nullptr))
        return 0;

    // درایور قدیمی: TRUE با0 بایت → پایه صفر برمی‌گردد
    if (bytes < sizeof(MB_REQUEST)) {
        SetLastError(KMI_ERROR_OLD_DRIVER);
        return 0;
    }

    return (uintptr_t)req.base;
}

} // namespace driver
