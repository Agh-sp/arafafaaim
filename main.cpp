#pragma warning( disable : 4995 )
#pragma warning( disable : 4616 )
#pragma warning( disable : 3491 )
#pragma warning( disable : 1097 )
#pragma warning( disable : 4244 )
#pragma warning( disable : 4477 )
#pragma warning( disable : 4101 )
#pragma warning( disable : 4002 )
#pragma warning( disable : 4305 )
#pragma warning( disable : 4018 )
#pragma warning( disable : 4312 )
#pragma warning( disable : 4313 )
#pragma warning( disable : 4018 )
#pragma warning( disable : 4005 )
#pragma warning( disable : 4102 )
#pragma warning( disable : 4267 )
#pragma warning( disable : 4715 )
#pragma warning( disable : 8015 )

#include <iostream>
#include <assert.h>
#include <windows.h>
#include <atlimage.h>
#include <comutil.h>
#include <filesystem>
#include <stdio.h>
#include <direct.h>
#include <cassert>
#include <Iphlpapi.h>
#include <Assert.h>
#include <string>
#include <algorithm>

#include "xor.h"
#include "vector.h"
#include "functions.h"
#include "includes.h"

#pragma comment(lib,"WS2_32")
#pragma comment(lib, "ntdll.lib")
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "comsuppw.lib")

using namespace std;

#define isLocalPlayer (strstr(entity_handle, "FPS_") && strstr(entity_handle, "_MESH.MDL"))
#define isPlayer (strstr(entity_handle, "CHAR_") && strstr(entity_handle, "_MESH.MDL"))
#define ZulaTeam (strstr(entity_handle, "CHAR_HALIL") || strstr(entity_handle, "CHAR_CEMAL") || strstr(entity_handle, "CHAR_AZAD") || strstr(entity_handle, "CHAR_DAYI") || strstr(entity_handle, "CHAR_TAHIR") || strstr(entity_handle, "CHAR_CETIN") || strstr(entity_handle, "CHAR_OSMAN") || strstr(entity_handle, "CHAR_SAMIL") || strstr(entity_handle, "CHAR_CUMALI") || strstr(entity_handle, "CHAR_POKADIN") || strstr(entity_handle, "CHAR_BAHRAM") || strstr(entity_handle, "CHAR_LEYLA") || strstr(entity_handle, "CHAR_ALMANCI"))
#define GladioTeam (strstr(entity_handle, "CHAR_AZER") || strstr(entity_handle, "CHAR_PIERRE") || strstr(entity_handle, "CHAR_BOB") || strstr(entity_handle, "CHAR_AVI") || strstr(entity_handle, "CHAR_EDWARD") || strstr(entity_handle, "CHAR_GEORGE") || strstr(entity_handle, "CHAR_IVAN") || strstr(entity_handle, "CHAR_JACK") || strstr(entity_handle, "CHAR_ROSA") || strstr(entity_handle, "CHAR_PABLO") || strstr(entity_handle, "CHAR_MILLA") || strstr(entity_handle, "CHAR_SALAH") || strstr(entity_handle, "CHAR_XENO") || strstr(entity_handle, "CHAR_KIERA") || strstr(entity_handle, "CHAR_ASYALI"))

void processCheat(uint32_t pEntity, Vector RootPos, float distance, bool isTeamValid)
{
	if (!pEntity || !isTeamValid)
		return;

	Vector vRoot, vHead, vFeet, vSpine, vSpine2, vNeck, vPelvis, rThigh;
	if (WorldToScreen(Vector((float)RootPos.x, (float)RootPos.z + 32.f, (float)RootPos.y), vHead, TempMatrix) &&
		WorldToScreen(Vector((float)RootPos.x, (float)RootPos.z - 30.f, (float)RootPos.y), vFeet, TempMatrix) &&
		WorldToScreen(Vector((float)RootPos.x, (float)RootPos.z + 23.f, (float)RootPos.y), vNeck, TempMatrix) &&
		WorldToScreen(Vector((float)RootPos.x, (float)RootPos.z, (float)RootPos.y), vRoot, TempMatrix)) {

		float BoxHeight = vFeet.y - vHead.y;
		float BoxWidth = BoxHeight / 2.4f;

		if (lithellx.esp.line) {
			Vector target = (lineSelected == 0) ? vFeet : (lineSelected == 1) ? vRoot : vHead;
		
			int startY = (lineSelected == 0) ? ScreenCenterY * 2 :    // Bottom
				(lineSelected == 1) ? ScreenCenterY :        // Middle
				0;                                            // Top
		
			DrawLine(ScreenCenterX, startY, target.x, target.y, &Col.white, 1);
		}

		if (lithellx.esp.box) {
			if (boxSelected == 0) Box3D(RootPos, &Col.red, 1.7);
			else if (boxSelected == 1) DrawESPBox(vHead, vFeet, &Col.red, 1.7);
		}

		char xdist[64];
		snprintf(xdist, sizeof(xdist), "%.fm", distance);

		if (lithellx.esp.distance)
			DrawStrokeText(vFeet.x - (int)(strlen(xdist) * 7 / 2), vFeet.y, &Col.yellow, xdist);

		if (lithellx.aim.aimbot)
			SetEnemy(pEntity, RootPos);
	}
}

void LoopESP()
{
	if (!hProcess)
		return;

	if (baseAddr == 0)
	{
		// فقط ثانیه‌ای یک بار تلاش کن؛ قبلاً هر فریم (۱۴۴ بار در ثانیه) اسنپ‌شات ماژول گرفته می‌شد که هم سنگین است هم آنتی‌چیت را تحریک می‌کند
		static ULONGLONG s_lastBaseTryTick = 0;
		ULONGLONG nowTick = GetTickCount64();
		if (nowTick - s_lastBaseTryTick >= 1000)
		{
			s_lastBaseTryTick = nowTick;
			// اول روش PEB (فقط خواندن حافظه، بدون اسنپ‌شات)؛ اگر نشد، Toolhelp به‌عنوان پشتیبان
			baseAddr = getModuleBaseViaPEB(XorString("acknex.dll"));
			if (baseAddr == 0)
				baseAddr = getModuleBaseViaPEB(XorString("zula.exe"));
			if (baseAddr == 0)
				baseAddr = getModuleBaseAddr(XorString("acknex.dll"));
			if (baseAddr == 0)
				baseAddr = getModuleBaseAddr(XorString("zula.exe")); // پشتیبان: اگر acknex.dll با exe اصلی ادغام/تغییرنام داده شده باشد
		}
	}

	if (baseAddr == 0)
	{
		static bool s_moduleListLogged = false;
		if (!s_moduleListLogged)
		{
			s_moduleListLogged = true;
			LogModuleListForDebug();
		}
		return;
	}

	bestAimDist = aimFov;
	bestEntity = 0;
	bool lockedEntitySeen = false;

	// شمارنده‌های تست‌لاگ: هر فریم از صفر شروع می‌شوند تا اسنپ‌شات وضعیت واقعی همین فریم را نشان دهد
	g_dbgEntitiesScanned = 0;
	g_dbgPlayersZula = 0;
	g_dbgPlayersGladio = 0;
	g_dbgLocalFound = false;
	g_dbgC4Seen = false;
	g_dbgGrenadeSeen = false;

	uint32_t matViewProj = readmem<uint32_t>(baseAddr + 0x243F8C);
	if (matViewProj != 0)
	{
		D3DXMATRIX Draw = readmem<D3DXMATRIX>(matViewProj);
		if (Draw._44 != 0.0f)
			TempMatrix = Draw;
	}
	g_dbgMatrixValid = (TempMatrix._44 != 0.0f);

	pEntity = readmem<uint32_t>(baseAddr + 0x265E6C);
	int maxIterations = 4096;
	while (pEntity && maxIterations-- > 0)
	{
		g_dbgEntitiesScanned++;
		if (pEntity == pEntityX)
			lockedEntitySeen = true;

		char entity_handle[128] = { 0 };

		// Acknex 2024: ENTITY + 0x260 points to its model.
		// The model file name is stored inline at MODEL + 0x10.
		// Confirmed in ent_for_file at 0x100622D0.
		uint32_t model = readmem<uint32_t>(pEntity + 0x260);
		if (model != 0)
		{
			readmemB(model + 0x10, entity_handle, sizeof(entity_handle) - 1);
			entity_handle[sizeof(entity_handle) - 1] = '\0';

			if (lithellx.misc.printModelNames && entity_handle[0] != '\0')
			{
				// هر اسم مدل فقط یک بار چاپ شود (کنسول مخفی است و فایل لاگ هم نباید با تکرار هر فریم باد کند)
				static char s_seenNames[128][128] = { 0 };
				static int s_seenCount = 0;
				bool seen = false;
				for (int i = 0; i < s_seenCount; i++)
				{
					if (strcmp(s_seenNames[i], entity_handle) == 0) { seen = true; break; }
				}
				if (!seen && s_seenCount < 128)
				{
					strncpy_s(s_seenNames[s_seenCount], entity_handle, _TRUNCATE);
					s_seenCount++;
					char dbg[512];
					snprintf(dbg, sizeof(dbg), "entity=%08X model=%08X name=%s", (unsigned)pEntity, (unsigned)model, entity_handle);
					printf("%s\n", dbg);
					LogLine(dbg);
					TestLogWrite(dbg);
				}
			}

			if (isLocalPlayer)
			{
				LocalPlayer = pEntity;
				g_dbgLocalFound = true;
			}

			if (isPlayer)
			{
				if (ZulaTeam) g_dbgPlayersZula++;
				else if (GladioTeam) g_dbgPlayersGladio++;
				Vector RootPos = readmem<Vector>(pEntity + 0x3DC);
				float distance = 0.f;
				if (LocalPlayer != 0)
				{
					Vector LocalPos = readmem<Vector>(LocalPlayer + 0x3DC);
					distance = LocalPos.DistTo(RootPos) / 100.f;
				}

				if (true /*isAlive(pEntity)*/)
				{
					if (enemyTeamSelected == 0) processCheat(pEntity, RootPos, distance, ZulaTeam);
					else if (enemyTeamSelected == 1) processCheat(pEntity, RootPos, distance, GladioTeam);
					else processCheat(pEntity, RootPos, distance, ZulaTeam || GladioTeam);
				}
			}

			if (lithellx.esp.c4)
			{
				if (strstr(entity_handle, XorString("SABOTAJ_C4_MEKAN.MDL")))
				{
					g_dbgC4Seen = true;
					if (true /*isPlanted(pEntity)*/)
					{
						Vector Screen, RootPos = readmem<Vector>(pEntity + 0x3DC);
						if (WorldToScreen(Vector((float)RootPos.x, (float)RootPos.z, (float)RootPos.y), Screen, TempMatrix))
						{
							DrawStrokeText(Screen.x, Screen.y, &Col.red, XorString("C4 PLANTED"));
							DrawLine(ScreenCenterX, ScreenCenterY + ScreenCenterY, Screen.x, Screen.y + 10, &Col.red, 2);
						}
					}
				}
			}

			if (lithellx.esp.grenade)
			{
				if (strstr(entity_handle, XorString("SIL_BS_M18_MESH.MDL")) ||
					strstr(entity_handle, XorString("SIL_BG_DUALK4_MESH.MDL")) ||
					strstr(entity_handle, XorString("SIL_BS_TRP90_MESH.MDL")) ||
					strstr(entity_handle, XorString("SIL_BF_M84_MESH.MDL")) ||
					strstr(entity_handle, XorString("SIL_BG_M61_MESH.MDL")) ||
					strstr(entity_handle, XorString("SIL_BG_C4KUMANDA_MESH.MDL")) ||
					strstr(entity_handle, XorString("SIL_BG_MK3_MESH.MDL")) ||
					strstr(entity_handle, XorString("SIL_BG_MK2_MESH.MDL")))
				{
					g_dbgGrenadeSeen = true;
					Vector Screen, RootPos = readmem<Vector>(pEntity + 0x3DC);

					if (WorldToScreen(Vector((float)RootPos.x, (float)RootPos.z, (float)RootPos.y), Screen, TempMatrix))
					{
						DrawStrokeText(Screen.x, Screen.y, &Col.red, XorString("DANGER"));
					}
				}
			}
		}

		pEntity = readmem<uint32_t>(pEntity + 0x4);
	}

	if (pEntityX != 0 && !lockedEntitySeen)
		pEntityX = 0;

	if (lithellx.esp.crosshair)
		Cross(ScreenCenterX, ScreenCenterY);

	if (lithellx.aim.aimbot)
		Aimbot();
}

bool isWaitingMessagePrinted = false;
bool checkGame()
{
	while (true)
	{
		HWND gameWindow = FindWindow(XorString("acknex_mainwin"), 0);
		if (gameWindow)
		{
			GetWindowThreadProcessId(gameWindow, &pid);
			if (pid != 0)
			{
				printf(XorString("Game found.\n"));
				return true;
			}
		}

		if (!isWaitingMessagePrinted) {
			printf(XorString("Waiting for game.\n"));
			isWaitingMessagePrinted = true;
		}
		Sleep(100);
	}
}

bool isActive = true, isGameChecked = true;
static DWORD s_openedForPid = 0; // پروسه‌ای که hProcess فعلاً برایش باز است
void GameProcessHandler()
{
	SetConsoleTitleA(XorString("zulaext by lithellx"));
	while (isActive)
	{
		if (isGameChecked)
		{
			if (!checkGame())
				continue;

			// اگر هندل فعلی برای پروسه‌ی دیگری است (مثلاً لانچر در main)، ببند و برای پروسه‌ی پنجره‌ی بازی از نو باز کن
			if (hProcess && s_openedForPid != pid)
			{
				CloseHandle(hProcess);
				hProcess = NULL;
				baseAddr = 0;
			}

			if (!hProcess)
			{
				// قبل از بازکردن پروسه، SeDebugPrivilege را فعال کن تا دسترسی به پروسه‌های High Integrity (مثل بازی) ممکن شود
				EnableDebugPrivilege();
				// ابتدا با دسترسی کامل سعی می‌شود؛ اگر رد شد، به حداقل دسترسی لازم برمی‌گردد
				hProcess = OpenGameProcess(pid);
				if (hProcess)
					s_openedForPid = pid;
				else
				{
					DWORD gle = GetLastError();
					char dbg[256];
					snprintf(dbg, sizeof(dbg), "OpenProcess failed pid=%lu gle=%lu", (unsigned long)pid, (unsigned long)gle);
					LogLine(dbg);
					TestLogWrite(dbg);
				}
			}

			if (!hProcess)
			{
				// قبلاً اینجا break بود و کنسول ساکت بسته می‌شد؛ حالا تلاش را تکرار کن تا پیام روی صفحه بماند
				printf(XorString("Failed to open game process. Try running as Administrator.\n"));
				Sleep(2000);
				continue;
			}

			printf(XorString("Please wait.\n"));
			Sleep(1000);
			isGameChecked = false;
		}
		else
			InitializeOverlayWindow();
	}
	isActive = false;
}

int main()
{
	// اولین خط لاگ: اگه این خط توی zulaext.log کنار exe نیست، یعنی exe جدید اجرا نشده (بیلد قدیمیه)
	SetUnhandledExceptionFilter(UnhandledExceptionLogger);
	LogLine("=== zulaext started (new build with crash logging) ===");
	{
		char dbgBuf[160];
		DWORD gleDbg = 0;
		snprintf(dbgBuf, sizeof(dbgBuf), "SeDebugPrivilege %s gle=%lu", EnableDebugPrivilegeEx(&gleDbg) ? "enabled" : "NOT enabled", (unsigned long)gleDbg);
		LogLine(dbgBuf);
	} // برای بازکردن پروسه‌های elevated لازم است

	// پیش‌فرض‌های تست اول: ESP از اول روشن باشد و تیم دشمن «All» باشد تا بدون تنظیم منو هم معلوم شود قابلیت‌ها کار می‌کنند یا نه
	// (قبلاً همه‌چیز خاموش بود و تیم دشمن روی Zula قفل بود؛ اگر کاربر تیم مقابل بود هیچ باکسی نمی‌دید)
	lithellx.esp.box = true;
	lithellx.esp.distance = true;
	lithellx.esp.line = true;
	enemyTeamSelected = 2; // All

	uintptr_t initialPid = getProcessIdByName(processName);
	if (initialPid != 0)
	{
		pid = (DWORD)initialPid;
		hProcess = OpenGameProcess(pid);
		if (hProcess)
			s_openedForPid = pid;
	}
	GameProcessHandler();
	if (hProcess)
		CloseHandle(hProcess);
}

// github.com/lithellx
