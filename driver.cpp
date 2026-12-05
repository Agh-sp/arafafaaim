#include "driver.h"
#include <iostream>

namespace driver {

HANDLE driver_handle = INVALID_HANDLE_VALUE;
uint32_t process_id = 0;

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
        DWORD err = GetLastError();
        std::cerr << "[driver] CreateFileW failed, GLE=" << err << std::endl;
        driver_handle = INVALID_HANDLE_VALUE;
        return false;
    }

    std::cout << "[driver] Handle to livaexternal.sys opened successfully." << std::endl;
    return true;
}

uintptr_t find_image(uint32_t pid) {
    uintptr_t image_address = 0;
    if (!driver_handle || driver_handle == INVALID_HANDLE_VALUE)
        return 0;

    BA_REQUEST req = { 0 };
    req.security   = CODE_SECURITY;
    req.process_id = (INT32)pid;
    req.address    = (ULONGLONG*)&image_address;

    DWORD bytes = 0;
    BOOL ok = DeviceIoControl(driver_handle, CTL_CODE_BA, &req, sizeof(req), nullptr, 0, &bytes, nullptr);
    if (!ok) {
        std::cerr << "[driver] find_image DeviceIoControl failed, GLE=" << GetLastError() << std::endl;
    }
    return image_address;
}

} // namespace driver