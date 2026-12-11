#pragma once
#include "includes.h"
#include "xor.h"
#include "vector.h"
#include "driver.h"

#include <ShlObj_core.h>
#pragma comment(lib,"shell32")

#define M_Name " "
#define TopWindowGame 11
#define TopWindowMvoe 22

DWORD pid = 0;
const char* processName = "zula.exe";

void LoopESP();
extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

HWND tWnd = 0x0;
HWND hWnd = 0x0;
HWND GameWnd = NULL;
HWND MyWnd = NULL;
MSG Message = { NULL };
RECT GameRect = { NULL };

IDirect3D9Ex* p_Object = NULL;
IDirect3DDevice9Ex* p_Device = NULL;
D3DPRESENT_PARAMETERS p_Params = { NULL };

int Width = GetSystemMetrics(SM_CXSCREEN);
int Height = GetSystemMetrics(SM_CYSCREEN);
int rWidth = 0;
int rHeight = 0;

const MARGINS Margin = { -1 };
DWORD ScreenCenterX;
DWORD ScreenCenterY;

HANDLE hProcess;
uint32_t pEntity, pEntityX;
uintptr_t baseAddr;
uint32_t LocalPlayer = NULL;
D3DXMATRIX TempMatrix;

bool menu = true;

// ============================================================
// شمارنده‌های دقیق تست‌لاگ: همیشه فعال‌اند (ارزان‌اند) و فقط
// موقع روشن بودن Start Log در فایل تست نوشته می‌شوند.
// با اینها از روی یک فایل testlog کاملاً معلوم می‌شود مشکل کجاست:
// خواندن‌ها شکست می‌خورند؟ W2S رد می‌شود؟ باکسی رسم نمی‌شود؟
// ============================================================
static long long g_dbgReadOk = 0;          // خواندن‌های موفق (درایور یا RPM)
static long long g_dbgReadFail = 0;        // کل خواندن‌های شکست‌خورده
static long long g_dbgReadFailLogged = 0;  // چند نمونه‌ی شکست به‌صورت خط جدا نوشته شده (سقف دارد)
static long long g_dbgW2SOk = 0;           // WorldToScreen موفق
static long long g_dbgW2SFail = 0;         // WorldToScreen شکست (پشت ماتریس/خارج صفحه)
static long long g_dbgBoxesDrawn = 0;      // باکس‌های واقعاً رسم‌شده
static long long g_dbgLinesDrawn = 0;      // خطوط ESP رسم‌شده
static long long g_dbgTextsDrawn = 0;      // متن‌های ESP (فاصله/C4/DANGER)
static long long g_dbgAimInputs = 0;       // حرکات ماوس ارسال‌شده توسط ایم‌بات
static long long g_dbgDeviceLost = 0;      // چند بار D3D device lost شده
static uint32_t g_dbgFirstPlayer = 0;      // اولین بازیکن دیده‌شده در این اجرا
static char g_dbgFirstName[48] = { 0 };    // اسم مدل اولین بازیکن
static void TestLogReadFail(const char* fn, uint32_t addr, DWORD size, DWORD gle); // تعریف کامل کنار TestLogWrite

static int boxSelected = 0;
static int lineSelected = 0;
static int aimKeySelected = 0;
static int aimPosSelected = 0;

const char* boxShape[] = { "3D", "2D" };
const char* linePos[] = { "Bottom", "Middle", "Top" };
const char* aimPos[] = { "Head", "Throat", "Body" };
const char* aimKey[] = { "Capslock", "Shift", "CTRL", "Alt", "L Click", "R Click" };
const char* enemyTeam[] = { "Zula", "Gladio", "All" };
int enemyTeamSelected;

bool isaimbotting;
float aimFov = 120.f;
float aimSmooth = 1.00f;
float bestAimDist = 120.f;
uint32_t bestEntity = 0;

struct ProcessInfo {
	HWND targetHWND;
	HWND overlayHWND;
	LPCWSTR className;
	MSG msg;
	RECT wRect;
};
ProcessInfo proc;

typedef struct
{
	DWORD R;
	DWORD G;
	DWORD B;
	DWORD A;
}RGBA;

class Color
{
public:
	RGBA red = { 255, 0, 0, 255 };
	RGBA green = { 0, 255, 0, 255 };
	RGBA blue = { 0, 0, 255, 255 };

	RGBA white = { 255, 255, 255, 255 };
	RGBA black = { 0, 0, 0, 255 };

	RGBA yellow = { 255, 255, 0, 255 };
	RGBA brown = { 192, 96, 0, 255 };
	RGBA pink = { 255, 168, 255, 255 };
	RGBA purple = { 144, 0, 255, 255 };
	RGBA skyblue = { 0, 136, 255, 255 };
	RGBA graygreen = { 128, 160, 128, 255 };
};
Color Col;

struct features
{
	struct esp
	{
		bool box, lookdirection, line, name, distance, skeleton, radar, crosshair, nosmoke, noflash, laser, grenade, c4;
	} esp;

	struct aim
	{
		bool aimbot, aimfov, triggerbot;
	} aim;

	struct misc
	{
		bool norecoil, noreload, noswitch, nospread, rapidfire, antiafk, rapidknife, nosway, fovchanger, allowSpam, speed, laser, megajump, printModelNames;
	} misc;

	struct settings
	{

	} settings;
};
features lithellx;

static std::string string_To_UTF8(const std::string& str)
{
	if (str.empty())
		return std::string();

	int nwLen = ::MultiByteToWideChar(CP_ACP, 0, str.c_str(), -1, NULL, 0);
	if (nwLen <= 0)
		return str;

	wchar_t* pwBuf = new wchar_t[nwLen + 1];
	ZeroMemory(pwBuf, (nwLen + 1) * sizeof(wchar_t));

	::MultiByteToWideChar(CP_ACP, 0, str.c_str(), (int)str.length(), pwBuf, nwLen);

	int nLen = ::WideCharToMultiByte(CP_UTF8, 0, pwBuf, -1, NULL, 0, NULL, NULL);
	if (nLen <= 0)
	{
		delete[] pwBuf;
		return str;
	}

	char* pBuf = new char[nLen + 1];
	ZeroMemory(pBuf, nLen + 1);

	::WideCharToMultiByte(CP_UTF8, 0, pwBuf, nwLen, pBuf, nLen, NULL, NULL);

	std::string retStr(pBuf);

	delete[]pwBuf;
	delete[]pBuf;

	pwBuf = NULL;
	pBuf = NULL;

	return retStr;
}

static void DrawStrokeText(int x, int y, RGBA* color, const char* str)
{
	std::string utf_8_1 = std::string(str);
	std::string utf_8_2 = string_To_UTF8(utf_8_1);
	ImGui::GetForegroundDrawList()->AddText(ImVec2(x, y - 1), ImGui::ColorConvertFloat4ToU32(ImVec4(1 / 255.0, 1 / 255.0, 1 / 255.0, 255 / 255.0)), utf_8_2.c_str());
	ImGui::GetForegroundDrawList()->AddText(ImVec2(x, y + 1), ImGui::ColorConvertFloat4ToU32(ImVec4(1 / 255.0, 1 / 255.0, 1 / 255.0, 255 / 255.0)), utf_8_2.c_str());
	ImGui::GetForegroundDrawList()->AddText(ImVec2(x - 1, y), ImGui::ColorConvertFloat4ToU32(ImVec4(1 / 255.0, 1 / 255.0, 1 / 255.0, 255 / 255.0)), utf_8_2.c_str());
	ImGui::GetForegroundDrawList()->AddText(ImVec2(x + 1, y), ImGui::ColorConvertFloat4ToU32(ImVec4(1 / 255.0, 1 / 255.0, 1 / 255.0, 255 / 255.0)), utf_8_2.c_str());
	ImGui::GetForegroundDrawList()->AddText(ImVec2(x, y), ImGui::ColorConvertFloat4ToU32(ImVec4(color->R / 255.0, color->G / 255.0, color->B / 255.0, color->A / 255.0)), utf_8_2.c_str());
}

static void DrawNewText(int x, int y, RGBA* color, const char* str)
{
	//	ImFont a;
	//litheIO& io = ImGui::GetIO();
		//ImFont* pFont = io.Fonts->AddFontFromFileTTF("sansation.ttf", 10.0f);
		//a.FontSize = 5.f;
	std::string utf_8_1 = std::string(str);
	std::string utf_8_2 = string_To_UTF8(utf_8_1);
	ImGui::GetForegroundDrawList()->AddText(ImVec2(x, y), ImGui::ColorConvertFloat4ToU32(ImVec4(color->R / 255.0, color->G / 255.0, color->B / 255.0, color->A / 255.0)), utf_8_2.c_str());
}

static void DrawRect(int x, int y, int w, int h, RGBA* color, int thickness)
{
	ImGui::GetForegroundDrawList()->AddRect(ImVec2(x, y), ImVec2(x + w, y + h), ImGui::ColorConvertFloat4ToU32(ImVec4(color->R / 255.0, color->G / 255.0, color->B / 255.0, color->A / 255.0)), 0, 0, thickness);
}

static void DrawFilledRect(int x, int y, int w, int h, RGBA* color)
{
	ImGui::GetForegroundDrawList()->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), ImGui::ColorConvertFloat4ToU32(ImVec4(color->R / 255.0, color->G / 255.0, color->B / 255.0, color->A / 255.0)), 0, 0);
}

void DrawColoredRect(int x, int y, int w, int h, RGBA* color, int thickness)
{
	ImGui::GetForegroundDrawList()->AddRect(ImVec2(x, y), ImVec2(x + w, y + h), ImGui::ColorConvertFloat4ToU32(ImVec4(color->R / 255.0, color->G / 255.0, color->B / 255.0, color->A / 255)), 3.f, 0, thickness);
}

static void DrawFilledRectIMCol(int x, int y, int w, int h, ImU32 col)
{
	ImGui::GetForegroundDrawList()->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), col, 0, 0);
}

static void DrawCircleFilled(int x, int y, int radius, RGBA* color, int segments)
{
	ImGui::GetForegroundDrawList()->AddCircleFilled(ImVec2(x, y), radius, ImGui::ColorConvertFloat4ToU32(ImVec4(color->R / 255.0, color->G / 255.0, color->B / 255.0, color->A / 255.0)), segments);
}

static void DrawCircle(int x, int y, int radius, RGBA* color, int segments)
{
	ImGui::GetForegroundDrawList()->AddCircle(ImVec2(x, y), radius, ImGui::ColorConvertFloat4ToU32(ImVec4(color->R / 255.0, color->G / 255.0, color->B / 255.0, color->A / 255.0)), segments);
}

static void DrawTriangle(int x1, int y1, int x2, int y2, int x3, int y3, RGBA* color, float thickness)
{
	ImGui::GetForegroundDrawList()->AddTriangle(ImVec2(x1, y1), ImVec2(x2, y2), ImVec2(x3, y3), ImGui::ColorConvertFloat4ToU32(ImVec4(color->R / 255.0, color->G / 255.0, color->B / 255.0, color->A / 255.0)), thickness);
}

static void DrawTriangleFilled(int x1, int y1, int x2, int y2, int x3, int y3, RGBA* color)
{
	ImGui::GetForegroundDrawList()->AddTriangleFilled(ImVec2(x1, y1), ImVec2(x2, y2), ImVec2(x3, y3), ImGui::ColorConvertFloat4ToU32(ImVec4(color->R / 255.0, color->G / 255.0, color->B / 255.0, color->A / 255.0)));
}

static void DrawLine(int x1, int y1, int x2, int y2, RGBA* color, int thickness)
{
	ImGui::GetForegroundDrawList()->AddLine(ImVec2(x1, y1), ImVec2(x2, y2), ImGui::ColorConvertFloat4ToU32(ImVec4(color->R / 255.0, color->G / 255.0, color->B / 255.0, color->A / 255.0)), thickness);
}

template <class dataType>
dataType readmem(DWORD addressToRead)
{
	dataType rpmbuffer{};
	if (driver::is_connected())
	{
		// از طریق درایور هسته‌ای (بدون ReadProcessMemory — آنتی‌چیت بیت VM_READ را از هندل حذف می‌کند)
		// read_buffer خودش تکه‌ها را داخل صفحه ۴KB نگه می‌دارد تا ماتریس/داده‌های بزرگ سالم برسند
		if (driver::read_buffer((uintptr_t)addressToRead, &rpmbuffer, (DWORD)sizeof(rpmbuffer)))
			g_dbgReadOk++;
		else
			TestLogReadFail("readmem", (uint32_t)addressToRead, (DWORD)sizeof(rpmbuffer), GetLastError());
	}
	else if (hProcess)
	{
		if (ReadProcessMemory(hProcess, (LPCVOID)(uintptr_t)addressToRead, &rpmbuffer, sizeof(rpmbuffer), 0))
			g_dbgReadOk++;
		else
			TestLogReadFail("readmem", (uint32_t)addressToRead, (DWORD)sizeof(rpmbuffer), GetLastError());
	}
	return rpmbuffer;
}

template <class data>
void readmemB(DWORD addressToRead, data* handle, SIZE_T size)
{
	if (!handle || size == 0)
		return;
	if (driver::is_connected())
	{
		// باگ قبلی: بافرهای بزرگ‌تر از sizeof(uintptr_t) (مثلاً اسم مدل ۱۲۷ بایتی)
		// اصلاً کپی نمی‌شدند → اسم‌ها خالی می‌ماندند و ESP با درایور کار نمی‌کرد
		if (driver::read_buffer((uintptr_t)addressToRead, handle, (DWORD)size))
			g_dbgReadOk++;
		else
			TestLogReadFail("readmemB", (uint32_t)addressToRead, (DWORD)size, GetLastError());
	}
	else if (hProcess)
	{
		if (ReadProcessMemory(hProcess, (LPCVOID)(uintptr_t)addressToRead, handle, size, 0))
			g_dbgReadOk++;
		else
			TestLogReadFail("readmemB", (uint32_t)addressToRead, (DWORD)size, GetLastError());
	}
}

// اول با دسترسی کامل باز کن؛ اگر پروسه‌ی محافظت‌شده ردش کرد با حداقل دسترسی لازم برگرد
static HANDLE OpenGameProcess(DWORD targetPid)
{
	HANDLE h = OpenProcess(PROCESS_ALL_ACCESS, FALSE, targetPid);
	if (h)
		return h;
	return OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, targetPid);
}

// فعال‌کردن SeDebugPrivilege: برای بازکردن پروسه‌های elevated/محافظت‌شده لازم است (اگر توکن‌مان اصلاً نداشته باشد بی‌اثر است)
static bool EnableDebugPrivilege()
{
	HANDLE tok = NULL;
	if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &tok))
		return false;
	LUID luid = { 0 };
	bool ok = LookupPrivilegeValueA(NULL, SE_DEBUG_NAME, &luid) != FALSE;
	if (ok)
	{
		TOKEN_PRIVILEGES tp = { 0 };
		tp.PrivilegeCount = 1;
		tp.Privileges[0].Luid = luid;
		tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
		SetLastError(0);
		ok = AdjustTokenPrivileges(tok, FALSE, &tp, 0, NULL, NULL) != FALSE && GetLastError() != ERROR_NOT_ALL_ASSIGNED;
	}
	CloseHandle(tok);
	return ok;
}

// ReadProcessMemory با گزارش نتیجه؛ برای دیاگنوستیک لازم است gle و bytes خوانده‌شده را بدانیم
static bool RpmTry(DWORD address, void* out, SIZE_T size, DWORD* gleOut, SIZE_T* bytesOut)
{
	if (gleOut)
		*gleOut = 0;
	if (bytesOut)
		*bytesOut = 0;
	if (!out || size == 0)
	{
		if (gleOut)
			*gleOut = ERROR_INVALID_HANDLE;
		return false;
	}

	if (driver::is_connected())
	{
		// یک‌جا و بدون عبور از مرز صفحه ۴KB (خواندن تکه‌تکه قبلی داده ناقص می‌داد)
		SetLastError(0);
		bool ok = driver::read_buffer((uintptr_t)address, out, (DWORD)size);
		DWORD gle = ok ? 0 : GetLastError();
		if (ok)
			g_dbgReadOk++;
		else
			TestLogReadFail("RpmTry", (uint32_t)address, (DWORD)size, gle);
		if (gleOut)
			*gleOut = gle;
		if (bytesOut)
			*bytesOut = ok ? size : 0;
		return ok;
	}
	else if (hProcess)
	{
		SetLastError(0);
		BOOL ok = ReadProcessMemory(hProcess, (LPCVOID)(uintptr_t)address, out, size, bytesOut);
		DWORD gle = ok ? 0 : GetLastError();
		if (ok)
			g_dbgReadOk++;
		else
			TestLogReadFail("RpmTry", (uint32_t)address, (DWORD)size, gle);
		if (gleOut)
			*gleOut = gle;
		return ok != FALSE;
	}

	if (gleOut)
		*gleOut = ERROR_INVALID_HANDLE;
	return false;
}

uintptr_t getProcessIdByName(const char* processName)
{
	uintptr_t processId = 0;
	HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

	if (snapshot != INVALID_HANDLE_VALUE) {
		PROCESSENTRY32 processEntry;
		processEntry.dwSize = sizeof(processEntry);

		if (Process32First(snapshot, &processEntry)) {
			do {
				if (!_stricmp(processEntry.szExeFile, processName)) {
					processId = processEntry.th32ProcessID;
					break;
				}
			} while (Process32Next(snapshot, &processEntry));
		}

		CloseHandle(snapshot);
	}

	return processId;
}

uintptr_t getModuleBaseAddr(const char* moduleName)
{
	uintptr_t baseAddr = 0;
	MODULEENTRY32 moduleEntry = { sizeof(MODULEENTRY32) };

	HANDLE handle = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);

	if (handle != INVALID_HANDLE_VALUE) {
		if (Module32First(handle, &moduleEntry)) {
			do {
				if (_stricmp(moduleEntry.szModule, moduleName) == 0) {
					baseAddr = reinterpret_cast<uintptr_t>(moduleEntry.modBaseAddr);
					break;
				}
			} while (Module32Next(handle, &moduleEntry));
		}
		CloseHandle(handle);
	}

	return baseAddr;
}

bool WorldToScreen(Vector WorldPos, Vector& Screen, D3DXMATRIX matrix)
{
	float z = WorldPos.x * matrix._13 + WorldPos.y * matrix._23 + WorldPos.z * matrix._33 + matrix._43;

	if (z < 0.0f)
	{
		g_dbgW2SFail++; // پشت دوربین / نامعتبر — در اسنپ‌شات تست‌لاگ می‌آید
		return false;
	}

	float x = WorldPos.x * matrix._11 + WorldPos.y * matrix._21 + WorldPos.z * matrix._31 + matrix._41;
	float y = WorldPos.x * matrix._12 + WorldPos.y * matrix._22 + WorldPos.z * matrix._32 + matrix._42;

	x /= z;
	y /= z;

	Screen.x = (1.0f + x) * (Width / 2);
	Screen.y = (1.0f - y) * (Height / 2);

	g_dbgW2SOk++;
	return true;
}

bool AimKey()
{
	switch (aimKeySelected)
	{
	case 0: return (GetAsyncKeyState(VK_CAPITAL) & 0x8000) != 0;
	case 1: return (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
	case 2: return (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
	case 3: return (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
	case 4: return (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
	case 5: return (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
	default: return false;
	}
}

float GetAimHeightOffset()
{
	switch (aimPosSelected)
	{
	case 0: return 22.f; // Head
	case 1: return 15.f; // Throat
	case 2: return 5.f;  // Body
	default: return 15.f;
	}
}

float DistanceBetweenCross(float X, float Y)
{
	float ydist = (Y - (Height / 2));
	float xdist = (X - (Width / 2));
	float Hypotenuse = sqrt(pow(ydist, 2) + pow(xdist, 2));
	return Hypotenuse;
}

bool GetClosestPlayerToCrossHair(Vector RootPos, float& max, float aimfov)
{
	float Dist = DistanceBetweenCross(RootPos.x, RootPos.y);

	if (Dist < max && Dist < aimfov)
	{
		max = Dist;
		aimFov = aimfov;
		return true;
	}
	return false;
}

void Cross(int CenterX, int CenterY)
{
	DrawFilledRect(CenterX - 9, CenterY, 7, 2, &Col.white); // Left
	DrawFilledRect(CenterX + 4, CenterY, 7, 2, &Col.white); // Right
	DrawFilledRect(CenterX, CenterY - 9, 2, 7, &Col.white); // Top
	DrawFilledRect(CenterX, CenterY + 4, 2, 7, &Col.white); // Bottom	
}

int SendMoveInput(float dwx, float dwy) {

	INPUT Input = { 0 };
	Input.type = INPUT_MOUSE;
	Input.mi.dx = (LONG)dwx; // X Ekseni
	Input.mi.dy = (LONG)dwy; // Y Ekseni
	Input.mi.dwFlags = MOUSEEVENTF_MOVE;

	g_dbgAimInputs++; // فقط وقتی واقعاً حرکت ماوس ارسال شده (در اسنپ‌شات تست‌لاگ)
	SendInput(1, &Input, sizeof(INPUT));
	return true;
}

static void MoveCross()
{
	float TargetX = 0;
	float TargetY = 0;
	float smooth = (aimSmooth > 0.0f) ? aimSmooth : 1.0f;

	Vector RootPos = readmem<Vector>(pEntityX + 0x3DC);
	Vector spos2;
	if (!WorldToScreen(Vector(RootPos.x, RootPos.z + GetAimHeightOffset(), RootPos.y), spos2, TempMatrix))
		return;

	if (spos2.x != 0 || spos2.y != 0)
	{
		if (DistanceBetweenCross(spos2.x, spos2.y) || isaimbotting)
		{
			//X Axis
			if (spos2.x != 0)
			{
				if (spos2.x > ScreenCenterX)
				{
					TargetX = -(float)(ScreenCenterX - spos2.x);
					TargetX /= smooth;
					if (TargetX + ScreenCenterX > ScreenCenterX * 2) TargetX = 0;
				}

				if (spos2.x < ScreenCenterX)
				{
					TargetX = spos2.x - (float)ScreenCenterX;
					TargetX /= smooth;
					if (TargetX + ScreenCenterX < 0) TargetX = 0;
				}
			}

			//Y Axis
			if (spos2.y != 0)
			{
				if (spos2.y > ScreenCenterY)
				{
					TargetY = -(float)(ScreenCenterY - spos2.y);
					TargetY /= smooth;
					if (TargetY + ScreenCenterY > ScreenCenterY * 2) TargetY = 0;
				}

				if (spos2.y < ScreenCenterY)
				{
					TargetY = spos2.y - (float)ScreenCenterY;
					TargetY /= smooth;
					if (TargetY + ScreenCenterY < 0) TargetY = 0;
				}
			}
			SendMoveInput(TargetX, TargetY);
		}
	}
}

void Aimbot()
{
	if (AimKey())
	{
		if (!pEntityX && bestEntity)
			pEntityX = bestEntity;

		if (pEntityX)
		{
			isaimbotting = true;
			MoveCross();
		}
		else
		{
			isaimbotting = false;
		}
	}
	else
	{
		isaimbotting = false;
		pEntityX = bestEntity;
	}
}

void SetEnemy(uint32_t pEntity, Vector RootPos)
{
	Vector enemyPos;
	if (!WorldToScreen(Vector(RootPos.x, RootPos.z + GetAimHeightOffset(), RootPos.y), enemyPos, TempMatrix))
		return;

	if (GetClosestPlayerToCrossHair(enemyPos, bestAimDist, aimFov))
		bestEntity = pEntity;
}

void DrawESPBox(Vector Head, Vector Foot, RGBA* dwColor, int thickness)
{
	Vector Box = Head - Foot;

	if (Box.y < 0)
		Box.y *= -1;

	int BoxWidth = (int)Box.y / 2;
	int DrawX = (int)Head.x - (BoxWidth / 2);
	int DrawY = (int)Head.y;

	DrawColoredRect(DrawX, DrawY, BoxWidth, (int)Box.y, dwColor, thickness);
}

void Box3D(Vector RootPos, RGBA* Color, int Thickness)
{
	auto a1 = RootPos.x;
	auto a2 = RootPos.z;
	auto a3 = RootPos.y;
	auto v7 = a1 - 16.3f;
	auto v8 = a2 - 43.f;
	auto v9 = a3 - 20.f;
	auto v10 = a1 + 17.f;
	auto v12 = a3 + 14.f;
	Vector line1, line2, line3, line4, line5, line6, line7, line8;
	if (WorldToScreen(Vector(v7, v8, v9), line1, TempMatrix))
	{
		auto v4 = a2 + 32.f;
		auto v11 = a2 + 32.f;
		auto v13 = v4;
		auto v14 = v4;

		if (WorldToScreen(Vector(v10, v4, v12), line2, TempMatrix))
		{
			if (WorldToScreen(Vector(v10, v8, v9), line3, TempMatrix))
			{
				if (WorldToScreen(Vector(v7, v11, v9), line4, TempMatrix))
				{
					if (WorldToScreen(Vector(v7, v8, v12), line5, TempMatrix))
					{
						if (WorldToScreen(Vector(v7, v13, v12), line6, TempMatrix))
						{
							if (WorldToScreen(Vector(v10, v8, v12), line7, TempMatrix))
							{
								if (WorldToScreen(Vector(v10, v14, v9), line8, TempMatrix))
								{
									DrawLine(line1.x, line1.y, line4.x, line4.y, Color, Thickness);
									DrawLine(line3.x, line3.y, line8.x, line8.y, Color, Thickness);
									DrawLine(line7.x, line7.y, line2.x, line2.y, Color, Thickness);
									DrawLine(line5.x, line5.y, line6.x, line6.y, Color, Thickness);

									DrawLine(line1.x, line1.y, line3.x, line3.y, Color, Thickness);
									DrawLine(line3.x, line3.y, line7.x, line7.y, Color, Thickness);
									DrawLine(line7.x, line7.y, line5.x, line5.y, Color, Thickness);
									DrawLine(line5.x, line5.y, line1.x, line1.y, Color, Thickness);

									DrawLine(line4.x, line4.y, line8.x, line8.y, Color, Thickness);
									DrawLine(line8.x, line8.y, line2.x, line2.y, Color, Thickness);
									DrawLine(line2.x, line2.y, line6.x, line6.y, Color, Thickness);
									DrawLine(line6.x, line6.y, line4.x, line4.y, Color, Thickness);
								}
							}
						}
					}
				}
			}
		}
	}
}

// ============================================================
// سیستم لاگ تست: با دکمه‌ی Start Log در منو شروع می‌شود، حین بازی
// همه‌ی تغییرات تنظیمات/قفل ایم‌بات و اسنپ‌شات هر ثانیه را در فایل
// testlog_YYYY-MM-DD_HH-MM-SS.log کنار exe می‌نویسد (هر خط flush می‌شود
// تا اگر بازی کرش کرد هم لاگ تا لحظه‌ی کرش سالم بماند)، و با Stop Log بسته می‌شود.
// ============================================================
static void GetExeLogPath(char* out, size_t outSize); // تعریف کامل پایین‌تر (کنار exe)
static void LogModuleListForDebug(); // تعریف کامل پایین‌تر (بعد از UnhandledExceptionLogger)
static void LogOffsetsProbe(); // تعریف کامل پایین‌تر (بعد از LogHandleDiagnostics)
static void LogLine(const char* msg); // تعریف کامل پایین‌تر (کنار exe)

static FILE* g_testLogFile = nullptr;
static bool g_testLogging = false;
static ULONGLONG g_testLogStartTick = 0;
static ULONGLONG g_lastSnapshotTick = 0;
static unsigned long long g_testLogLines = 0;
static unsigned long long g_dbgFrameCount = 0;
static unsigned long long g_framesAtLastSnapshot = 0;
static char g_testLogPath[MAX_PATH] = { 0 };
static char g_testLogStatus[512] = "Log is OFF. Press Start Log, test in game, then Stop Log and send the testlog file.";

// شمارنده‌های دیباگ که LoopESP هر فریم پرشان می‌کند
static int g_dbgEntitiesScanned = 0;
static int g_dbgPlayersZula = 0;
static int g_dbgPlayersGladio = 0;
static bool g_dbgLocalFound = false;
static bool g_dbgMatrixValid = false;
static bool g_dbgC4Seen = false;
static bool g_dbgGrenadeSeen = false;

static void TestLogWrite(const char* msg)
{
	if (!g_testLogging || !g_testLogFile)
		return;
	SYSTEMTIME st;
	GetLocalTime(&st);
	fprintf(g_testLogFile, "[%02d:%02d:%02d.%03d] %s\n",
		(int)st.wHour, (int)st.wMinute, (int)st.wSecond, (int)st.wMilliseconds, msg);
	fflush(g_testLogFile);
	g_testLogLines++;
}

// ثبت نمونه‌های شکست خواندن حافظه: حداکثر ۵۰ خط جدا نوشته می‌شود (با fn/addr/size/gle)
// تا علت دقیق معلوم شود؛ بقیه فقط شمارش می‌شوند و در اسنپ‌شات می‌آیند (جلوی اسپم را می‌گیرد)
static void TestLogReadFail(const char* fn, uint32_t addr, DWORD size, DWORD gle)
{
	g_dbgReadFail++;
	if (!g_testLogging || !g_testLogFile)
		return;
	if (g_dbgReadFailLogged >= 50)
		return;
	g_dbgReadFailLogged++;
	char buf[320];
	snprintf(buf, sizeof(buf),
		"READ FAIL #%d fn=%s addr=0x%08X size=%lu gle=%lu  (total fails=%lld; further fails only counted)",
		(int)g_dbgReadFailLogged, fn ? fn : "?", (unsigned)addr,
		(unsigned long)size, (unsigned long)gle, g_dbgReadFail);
	TestLogWrite(buf);
}

static void TestLogSnapshot(const char* reason)
{
	if (!g_testLogging || !g_testLogFile)
		return;

	ULONGLONG now = GetTickCount64();
	double fps = 0.0;
	if (g_lastSnapshotTick != 0 && now > g_lastSnapshotTick)
	{
		double elapsedMs = (double)(now - g_lastSnapshotTick);
		fps = (double)(g_dbgFrameCount - g_framesAtLastSnapshot) * 1000.0 / elapsedMs;
	}
	g_framesAtLastSnapshot = g_dbgFrameCount;
	g_lastSnapshotTick = now;

	char buf[1536];
	snprintf(buf, sizeof(buf),
		"SNAPSHOT reason=%s menu=%d espBox=%d boxType=%d distance=%d line=%d linePos=%d grenade=%d c4=%d crosshair=%d "
		"aimbot=%d aimPos=%d aimKey=%d aimKeyDown=%d aimFov=%.1f aimSmooth=%.2f enemyTeam=%d "
		"entities=%d playersZula=%d playersGladio=%d localFound=%d matrixValid=%d c4Seen=%d grenadeSeen=%d "
		"bestEntity=%08X lockedEntity=%08X baseAddr=%p pid=%lu width=%d height=%d fps=%.1f driver=%s "
		"frames=%llu readsOk=%lld readsFail=%lld w2sOk=%lld w2sFail=%lld "
		"drawnBox=%lld drawnLine=%lld drawnText=%lld aimInputs=%lld devLost=%lld "
		"m41=%.3f m42=%.3f m43=%.3f m44=%.4f firstPlayer=%08X firstName=%s aimDist=%.0f",
		reason,
		menu ? 1 : 0,
		lithellx.esp.box ? 1 : 0, boxSelected,
		lithellx.esp.distance ? 1 : 0,
		lithellx.esp.line ? 1 : 0, lineSelected,
		lithellx.esp.grenade ? 1 : 0,
		lithellx.esp.c4 ? 1 : 0,
		lithellx.esp.crosshair ? 1 : 0,
		lithellx.aim.aimbot ? 1 : 0, aimPosSelected, aimKeySelected,
		AimKey() ? 1 : 0, (double)aimFov, (double)aimSmooth, enemyTeamSelected,
		g_dbgEntitiesScanned, g_dbgPlayersZula, g_dbgPlayersGladio,
		g_dbgLocalFound ? 1 : 0, g_dbgMatrixValid ? 1 : 0,
		g_dbgC4Seen ? 1 : 0, g_dbgGrenadeSeen ? 1 : 0,
		(unsigned)bestEntity, (unsigned)pEntityX, (void*)baseAddr,
		(unsigned long)pid, Width, Height, fps,
		driver::is_connected() ? "livaexternal" : "none",
		g_dbgFrameCount,
		g_dbgReadOk, g_dbgReadFail,
		g_dbgW2SOk, g_dbgW2SFail,
		g_dbgBoxesDrawn, g_dbgLinesDrawn, g_dbgTextsDrawn,
		g_dbgAimInputs, g_dbgDeviceLost,
		(double)TempMatrix._41, (double)TempMatrix._42, (double)TempMatrix._43, (double)TempMatrix._44,
		(unsigned)g_dbgFirstPlayer, g_dbgFirstName[0] ? g_dbgFirstName : "-",
		(double)bestAimDist);
	TestLogWrite(buf);
}

// اعلان‌های extern "C" باید scope سراسری داشته باشند (MSVC C2598: linkage specification must be at global scope)
typedef struct _ZP_OSVERSIONINFOW {
	ULONG dwOSVersionInfoSize;
	ULONG dwMajorVersion;
	ULONG dwMinorVersion;
	ULONG dwBuildNumber;
	ULONG dwPlatformId;
	WCHAR szCSDVersion[128];
} ZP_OSVERSIONINFOW;
extern "C" LONG NTAPI RtlGetVersion(ZP_OSVERSIONINFOW*);
extern "C" NTSTATUS NTAPI NtQueryObject(HANDLE, ULONG, PVOID, ULONG, PULONG);
extern "C" LONG NTAPI NtQuerySystemInformation(ULONG, PVOID, ULONG, PULONG);

static void StartTestLog()
{
	if (g_testLogging)
		return;

	char path[MAX_PATH];
	GetExeLogPath(path, sizeof(path)); // ...\zulaext.log
	const char* suffix = "zulaext.log";
	size_t pathLen = strlen(path);
	size_t suffixLen = strlen(suffix);
	if (pathLen >= suffixLen)
		path[pathLen - suffixLen] = '\0'; // فقط پوشه‌ی exe بماند

	SYSTEMTIME st;
	GetLocalTime(&st);
	snprintf(path + strlen(path), sizeof(path) - strlen(path),
		"testlog_%04d-%02d-%02d_%02d-%02d-%02d.log",
		(int)st.wYear, (int)st.wMonth, (int)st.wDay,
		(int)st.wHour, (int)st.wMinute, (int)st.wSecond);
	snprintf(g_testLogPath, sizeof(g_testLogPath), "%s", path);

	FILE* f = nullptr;
	if (fopen_s(&f, path, "w") != 0 || !f)
	{
		snprintf(g_testLogStatus, sizeof(g_testLogStatus),
			"Log FAILED to create file (gle=%lu). Check folder permissions / antivirus.",
			(unsigned long)GetLastError());
		return;
	}

	g_testLogFile = f;
	setvbuf(g_testLogFile, NULL, _IONBF, 0); // بدون بافر: هر خط فوراً روی دیسک
	g_testLogging = true;
	g_testLogLines = 0;
	g_dbgReadFailLogged = 0; // سقف ۵۰ خط READ FAIL برای هر نشست لاگ جدید از نو شمرده شود
	g_testLogStartTick = GetTickCount64();
	g_lastSnapshotTick = 0;
	g_framesAtLastSnapshot = g_dbgFrameCount;
	snprintf(g_testLogStatus, sizeof(g_testLogStatus), "Recording to: %s", g_testLogPath);

	char header[512];
#ifdef _WIN64
	const char* archStr = "x64(WRONG-build-must-be-Win32)";
#else
	const char* archStr = "x86";
#endif
	snprintf(header, sizeof(header),
		"=== TEST LOG START pid=%lu baseAddr=%p hProcess=%p arch=%s driver=%s width=%d height=%d ===",
		(unsigned long)pid, (void*)baseAddr, (void*)hProcess, archStr,
		driver::is_connected() ? "livaexternal(OK)" : "none(RPM-fallback)", Width, Height);
	TestLogWrite(header);

	// ---- اطلاعات دقیق محیط اجرا، همان لحظه‌ی Start Log (برای اینکه بعداً بدون حدس مشکل معلوم شود) ----
	{
		// نسخه‌ی ویندوز + مسیر exe (ZP_OSVERSIONINFOW + RtlGetVersion سراسری تعریف شده‌اند)
		char line[600];
		char exePath[MAX_PATH] = { 0 };
		GetModuleFileNameA(NULL, exePath, MAX_PATH);
		snprintf(line, sizeof(line), "ENV exe=%s", exePath);
		TestLogWrite(line);

		ZP_OSVERSIONINFOW osvi = { 0 };
		osvi.dwOSVersionInfoSize = sizeof(osvi);
		LONG osr = RtlGetVersion(&osvi);
		snprintf(line, sizeof(line), "ENV windows build=%lu major=%lu minor=%lu rtlStatus=0x%lX",
			(unsigned long)osvi.dwBuildNumber, (unsigned long)osvi.dwMajorVersion,
			(unsigned long)osvi.dwMinorVersion, (unsigned long)osr);
		TestLogWrite(line);

		// آیا ادمین هستیم؟ (بدون ادمین خواندن پروسه‌ی elevated رد می‌شود)
		{
			HANDLE tok = NULL;
			if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok))
			{
				TOKEN_ELEVATION te = { 0 };
				DWORD teSize = 0;
				if (GetTokenInformation(tok, TokenElevation, &te, sizeof(te), &teSize))
					snprintf(line, sizeof(line), "ENV elevated=%lu (1=Administrator)", (unsigned long)te.TokenIsElevated);
				else
					snprintf(line, sizeof(line), "ENV elevated=? GetTokenInformation failed gle=%lu", (unsigned long)GetLastError());
				CloseHandle(tok);
			}
			else
				snprintf(line, sizeof(line), "ENV elevated=? OpenProcessToken failed gle=%lu", (unsigned long)GetLastError());
			TestLogWrite(line);
		}

		// ---- وضعیت DSE/CI و پیش‌نیازهای KDMapper (لاگ خودتشکی: علت شکست مپ درایو حدس زده نشود) ----
		{
			// 1) وضعیت Code Integrity همین لحظه (SystemCodeIntegrityInformation=103)
			typedef struct _ZP_CODEINTEGRITY_INFORMATION {
				ULONG Length;
				ULONG CodeIntegrityOptions;
			} ZP_CODEINTEGRITY_INFORMATION;
			ZP_CODEINTEGRITY_INFORMATION cii = { 0 };
			cii.Length = (ULONG)sizeof(cii);
			ULONG ciret = 0;
			LONG cist = NtQuerySystemInformation(103, &cii, sizeof(cii), &ciret);
			if (cist >= 0)
				snprintf(line, sizeof(line), "ENV ciOptions=0x%08lX CI-enabled=%d testsign=%d (KDMapper bypasses CI by mapping, never patches it)",
					(unsigned long)cii.CodeIntegrityOptions,
					(cii.CodeIntegrityOptions & 0x1) ? 1 : 0,
					(cii.CodeIntegrityOptions & 0x2) ? 1 : 0);
			else
				snprintf(line, sizeof(line), "ENV ciOptions=? status=0x%lX", (unsigned long)cist);
			TestLogWrite(line);

			// 2) بلاک‌لیست درایوهای آسیب‌پذیر: فعال باشد iqvw64e با 0xC0000603 رد می‌شود
			{
				HKEY hk = NULL;
				DWORD bl = 0xFFFFFFFF, blsz = sizeof(bl);
				LONG br = RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\CI\\Config", 0, KEY_READ, &hk);
				LONG qr = (br == ERROR_SUCCESS) ? RegQueryValueExA(hk, "VulnerableDriverBlocklistEnable", NULL, NULL, (LPBYTE)&bl, &blsz) : br;
				if (hk) RegCloseKey(hk);
				if (qr == ERROR_SUCCESS)
					snprintf(line, sizeof(line), "ENV blocklist=%lu (VulnerableDriverBlocklistEnable 0=KDMapper-OK 1=fail-0xC0000603)", (unsigned long)bl);
				else
					snprintf(line, sizeof(line), "ENV blocklist=missing(default-ON Win11) regStatus=%ld", (long)qr);
				TestLogWrite(line);
			}

			// 3) Memory Integrity (HVCI): روشن باشد مپ دستی در هسته اجرا نمی‌شود
			{
				HKEY hk = NULL;
				DWORD hv = 0xFFFFFFFF, hvsz = sizeof(hv);
				LONG hr = RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\DeviceGuard\\Scenarios\\HypervisorEnforcedCodeIntegrity", 0, KEY_READ, &hk);
				LONG qr = (hr == ERROR_SUCCESS) ? RegQueryValueExA(hk, "Enabled", NULL, NULL, (LPBYTE)&hv, &hvsz) : hr;
				if (hk) RegCloseKey(hk);
				if (qr == ERROR_SUCCESS)
					snprintf(line, sizeof(line), "ENV hvci=%lu (MemoryIntegrity 1=blocks-KDMapper, turn Off in Core isolation)", (unsigned long)hv);
				else
					snprintf(line, sizeof(line), "ENV hvci=missing(=OFF) regStatus=%ld", (long)qr);
				TestLogWrite(line);
			}

			// 4) BattlEye: فعال باشد لود iqvw64e معمولاً 0xC0000022/0xC000009A می‌دهد → قبل از بازی مپ کن
			{
				const char* beDrv = "?";
				const char* beSvc = "?";
				SC_HANDLE scm = OpenSCManagerA(NULL, NULL, SC_MANAGER_CONNECT);
				if (scm)
				{
					struct { const char* name; const char** out; } q[2] = {
						{ "BEDaisy", &beDrv },
						{ "BEService", &beSvc },
					};
					for (int i = 0; i < 2; i++)
					{
						SC_HANDLE s = OpenServiceA(scm, q[i].name, SERVICE_QUERY_STATUS);
						if (!s)
							*q[i].out = (GetLastError() == ERROR_SERVICE_DOES_NOT_EXIST) ? "absent" : "err";
						else
						{
							SERVICE_STATUS_PROCESS ssp = { 0 };
							DWORD need = 0;
							if (QueryServiceStatusEx(s, SC_STATUS_PROCESS_INFO, (LPBYTE)&ssp, sizeof(ssp), &need))
								*q[i].out = (ssp.dwCurrentState == SERVICE_RUNNING) ? "RUNNING" : "stopped";
							else
								*q[i].out = "qerr";
							CloseServiceHandle(s);
						}
					}
					CloseServiceHandle(scm);
				}
				else
				{
					beDrv = "scm-err";
					beSvc = "scm-err";
				}
				snprintf(line, sizeof(line), "ENV bedaisy=%s beservice=%s (RUNNING=BE-active: map driver BEFORE launching game)", beDrv, beSvc);
				TestLogWrite(line);
			}
		}

		// ماسک دسترسی واقعی هندل بازی — فقط NtQueryObject؛ عمداً تست RPM زده نمی‌شود
		// (تا اگر درایور وصل است خطای کاذب «RPM FAILED» وارد لاگ نشود)
		{
			if (hProcess)
			{
				// 128 بایت به‌جای 64: اگر ساختار/سیستم‌عامل بزرگ‌تر از حدس باشد
				// STATUS_INFO_LENGTH_MISMATCH نگیریم؛ در بدترین حالت هم retLen می‌گوید چقدر لازم بوده
				unsigned char obi[128] = { 0 };
				ULONG retLen = 0;
				NTSTATUS st = NtQueryObject(hProcess, 0 /*ObjectBasicInformation*/, obi, sizeof(obi), &retLen);
				if (st >= 0)
				{
					ULONG granted = *(ULONG*)(obi + 4);
					snprintf(line, sizeof(line), "ENV hProcess=%p grantedAccess=0x%08lX VM_READ=%d QUERY_INFO=%d NtQueryObject=0x%08lX",
						(void*)hProcess, (unsigned long)granted,
						(granted & PROCESS_VM_READ) ? 1 : 0, (granted & PROCESS_QUERY_INFORMATION) ? 1 : 0, (unsigned long)st);
				}
				else
				{
					// آنتی‌چیت در لاگ‌های واقعی ماسک را پنهان کرد (0xC0000004) — صادقانه «معلوم نیست» بنویس،
					// نه صفرِ گمراه‌کننده که فکر کنی هندل هیچ دسترسی ندارد
					snprintf(line, sizeof(line), "ENV hProcess=%p grantedAccess=? (NtQueryObject=0x%08lX retLen=%lu — mask unavailable, see RPM/READ FAIL lines for real read state)",
						(void*)hProcess, (unsigned long)st, (unsigned long)retLen);
				}
			}
			else
				snprintf(line, sizeof(line), "ENV hProcess=NULL (memory reads go through kernel driver only)");
			TestLogWrite(line);
		}

		// پنجره‌ی بازی: آیا هست؟ کجاست؟ foreground است؟
		{
			HWND gw = FindWindow(XorString("acknex_mainwin"), NULL);
			if (gw)
			{
				RECT rc = { 0 };
				GetWindowRect(gw, &rc);
				DWORD gwpid = 0;
				GetWindowThreadProcessId(gw, &gwpid);
				snprintf(line, sizeof(line), "ENV gameWindow=%p pid=%lu rect=(%ld,%ld)-(%ld,%ld) size=%ldx%ld foreground=%d",
					(void*)gw, (unsigned long)gwpid,
					(long)rc.left, (long)rc.top, (long)rc.right, (long)rc.bottom,
					(long)(rc.right - rc.left), (long)(rc.bottom - rc.top),
					(GetForegroundWindow() == gw) ? 1 : 0);
			}
			else
				snprintf(line, sizeof(line), "ENV gameWindow=NOT FOUND (acknex_mainwin)");
			TestLogWrite(line);
		}

		// همه‌ی تنظیمات منو در لحظه‌ی شروع (بعداً با اسنپ‌شات‌ها مقایسه می‌شود)
		snprintf(line, sizeof(line),
			"SETTINGS menu=%d box=%d boxType=%d distance=%d line=%d linePos=%d grenade=%d c4=%d crosshair=%d "
			"aimbot=%d aimPos=%d aimKey=%d aimFov=%.0f aimSmooth=%.2f enemyTeam=%d printModelNames=%d",
			menu ? 1 : 0,
			lithellx.esp.box ? 1 : 0, boxSelected,
			lithellx.esp.distance ? 1 : 0,
			lithellx.esp.line ? 1 : 0, lineSelected,
			lithellx.esp.grenade ? 1 : 0, lithellx.esp.c4 ? 1 : 0, lithellx.esp.crosshair ? 1 : 0,
			lithellx.aim.aimbot ? 1 : 0, aimPosSelected, aimKeySelected,
			(double)aimFov, (double)aimSmooth, enemyTeamSelected,
			lithellx.misc.printModelNames ? 1 : 0);
		TestLogWrite(line);

		// مبنا (baseline) شمارنده‌ها: اختلاف هر اسنپ‌شات بعدی با این خط = اتفاقات همان بازه
		snprintf(line, sizeof(line),
			"COUNTERS baseline readsOk=%lld readsFail=%lld w2sOk=%lld w2sFail=%lld drawnBox=%lld drawnLine=%lld drawnText=%lld aimInputs=%lld devLost=%lld frames=%llu",
			g_dbgReadOk, g_dbgReadFail, g_dbgW2SOk, g_dbgW2SFail,
			g_dbgBoxesDrawn, g_dbgLinesDrawn, g_dbgTextsDrawn, g_dbgAimInputs, g_dbgDeviceLost, g_dbgFrameCount);
		TestLogWrite(line);
	}

	if (baseAddr == 0)
		LogModuleListForDebug(); // لیست ماژول‌ها همینجا توی فایل تست بیاید، نه فقط لاگ استارتاپ
	else
		LogOffsetsProbe(); // baseAddr هست: آفست‌ها را پروب کن تا اعتبارشان در تست‌لاگ بیاید
	TestLogSnapshot("start");
}

static void StopTestLog()
{
	if (!g_testLogging || !g_testLogFile)
		return;

	double elapsedSec = (double)(GetTickCount64() - g_testLogStartTick) / 1000.0;
	char footer[256];
	snprintf(footer, sizeof(footer), "=== TEST LOG STOP elapsed=%.1fs lines=%llu file=%s ===",
		elapsedSec, g_testLogLines, g_testLogPath);
	TestLogWrite(footer);

	fclose(g_testLogFile);
	g_testLogFile = nullptr;
	g_testLogging = false;
	snprintf(g_testLogStatus, sizeof(g_testLogStatus),
		"Log STOPPED (%.1fs, %llu lines). Send this file: %s", elapsedSec, g_testLogLines, g_testLogPath);
}

// هر فریم از DrawMenu صدا زده می‌شود: تغییرات تنظیمات و قفل ایم‌بات را رویداد می‌کند
// و وقتی لاگ روشن است هر ۱ ثانیه یک اسنپ‌شات می‌نویسد (حتی وقتی منو بسته است و داری بازی می‌کنی)
static void TestLogOnFrame()
{
	g_dbgFrameCount++;

	static bool s_prevBox = false, s_prevDistance = false, s_prevLine = false;
	static bool s_prevGrenade = false, s_prevC4 = false, s_prevCrosshair = false, s_prevAimbot = false;
	static int s_prevBoxSel = 0, s_prevLineSel = 0, s_prevAimPos = 0, s_prevAimKey = 0, s_prevEnemyTeam = 0;
	static uint32_t s_prevBest = 0, s_prevLocked = 0;

	char buf[256];
	if (lithellx.esp.box != s_prevBox) { snprintf(buf, sizeof(buf), "event setting esp.box %d->%d", s_prevBox ? 1 : 0, lithellx.esp.box ? 1 : 0); TestLogWrite(buf); s_prevBox = lithellx.esp.box; }
	if (lithellx.esp.distance != s_prevDistance) { snprintf(buf, sizeof(buf), "event setting esp.distance %d->%d", s_prevDistance ? 1 : 0, lithellx.esp.distance ? 1 : 0); TestLogWrite(buf); s_prevDistance = lithellx.esp.distance; }
	if (lithellx.esp.line != s_prevLine) { snprintf(buf, sizeof(buf), "event setting esp.line %d->%d", s_prevLine ? 1 : 0, lithellx.esp.line ? 1 : 0); TestLogWrite(buf); s_prevLine = lithellx.esp.line; }
	if (lithellx.esp.grenade != s_prevGrenade) { snprintf(buf, sizeof(buf), "event setting esp.grenade %d->%d", s_prevGrenade ? 1 : 0, lithellx.esp.grenade ? 1 : 0); TestLogWrite(buf); s_prevGrenade = lithellx.esp.grenade; }
	if (lithellx.esp.c4 != s_prevC4) { snprintf(buf, sizeof(buf), "event setting esp.c4 %d->%d", s_prevC4 ? 1 : 0, lithellx.esp.c4 ? 1 : 0); TestLogWrite(buf); s_prevC4 = lithellx.esp.c4; }
	if (lithellx.esp.crosshair != s_prevCrosshair) { snprintf(buf, sizeof(buf), "event setting esp.crosshair %d->%d", s_prevCrosshair ? 1 : 0, lithellx.esp.crosshair ? 1 : 0); TestLogWrite(buf); s_prevCrosshair = lithellx.esp.crosshair; }
	if (lithellx.aim.aimbot != s_prevAimbot) { snprintf(buf, sizeof(buf), "event setting aim.aimbot %d->%d", s_prevAimbot ? 1 : 0, lithellx.aim.aimbot ? 1 : 0); TestLogWrite(buf); s_prevAimbot = lithellx.aim.aimbot; }
	if (boxSelected != s_prevBoxSel) { snprintf(buf, sizeof(buf), "event setting esp.boxType %d->%d", s_prevBoxSel, boxSelected); TestLogWrite(buf); s_prevBoxSel = boxSelected; }
	if (lineSelected != s_prevLineSel) { snprintf(buf, sizeof(buf), "event setting esp.linePos %d->%d", s_prevLineSel, lineSelected); TestLogWrite(buf); s_prevLineSel = lineSelected; }
	if (aimPosSelected != s_prevAimPos) { snprintf(buf, sizeof(buf), "event setting aim.position %d->%d", s_prevAimPos, aimPosSelected); TestLogWrite(buf); s_prevAimPos = aimPosSelected; }
	if (aimKeySelected != s_prevAimKey) { snprintf(buf, sizeof(buf), "event setting aim.key %d->%d", s_prevAimKey, aimKeySelected); TestLogWrite(buf); s_prevAimKey = aimKeySelected; }
	if (enemyTeamSelected != s_prevEnemyTeam) { snprintf(buf, sizeof(buf), "event setting enemyTeam %d->%d", s_prevEnemyTeam, enemyTeamSelected); TestLogWrite(buf); s_prevEnemyTeam = enemyTeamSelected; }
	if (bestEntity != s_prevBest) { snprintf(buf, sizeof(buf), "event aim bestEntity %08X->%08X locked=%08X aimKeyDown=%d", (unsigned)s_prevBest, (unsigned)bestEntity, (unsigned)pEntityX, AimKey() ? 1 : 0); TestLogWrite(buf); s_prevBest = bestEntity; }
	if (pEntityX != s_prevLocked) { snprintf(buf, sizeof(buf), "event aim lockedEntity %08X->%08X aimKeyDown=%d", (unsigned)s_prevLocked, (unsigned)pEntityX, AimKey() ? 1 : 0); TestLogWrite(buf); s_prevLocked = pEntityX; }

	// ---- رویدادهای گذار جدید: دقیقاً لحظه‌ای که چیزی «از سالم به خراب» (یا برعکس) می‌شود ----
	{
		// سلامت ماتریس دوربین: اگر وسط بازی false شد یعنی خواندن ماتریس/آفست خراب شده
		static int s_prevMatrix = -1;
		if (s_prevMatrix == -1) s_prevMatrix = g_dbgMatrixValid ? 1 : 0;
		int curMatrix = g_dbgMatrixValid ? 1 : 0;
		if (curMatrix != s_prevMatrix)
		{
			snprintf(buf, sizeof(buf), "event matrixValid %d->%d m44=%.4f m41=%.2f m42=%.2f m43=%.2f",
				s_prevMatrix, curMatrix, (double)TempMatrix._44, (double)TempMatrix._41, (double)TempMatrix._42, (double)TempMatrix._43);
			TestLogWrite(buf);
			s_prevMatrix = curMatrix;
		}

		// لیست Entity: صفر شدن/از صفر درآمدن (قطع شدن لیست یا خراب شدن آفست)
		static int s_prevEntZero = -1;
		int entZero = (g_dbgEntitiesScanned == 0) ? 1 : 0;
		if (s_prevEntZero == -1) s_prevEntZero = entZero;
		if (entZero != s_prevEntZero)
		{
			snprintf(buf, sizeof(buf), "event entitiesZero %d->%d scanned=%d players=%d/%d", s_prevEntZero, entZero,
				g_dbgEntitiesScanned, g_dbgPlayersZula, g_dbgPlayersGladio);
			TestLogWrite(buf);
			s_prevEntZero = entZero;
		}

		// پیدا شدن/گم شدن خودت (LocalPlayer)
		static int s_prevLocal = -1;
		int localNow = g_dbgLocalFound ? 1 : 0;
		if (s_prevLocal == -1) s_prevLocal = localNow;
		if (localNow != s_prevLocal)
		{
			snprintf(buf, sizeof(buf), "event localFound %d->%d", s_prevLocal, localNow);
			TestLogWrite(buf);
			s_prevLocal = localNow;
		}

		// تغییر اسلایدرهای FOV/Smooth و چک‌باکس debug (قبلاً فقط در اسنپ‌شات بود)
		static float s_prevFov = -1.f, s_prevSmooth = -1.f;
		if (s_prevFov < 0.f) { s_prevFov = aimFov; s_prevSmooth = aimSmooth; }
		if (aimFov != s_prevFov) { snprintf(buf, sizeof(buf), "event setting aimFov %.0f->%.0f", (double)s_prevFov, (double)aimFov); TestLogWrite(buf); s_prevFov = aimFov; }
		if (aimSmooth != s_prevSmooth) { snprintf(buf, sizeof(buf), "event setting aimSmooth %.2f->%.2f", (double)s_prevSmooth, (double)aimSmooth); TestLogWrite(buf); s_prevSmooth = aimSmooth; }
		static int s_prevPrintModels = -1;
		int pm = lithellx.misc.printModelNames ? 1 : 0;
		if (s_prevPrintModels == -1) s_prevPrintModels = pm;
		if (pm != s_prevPrintModels) { snprintf(buf, sizeof(buf), "event setting printModelNames %d->%d", s_prevPrintModels, pm); TestLogWrite(buf); s_prevPrintModels = pm; }

		// فشردن/رها کردن کلید Aim (مهم‌ترین ورودی ایم‌بات)
		static int s_prevAimDown = -1;
		int aimDown = AimKey() ? 1 : 0;
		if (s_prevAimDown == -1) s_prevAimDown = aimDown;
		if (aimDown != s_prevAimDown)
		{
			snprintf(buf, sizeof(buf), "event aimKeyDown %d->%d (key=%s)", s_prevAimDown, aimDown, aimKey[aimKeySelected]);
			TestLogWrite(buf);
			s_prevAimDown = aimDown;
		}

		// فوکوس ویندوز: بازی foreground است یا Overlay یا برنامه‌ی دیگر؟ (برای تشخیص «کلیک به کجا می‌رسد»)
		static int s_prevFocus = -1;
		{
			HWND fg = GetForegroundWindow();
			int focusNow = (fg && GameWnd && fg == GameWnd) ? 1 : ((fg && MyWnd && fg == MyWnd) ? 2 : 0);
			if (s_prevFocus == -1) s_prevFocus = focusNow;
			else if (focusNow != s_prevFocus)
			{
				snprintf(buf, sizeof(buf), "event focus -> %s (game=%p overlay=%p fg=%p)",
					focusNow == 1 ? "GAME" : focusNow == 2 ? "OVERLAY" : "other",
					(void*)GameWnd, (void*)MyWnd, (void*)fg);
				TestLogWrite(buf);
				s_prevFocus = focusNow;
			}
		}
	}

	if (!g_testLogging)
		return;

	ULONGLONG now = GetTickCount64();
	if (g_lastSnapshotTick == 0 || now - g_lastSnapshotTick >= 1000)
		TestLogSnapshot("periodic");
}

// ============================================================
// پیدا کردن آدرس ماژول از روی PEB خودِ پروسه‌ی بازی (فقط ReadProcessMemory)
// به‌جای CreateToolhelp32Snapshot مکرر که هم سنگین است هم آنتی‌چیت را تحریک می‌کند.
// نتیجه در baseAddr کش می‌شود و بعد از پیدا شدن دیگر هیچ اسنپ‌شاتی گرفته نمی‌شود.
// ============================================================
typedef struct _ZP_PROCESS_BASIC_INFORMATION_32
{
	DWORD Reserved1;
	DWORD PebBaseAddress;
	DWORD Reserved2[2];
	DWORD UniqueProcessId;
	DWORD Reserved3;
} ZP_PROCESS_BASIC_INFORMATION_32;
typedef struct _ZP_MEMORY_BASIC_INFORMATION_32
{
	DWORD BaseAddress;
	DWORD AllocationBase;
	DWORD AllocationProtect;
	DWORD RegionSize;
	DWORD State;
	DWORD Protect;
	DWORD Type;
} ZP_MEMORY_BASIC_INFORMATION_32;

extern "C" NTSTATUS NTAPI NtQueryInformationProcess(HANDLE ProcessHandle, ULONG ProcessInformationClass, PVOID ProcessInformation, ULONG ProcessInformationLength, PULONG ReturnLength);
extern "C" NTSTATUS NTAPI NtReadVirtualMemory(HANDLE ProcessHandle, PVOID BaseAddress, PVOID Buffer, SIZE_T NumberOfBytesToRead, PSIZE_T NumberOfBytesRead);
extern "C" NTSTATUS NTAPI NtQueryVirtualMemory(HANDLE ProcessHandle, PVOID BaseAddress, ULONG MemoryInformationClass, PVOID MemoryInformation, SIZE_T MemoryInformationLength, PSIZE_T ReturnLength);
extern "C" NTSTATUS NTAPI NtQueryObject(HANDLE Handle, ULONG ObjectInformationClass, PVOID ObjectInformation, ULONG ObjectInformationLength, PULONG ReturnLength);

static int WalkPEBModules(const char* findName, uintptr_t* foundBase, bool logModules)
{
	if (foundBase)
		*foundBase = 0;
	if (!hProcess || !pid)
		return 0;

	ZP_PROCESS_BASIC_INFORMATION_32 pbi = { 0 };
	ULONG retLen = 0;
	NTSTATUS status = NtQueryInformationProcess(hProcess, 0, &pbi, sizeof(pbi), &retLen);
	if (status != 0 || pbi.PebBaseAddress == 0)
	{
		if (logModules)
		{
			char buf[256];
			snprintf(buf, sizeof(buf), "BASEADDR DEBUG: NtQueryInformationProcess failed status=0x%08lX peb=0x%08lX", (unsigned long)status, (unsigned long)pbi.PebBaseAddress);
			LogLine(buf);
		}
		return 0;
	}

	if (logModules)
	{
		char buf[256];
		snprintf(buf, sizeof(buf), "BASEADDR DEBUG: NtQueryInformationProcess ok status=0x%08lX peb=0x%08lX", (unsigned long)status, (unsigned long)pbi.PebBaseAddress);
		LogLine(buf);
	}

	DWORD ldr = 0;
	SIZE_T bytesRead = 0;
	DWORD rpmGle = 0;
	bool ldrOk = RpmTry(pbi.PebBaseAddress + 0x0C, &ldr, sizeof(ldr), &rpmGle, &bytesRead); // PEB32->Ldr
	if (logModules)
	{
		char buf[256];
		snprintf(buf, sizeof(buf), "BASEADDR DEBUG: RPM PEB+0x0C -> Ldr %s gle=%lu bytes=%lu value=0x%08lX", ldrOk ? "OK" : "FAILED", (unsigned long)rpmGle, (unsigned long)bytesRead, (unsigned long)ldr);
		LogLine(buf);
	}
	if (!ldr)
		return 0;

	DWORD listHead = ldr + 0x0C; // InLoadOrderModuleList
	DWORD current = 0;
	bytesRead = 0;
	bool flinkOk = RpmTry(listHead, &current, sizeof(current), &rpmGle, &bytesRead); // Flink
	if (logModules)
	{
		char buf[256];
		snprintf(buf, sizeof(buf), "BASEADDR DEBUG: RPM listHead=0x%08lX -> Flink %s gle=%lu bytes=%lu value=0x%08lX", (unsigned long)listHead, flinkOk ? "OK" : "FAILED", (unsigned long)rpmGle, (unsigned long)bytesRead, (unsigned long)current);
		LogLine(buf);
	}
	int count = 0;
	while (current && current != listHead && count < 256)
	{
		DWORD entry = current; // InLoadOrderLinks در آفست ۰ قرار دارد
		DWORD dllBase = readmem<DWORD>(entry + 0x18);
		DWORD imageSize = readmem<DWORD>(entry + 0x20);
		USHORT nameLen = readmem<USHORT>(entry + 0x2C); // BaseDllName.Length (بایت)
		DWORD nameBuf = readmem<DWORD>(entry + 0x30);

		char asciiName[256] = { 0 };
		if (dllBase && nameLen > 0 && nameLen < 512 && nameBuf)
		{
			wchar_t wideName[256] = { 0 };
			readmemB(nameBuf, wideName, nameLen);
			for (USHORT i = 0; i < nameLen / 2 && i < 255; i++)
			{
				wchar_t c = wideName[i];
				if (c >= L'A' && c <= L'Z')
					c += (L'a' - L'A');
				asciiName[i] = (c < 128) ? (char)c : '?';
			}
		}

		if (logModules)
		{
			char buf[512];
			snprintf(buf, sizeof(buf), "BASEADDR DEBUG: PEB module[%d] %s base=%p size=%lu", count, asciiName, (void*)(uintptr_t)dllBase, (unsigned long)imageSize);
			LogLine(buf);
		}

		if (findName && foundBase && dllBase && _stricmp(asciiName, findName) == 0)
			*foundBase = (uintptr_t)dllBase;

		current = readmem<DWORD>(entry + 0x00); // Flink بعدی
		count++;
	}
	return count;
}

static uintptr_t getModuleBaseViaPEB(const char* moduleName)
{
	uintptr_t found = 0;
	WalkPEBModules(moduleName, &found, false);
	return found;
}

// وقتی منو باز است کلیک‌ها باید به خود Overlay برسد (WS_EX_TRANSPARENT حذف)،
// وقتی منو بسته است کلیک‌ها باید از Overlay رد شوند و به بازی برسند (WS_EX_TRANSPARENT اضافه).
// TOPMOST و LAYERED همیشه حفظ می‌شوند تا Overlay روی بازی بماند و دیده شود.
static void ApplyMenuClickThrough(bool menuOpen)
{
	if (!MyWnd || !IsWindow(MyWnd))
		return;
	LONG exStyle = GetWindowLong(MyWnd, GWL_EXSTYLE);
	LONG want = exStyle;
	if (menuOpen)
		want &= ~WS_EX_TRANSPARENT;
	else
		want |= WS_EX_TRANSPARENT;
	// NOACTIVATE: پنجره‌ی Overlay هرگز فوکوس/اکتیو نمی‌شود تا بازی foreground بماند و نیازی به Alt-Tab نباشد
	want |= WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE;
	if (want != exStyle)
	{
		SetWindowLong(MyWnd, GWL_EXSTYLE, want);
		SetWindowPos(MyWnd, HWND_TOPMOST, 0, 0, 0, 0,
			SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED);
	}
}

namespace Render
{
	void ApplyDarkTheme()
	{
		ImGuiStyle& style = ImGui::GetStyle();

		// پالت مدرن تیره + اکسنت بنفش گیمینگ
		const ImVec4 accent(0.49f, 0.36f, 1.00f, 1.00f);       // #7D5CFF
		const ImVec4 accentDim(0.30f, 0.22f, 0.65f, 1.00f);
		const ImVec4 accentSoft(0.38f, 0.30f, 0.80f, 1.00f);

		style.Colors[ImGuiCol_WindowBg] = ImVec4(0.05f, 0.05f, 0.07f, 0.96f);
		style.Colors[ImGuiCol_ChildBg] = ImVec4(0.07f, 0.07f, 0.09f, 1.00f);
		style.Colors[ImGuiCol_PopupBg] = ImVec4(0.08f, 0.08f, 0.10f, 0.98f);
		style.Colors[ImGuiCol_Border] = ImVec4(0.20f, 0.20f, 0.27f, 1.00f);
		style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		style.Colors[ImGuiCol_Text] = ImVec4(0.92f, 0.93f, 0.96f, 1.00f);
		style.Colors[ImGuiCol_TextDisabled] = ImVec4(0.45f, 0.47f, 0.55f, 1.00f);

		style.Colors[ImGuiCol_FrameBg] = ImVec4(0.11f, 0.11f, 0.14f, 1.00f);
		style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.15f, 0.15f, 0.19f, 1.00f);
		style.Colors[ImGuiCol_FrameBgActive] = accentDim;
		style.Colors[ImGuiCol_CheckMark] = accent;
		style.Colors[ImGuiCol_SliderGrab] = accent;
		style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.65f, 0.55f, 1.00f, 1.00f);

		style.Colors[ImGuiCol_Button] = ImVec4(0.13f, 0.13f, 0.17f, 1.00f);
		style.Colors[ImGuiCol_ButtonHovered] = accentSoft;
		style.Colors[ImGuiCol_ButtonActive] = accent;

		style.Colors[ImGuiCol_Header] = ImVec4(0.12f, 0.12f, 0.16f, 1.00f);
		style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.18f, 0.18f, 0.24f, 1.00f);
		style.Colors[ImGuiCol_HeaderActive] = accentDim;

		style.Colors[ImGuiCol_Separator] = ImVec4(0.22f, 0.22f, 0.29f, 1.00f);
		style.Colors[ImGuiCol_SeparatorHovered] = accentSoft;
		style.Colors[ImGuiCol_SeparatorActive] = accent;

		style.Colors[ImGuiCol_TitleBg] = ImVec4(0.07f, 0.07f, 0.10f, 1.00f);
		style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.09f, 0.09f, 0.13f, 1.00f);
		style.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.06f, 0.06f, 0.08f, 1.00f);

		style.Colors[ImGuiCol_Tab] = ImVec4(0.09f, 0.09f, 0.12f, 1.00f);
		style.Colors[ImGuiCol_TabHovered] = accentSoft;
		style.Colors[ImGuiCol_TabActive] = accent;
		style.Colors[ImGuiCol_TabUnfocused] = ImVec4(0.08f, 0.08f, 0.10f, 1.00f);
		style.Colors[ImGuiCol_TabUnfocusedActive] = accentDim;

		style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.06f, 0.06f, 0.08f, 1.00f);
		style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.25f, 0.25f, 0.32f, 1.00f);
		style.Colors[ImGuiCol_ScrollbarGrabHovered] = accentSoft;
		style.Colors[ImGuiCol_ScrollbarGrabActive] = accent;

		style.WindowRounding = 10.0f;
		style.ChildRounding = 8.0f;
		style.FrameRounding = 6.0f;
		style.PopupRounding = 8.0f;
		style.ScrollbarRounding = 8.0f;
		style.GrabRounding = 6.0f;
		style.TabRounding = 6.0f;
		style.WindowBorderSize = 1.0f;
		style.ChildBorderSize = 1.0f;
		style.FrameBorderSize = 1.0f;
		style.WindowPadding = ImVec2(14.0f, 12.0f);
		style.FramePadding = ImVec2(8.0f, 5.0f);
		style.ItemSpacing = ImVec2(8.0f, 7.0f);
		style.ItemInnerSpacing = ImVec2(6.0f, 5.0f);
		style.IndentSpacing = 18.0f;
		style.ScrollbarSize = 10.0f;
		style.GrabMinSize = 12.0f;
		style.WindowTitleAlign = ImVec2(0.5f, 0.5f);
	}

	void DrawMenu(IDirect3DDevice9* pDevice)
	{
		if (GetAsyncKeyState(VK_INSERT) & 1)
		{
			menu = !menu;
			TestLogWrite(menu ? "event menu opened (Insert)" : "event menu closed (Insert)");
			if (!menu && GameWnd && IsWindow(GameWnd))
				SetForegroundWindow(GameWnd); // منو بسته شد: بازی همان لحظه فوکوس بگیرد، بدون Alt-Tab
		}

		LoopESP();

		ImGui::GetIO().MouseDrawCursor = menu;
		if (menu)
		{
			ImGui::SetNextWindowSize(ImVec2(440.0f, 500.0f), ImGuiCond_FirstUseEver);
			ImGui::SetNextWindowPos(ImVec2(24.0f, 24.0f), ImGuiCond_FirstUseEver);
			ImGui::Begin(XorString("Depapex"), &menu, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings);

			const ImVec4 accentCol(0.49f, 0.36f, 1.00f, 1.00f);
			const ImVec4 mutedCol(0.55f, 0.57f, 0.66f, 1.00f);
			const ImVec4 okCol(0.35f, 0.95f, 0.55f, 1.00f);
			const ImVec4 badCol(0.98f, 0.45f, 0.45f, 1.00f);

			ImGui::TextColored(accentCol, XorString("ZULA"));
			ImGui::SameLine(0.0f, 2.0f);
			ImGui::Text(XorString("EXTERNAL OVERLAY"));
			{
				const char* ver = "v2.1";
				float verX = ImGui::GetWindowContentRegionMax().x - ImGui::CalcTextSize(ver).x;
				ImGui::SameLine(verX);
				ImGui::TextColored(mutedCol, "%s", ver);
			}
			ImGui::PushStyleColor(ImGuiCol_Separator, accentCol);
			ImGui::Separator();
			ImGui::PopStyleColor();
			ImGui::NewLine();

			if (ImGui::BeginTabBar(XorString("##mainTabs")))
			{
				if (ImGui::BeginTabItem(XorString("ESP")))
				{
					ImGui::TextColored(accentCol, XorString("BOX"));
					ImGui::Separator();
					ImGui::Checkbox(XorString("Enable Box ESP"), &lithellx.esp.box);
					ImGui::SameLine(170.0f);
					ImGui::PushItemWidth(110.0f);
					ImGui::Combo(XorString("##espbox"), &boxSelected, boxShape, IM_ARRAYSIZE(boxShape));
					ImGui::PopItemWidth();
					ImGui::Checkbox(XorString("Show Distance"), &lithellx.esp.distance);

					ImGui::NewLine();
					ImGui::TextColored(accentCol, XorString("LINES & MARKERS"));
					ImGui::Separator();
					ImGui::Checkbox(XorString("Draw Lines"), &lithellx.esp.line);
					ImGui::SameLine(170.0f);
					ImGui::PushItemWidth(110.0f);
					ImGui::Combo(XorString("##espline"), &lineSelected, linePos, IM_ARRAYSIZE(linePos));
					ImGui::PopItemWidth();
					ImGui::Checkbox(XorString("Show Grenades"), &lithellx.esp.grenade);
					ImGui::Checkbox(XorString("Show Bomb (C4)"), &lithellx.esp.c4);
					ImGui::Checkbox(XorString("Crosshair"), &lithellx.esp.crosshair);
					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem(XorString("AIMBOT")))
				{
					ImGui::Checkbox(XorString("Enable Aimbot"), &lithellx.aim.aimbot);
					ImGui::NewLine();
					ImGui::Text(XorString("Aim Position"));
					ImGui::SameLine(150.0f);
					ImGui::PushItemWidth(150.0f);
					ImGui::Combo(XorString("##aimpos"), &aimPosSelected, aimPos, IM_ARRAYSIZE(aimPos));
					ImGui::PopItemWidth();

					ImGui::Text(XorString("Aim Key"));
					ImGui::SameLine(150.0f);
					ImGui::PushItemWidth(150.0f);
					ImGui::Combo(XorString("##aimkey"), &aimKeySelected, aimKey, IM_ARRAYSIZE(aimKey));
					ImGui::PopItemWidth();

					ImGui::NewLine();
					ImGui::SliderFloat(XorString("Aim FOV"), &aimFov, 60.f, 120.f, "%.0f px");
					ImGui::SliderFloat(XorString("Aim Smooth"), &aimSmooth, 0.50f, 5.00f, "%.2f");
					ImGui::NewLine();
					ImGui::TextColored(mutedCol, XorString("Hold the Aim Key in game to lock on."));
					ImGui::TextColored(mutedCol, XorString("Smaller FOV looks more legit."));
					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem(XorString("SETTINGS")))
				{
					ImGui::Text(XorString("Enemy Team"));
					ImGui::SameLine(150.0f);
					ImGui::PushItemWidth(150.0f);
					ImGui::Combo(XorString("##enemyteam"), &enemyTeamSelected, enemyTeam, IM_ARRAYSIZE(enemyTeam));
					ImGui::PopItemWidth();

					ImGui::Checkbox(XorString("Print Model Names (debug)"), &lithellx.misc.printModelNames);

					ImGui::NewLine();
					ImGui::TextColored(accentCol, XorString("STATUS"));
					ImGui::Separator();
					ImGui::TextColored(mutedCol, XorString("Base address:"));
					ImGui::SameLine(150.0f);
					if (baseAddr != 0)
						ImGui::TextColored(okCol, "OK  %p", (void*)baseAddr);
					else
						ImGui::TextColored(badCol, XorString("--"));
					ImGui::TextColored(mutedCol, XorString("Entities scanned:"));
					ImGui::SameLine(150.0f);
					ImGui::Text("%d", g_dbgEntitiesScanned);
					ImGui::TextColored(mutedCol, XorString("Players (Zula / Gladio):"));
					ImGui::SameLine(150.0f);
					ImGui::Text("%d / %d", g_dbgPlayersZula, g_dbgPlayersGladio);
					ImGui::TextColored(mutedCol, XorString("Local player:"));
					ImGui::SameLine(150.0f);
					if (g_dbgLocalFound)
						ImGui::TextColored(okCol, XorString("Found"));
					else
						ImGui::TextColored(badCol, XorString("--"));
					ImGui::TextColored(mutedCol, XorString("Camera matrix:"));
					ImGui::SameLine(150.0f);
					if (g_dbgMatrixValid)
						ImGui::TextColored(okCol, XorString("OK"));
					else
						ImGui::TextColored(badCol, XorString("--"));
					ImGui::TextColored(mutedCol, XorString("Window / FPS:"));
					ImGui::SameLine(150.0f);
					ImGui::Text("%dx%d  @  %.0f", Width, Height, (double)ImGui::GetIO().Framerate);
					ImGui::TextColored(mutedCol, XorString("Memory driver:"));
					ImGui::SameLine(150.0f);
					if (driver::is_connected())
						ImGui::TextColored(okCol, XorString("livaexternal OK"));
					else
						ImGui::TextColored(badCol, XorString("not loaded (RPM fallback)"));
					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem(XorString("TEST LOG")))
				{
					ImGui::TextWrapped(XorString("Press Start Log, test the features in game, then press Stop Log and send the testlog file for analysis."));
					ImGui::NewLine();
					if (g_testLogging)
					{
						ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.62f, 0.20f, 0.28f, 1.0f));
						ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.75f, 0.28f, 0.36f, 1.0f));
						ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.85f, 0.32f, 0.42f, 1.0f));
						if (ImGui::Button(XorString("Stop Log"), ImVec2(-1.0f, 34.0f)))
							StopTestLog();
						ImGui::PopStyleColor(3);
						double elapsedSec = (double)(GetTickCount64() - g_testLogStartTick) / 1000.0;
						ImGui::TextColored(ImVec4(1.0f, 0.40f, 0.45f, 1.0f), "[REC] Recording  %.0fs  -  %llu lines", elapsedSec, g_testLogLines);
					}
					else
					{
						ImGui::PushStyleColor(ImGuiCol_Button, accentCol);
						ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.58f, 0.45f, 1.0f, 1.0f));
						ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.42f, 0.30f, 0.92f, 1.0f));
						if (ImGui::Button(XorString("Start Log"), ImVec2(-1.0f, 34.0f)))
							StartTestLog();
						ImGui::PopStyleColor(3);
					}
					ImGui::NewLine();
					ImGui::TextWrapped("%s", g_testLogStatus);
					ImGui::NewLine();
					if (g_testLogging)
					{
						// آمار زنده حین ضبط: اگر چیزی خراب باشد همین‌جا هم دیده می‌شود
						ImGui::TextColored(accentCol, XorString("LIVE COUNTERS"));
						ImGui::Text("reads ok/fail:   %lld / %lld", g_dbgReadOk, g_dbgReadFail);
						ImGui::Text("w2s ok/fail:     %lld / %lld", g_dbgW2SOk, g_dbgW2SFail);
						ImGui::Text("drawn box/line/text: %lld / %lld / %lld", g_dbgBoxesDrawn, g_dbgLinesDrawn, g_dbgTextsDrawn);
						ImGui::Text("aim inputs: %lld   frames: %llu   deviceLost: %lld", g_dbgAimInputs, g_dbgFrameCount, g_dbgDeviceLost);
						ImGui::Text("entities: %d   players: %d/%d   matrix: %s", g_dbgEntitiesScanned, g_dbgPlayersZula, g_dbgPlayersGladio, g_dbgMatrixValid ? "OK" : "BAD");
						ImGui::NewLine();
					}
					ImGui::TextColored(mutedCol, XorString("- Snapshot every 1 second (counters + matrix + first player)"));
					ImGui::TextColored(mutedCol, XorString("- Every setting / aim / focus / matrix change"));
					ImGui::TextColored(mutedCol, XorString("- Read failures with addr + error code (first 50)"));
					ImGui::TextColored(mutedCol, XorString("- All Depapex log lines are mirrored here"));
					ImGui::TextColored(mutedCol, XorString("- Flushed per line (crash-safe)"));
					ImGui::EndTabItem();
				}

				ImGui::EndTabBar();
			}

			ImGui::NewLine();
			ImGui::PushStyleColor(ImGuiCol_Separator, accentCol);
			ImGui::Separator();
			ImGui::PopStyleColor();
			ImGui::TextColored(mutedCol, XorString("Insert: show/hide menu"));
			{
				const char* credit = "by lithellx";
				float creditX = ImGui::GetWindowContentRegionMax().x - ImGui::CalcTextSize(credit).x;
				ImGui::SameLine(creditX);
				ImGui::TextColored(mutedCol, "%s", credit);
			}

			ImGui::End();
		}
		TestLogOnFrame();
		ImGui::Render();
		ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
	}
}

static void CleanuoD3D()
{
	if (p_Device != NULL)
	{
		p_Device->Release();
		p_Device = NULL;
	}

	if (p_Object != NULL)
	{
		p_Object->Release();
		p_Object = NULL;
	}
}

static int isTopWin()
{
	HWND hWnd = GetForegroundWindow();
	if (hWnd == GameWnd)
		return TopWindowGame;
	if (hWnd == MyWnd)
		return TopWindowMvoe;

	return 0;
}

static void SetWindowToTarget()
{
	while (1)
	{
		HWND XGameWnd = FindWindow(XorString("acknex_mainwin"), 0);
		if (XGameWnd)
		{
			RECT clientRect = { 0 };
			POINT xy = { 0, 0 };
			if (GetClientRect(XGameWnd, &clientRect) && ClientToScreen(XGameWnd, &xy))
			{
				int newWidth = clientRect.right - clientRect.left;
				int newHeight = clientRect.bottom - clientRect.top;
				if (newWidth > 0 && newHeight > 0)
				{
					GameRect.left = xy.x;
					GameRect.top = xy.y;
					GameRect.right = xy.x + newWidth;
					GameRect.bottom = xy.y + newHeight;
					Width = newWidth;
					Height = newHeight;
					ScreenCenterX = Width / 2;
					ScreenCenterY = Height / 2;
					MoveWindow(MyWnd, GameRect.left, GameRect.top, Width, Height, true);
				}
			}
		}
		Sleep(10);
	}
}

BOOL CALLBACK EnumWindowsCallback(HWND hwnd, LPARAM lParam)
{
	wchar_t className[255] = L"";
	GetClassNameW(hwnd, className, 255);
	//litzext
	std::wstring xw = std::wstring(L"z");

	std::wstring yw = (std::wstring(L"lit") + xw + std::wstring(L"ext"));
	const wchar_t* ptr = yw.c_str();

	if (wcscmp((wchar_t*)ptr, className) == 0)
	{
		ProcessInfo* proc = (ProcessInfo*)lParam;
		proc->overlayHWND = hwnd;
		// نکته: قبلاً اینجا روی بافر داخلی wstring با memset دست‌کاری می‌شد (UB و مظنون کرش) — حذف شد
		return TRUE;
	}
	return TRUE;
}

// مسیر لاگ همیشه کنار خودِ exe باشد (نه Current Working Directory که بسته به نحوه‌ی اجرا فرق می‌کند)
static void GetExeLogPath(char* out, size_t outSize)
{
	out[0] = '\0';
	char exePath[MAX_PATH] = { 0 };
	DWORD len = GetModuleFileNameA(NULL, exePath, MAX_PATH);
	if (len == 0 || len >= MAX_PATH)
	{
		snprintf(out, outSize, "zulaext.log");
		return;
	}
	snprintf(out, outSize, "%s", exePath);
	char* slash = strrchr(out, '\\');
	if (slash)
	{
		slash[1] = '\0';
		snprintf(out + strlen(out), outSize - strlen(out), "zulaext.log");
	}
	else
		snprintf(out, outSize, "zulaext.log");
}

static void LogLine(const char* msg)
{
	char path[MAX_PATH];
	GetExeLogPath(path, sizeof(path));
	FILE* f = nullptr;
	if (fopen_s(&f, path, "a") == 0 && f)
	{
		fprintf(f, "%s\n", msg);
		fclose(f);
	}
	printf("%s\n", msg);
	fflush(stdout);
	// آینه در تست‌لاگ: هرچه وارد zulaext.log شود (مراحل DirectX، پنجره، کرش، دیاگ‌ها)
	// هنگام روشن بودن Start Log همین‌جا هم ثبت شود — فایل testlog کامل و تنها باشد
	TestLogWrite(msg);
}

// Crash/exit را ساکت رد نکن: دلیل را توی کنسول، فایل zulaext.log (کنار exe) و MessageBox نشان بده
// تا کاربر بفهمد چرا صفحه‌ی سیاه بسته می‌شود (exit code ها: 2=پنجره بازی پیدا نشد،
// 3=Direct3DCreate9Ex ناموفق، 4=CreateDeviceEx ناموفق یا پنجره نابود شد، 5=ساخته نشدن پنجره Overlay)
[[maybe_unused]] static void LogFatalExit(const char* stage, int code, long hr = 0)
{
	char buf[512];
	if (hr != 0)
		snprintf(buf, sizeof(buf), "%s (exit %d, HRESULT=0x%08lX)", stage, code, (unsigned long)hr);
	else
		snprintf(buf, sizeof(buf), "%s (exit %d)", stage, code);

	LogLine(buf);
	MessageBoxA(NULL, buf, "Depapex error", MB_OK | MB_ICONERROR);
	exit(code);
}

// Access Violation و کرش‌های unhandled را هم توی همان لاگ بنویس (قبلاً برنامه ساکت می‌خوابید و هیچ لاگی نبود)
static LONG WINAPI UnhandledExceptionLogger(EXCEPTION_POINTERS* info)
{
	DWORD code = (info && info->ExceptionRecord) ? info->ExceptionRecord->ExceptionCode : 0;
	void* addr = (info && info->ExceptionRecord) ? info->ExceptionRecord->ExceptionAddress : nullptr;
	char buf[512];
	snprintf(buf, sizeof(buf), "UNHANDLED EXCEPTION code=0x%08lX address=%p", (unsigned long)code, addr);
	LogLine(buf); // اگر وسط تست لاگ کرش کرد، توی فایل تست هم ثبت شود
	return EXCEPTION_EXECUTE_HANDLER;
}

// برای یک هندل مشخص: ماسک دسترسی واقعی + تست خواندن PEB+0x0C را لاگ کن
static void LogHandleAccess(const char* tag, HANDLE h, DWORD pebAddr)
{
	char buf[512];
	unsigned char obi[128] = { 0 };
	ULONG retLen = 0;
	NTSTATUS st = NtQueryObject(h, 0 /*ObjectBasicInformation*/, obi, sizeof(obi), &retLen);
	ULONG granted = *(ULONG*)(obi + 4);
	DWORD ldrVal = 0;
	SIZE_T br = 0;
	SetLastError(0);
	BOOL ok = ReadProcessMemory(h, (LPCVOID)(uintptr_t)(pebAddr + 0x0C), &ldrVal, sizeof(ldrVal), &br);
	snprintf(buf, sizeof(buf), "BASEADDR DEBUG: handle[%s] grantedAccess=0x%08lX VM_READ=%d NtQueryObject=0x%08lX RPM(PEB+0x0C)=%s gle=%lu bytes=%lu value=0x%08lX", tag, (unsigned long)granted, (granted & PROCESS_VM_READ) ? 1 : 0, (unsigned long)st, ok ? "OK" : "FAILED", (unsigned long)GetLastError(), (unsigned long)br, (unsigned long)ldrVal);
	LogLine(buf);
}

// دیاگنوستیک عمیق هندل: دقیقاً مشخص می‌کند چرا خواندن حافظه رد می‌شود
// (ماسک دسترسی واقعی هندل، نتیجه‌ی NtReadVirtualMemory، مسیر exe پروسه‌ی هدف، elevated بودن ما، integrity بازی)
static void LogHandleDiagnostics()
{
	char buf[512];

	// مسیر کامل exe پروسه‌ی هدف؛ ثابت می‌کند pid درستِ خود بازی است یا لانچر
	{
		char imgPath[MAX_PATH] = { 0 };
		DWORD imgSize = sizeof(imgPath);
		if (QueryFullProcessImageNameA(hProcess, 0, imgPath, &imgSize))
			snprintf(buf, sizeof(buf), "BASEADDR DEBUG: target image=%s pid=%lu", imgPath, (unsigned long)pid);
		else
			snprintf(buf, sizeof(buf), "BASEADDR DEBUG: QueryFullProcessImageNameA failed gle=%lu pid=%lu", (unsigned long)GetLastError(), (unsigned long)pid);
		LogLine(buf);
	}

	// ماسک دسترسی واقعی هندل ما: اگر بیت VM_READ (0x10) نباشد یعنی آنتی‌چیت دسترسی را از هندل حذف کرده
	{
		unsigned char obi[128] = { 0 };
		ULONG retLen = 0;
		NTSTATUS st = NtQueryObject(hProcess, 0 /*ObjectBasicInformation*/, obi, sizeof(obi), &retLen);
		ULONG granted = *(ULONG*)(obi + 4); // GrantedAccess در آفست ۴ ساختار
		snprintf(buf, sizeof(buf), "BASEADDR DEBUG: hProcess grantedAccess=0x%08lX VM_READ=%d QUERY_INFO=%d NtQueryObject=0x%08lX", (unsigned long)granted, (granted & PROCESS_VM_READ) ? 1 : 0, (granted & PROCESS_QUERY_INFORMATION) ? 1 : 0, (unsigned long)st);
		LogLine(buf);
	}

	// دوباره PEB را بگیر و با NtReadVirtualMemory مستقیم بخوان؛ NTSTATUS دقیق علت رد شدن را می‌گوید
	{
		ZP_PROCESS_BASIC_INFORMATION_32 pbi = { 0 };
		ULONG retLen = 0;
		NTSTATUS qst = NtQueryInformationProcess(hProcess, 0, &pbi, sizeof(pbi), &retLen);
		DWORD ldrNt = 0;
		SIZE_T brNt = 0;
		NTSTATUS rst = (NTSTATUS)0xDEADBEEF;
		if (qst == 0 && pbi.PebBaseAddress)
			rst = NtReadVirtualMemory(hProcess, (PVOID)(uintptr_t)(pbi.PebBaseAddress + 0x0C), &ldrNt, sizeof(ldrNt), &brNt);
		snprintf(buf, sizeof(buf), "BASEADDR DEBUG: NtReadVirtualMemory PEB+0x0C status=0x%08lX bytes=%lu value=0x%08lX (NtQuery=0x%08lX peb=0x%08lX)", (unsigned long)rst, (unsigned long)brNt, (unsigned long)ldrNt, (unsigned long)qst, (unsigned long)pbi.PebBaseAddress);
		LogLine(buf);

		// تست هندل دوم با PROCESS_ALL_ACCESS: اگر این خواند، مشکل از سطح دسترسی هندل فعلی است
		HANDLE hAll = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
		if (hAll)
		{
			DWORD ldrAll = 0;
			SIZE_T brAll = 0;
			SetLastError(0);
			BOOL okAll = ReadProcessMemory(hAll, (LPCVOID)(uintptr_t)(pbi.PebBaseAddress + 0x0C), &ldrAll, sizeof(ldrAll), &brAll);
			snprintf(buf, sizeof(buf), "BASEADDR DEBUG: ALL_ACCESS handle RPM PEB+0x0C %s gle=%lu bytes=%lu value=0x%08lX", okAll ? "OK" : "FAILED", (unsigned long)GetLastError(), (unsigned long)brAll, (unsigned long)ldrAll);
			LogLine(buf);
			CloseHandle(hAll);
		}
		else
		{
			snprintf(buf, sizeof(buf), "BASEADDR DEBUG: OpenProcess(PROCESS_ALL_ACCESS) failed gle=%lu pid=%lu", (unsigned long)GetLastError(), (unsigned long)pid);
			LogLine(buf);
		}
	}

	// آیا خودمان elevated هستیم؟ (برای خواندن پروسه‌ی elevated بازی باید ادمین باشیم)
	{
		HANDLE tok = NULL;
		if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok))
		{
			TOKEN_ELEVATION te = { 0 };
			DWORD teSize = 0;
			if (GetTokenInformation(tok, TokenElevation, &te, sizeof(te), &teSize))
				snprintf(buf, sizeof(buf), "BASEADDR DEBUG: overlay elevated=%lu (1=Administrator)", (unsigned long)te.TokenIsElevated);
			else
				snprintf(buf, sizeof(buf), "BASEADDR DEBUG: GetTokenInformation(TokenElevation) failed gle=%lu", (unsigned long)GetLastError());
			CloseHandle(tok);
		}
		else
			snprintf(buf, sizeof(buf), "BASEADDR DEBUG: OpenProcessToken(self) failed gle=%lu", (unsigned long)GetLastError());
		LogLine(buf);
	}

	// integrity level پروسه‌ی بازی؛ اگر توکنش باز نشود gle خودش یک سرنخ است
	{
		HANDLE ttok = NULL;
		if (OpenProcessToken(hProcess, TOKEN_QUERY, &ttok))
		{
			unsigned char tilBuf[256] = { 0 };
			DWORD tilSize = 0;
			if (GetTokenInformation(ttok, TokenIntegrityLevel, tilBuf, sizeof(tilBuf), &tilSize) && tilSize >= sizeof(void*))
			{
				PSID sid = *(PSID*)tilBuf;
				DWORD rid = 0;
				if (sid && IsValidSid(sid))
				{
					PUCHAR count = GetSidSubAuthorityCount(sid);
					if (count && *count > 0)
						rid = *GetSidSubAuthority(sid, (DWORD)(*count - 1));
				}
				snprintf(buf, sizeof(buf), "BASEADDR DEBUG: target integrity RID=%lu (4096=low 8192=medium 12288=high)", (unsigned long)rid);
			}
			else
				snprintf(buf, sizeof(buf), "BASEADDR DEBUG: GetTokenInformation(TokenIntegrityLevel) failed gle=%lu", (unsigned long)GetLastError());
			CloseHandle(ttok);
		}
		else
			snprintf(buf, sizeof(buf), "BASEADDR DEBUG: OpenProcessToken(target) failed gle=%lu", (unsigned long)GetLastError());
		LogLine(buf);
	}
	// وضعیت ناحیه‌ی حافظه‌ی PEB + خواندن ImageBaseAddress و هدر exe هدف (MZ)
	{
		ZP_PROCESS_BASIC_INFORMATION_32 pbi = { 0 };
		ULONG retLen = 0;
		NTSTATUS qst = NtQueryInformationProcess(hProcess, 0, &pbi, sizeof(pbi), &retLen);
		if (qst == 0 && pbi.PebBaseAddress)
		{
			ZP_MEMORY_BASIC_INFORMATION_32 mbi = { 0 };
			SIZE_T qvRet = 0;
			NTSTATUS vst = NtQueryVirtualMemory(hProcess, (PVOID)(uintptr_t)pbi.PebBaseAddress, 0 /*MemoryBasicInformation*/, &mbi, sizeof(mbi), &qvRet);
			snprintf(buf, sizeof(buf), "BASEADDR DEBUG: NtQueryVirtualMemory(PEB) status=0x%08lX base=0x%08lX regionSize=0x%08lX state=0x%08lX protect=0x%08lX type=0x%08lX", (unsigned long)vst, (unsigned long)mbi.BaseAddress, (unsigned long)mbi.RegionSize, (unsigned long)mbi.State, (unsigned long)mbi.Protect, (unsigned long)mbi.Type);
			LogLine(buf);

			DWORD imgBase = 0;
			DWORD gle2 = 0;
			SIZE_T br2 = 0;
			bool ibOk = RpmTry(pbi.PebBaseAddress + 0x08, &imgBase, sizeof(imgBase), &gle2, &br2);
			snprintf(buf, sizeof(buf), "BASEADDR DEBUG: RPM PEB+0x08 ImageBaseAddress %s gle=%lu value=0x%08lX", ibOk ? "OK" : "FAILED", (unsigned long)gle2, (unsigned long)imgBase);
			LogLine(buf);

			if (imgBase)
			{
				USHORT mz = 0;
				bool mzOk = RpmTry(imgBase, &mz, sizeof(mz), &gle2, &br2);
				snprintf(buf, sizeof(buf), "BASEADDR DEBUG: RPM image header %s gle=%lu magic=0x%04X (0x5A4D=MZ)", mzOk ? "OK" : "FAILED", (unsigned long)gle2, (unsigned long)mz);
				LogLine(buf);
			}
		}
		else
		{
			snprintf(buf, sizeof(buf), "BASEADDR DEBUG: NtQueryInformationProcess(recheck) status=0x%08lX peb=0x%08lX", (unsigned long)qst, (unsigned long)pbi.PebBaseAddress);
			LogLine(buf);
		}
	}
	// دیباگ‌پورت و سطح حفاظت پروسه: اگر پروسه Protected باشد خواندن خارجی ذاتاً رد می‌شود
	{
		ULONG_PTR debugPort = 0;
		ULONG rl = 0;
		NTSTATUS dst = NtQueryInformationProcess(hProcess, 7 /*ProcessDebugPort*/, &debugPort, sizeof(debugPort), &rl);
		unsigned char prot = 0;
		NTSTATUS pst = NtQueryInformationProcess(hProcess, 61 /*ProcessProtectionInformation*/, &prot, sizeof(prot), &rl);
		snprintf(buf, sizeof(buf), "BASEADDR DEBUG: ProcessDebugPort status=0x%08lX value=0x%08lX | ProcessProtection status=0x%08lX level=%u (0=None)", (unsigned long)dst, (unsigned long)debugPort, (unsigned long)pst, (unsigned)prot);
		LogLine(buf);
	}
	// وضعیت SeDebugPrivilege در توکن خودمان (حاضر است؟ فعال است؟)
	{
		HANDLE tok = NULL;
		if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok))
		{
			LUID luid = { 0 };
			if (LookupPrivilegeValueA(NULL, SE_DEBUG_NAME, &luid))
			{
				PRIVILEGE_SET ps = { 0 };
				ps.PrivilegeCount = 1;
				ps.Control = PRIVILEGE_SET_ALL_NECESSARY;
				ps.Privilege[0].Luid = luid;
				ps.Privilege[0].Attributes = 0;
				BOOL hasPriv = FALSE;
				if (PrivilegeCheck(tok, &ps, &hasPriv))
					snprintf(buf, sizeof(buf), "BASEADDR DEBUG: SeDebugPrivilege present=%d enabled=%d", hasPriv ? 1 : 0, (ps.Privilege[0].Attributes & SE_PRIVILEGE_ENABLED) ? 1 : 0);
				else
					snprintf(buf, sizeof(buf), "BASEADDR DEBUG: PrivilegeCheck(SeDebug) failed gle=%lu", (unsigned long)GetLastError());
			}
			else
				snprintf(buf, sizeof(buf), "BASEADDR DEBUG: LookupPrivilegeValue(SeDebug) failed gle=%lu", (unsigned long)GetLastError());
			CloseHandle(tok);
		}
		else
			snprintf(buf, sizeof(buf), "BASEADDR DEBUG: OpenProcessToken(self, SeDebug check) failed gle=%lu", (unsigned long)GetLastError());
		LogLine(buf);
	}
	// مقایسه‌ی سه هندل: فعلی، تازه با VM_READ|QUERY، تازه با ALL_ACCESS — ماسک واقعی + تست خواندن برای هرکدام
	{
		ZP_PROCESS_BASIC_INFORMATION_32 pbi = { 0 };
		ULONG rl = 0;
		if (NtQueryInformationProcess(hProcess, 0, &pbi, sizeof(pbi), &rl) == 0 && pbi.PebBaseAddress)
		{
			LogHandleAccess("current", hProcess, pbi.PebBaseAddress);
			HANDLE hMin = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid);
			if (hMin)
			{
				LogHandleAccess("fresh-min", hMin, pbi.PebBaseAddress);
				CloseHandle(hMin);
			}
			else
			{
				snprintf(buf, sizeof(buf), "BASEADDR DEBUG: fresh-min OpenProcess failed gle=%lu", (unsigned long)GetLastError());
				LogLine(buf);
			}
			HANDLE hAll3 = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
			if (hAll3)
			{
				LogHandleAccess("fresh-all", hAll3, pbi.PebBaseAddress);
				CloseHandle(hAll3);
			}
			else
			{
				snprintf(buf, sizeof(buf), "BASEADDR DEBUG: fresh-all OpenProcess failed gle=%lu", (unsigned long)GetLastError());
				LogLine(buf);
			}
		}
	}
	// روش سوم شمارش ماژول‌ها: EnumProcessModulesEx (psapi، بارگذاری داینامیک)
	{
		HMODULE psapi = LoadLibraryA("psapi.dll");
		if (psapi)
		{
			typedef BOOL(WINAPI* PFN_EnumProcessModulesEx)(HANDLE, HMODULE*, DWORD, LPDWORD, DWORD);
			typedef DWORD(WINAPI* PFN_GetModuleBaseNameA)(HANDLE, HMODULE, LPSTR, DWORD);
			PFN_EnumProcessModulesEx fnEnum = (PFN_EnumProcessModulesEx)GetProcAddress(psapi, "EnumProcessModulesEx");
			PFN_GetModuleBaseNameA fnName = (PFN_GetModuleBaseNameA)GetProcAddress(psapi, "GetModuleBaseNameA");
			if (fnEnum)
			{
				HMODULE mods[64] = { 0 };
				DWORD needed = 0;
				SetLastError(0);
				BOOL okE = fnEnum(hProcess, mods, sizeof(mods), &needed, 0x03 /*LIST_MODULES_ALL*/);
				snprintf(buf, sizeof(buf), "BASEADDR DEBUG: EnumProcessModulesEx %s gle=%lu neededBytes=%lu", okE ? "OK" : "FAILED", (unsigned long)GetLastError(), (unsigned long)needed);
				LogLine(buf);
				if (okE && needed >= sizeof(HMODULE) && fnName)
				{
					char mn[MAX_PATH] = { 0 };
					DWORD nl = fnName(hProcess, mods[0], mn, sizeof(mn));
					snprintf(buf, sizeof(buf), "BASEADDR DEBUG: EnumProcessModulesEx first module=%s base=%p nameLen=%lu", mn, (void*)mods[0], (unsigned long)nl);
					LogLine(buf);
				}
			}
			else
			{
				snprintf(buf, sizeof(buf), "BASEADDR DEBUG: EnumProcessModulesEx export not found");
				LogLine(buf);
			}
			FreeLibrary(psapi);
		}
		else
		{
			snprintf(buf, sizeof(buf), "BASEADDR DEBUG: LoadLibrary(psapi) failed gle=%lu", (unsigned long)GetLastError());
			LogLine(buf);
		}
	}
}

// پروب آفست‌ها: مقادیر خام ماتریس و entityها را یک بار در لاگ بنویس تا اعتبار آفست‌ها (0x243F8C / 0x265E6C / 0x260 / 0x3DC) معلوم شود
static void LogOffsetsProbe()
{
	char buf[512];
	DWORD gle = 0;
	SIZE_T br = 0;
	if (!baseAddr)
	{
		snprintf(buf, sizeof(buf), "OFFSETS PROBE: skipped, baseAddr=0");
		LogLine(buf);
		return;
	}

	// ماتریس: اول پوینتر در baseAddr+0x243F8C، بعد خود ماتریس از روی آن پوینتر
	DWORD matPtr = 0;
	bool okPtr = RpmTry((DWORD)(baseAddr + 0x243F8C), &matPtr, sizeof(matPtr), &gle, &br);
	float m[16] = { 0 };
	bool okMat = false;
	if (matPtr)
		okMat = RpmTry(matPtr, m, sizeof(m), &gle, &br);
	snprintf(buf, sizeof(buf), "OFFSETS PROBE: matrixPtr RPM %s gle=%lu matPtr=0x%08lX | matrix RPM %s m00=%.4f m11=%.4f m22=%.4f m33=%.4f m41=%.4f m42=%.4f m43=%.4f", okPtr ? "OK" : "FAILED", (unsigned long)gle, (unsigned long)matPtr, okMat ? "OK" : "FAILED", m[0], m[5], m[10], m[15], m[12], m[13], m[14]);
	LogLine(buf);

	// هد لیست entityها در baseAddr+0x265E6C
	DWORD head = 0;
	bool okHead = RpmTry((DWORD)(baseAddr + 0x265E6C), &head, sizeof(head), &gle, &br);
	snprintf(buf, sizeof(buf), "OFFSETS PROBE: entityHead RPM %s gle=%lu head=0x%08lX", okHead ? "OK" : "FAILED", (unsigned long)gle, (unsigned long)head);
	LogLine(buf);

	// چند entity اول: مدل (entity+0x260)، نام (مدل+0x10)، موقعیت (entity+0x3DC)؛ لینک بعدی در entity+0x4
	DWORD cur = head;
	int shown = 0;
	while (cur && shown < 8)
	{
		DWORD model = 0;
		RpmTry(cur + 0x260, &model, sizeof(model), &gle, &br);
		char name[128] = { 0 };
		if (model)
		{
			RpmTry(model + 0x10, name, sizeof(name) - 1, &gle, &br);
			name[sizeof(name) - 1] = '\0';
		}
		float pos[3] = { 0, 0, 0 };
		RpmTry(cur + 0x3DC, pos, sizeof(pos), &gle, &br);
		snprintf(buf, sizeof(buf), "OFFSETS PROBE: entity[%d]=0x%08lX model=0x%08lX name=\"%s\" pos=(%.2f, %.2f, %.2f)", shown, (unsigned long)cur, (unsigned long)model, name, pos[0], pos[1], pos[2]);
		LogLine(buf);
		DWORD next = 0;
		if (!RpmTry(cur + 0x4, &next, sizeof(next), &gle, &br))
			break;
		cur = next;
		shown++;
	}

	// طول کل لیست (تا ۴۰۹۶) بدون لاگ تک‌تک
	int total = 0;
	DWORD c2 = head;
	while (c2 && total < 4096)
	{
		DWORD nx = 0;
		if (!RpmTry(c2 + 0x4, &nx, sizeof(nx), &gle, &br))
			break;
		c2 = nx;
		total++;
	}
	snprintf(buf, sizeof(buf), "OFFSETS PROBE: entity list length=%d (shown first %d)", total, shown);
	LogLine(buf);
}

// وقتی baseAddr پیدا نمی‌شود، لیست ماژول‌های بازی را یک بار در لاگ بنویس تا معلوم شود acknex.dll چه نامی دارد
static void LogModuleListForDebug()
{
	char buf[512];

	if (driver::is_connected())
	{
		// درایور وصل است: همه‌ی خواندن‌ها از مسیر کرنل می‌روند؛ دیاگنوستیک هندل/RPM
		// (منبع خطاهای gle=5 / grantedAccess VM_READ=0 در تست‌لاگ) بی‌معناست و نباید اسپم شود
		snprintf(buf, sizeof(buf), "BASEADDR DEBUG: driver=livaexternal connected - RPM/grantedAccess diagnostics skipped (reads via kernel)");
		LogLine(buf);
	}
	else
		LogHandleDiagnostics();

	// اول لیست PEB (فقط خواندن حافظه)؛ اگر acknex.dll آنجا بود baseAddr را هم همانجا ست کن
	{
		uintptr_t pebBase = 0;
		int pebCount = WalkPEBModules("acknex.dll", &pebBase, true);
		snprintf(buf, sizeof(buf), "BASEADDR DEBUG: PEB enumerated %d modules, acknex.dll base=%p", pebCount, (void*)pebBase);
		LogLine(buf);
		if (pebBase)
			baseAddr = pebBase;
	}

	if (baseAddr)
		LogOffsetsProbe(); // آفست‌ها را هم پروب کن تا اعتبارشان در تست‌لاگ معلوم شود

	HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
	if (snap == INVALID_HANDLE_VALUE)
	{
		snprintf(buf, sizeof(buf), "BASEADDR DEBUG: CreateToolhelp32Snapshot failed gle=%lu pid=%lu", (unsigned long)GetLastError(), (unsigned long)pid);
		LogLine(buf);
		return;
	}

	MODULEENTRY32 me = { sizeof(MODULEENTRY32) };
	int count = 0;
	if (Module32First(snap, &me))
	{
		do
		{
			if (count >= 120)
				break;
			snprintf(buf, sizeof(buf), "BASEADDR DEBUG: module[%d] %s base=%p size=%lu",
				count, me.szModule, (void*)me.modBaseAddr, (unsigned long)me.modBaseSize);
			LogLine(buf);
			count++;
		} while (Module32Next(snap, &me));
	}
	else
	{
		snprintf(buf, sizeof(buf), "BASEADDR DEBUG: Module32First failed gle=%lu pid=%lu", (unsigned long)GetLastError(), (unsigned long)pid);
		LogLine(buf);
	}
	CloseHandle(snap);

	snprintf(buf, sizeof(buf), "BASEADDR DEBUG: enumerated %d modules (looking for acknex.dll / zula.exe)", count);
	LogLine(buf);
}

static LRESULT CALLBACK WinProc(HWND hWnd, UINT Message, WPARAM wParam, LPARAM lParam)
{
	if (ImGui_ImplWin32_WndProcHandler(hWnd, Message, wParam, lParam))
		return true;

	switch (Message)
	{
	case WM_DESTROY:
		// خروج ساکت از اینجا باعث می‌شد صفحه‌ی سیاه بسته شود و منو هرگز نیاید؛
		// فقط کویت بده، حلقه‌ی GameProcessHandler خودش Overlay را از نو می‌سازد
		CleanuoD3D();
		PostQuitMessage(0);
		break;
	case WM_SIZE:
		if (p_Device != NULL && wParam != SIZE_MINIMIZED && LOWORD(lParam) > 0 && HIWORD(lParam) > 0)
		{
			ImGui_ImplDX9_InvalidateDeviceObjects();
			p_Params.BackBufferWidth = LOWORD(lParam);
			p_Params.BackBufferHeight = HIWORD(lParam);
			HRESULT hr = p_Device->Reset(&p_Params);
			if (SUCCEEDED(hr))
				ImGui_ImplDX9_CreateDeviceObjects();
		}
		break;
	default:
		return DefWindowProc(hWnd, Message, wParam, lParam);
		break;
	}
	return 0;
}

static HRESULT DirectXInit(HWND hWnd)
{
	LogLine("DirectXInit: entering");
	GameWnd = FindWindow(XorString("acknex_mainwin"), 0);
	{
		char dbg[256];
		snprintf(dbg, sizeof(dbg), "DirectXInit: GameWnd=%p hWnd=%p Width=%d Height=%d", (void*)GameWnd, (void*)hWnd, Width, Height);
		LogLine(dbg);
	}
	if (GameWnd)
	{
		GetClientRect(GameWnd, &GameRect);
		POINT xy = { 0, 0 };
		ClientToScreen(GameWnd, &xy);
		GameRect.left = xy.x;
		GameRect.top = xy.y;

		if (GameRect.right > 0 && GameRect.bottom > 0)
		{
			Width = GameRect.right;
			Height = GameRect.bottom;
		}
		ScreenCenterX = Width / 2;
		ScreenCenterY = Height / 2;
	}
	else
	{
		// قبلاً اینجا exit(2) بود و کنسول ساکت بسته می‌شد؛ حالا برگرد تا GameProcessHandler دوباره تلاش کند
		LogLine("DirectXInit: Game window (acknex_mainwin) not found, will retry");
		return E_FAIL;
	}

	if (!hWnd || !MyWnd)
	{
		LogLine("DirectXInit: overlay window handle is NULL, will retry");
		return E_INVALIDARG;
	}

	// پنجره‌ی Overlay را قبل از ساخت Device دقیقاً روی اندازه/جای پنجره‌ی بازی ببر
	MoveWindow(MyWnd, GameRect.left, GameRect.top, Width, Height, TRUE);

	static bool targetThreadStarted = false;
	if (!targetThreadStarted)
	{
		CreateThread(0, 0, (LPTHREAD_START_ROUTINE)SetWindowToTarget, 0, 0, 0);
		targetThreadStarted = true;
	}

	DwmExtendFrameIntoClientArea(MyWnd, &Margin);

	// TOPMOST باید بماند، وگرنه Overlay زیر پنجره‌ی بازی قایم می‌شود و منو دیده نمی‌شود
	SetWindowLong(MyWnd, GWL_EXSTYLE, WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE);
	SetWindowPos(MyWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED);

	HRESULT hrObject = Direct3DCreate9Ex(D3D_SDK_VERSION, &p_Object);
	{
		char dbg[256];
		snprintf(dbg, sizeof(dbg), "DirectXInit: Direct3DCreate9Ex hr=0x%08lX p_Object=%p", (unsigned long)hrObject, (void*)p_Object);
		LogLine(dbg);
	}
	if (FAILED(hrObject) || !p_Object)
	{
		LogLine("DirectXInit: Direct3DCreate9Ex failed, will retry");
		return hrObject;
	}

	ZeroMemory(&p_Params, sizeof(p_Params));
	p_Params.Windowed = TRUE;
	p_Params.SwapEffect = D3DSWAPEFFECT_DISCARD;
	p_Params.hDeviceWindow = hWnd;
	p_Params.MultiSampleQuality = D3DMULTISAMPLE_NONE;
	p_Params.BackBufferFormat = D3DFMT_A8R8G8B8;
	p_Params.BackBufferWidth = Width;
	p_Params.BackBufferHeight = Height;
	p_Params.EnableAutoDepthStencil = TRUE;
	p_Params.AutoDepthStencilFormat = D3DFMT_D16;

	if (Width <= 0) Width = GetSystemMetrics(SM_CXSCREEN);
	if (Height <= 0) Height = GetSystemMetrics(SM_CYSCREEN);
	p_Params.BackBufferWidth = Width;
	p_Params.BackBufferHeight = Height;

	p_Device = NULL;
	HRESULT hrDevice = p_Object->CreateDeviceEx(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hWnd, D3DCREATE_HARDWARE_VERTEXPROCESSING, &p_Params, 0, &p_Device);
	{
		char dbg[256];
		snprintf(dbg, sizeof(dbg), "DirectXInit: CreateDeviceEx(HARDWARE) hr=0x%08lX p_Device=%p BackBuffer=%dx%d", (unsigned long)hrDevice, (void*)p_Device, (int)p_Params.BackBufferWidth, (int)p_Params.BackBufferHeight);
		LogLine(dbg);
	}
	if (FAILED(hrDevice) || !p_Device)
	{
		// Fallback: روی بعضی سیستم‌ها (VM، درایور خاص) HARDWARE_VERTEXPROCESSING رد می‌شه
		hrDevice = p_Object->CreateDeviceEx(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hWnd, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &p_Params, 0, &p_Device);
		char dbg[256];
		snprintf(dbg, sizeof(dbg), "DirectXInit: CreateDeviceEx(SOFTWARE fallback) hr=0x%08lX p_Device=%p", (unsigned long)hrDevice, (void*)p_Device);
		LogLine(dbg);
	}
	if (FAILED(hrDevice) || !p_Device)
	{
		LogLine("DirectXInit: CreateDeviceEx failed (Hardware and Software), will retry");
		p_Device = NULL;
		if (p_Object) { p_Object->Release(); p_Object = NULL; }
		return hrDevice;
	}

	ImGui::CreateContext();
	Render::ApplyDarkTheme();
	ImGui_ImplWin32_Init(hWnd);
	ImGui_ImplDX9_Init(p_Device);
	p_Object->Release();
	p_Object = NULL;

	return S_OK;
}

void RenderFrame() {
	if (!p_Device)
		return;

	p_Device->Clear(0, 0, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0, 1.0f, 0);
	if (SUCCEEDED(p_Device->BeginScene()))
	{
		// قبلاً منو فقط وقتی رسم می‌شد که بازی Foreground باشد؛ موقع استارت کنسول/Overlay جلو بود
		// و منو هرگز رسم نمی‌شد. حالا همیشه رسم می‌شود تا منو از همان لحظه‌ی اول بالا بیاید.
		ImGui_ImplDX9_NewFrame();
		ImGui_ImplWin32_NewFrame();
		ImGui::NewFrame();
		Render::DrawMenu(p_Device);

		p_Device->EndScene();
	}

	HRESULT result = p_Device->PresentEx(0, 0, 0, 0, 0);
	if (result == D3DERR_DEVICELOST && p_Device->TestCooperativeLevel() == D3DERR_DEVICENOTRESET)
	{
		g_dbgDeviceLost++;
		TestLogWrite("event D3D device lost -> attempting Reset");
		ImGui_ImplDX9_InvalidateDeviceObjects();
		if (SUCCEEDED(p_Device->Reset(&p_Params)))
		{
			ImGui_ImplDX9_CreateDeviceObjects();
			TestLogWrite("event D3D Reset OK");
		}
		else
			TestLogWrite("event D3D Reset FAILED (overlay may freeze until next size change)");
	}
	else if (result != D3DERR_DEVICELOST && FAILED(result))
	{
		// خطاهای دیگر Present (مثل DEVICE_REMOVED) — کمتر دیده می‌شوند ولی مهم‌اند
		static DWORD s_lastPresentFail = 0;
		if (GetTickCount64() - s_lastPresentFail > 1000) // حداکثر ۱ خط در ثانیه
		{
			s_lastPresentFail = GetTickCount64();
			char b[160];
			snprintf(b, sizeof(b), "event PresentEx FAILED hr=0x%08lX", (unsigned long)result);
			TestLogWrite(b);
		}
	}
}

WPARAM MainLoop()
{
	static RECT old_rc = { 0 };
	ZeroMemory(&Message, sizeof(MSG));

	// WM_QUIT قدیمی از تلاش ناموفق قبلی (DestroyWindow موقع retry) را پاک کن تا حلقه‌ی جدید فوری نخوابد
	{
		MSG drained;
		while (PeekMessage(&drained, NULL, 0, 0, PM_REMOVE))
		{
			if (drained.message == WM_QUIT)
				continue;
			TranslateMessage(&drained);
			DispatchMessage(&drained);
		}
		ZeroMemory(&Message, sizeof(MSG));
	}

	while (Message.message != WM_QUIT)
	{
		if (PeekMessage(&Message, MyWnd, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&Message);
			DispatchMessage(&Message);
		}

		if (!IsWindow(GameWnd))
			GameWnd = FindWindow(XorString("acknex_mainwin"), 0);

		// تغییر/گم شدن پنجره‌ی بازی وسط تست (مثلاً ری‌استارت بازی) را ثبت کن
		{
			static HWND s_lastGw = NULL;
			if (GameWnd != s_lastGw)
			{
				if (s_lastGw != NULL || GameWnd != NULL)
				{
					char b[192];
					snprintf(b, sizeof(b), "event gameWindow %s old=%p new=%p (size=%dx%d)",
						GameWnd ? "updated" : "LOST", (void*)s_lastGw, (void*)GameWnd, Width, Height);
					TestLogWrite(b);
				}
				s_lastGw = GameWnd;
			}
		}

		// Overlay باید بالای بازی بماند تا منو/ESP دیده شود.
		// کد قبلی Overlay را هر فریم زیر پنجره‌ی بازی می‌فرستاد و منو پشت بازی قایم می‌شد.
		if (GameWnd && MyWnd && IsWindow(MyWnd))
			SetWindowPos(MyWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);

		if (GameWnd)
		{
			RECT rc;
			POINT xy;

			ZeroMemory(&rc, sizeof(RECT));
			ZeroMemory(&xy, sizeof(POINT));
			GetClientRect(GameWnd, &rc);
			ClientToScreen(GameWnd, &xy);
			rc.left = xy.x;
			rc.top = xy.y;

			ImGuiIO& io = ImGui::GetIO();
			io.ImeWindowHandle = GameWnd;

			POINT p;
			GetCursorPos(&p);
			io.MousePos.x = (float)(p.x - xy.x);
			io.MousePos.y = (float)(p.y - xy.y);

			if (GetAsyncKeyState(VK_LBUTTON) & 0x8000)
			{
				io.MouseDown[0] = true;
				io.MouseClicked[0] = true;
				io.MouseClickedPos[0].x = io.MousePos.x;
				io.MouseClickedPos[0].y = io.MousePos.y;
			}
			else
				io.MouseDown[0] = false;

			if (rc.right > 0 && rc.bottom > 0 &&
				(rc.left != old_rc.left || rc.right != old_rc.right || rc.top != old_rc.top || rc.bottom != old_rc.bottom))
			{
				old_rc = rc;

				Width = rc.right;
				Height = rc.bottom;
				ScreenCenterX = Width / 2;
				ScreenCenterY = Height / 2;

				// فقط وقتی اندازه‌ی بافر واقعاً عوض شده Reset کن؛
				// Reset اضافه در فریم اول می‌توانست آبجکت‌های ImGui را خراب و برنامه را ساکت کرش کند
				if ((int)p_Params.BackBufferWidth != Width || (int)p_Params.BackBufferHeight != Height)
				{
					char b[192];
					snprintf(b, sizeof(b), "event resize %dx%d -> %dx%d (game client changed)",
						(int)p_Params.BackBufferWidth, (int)p_Params.BackBufferHeight, Width, Height);
					TestLogWrite(b);
					p_Params.BackBufferWidth = Width;
					p_Params.BackBufferHeight = Height;
					SetWindowPos(MyWnd, (HWND)0, xy.x, xy.y, Width, Height, SWP_NOREDRAW | SWP_NOACTIVATE);
					ImGui_ImplDX9_InvalidateDeviceObjects();
					if (SUCCEEDED(p_Device->Reset(&p_Params)))
						ImGui_ImplDX9_CreateDeviceObjects();
					else
						LogLine("MainLoop: Device Reset failed on resize, retrying next size change");
				}
				else
				{
					SetWindowPos(MyWnd, (HWND)0, xy.x, xy.y, Width, Height, SWP_NOREDRAW | SWP_NOACTIVATE);
				}
			}
		}
		// تغییر کلیک‌پذیری (منو باز/بسته) باید بیرون از Scene دایرکت‌ایکس انجام شود، نه وسط DrawMenu
		ApplyMenuClickThrough(menu);
		RenderFrame();
	}
	ImGui_ImplDX9_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	CleanuoD3D();
	DestroyWindow(MyWnd);

	return Message.wParam;
}

DWORD InitializeOverlayWindow()
{
	LogLine("InitializeOverlayWindow: entering");
	WNDCLASSEXA wc;
	ZeroMemory(&wc, sizeof(wc));
	// قبلاً hInstance = 0 بود؛ برای exe باید هندل ماژول خود برنامه باشد
	HINSTANCE hInstance = GetModuleHandleA(NULL);
	wc.cbSize = sizeof(WNDCLASSEX);
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = WinProc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = (HINSTANCE)hInstance;
	wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)(RGB(0, 0, 0));
	wc.lpszMenuName = NULL;
	// رشته‌ی ساده‌ی ثابت: XorString یک آبجکت موقت برمی‌گرداند و اشاره‌گرش بعد از انتهای عبارت آویزان می‌شد
	wc.lpszClassName = "litzext";
	wc.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
	ATOM classAtom = RegisterClassExA(&wc);
	{
		char dbg[256];
		snprintf(dbg, sizeof(dbg), "InitializeOverlayWindow: RegisterClassExA atom=%u gle=%lu", (unsigned)classAtom, (unsigned long)GetLastError());
		LogLine(dbg);
	}

	MyWnd = CreateWindowExA(
		// TOOLWINDOW: در تسک‌بار و لیست Alt-Tab ویندوز نمی‌آید؛ NOACTIVATE: فوکوس را از بازی نمی‌دزدد
		WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
		"litzext",
		"litzext",
		WS_POPUP | WS_VISIBLE,
		GameRect.left, GameRect.top, Width, Height,
		NULL, NULL, hInstance, 0);

	if (!MyWnd)
	{
		char dbg[256];
		snprintf(dbg, sizeof(dbg), "InitializeOverlayWindow: CreateWindowExA failed gle=%lu, will retry", (unsigned long)GetLastError());
		LogLine(dbg);
		Sleep(1000);
		return 1;
	}
	{
		char dbg[256];
		snprintf(dbg, sizeof(dbg), "InitializeOverlayWindow: Overlay window created MyWnd=%p", (void*)MyWnd);
		LogLine(dbg);
	}

	SetLayeredWindowAttributes(MyWnd, RGB(0, 0, 0), 255, LWA_ALPHA);
	MARGINS Margin = { -1 };
	DwmExtendFrameIntoClientArea(MyWnd, &Margin);

	ShowWindow(MyWnd, SW_SHOWNOACTIVATE);
	UpdateWindow(MyWnd);
	EnumWindows(EnumWindowsCallback, (LPARAM)&proc);
	system("cls");
	std::cout << XorString("Toggle menu with [Insert] key.") << std::endl;
	HRESULT hrInit = DirectXInit(MyWnd);
	if (FAILED(hrInit))
	{
		// به‌جای بستن برنامه: پنجره را پاک کن، پیام‌های صف را خالی کن و برگرد؛ GameProcessHandler دوباره تلاش می‌کند
		LogLine("InitializeOverlayWindow: DirectXInit failed, destroying overlay and retrying");
		if (MyWnd)
		{
			DestroyWindow(MyWnd);
			MyWnd = NULL;
		}
		MSG drained;
		while (PeekMessage(&drained, NULL, 0, 0, PM_REMOVE))
		{
			if (drained.message == WM_QUIT)
				continue;
			TranslateMessage(&drained);
			DispatchMessage(&drained);
		}
		Sleep(1000);
		return 1;
	}
	// کنسول سیاه را مخفی کن تا صفحه‌ی جدا در ویندوز/Alt-Tab ساخته نشود؛ همه‌ی لاگ‌ها در فایل می‌روند
	{
		HWND consoleWnd = GetConsoleWindow();
		if (consoleWnd)
			ShowWindow(consoleWnd, SW_HIDE);
		if (GameWnd && IsWindow(GameWnd))
			SetForegroundWindow(GameWnd);
	}
	LogLine("InitializeOverlayWindow: DirectXInit OK, entering MainLoop (menu is drawn every frame; Insert toggles it)");
	MainLoop();
	LogLine("InitializeOverlayWindow: MainLoop returned");
	return 0;
}

// github.com/lithellx