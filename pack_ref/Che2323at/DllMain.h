#pragma once

#include <windows.h>
#include <wininet.h>
#include <iostream>
#include <fstream>
#include <string>
#include <ctime>

#pragma comment(lib, "wininet.lib")

// تابعی برای لاگ‌گیری
void Log(const std::string& message);

// تابعی برای ارسال درخواست HTTP POST
std::string SendHttpPostRequest(const std::string& url);

// تابع ورودی دی‌ال‌ال
extern "C" __declspec(dllexport) BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved);