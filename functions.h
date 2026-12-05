#pragma once
#include "includes.h"
#include "xor.h"
#include "vector.h"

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
	if (hProcess)
		ReadProcessMemory(hProcess, (LPCVOID)(uintptr_t)addressToRead, &rpmbuffer, sizeof(rpmbuffer), 0);
	return rpmbuffer;
}

template <class data>
void readmemB(DWORD addressToRead, data* handle, SIZE_T size)
{
	if (hProcess && handle && size > 0)
		ReadProcessMemory(hProcess, (LPCVOID)(uintptr_t)addressToRead, handle, size, 0);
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
		return false;

	float x = WorldPos.x * matrix._11 + WorldPos.y * matrix._21 + WorldPos.z * matrix._31 + matrix._41;
	float y = WorldPos.x * matrix._12 + WorldPos.y * matrix._22 + WorldPos.z * matrix._32 + matrix._42;

	x /= z;
	y /= z;

	Screen.x = (1.0f + x) * (Width / 2);
	Screen.y = (1.0f - y) * (Height / 2);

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
	want |= WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST;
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

		style.Colors[ImGuiCol_WindowBg] = ImVec4(0.10f, 0.10f, 0.10f, 1.00f);
		style.Colors[ImGuiCol_Text] = ImVec4(0.95f, 0.95f, 0.95f, 1.00f);
		style.Colors[ImGuiCol_Border] = ImVec4(0.30f, 0.30f, 0.30f, 1.00f);
		style.Colors[ImGuiCol_FrameBg] = ImVec4(0.20f, 0.20f, 0.20f, 1.00f);
		style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.30f, 0.30f, 0.30f, 1.00f);
		style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.40f, 0.40f, 0.40f, 1.00f);

		style.Colors[ImGuiCol_Button] = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
		style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.35f, 0.35f, 0.35f, 1.00f);
		style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.45f, 0.45f, 0.45f, 1.00f);

		style.Colors[ImGuiCol_Header] = ImVec4(0.30f, 0.30f, 0.30f, 1.00f);
		style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.40f, 0.40f, 0.40f, 1.00f);
		style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.50f, 0.50f, 0.50f, 1.00f);

		style.Colors[ImGuiCol_TitleBg] = ImVec4(0.15f, 0.15f, 0.15f, 1.00f);
		style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.20f, 0.20f, 0.20f, 1.00f);
		style.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.10f, 0.10f, 0.10f, 1.00f);

		style.WindowRounding = 8.0f;
		style.FrameRounding = 5.0f;
		style.ScrollbarRounding = 5.0f;
		style.GrabRounding = 5.0f;
	}

	void DrawMenu(IDirect3DDevice9* pDevice)
	{
		if (GetAsyncKeyState(VK_INSERT) & 1)
			menu = !menu;

		LoopESP();

		ImGui::GetIO().MouseDrawCursor = menu;
		if (menu)
		{
			ImGui::Begin(XorString("zulaext"), &menu, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings);

			// Esp
			ImGui::Text(XorString("ESP"));
			ImGui::Separator();

			ImGui::Checkbox(XorString("Enable ESP"), &lithellx.esp.box);
			ImGui::PushItemWidth(100);
			ImGui::Combo(XorString("##espbox"), &boxSelected, boxShape, IM_ARRAYSIZE(boxShape));
			ImGui::PopItemWidth();

			ImGui::Checkbox(XorString("Show Distance"), &lithellx.esp.distance);

			ImGui::Checkbox(XorString("Draw Lines"), &lithellx.esp.line);
			ImGui::PushItemWidth(100);
			ImGui::Combo(XorString("##espline"), &lineSelected, linePos, IM_ARRAYSIZE(linePos));
			ImGui::PopItemWidth();

			ImGui::Checkbox(XorString("Show Grenades"), &lithellx.esp.grenade);

			ImGui::Checkbox(XorString("Show Bomb (C4)"), &lithellx.esp.c4);

			ImGui::Checkbox(XorString("Crosshair"), &lithellx.esp.crosshair);

			// Aimbot
			ImGui::NewLine();
			ImGui::Text(XorString("AIM"));
			ImGui::Separator();

			ImGui::Checkbox(XorString("Enable Aimbot"), &lithellx.aim.aimbot);

			ImGui::Text(XorString("Aim Position:"));
			ImGui::PushItemWidth(100);
			ImGui::Combo(XorString("##aimpos"), &aimPosSelected, aimPos, IM_ARRAYSIZE(aimPos));
			ImGui::PopItemWidth();

			ImGui::Text(XorString("Aim Key:"));
			ImGui::PushItemWidth(100);
			ImGui::Combo(XorString("##aimkey"), &aimKeySelected, aimKey, IM_ARRAYSIZE(aimKey));
			ImGui::PopItemWidth();

			ImGui::Text(XorString("Aim FOV:"));
			ImGui::SliderFloat(XorString("##aimfov"), &aimFov, 60.f, 120.f, XorString("%.2f"));

			ImGui::Text(XorString("Aim Smooth:"));
			ImGui::SliderFloat(XorString("##aimsmooth"), &aimSmooth, 0.50f, 5.00f, XorString("%.2f"));

			// Settings
			ImGui::NewLine();
			ImGui::Text(XorString("SETTINGS"));
			ImGui::Separator();

			ImGui::Text(XorString("Enemy Team"));
			ImGui::Combo(XorString("##enemyteam"), &enemyTeamSelected, enemyTeam, IM_ARRAYSIZE(enemyTeam));

			ImGui::Checkbox(XorString("Print Model Names (debug)"), &lithellx.misc.printModelNames);

			ImGui::End();
		}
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
	MessageBoxA(NULL, buf, "zulaext error", MB_OK | MB_ICONERROR);
	exit(code);
}

// Access Violation و کرش‌های unhandled را هم توی همان لاگ بنویس (قبلاً برنامه ساکت می‌خوابید و هیچ لاگی نبود)
static LONG WINAPI UnhandledExceptionLogger(EXCEPTION_POINTERS* info)
{
	DWORD code = (info && info->ExceptionRecord) ? info->ExceptionRecord->ExceptionCode : 0;
	void* addr = (info && info->ExceptionRecord) ? info->ExceptionRecord->ExceptionAddress : nullptr;
	char buf[512];
	snprintf(buf, sizeof(buf), "UNHANDLED EXCEPTION code=0x%08lX address=%p", (unsigned long)code, addr);
	LogLine(buf);
	return EXCEPTION_EXECUTE_HANDLER;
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
	SetWindowLong(MyWnd, GWL_EXSTYLE, WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_TOPMOST);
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
		ImGui_ImplDX9_InvalidateDeviceObjects();
		if (SUCCEEDED(p_Device->Reset(&p_Params)))
			ImGui_ImplDX9_CreateDeviceObjects();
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
		WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST,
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

	ShowWindow(MyWnd, SW_SHOW);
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
	LogLine("InitializeOverlayWindow: DirectXInit OK, entering MainLoop (menu is drawn every frame; Insert toggles it)");
	MainLoop();
	LogLine("InitializeOverlayWindow: MainLoop returned");
	return 0;
}

// github.com/lithellx