#pragma once
#include <Windows.h>
#include <cstdint>
#include <iostream>

// ============================================================================
// لایه کاربر côté برای درایور livaexternal.sys (از پوشه اموزش)
// ارتباط از طریق DeviceIoControl — خواندن/نوشتن حافظه فیزیکی (Bypass آنتی‌چیت)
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

typedef struct _BA_REQUEST {
    INT32  security;
    INT32  process_id;
    ULONGLONG* address;
} BA_REQUEST, *PBA_REQUEST;

namespace driver {

extern HANDLE driver_handle;
extern uint32_t process_id;

// باز کردن هندل به درایور (باید درایور livaexternal.sys لود شده باشد)
bool find_driver();

// خواندن از حافظه هدف از طریق درایور (حذف وابستگی به ReadProcessMemory)
template <typename T>
T read(uintptr_t address) {
    T buffer{};
    if (!driver_handle || driver_handle == INVALID_HANDLE_VALUE)
        return buffer;

    RW_REQUEST req = { 0 };
    req.security   = CODE_SECURITY;
    req.process_id = process_id;
    req.address    = (ULONGLONG)address;
    req.buffer     = (ULONGLONG)&buffer;
    req.size       = sizeof(T);
    req.write      = FALSE;

    DWORD bytes = 0;
    DeviceIoControl(driver_handle, CTL_CODE_RW, &req, sizeof(req), nullptr, 0, &bytes, nullptr);
    return buffer;
}

// نوشتن به حافظه هدف از طریق درایور
template <typename T>
bool write(uintptr_t address, const T& value) {
    if (!driver_handle || driver_handle == INVALID_HANDLE_VALUE)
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

// دریافت آدرس پایه ماژول (مثلاً acknex.dll) از طریق درایور
uintptr_t find_image(uint32_t pid);

} // namespace driver