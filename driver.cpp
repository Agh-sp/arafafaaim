#include "driver.h"
#include <iostream>

namespace driver {

HANDLE driver_handle = INVALID_HANDLE_VALUE;
uint32_t process_id = 0;

bool is_connected() {
    return driver_handle && driver_handle != INVALID_HANDLE_VALUE;
}

bool find_driver() {
    driver_handle = CreateFileW(
        DRIVER_DEVICE,
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr,
        OPEN_EXISTING,
        0,
        nullptr
    );

    if (driver_handle == INVALID_HANDLE_VALUE || !driver_handle) {
        // خطا اینجا پرینت نمی‌شود تا هر ۳ ثانیه در کنسول اسپم نشود؛
        // SetupDriverForPid در main.cpp یک‌بار با GetLastError لاگ می‌کند
        driver_handle = INVALID_HANDLE_VALUE;
        return false;
    }

    std::cout << "[driver] Handle to livaexternal.sys opened successfully." << std::endl;
    return true;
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

} // namespace driver
