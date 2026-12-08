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
#include "driver.h"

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
			g_dbgLinesDrawn++;
		}

		if (lithellx.esp.box) {
			if (boxSelected == 0) Box3D(RootPos, &Col.red, 1.7);
			else if (boxSelected == 1) DrawESPBox(vHead, vFeet, &Col.red, 1.7);
			g_dbgBoxesDrawn++;
		}

		char xdist[64];
		snprintf(xdist, sizeof(xdist), "%.fm", distance);

		if (lithellx.esp.distance) {
			DrawStrokeText(vFeet.x - (int)(strlen(xdist) * 7 / 2), vFeet.y, &Col.yellow, xdist);
			g_dbgTextsDrawn++;
		}

		if (lithellx.aim.aimbot)
			SetEnemy(pEntity, RootPos);
	}
}

// ============================================================================
// اتصال درایور livaexternal.sys (از پوشه اموزش) برای pid جاری.
// اگر وصل شد همه‌ی خواندن‌های حافظه (آدرس پایه، ماتریس، Entityها) از مسیر
// کرنل می‌روند و خطاهای تست‌لاگ مثل OpenProcess failed / RPM PEB FAILED / baseAddr=0
// دیگر پیش نمی‌آیند. اگر وصل نشد، مثل قبل ReadProcessMemory (fallback) ادامه می‌دهد.
// تلاش تکراری هر ۳ ثانیه یک‌بار انجام می‌شود و فقط «تغییر وضعیت» در لاگ ثبت می‌شود.
// ============================================================================
static void SetupDriverForPid(DWORD targetPid)
{
	driver::process_id = targetPid;
	if (driver::is_connected())
		return;

	static ULONGLONG s_lastTryTick = 0;
	static bool s_failLogged = false;
	ULONGLONG nowTick = GetTickCount64();
	if (s_lastTryTick != 0 && nowTick - s_lastTryTick < 3000)
		return;
	s_lastTryTick = nowTick;

	if (driver::find_driver())
	{
		char dbg[256];
		snprintf(dbg, sizeof(dbg), "[driver] livaexternal CONNECTED pid=%lu - memory reads via kernel driver", (unsigned long)targetPid);
		LogLine(dbg);
		s_failLogged = false;
	}
	else if (!s_failLogged)
	{
		s_failLogged = true;
		DWORD gle = GetLastError();
		char dbg[320];
		snprintf(dbg, sizeof(dbg), "[driver] livaexternal NOT loaded gle=%lu - fallback ReadProcessMemory (load livaexternal.sys to bypass anti-cheat)",
			(unsigned long)gle);
		LogLine(dbg);
	}
}

void LoopESP()
{
	// حتی اگر OpenProcess شکست خورده باشد، با درایور وصل می‌شود ادامه داد
	if (!hProcess && !driver::is_connected())
	{
		// دلیل اینکه ESP کار نمی‌کند را در تست‌لاگ ثبت کن (حداکثر هر ۵ ثانیه یک‌بار)
		static ULONGLONG s_lastSkipLog = 0;
		ULONGLONG nowSkip = GetTickCount64();
		if (g_testLogging && (s_lastSkipLog == 0 || nowSkip - s_lastSkipLog >= 5000))
		{
			s_lastSkipLog = nowSkip;
			char b[192];
			snprintf(b, sizeof(b), "ESP SKIP: no hProcess and no driver (pid=%lu) - overlay cannot read memory", (unsigned long)pid);
			TestLogWrite(b);
		}
		return;
	}

	if (pid)
		SetupDriverForPid(pid); // تلاش زیر ۳ ثانیه no-op است؛ برای اتصال دیرهنگام درایور

	if (baseAddr == 0)
	{
		// ÙÙ‚Ø· Ø«Ø§Ù†ÛŒÙ‡â€ŒØ§ÛŒ ÛŒÚ© Ø¨Ø§Ø± ØªÙ„Ø§Ø´ Ú©Ù†Ø› Ù‚Ø¨Ù„Ø§Ù‹ Ù‡Ø± ÙØ±ÛŒÙ… (Û±Û´Û´ Ø¨Ø§Ø± Ø¯Ø± Ø«Ø§Ù†ÛŒÙ‡) Ø§Ø³Ù†Ù¾â€ŒØ´Ø§Øª Ù…Ø§Ú˜ÙˆÙ„ Ú¯Ø±ÙØªÙ‡ Ù…ÛŒâ€ŒØ´Ø¯ Ú©Ù‡ Ù‡Ù… Ø³Ù†Ú¯ÛŒÙ† Ø§Ø³Øª Ù‡Ù… Ø¢Ù†ØªÛŒâ€ŒÚ†ÛŒØª Ø±Ø§ ØªØ­Ø±ÛŒÚ© Ù…ÛŒâ€ŒÚ©Ù†Ø¯
		static ULONGLONG s_lastBaseTryTick = 0;
		ULONGLONG nowTick = GetTickCount64();
		if (nowTick - s_lastBaseTryTick >= 1000)
		{
			s_lastBaseTryTick = nowTick;

			// روش‌های PEB/Toolhelp (وقتی درایور وصل است، خواندن حافظه از مسیر کرنل انجام می‌شود)
			baseAddr = getModuleBaseViaPEB(XorString("acknex.dll"));
			if (baseAddr == 0)
				baseAddr = getModuleBaseViaPEB(XorString("zula.exe"));
			if (baseAddr == 0)
				baseAddr = getModuleBaseAddr(XorString("acknex.dll"));
			if (baseAddr == 0)
				baseAddr = getModuleBaseAddr(XorString("zula.exe")); // پشتیبان: اگر acknex.dll با exe اصلی ادغام شده

			// آخرین پشتیبان (فقط با درایور): آدرس پایه تصویر اصلی پروسه مستقیم از کرنل
			// (PsGetProcessSectionBaseAddress) — بدون ReadProcessMemory، بدون PEB، بدون Toolhelp
			if (baseAddr == 0 && driver::is_connected() && pid)
			{
				uintptr_t drvBase = driver::find_image(pid);
				if (drvBase)
					baseAddr = drvBase;
			}
		}
	} // پایان بلوک if (baseAddr == 0) — بسته شدن درست آکولادها

	// یک‌بار موقع اولین موفقیت، پیدا شدن آدرس پایه را در لاگ/تست‌لاگ ثبت کن (خط ارور نیست)
	if (baseAddr != 0)
	{
		static bool s_baseLogged = false;
		if (!s_baseLogged)
		{
			s_baseLogged = true;
			char dbg[256];
			snprintf(dbg, sizeof(dbg), "baseAddr resolved -> %p (driver=%s)", (void*)baseAddr, driver::is_connected() ? "connected" : "none");
			LogLine(dbg);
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

	// Ø´Ù…Ø§Ø±Ù†Ø¯Ù‡â€ŒÙ‡Ø§ÛŒ ØªØ³Øªâ€ŒÙ„Ø§Ú¯: Ù‡Ø± ÙØ±ÛŒÙ… Ø§Ø² ØµÙØ± Ø´Ø±ÙˆØ¹ Ù…ÛŒâ€ŒØ´ÙˆÙ†Ø¯ ØªØ§ Ø§Ø³Ù†Ù¾â€ŒØ´Ø§Øª ÙˆØ¶Ø¹ÛŒØª ÙˆØ§Ù‚Ø¹ÛŒ Ù‡Ù…ÛŒÙ† ÙØ±ÛŒÙ… Ø±Ø§ Ù†Ø´Ø§Ù† Ø¯Ù‡Ø¯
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
				// Ù‡Ø± Ø§Ø³Ù… Ù…Ø¯Ù„ ÙÙ‚Ø· ÛŒÚ© Ø¨Ø§Ø± Ú†Ø§Ù¾ Ø´ÙˆØ¯ (Ú©Ù†Ø³ÙˆÙ„ Ù…Ø®ÙÛŒ Ø§Ø³Øª Ùˆ ÙØ§ÛŒÙ„ Ù„Ø§Ú¯ Ù‡Ù… Ù†Ø¨Ø§ÛŒØ¯ Ø¨Ø§ ØªÚ©Ø±Ø§Ø± Ù‡Ø± ÙØ±ÛŒÙ… Ø¨Ø§Ø¯ Ú©Ù†Ø¯)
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
				// اولین بازیکن دیده‌شده + اسم مدلش برای تست‌لاگ (در هر اسنپ‌شات می‌آید)
				if (g_dbgFirstPlayer == 0)
				{
					g_dbgFirstPlayer = pEntity;
					strncpy_s(g_dbgFirstName, entity_handle, _TRUNCATE);
					char b[192];
					snprintf(b, sizeof(b), "event firstPlayer seen entity=%08X name=%s", (unsigned)pEntity, g_dbgFirstName);
					LogLine(b);
				}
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
							g_dbgTextsDrawn++;
							g_dbgLinesDrawn++;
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
						g_dbgTextsDrawn++;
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
static DWORD s_openedForPid = 0; // Ù¾Ø±ÙˆØ³Ù‡â€ŒØ§ÛŒ Ú©Ù‡ hProcess ÙØ¹Ù„Ø§Ù‹ Ø¨Ø±Ø§ÛŒØ´ Ø¨Ø§Ø² Ø§Ø³Øª
void GameProcessHandler()
{
	SetConsoleTitleA(XorString("zulaext by lithellx"));
	while (isActive)
	{
		if (isGameChecked)
		{
			if (!checkGame())
				continue;

			// Ø§Ú¯Ø± Ù‡Ù†Ø¯Ù„ ÙØ¹Ù„ÛŒ Ø¨Ø±Ø§ÛŒ Ù¾Ø±ÙˆØ³Ù‡â€ŒÛŒ Ø¯ÛŒÚ¯Ø±ÛŒ Ø§Ø³Øª (Ù…Ø«Ù„Ø§Ù‹ Ù„Ø§Ù†Ú†Ø± Ø¯Ø± main)ØŒ Ø¨Ø¨Ù†Ø¯ Ùˆ Ø¨Ø±Ø§ÛŒ Ù¾Ø±ÙˆØ³Ù‡â€ŒÛŒ Ù¾Ù†Ø¬Ø±Ù‡â€ŒÛŒ Ø¨Ø§Ø²ÛŒ Ø§Ø² Ù†Ùˆ Ø¨Ø§Ø² Ú©Ù†
			if (hProcess && s_openedForPid != pid)
			{
				CloseHandle(hProcess);
				hProcess = NULL;
				baseAddr = 0;
				// عوض شدن پروسه‌ی بازی (ری‌استارت/لاگین دوباره) — همه‌چیز از نو پیدا می‌شود
				TestLogWrite("event game process changed -> hProcess closed, baseAddr reset to 0");
			}

			// اتصال درایور برای pid جاری (لاگ فقط موقع تغییر وضعیت)
			SetupDriverForPid(pid);

			if (!hProcess)
			{
				// قبل از بازکردن پروسه، SeDebugPrivilege را فعال کن تا دسترسی به پروسه‌های High Integrity (مثل بازی) ممکن شود
				EnableDebugPrivilege();
				// ابتدا با دسترسی کامل سعی می‌شود؛ اگر رد شد، به حداقل دسترسی لازم برمی‌گردد
				hProcess = OpenGameProcess(pid);
				if (hProcess)
				{
					s_openedForPid = pid;
				}
				else
				{
					// (باگ قبلی: این else به شرط درایور وصل شده بود و پیام «OpenProcess failed» را حتی وقتی
					//  همه‌چیز درست بود در تست‌لاگ می‌نوشت؛ حالا فقط وقتی OpenProcess واقعاً شکست خورده ثبت می‌شود)
					DWORD gle = GetLastError();
					char dbg[256];
					snprintf(dbg, sizeof(dbg), "OpenProcess failed pid=%lu gle=%lu driver=%s",
						(unsigned long)pid, (unsigned long)gle, driver::is_connected() ? "connected" : "none");
					LogLine(dbg);

					if (!driver::is_connected())
					{
						// درایور هم وصل نیست؛ بدون هندل بازی کاری نمی‌شود کرد — پیام بده و دوباره تلاش کن
						printf(XorString("Failed to open game process. Try running as Administrator.\n"));
						Sleep(2000);
						continue;
					}
					// درایور وصل است: خواندن حافظه از مسیر کرنل انجام می‌شود؛ بدون hProcess ادامه بده
				}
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
	// Ø§ÙˆÙ„ÛŒÙ† Ø®Ø· Ù„Ø§Ú¯: Ø§Ú¯Ù‡ Ø§ÛŒÙ† Ø®Ø· ØªÙˆÛŒ zulaext.log Ú©Ù†Ø§Ø± exe Ù†ÛŒØ³ØªØŒ ÛŒØ¹Ù†ÛŒ exe Ø¬Ø¯ÛŒØ¯ Ø§Ø¬Ø±Ø§ Ù†Ø´Ø¯Ù‡ (Ø¨ÛŒÙ„Ø¯ Ù‚Ø¯ÛŒÙ…ÛŒÙ‡)
	SetUnhandledExceptionFilter(UnhandledExceptionLogger);
	LogLine("=== zulaext started (new build with crash logging) ===");
	LogLine(EnableDebugPrivilege() ? "SeDebugPrivilege enabled" : "SeDebugPrivilege NOT enabled (run as Administrator)"); // Ø¨Ø±Ø§ÛŒ Ø¨Ø§Ø²Ú©Ø±Ø¯Ù† Ù¾Ø±ÙˆØ³Ù‡â€ŒÙ‡Ø§ÛŒ elevated Ù„Ø§Ø²Ù… Ø§Ø³Øª

	// Ù¾ÛŒØ´â€ŒÙØ±Ø¶â€ŒÙ‡Ø§ÛŒ ØªØ³Øª Ø§ÙˆÙ„: ESP Ø§Ø² Ø§ÙˆÙ„ Ø±ÙˆØ´Ù† Ø¨Ø§Ø´Ø¯ Ùˆ ØªÛŒÙ… Ø¯Ø´Ù…Ù† Â«AllÂ» Ø¨Ø§Ø´Ø¯ ØªØ§ Ø¨Ø¯ÙˆÙ† ØªÙ†Ø¸ÛŒÙ… Ù…Ù†Ùˆ Ù‡Ù… Ù…Ø¹Ù„ÙˆÙ… Ø´ÙˆØ¯ Ù‚Ø§Ø¨Ù„ÛŒØªâ€ŒÙ‡Ø§ Ú©Ø§Ø± Ù…ÛŒâ€ŒÚ©Ù†Ù†Ø¯ ÛŒØ§ Ù†Ù‡
	// (Ù‚Ø¨Ù„Ø§Ù‹ Ù‡Ù…Ù‡â€ŒÚ†ÛŒØ² Ø®Ø§Ù…ÙˆØ´ Ø¨ÙˆØ¯ Ùˆ ØªÛŒÙ… Ø¯Ø´Ù…Ù† Ø±ÙˆÛŒ Zula Ù‚ÙÙ„ Ø¨ÙˆØ¯Ø› Ø§Ú¯Ø± Ú©Ø§Ø±Ø¨Ø± ØªÛŒÙ… Ù…Ù‚Ø§Ø¨Ù„ Ø¨ÙˆØ¯ Ù‡ÛŒÚ† Ø¨Ø§Ú©Ø³ÛŒ Ù†Ù…ÛŒâ€ŒØ¯ÛŒØ¯)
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
		// اتصال درایور livaexternal (کد در پوشه اموزش) — خواندن حافظه بدون ReadProcessMemory
		SetupDriverForPid(pid);
	}
	GameProcessHandler();
	if (hProcess)
		CloseHandle(hProcess);
}

// github.com/lithellx





