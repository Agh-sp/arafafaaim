#include "main.h"
#include "arama.h"
#include "icons.h"
#include "Fonts.h"
#include "Enc.h"
#include "Theme.h"
#include "vector.h"
#include <ctime>
#include <chrono>
#include <fstream>
#include <Windows.h>
#include <thread>
#include <iostream>
#include "Cursor.h"
#include <windows.h>
#include <string>
#include <iostream>
#include <fstream>
#include <intrin.h> // __readfsdword (PEB walk برای crash logger)
#include <tlhelp32.h> // TH32CS_SNAPTHREAD — ثبت همه تردها در تراکنش Detours

LPDIRECT3DTEXTURE9 DrawCursor;

// تعریف نزدیک GU است؛ LoopMatrix (خط ~۵۴۰) زودتر صداش می‌زنه
void LogMessage(const std::string& message);

// ================= crash logger (لحظه‌ای) =================
// SetPhase: برچسب فاز جاری — هر تغییر فاز فوراً در لاگ نوشته می‌شود و هنگام
// کرش، آخرین فاز به‌عنوان «کجا بودیم» در گزارش کرش می‌آید.
void SetPhase(const char* p);
static char g_phase[80] = "pre-dllmain";
// شناسهٔ ترد هر مسیر مهم — موقع کرش می‌گوید کرش روی کدام ترد رخ داده
// (LoopMatrix = ویو/ماتریکس، render = حلقهٔ ESP/منو، GU = راه‌اندازی hook)
static DWORD g_tidGU = 0, g_tidMatrix = 0, g_tidRender = 0;
// #115 (درس #56): وقتی GU روی ترد پنجرهٔ بازی inline اجرا می‌شود، Sleepهای
// کور پمپ پیام‌ها را قفل می‌کنند — در #56 این Sleepها بی‌ضرر بودند چون GU روی
// ترد جدا می‌خوابید
static bool g_guInline = false;
// #119/#120: حالت پک/اصلی — **پیش‌فرض روشن** (روش pack_ref/Che2323at):
// GU روی تردِ جدا، بدون race-fix، بدون VEH، بدون idle،7 hook
// با CHE2323AT_ORIGINAL=0 → مدرن (inline GU + race-fix + VEH + idle +4 hook)
static bool s_origMode = true;
static HMODULE g_selfBase = NULL;   // base تصویر manual-mapped خودِ ما
static DWORD g_selfSize = 0;

const char* entity_handle;
uint32_t LocalPlayer = NULL;
#define isLocalPlayer ((strstr(entity_handle, "FPS_")) && (strstr(entity_handle, "MESH.M")))
#define isPlayer (strstr(entity_handle, "CHAR") && (strstr(XorString, "MESH.MD") || strstr(entity_handle, "HED")))
#define ZulaTeam (strstr(entity_handle, "CHAR_HALIL") || strstr(entity_handle, "CHAR_CEMAL") || strstr(entity_handle, "CHAR_AZAD") || strstr(entity_handle, "CHAR_DAYI") || strstr(entity_handle, "CHAR_TAHIR") || strstr(entity_handle, "CHAR_CETIN") || strstr(entity_handle, "CHAR_SPIDERF") || strstr(entity_handle, "CHAR_OSMAN") || strstr(entity_handle, "CHAR_SAMIL") || strstr(entity_handle, "CHAR_CUMALI") || strstr(entity_handle, "KADIN") || strstr(entity_handle, "CHAR_BAHRAM") || strstr(entity_handle, "CHAR_MILLA") || strstr(entity_handle, "CHAR_ALMANCI") || strstr(entity_handle, "CHAR_SALAH") || strstr(entity_handle, "CHAR_LEYLA") || strstr(entity_handle, "CHAR_HALIL_HED") || strstr(entity_handle, "CHAR_CEMAL_HED") || strstr(entity_handle, "CHAR_AZAD_HED") || strstr(entity_handle, "CHAR_DAYI_HED") || strstr(entity_handle, "CHAR_TAHIR_HED") || strstr(entity_handle, "CHAR_CETIN_HED") || strstr(entity_handle, "CHAR_OSMAN_HED") || strstr(entity_handle, "CHAR_SAMIL_HED") || strstr(entity_handle, "CHAR_CUMALI_HED") || strstr(entity_handle, "KADIN_HED") || strstr(entity_handle, "CHAR_BAHRAM_HED") || strstr(entity_handle, "CHAR_ALMANCI_HED") || strstr(entity_handle, "CHAR_SALAH_HED") || strstr(entity_handle, "CHAR_SPIDERF_HED")) // CHAR_SPIDERF
#define GladioTeam (strstr(entity_handle, "CHAR_AZER") || strstr(entity_handle, "CHAR_PIERRE") || strstr(entity_handle, "CHAR_BOB") || strstr(entity_handle, "CHAR_AVI") || strstr(entity_handle, "CHAR_EDWARD") || strstr(entity_handle, "CHAR_GEORGE") || strstr(entity_handle, "CHAR_IVAN") || strstr(entity_handle, "CHAR_JACK") || strstr(entity_handle, "CHAR_ROSA") || strstr(entity_handle, "CHAR_PABLO") || strstr(entity_handle, "CHAR_XENO") || strstr(entity_handle, "CHAR_ASYALI") || strstr(entity_handle, "CHAR_KIERA") || strstr(entity_handle, "CHAR_AZER_HED") || strstr(entity_handle, "CHAR_PIERRE_HED") || strstr(entity_handle, "CHAR_BOB_HED") || strstr(entity_handle, "CHAR_AVI_HED") || strstr(entity_handle, "CHAR_EDWARD_HED") || strstr(entity_handle, "CHAR_GEORGE_HED") || strstr(entity_handle, "CHAR_IVAN_HED") || strstr(entity_handle, "CHAR_JACK_HED") || strstr(entity_handle, "CHAR_ROSA_HED") || strstr(entity_handle, "CHAR_PABLO_HED") || strstr(entity_handle, "CHAR_MILLA_HED") || strstr(entity_handle, "CHAR_XENO_HED") || strstr(entity_handle, "CHAR_ASYALI_HED"))


#define INRANGE(x,a,b)   (x >= a && x <= b)
#define GET_BYTE( x )    (GET_BITS(x[0]) << 4 | GET_BITS(x[1]))
#define GET_BITS( x )    (INRANGE((x&(~0x20)),'A','F') ? ((x&(~0x20)) - 'A' + 0xa) : (INRANGE(x,'0','9') ? x - '0' : 0))

#define M_PI                       3.14159265358979323846f

#define URotationToRadians(URotation)		((URotation)* (M_PI / 32768.0f))
#define URotationToDegree( URotation )		( ( URotation ) * ( 360.0f / 65536.0f ) ) 

#define DegreeToURotation( Degree )			( ( Degree ) * ( 65536.0f / 360.0f ) )
#define DegreeToRadian( Degree )			( ( Degree ) * ( M_PI / 180.0f ) )

#define RadianToURotation( URotation )		( ( URotation ) * ( 32768.0f / M_PI ) ) 
#define RadianToDegree( Radian )			( ( Radian ) * ( 180.0f / M_PI ) )


struct ModelPlayer {
	Vector Player;
	float CrossDist;
};
std::vector<ModelPlayer*>cPlayerA2;
std::vector<ModelPlayer*>cPlayerManual;



HANDLE MEMORY = OpenProcess(PROCESS_ALL_ACCESS, 0, GetCurrentProcessId());
DWORD AckBase = NULL;
DWORD NetBase = NULL;

LPDIRECT3DTEXTURE9 zulachamscolor;
LPDIRECT3DTEXTURE9 gladyochamscolor;
LPDIRECT3DTEXTURE9 zulachamscolor1;
LPDIRECT3DTEXTURE9 gladyochamscolor1;
LPD3DXLINE      g_pLine = NULL; //D3D Line
D3DVIEWPORT9    g_ViewPort; //ViewPort
LPD3DXLINE	 Line1;
HWND hewnwem;
IDirect3D9Ex* p_Object = NULL;
typedef long var;

typedef struct {
	var x, y, z;
} VECTOR;

HMODULE acknexDll = GetModuleHandleA("acknex.dll"); // بارگذاری یک بار DLL

// فراخوانی توابع تنها یک بار
typedef DWORD(*numelel)(const char* name);
typedef DWORD(*numelea)(const char* name, long* a);
typedef var(*avec_to_angle)(Vector*, Vector*);
typedef DWORD(*ent_next_0)(DWORD ent);
typedef var(*trace_0)(VECTOR*, VECTOR*, var mode);
typedef VECTOR* (*vec_for_ent_0)(VECTOR*, DWORD);
typedef VECTOR* (*vec_to_ent_0)(VECTOR*, DWORD);
typedef DWORD(*ent_file_0)(char* s);
typedef DWORD(*vec_diff_0)(VECTOR* vector, VECTOR* vector1, VECTOR* vector2);
typedef DWORD(*vec_set_0)(VECTOR* vector, VECTOR* vector1);
typedef DWORD(*vec_normalize_0)(VECTOR* vector, int vector1);


// ذخیره توابع
numelel engine_getscript = (numelel)GetProcAddress(acknexDll, "engine_getscript");
numelea engine_getvar = (numelea)GetProcAddress(acknexDll, "engine_getvar");


avec_to_angle vec_to_angle = (avec_to_angle)GetProcAddress(acknexDll, "vec_to_angle");
ent_next_0 ent_next = (ent_next_0)GetProcAddress(acknexDll, "ent_next");
trace_0 c_trace = (trace_0)GetProcAddress(acknexDll, "c_trace");
vec_for_ent_0 vec_for_ent = (vec_for_ent_0)GetProcAddress(acknexDll, "vec_for_ent");
vec_to_ent_0 vec_to_ent = (vec_to_ent_0)GetProcAddress(acknexDll, "vec_to_ent");
ent_file_0 ent_file = (ent_file_0)GetProcAddress(acknexDll, "ent_file");
vec_diff_0 vec_diff = (vec_diff_0)GetProcAddress(acknexDll, "vec_diff");
vec_set_0 vec_set = (vec_set_0)GetProcAddress(acknexDll, "vec_set");
vec_normalize_0 vec_normalize = (vec_normalize_0)GetProcAddress(acknexDll, "vec_normalize");

// اگه DLL خیلی زود تزریق شده باشه acknex.dll هنوز لود نیست و اشاره‌گرهای
// بالا NULL می‌مونن؛ این تابع بعد از لود شدن موتور دوباره‌شون می‌گیره.
static void RefreshEngineFns()
{
	acknexDll = GetModuleHandleA("acknex.dll");
	if (!acknexDll)
		return;
	engine_getscript = (numelel)GetProcAddress(acknexDll, "engine_getscript");
	engine_getvar = (numelea)GetProcAddress(acknexDll, "engine_getvar");
	vec_to_angle = (avec_to_angle)GetProcAddress(acknexDll, "vec_to_angle");
	ent_next = (ent_next_0)GetProcAddress(acknexDll, "ent_next");
	c_trace = (trace_0)GetProcAddress(acknexDll, "c_trace");
	vec_for_ent = (vec_for_ent_0)GetProcAddress(acknexDll, "vec_for_ent");
	vec_to_ent = (vec_to_ent_0)GetProcAddress(acknexDll, "vec_to_ent");
	ent_file = (ent_file_0)GetProcAddress(acknexDll, "ent_file");
	vec_diff = (vec_diff_0)GetProcAddress(acknexDll, "vec_diff");
	vec_set = (vec_set_0)GetProcAddress(acknexDll, "vec_set");
	vec_normalize = (vec_normalize_0)GetProcAddress(acknexDll, "vec_normalize");
}




static ImVec2 pRadar;

VECTOR* vec_for_bone(VECTOR* temp, DWORD ent, const char* bonename) {

	FARPROC v30 = GetProcAddress(GetModuleHandleA("acknex.dll"), (LPCSTR)"vec_for_bone");
	((void(__cdecl*)(VECTOR*, DWORD, const char*))v30)(temp, ent, (char*)bonename);
	return temp;
}

struct HEXXModelPlayer2
{
	D3DXVECTOR3 Player;
	float CrossDist;
};
std::vector<HEXXModelPlayer2*>HEXXcPlayerA;


static void DrawLine(int x1, int y1, int x2, int y2, Vector color, int thickness)
{
	ImGui::GetOverlayDrawList()->AddLine(ImVec2(x1, y1), ImVec2(x2, y2), ImGui::ColorConvertFloat4ToU32(ImVec4(color.x / 255.0, color.y / 255.0, color.z / 255.0, 255)), thickness);
}

D3DMATRIX TempMatrix;

static bool WorldToScreen(const Vector& pos, Vector& screen, const D3DXMATRIX& matrix)
{
	D3DXVECTOR4 clipCoords;
	clipCoords.x = pos.x * matrix._11 + pos.y * matrix._21 + pos.z * matrix._31 + matrix._41;
	clipCoords.y = pos.x * matrix._12 + pos.y * matrix._22 + pos.z * matrix._32 + matrix._42;
	clipCoords.z = pos.x * matrix._13 + pos.y * matrix._23 + pos.z * matrix._33 + matrix._43;
	clipCoords.w = pos.x * matrix._14 + pos.y * matrix._24 + pos.z * matrix._34 + matrix._44;

	if (clipCoords.w < 0.1f)
		return false;

	D3DXVECTOR3 NDC;
	NDC.x = clipCoords.x / clipCoords.w;
	NDC.y = clipCoords.y / clipCoords.w;
	NDC.z = clipCoords.z / clipCoords.w;

	// بهینه‌سازی برای مختصات صفحه
	screen.x = (ScreenCenterX * (1 + NDC.x));
	screen.y = (ScreenCenterY * (1 - NDC.y));

	return true;
}

Vector CreateScreen(Vector Rootpoz)
{
	Vector screen;
	WorldToScreen(Vector(Rootpoz.x, Rootpoz.z, Rootpoz.y), screen, TempMatrix);
	return screen;
}

static bool W2SForSkeleton(const VECTOR& pos, VECTOR& screen, const D3DXMATRIX& matrix)
{
	// تبدیل مختصات مقیاس‌بندی شده
	VECTOR v20;
	v20.x = pos.x * 0.0009765625f;  // معادل 1 / 1024
	v20.y = pos.y * 0.0009765625f;
	v20.z = pos.z * 0.0009765625f;

	D3DXVECTOR4 clipCoords;
	clipCoords.x = v20.x * matrix._11 + v20.y * matrix._21 + v20.z * matrix._31 + matrix._41;
	clipCoords.y = v20.x * matrix._12 + v20.y * matrix._22 + v20.z * matrix._32 + matrix._42;
	clipCoords.z = v20.x * matrix._13 + v20.y * matrix._23 + v20.z * matrix._33 + matrix._43;
	clipCoords.w = v20.x * matrix._14 + v20.y * matrix._24 + v20.z * matrix._34 + matrix._44;

	if (clipCoords.w < 0.1f)
		return false;

	D3DXVECTOR3 NDC;
	NDC.x = clipCoords.x / clipCoords.w;
	NDC.y = clipCoords.y / clipCoords.w;
	NDC.z = clipCoords.z / clipCoords.w;

	// بهینه‌سازی برای مختصات صفحه
	screen.x = (ScreenCenterX * (1 + NDC.x));
	screen.y = (ScreenCenterY * (1 - NDC.y));

	return true;
}

VECTOR SkeletonScreen(VECTOR Rootpoz)
{
	VECTOR screen;
	VECTOR screen2;
	screen2.x = Rootpoz.x;
	screen2.y = Rootpoz.z;
	screen2.z = Rootpoz.y;
	W2SForSkeleton(screen2, screen, TempMatrix);
	return screen;
}


void Box3D(Vector RootPos, Vector Color, int Thickness)
{
	auto a1 = RootPos.x;
	auto a2 = RootPos.z; //height
	auto a3 = RootPos.y;
	auto v7 = a1 - 31.5f; //width
	auto v8 = a2 - 50.f;
	auto v9 = a3 - 29.5f;
	auto v10 = a1 + 27.5f; //width
	auto v12 = a3 + 26.0f;
	Vector line1, line2, line3, line4, line5, line6, line7, line8;
	if (WorldToScreen(Vector(v7, v8, v9), line1, TempMatrix))
	{
		auto v4 = a2 + 40.5f;
		auto v11 = a2 + 40.5f;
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

									//Chan
									DrawLine(line1.x, line1.y, line3.x, line3.y, Color, Thickness);
									DrawLine(line3.x, line3.y, line7.x, line7.y, Color, Thickness);
									DrawLine(line7.x, line7.y, line5.x, line5.y, Color, Thickness);
									DrawLine(line5.x, line5.y, line1.x, line1.y, Color, Thickness);

									//Dau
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










void LAPDRWCRNbx(int X, int Y, int W, int H, Vector color, int thickness)
{
	float lineW = (W / 3);
	float lineH = (H / 3);
	ImU32 lineColor = ImGui::ColorConvertFloat4ToU32(ImVec4(color.x / 255.0f, color.y / 255.0f, color.z / 255.0f, 255));

	ImDrawList* drawList = ImGui::GetOverlayDrawList();
	drawList->AddLine(ImVec2(X, Y), ImVec2(X, Y + lineH), lineColor, thickness);
	drawList->AddLine(ImVec2(X, Y), ImVec2(X + lineW, Y), lineColor, thickness);
	drawList->AddLine(ImVec2(X + W - lineW, Y), ImVec2(X + W, Y), lineColor, thickness);
	drawList->AddLine(ImVec2(X + W, Y), ImVec2(X + W, Y + lineH), lineColor, thickness);
	drawList->AddLine(ImVec2(X, Y + H - lineH), ImVec2(X, Y + H), lineColor, thickness);
	drawList->AddLine(ImVec2(X, Y + H), ImVec2(X + lineW, Y + H), lineColor, thickness);
	drawList->AddLine(ImVec2(X + W - lineW, Y + H), ImVec2(X + W, Y + H), lineColor, thickness);
	drawList->AddLine(ImVec2(X + W, Y + H - lineH), ImVec2(X + W, Y + H), lineColor, thickness);
}


void RenderZ() {
	static ImVec4 textColor = ImVec4(1.0f, 0.2f, 0.2f, 1.0f); // Text color: Bright red
	static ImVec4 bgColor = ImVec4(0.0f, 0.0f, 0.0f, 0.7f);   // Background color: Black with transparency
	ImVec2 position = ImVec2(50, 20); // Text position
	ImGui::SetNextWindowPos(position);

	ImGui::Begin("MR33", nullptr,
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoInputs);

	// متن‌ها
	const char* mainText = "Mr33 VarKarjoo";
	char fpsText[32];
	snprintf(fpsText, sizeof(fpsText), "FPS: %.1f", ImGui::GetIO().Framerate);

	// محاسبه اندازه متن
	ImVec2 textSizeMain = ImGui::CalcTextSize(mainText);
	ImVec2 textSizeFPS = ImGui::CalcTextSize(fpsText);

	// عرض و ارتفاع پس‌زمینه
	float padding = 10.0f; // Padding around text
	float backgroundWidth = fmax(textSizeMain.x, textSizeFPS.x) + padding * 2;
	float backgroundHeight = textSizeMain.y + textSizeFPS.y + padding * 3;

	// رسم پس‌زمینه
	ImGui::SetCursorPos(ImVec2(0, 0));
	ImDrawList* drawList = ImGui::GetWindowDrawList();
	ImVec2 windowPos = ImGui::GetWindowPos();
	drawList->AddRectFilled(
		windowPos,
		ImVec2(windowPos.x + backgroundWidth, windowPos.y + backgroundHeight),
		ImGui::GetColorU32(bgColor));

	// رسم متن اصلی
	ImGui::SetCursorPos(ImVec2(padding, padding));
	ImGui::PushStyleColor(ImGuiCol_Text, textColor);
	ImGui::Text("%s", mainText);

	// رسم FPS
	ImGui::SetCursorPos(ImVec2(padding, padding + textSizeMain.y + padding / 2));
	ImGui::Text("%s", fpsText);
	ImGui::PopStyleColor();

	ImGui::End();
}

bool visiblecheck;



void InputHandler()
{
	for (int i = 0; i < 5; i++) ImGui::GetIO().MouseDown[i] = false;

	int button = -1;
	if (GetAsyncKeyState(VK_LBUTTON)) button = 0;

	if (button != -1) ImGui::GetIO().MouseDown[button] = true;
}

HRESULT GenerateTexture32(IDirect3DDevice9* pD3Ddev, IDirect3DTexture9** ppD3Dtex, DWORD colour32)
{
	if (FAILED(pD3Ddev->CreateTexture(8, 8, 1, 0, D3DFMT_A4R4G4B4, D3DPOOL_MANAGED, ppD3Dtex, NULL)))
		return E_FAIL;

	WORD colour16 = ((WORD)((colour32 >> 28) & 0xF) << 12)
		| (WORD)(((colour32 >> 20) & 0xF) << 8)
		| (WORD)(((colour32 >> 12) & 0xF) << 4)
		| (WORD)(((colour32 >> 4) & 0xF) << 0);

	D3DLOCKED_RECT d3dlr;
	(*ppD3Dtex)->LockRect(0, &d3dlr, 0, 0);
	WORD* pDst16 = (WORD*)d3dlr.pBits;

	for (int xy = 0; xy < 8 * 8; xy++)
		*pDst16++ = colour16;

	(*ppD3Dtex)->UnlockRect(0);

	return S_OK;
}
#define MAX_MOUSE_RANGE 65535

#include <Windows.h>

void mousee(float x, float y, bool leftClick = false, bool rightClick = false, int wheelDelta = 0)
{
	// دریافت ابعاد صفحه نمایش
	int screenWidth = GetSystemMetrics(SM_CXSCREEN);
	int screenHeight = GetSystemMetrics(SM_CYSCREEN);

	// تبدیل مختصات ورودی به مقیاس 0 تا 65535
	LONG mappedX = (LONG)(x * (65535.0f / (float)screenWidth));
	LONG mappedY = (LONG)(y * (65535.0f / (float)screenHeight));

	// تنظیم ساختار INPUT برای ارسال رویداد موس
	INPUT input = { 0 };
	input.type = INPUT_MOUSE;
	input.mi.dx = mappedX;
	input.mi.dy = mappedY;
	input.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE; // حرکت موس با دقت بالا

	// بررسی کلیک چپ موس
	if (leftClick)
	{
		input.mi.dwFlags |= MOUSEEVENTF_LEFTDOWN;  // فشار دادن دکمه چپ موس
		SendInput(1, &input, sizeof(INPUT));
		ZeroMemory(&input, sizeof(INPUT));
		input.type = INPUT_MOUSE;
		input.mi.dwFlags = MOUSEEVENTF_LEFTUP;    // رها کردن دکمه چپ موس
	}

	// بررسی کلیک راست موس
	if (rightClick)
	{
		input.mi.dwFlags |= MOUSEEVENTF_RIGHTDOWN;  // فشار دادن دکمه راست موس
		SendInput(1, &input, sizeof(INPUT));
		ZeroMemory(&input, sizeof(INPUT));
		input.type = INPUT_MOUSE;
		input.mi.dwFlags = MOUSEEVENTF_RIGHTUP;    // رها کردن دکمه راست موس
	}

	// بررسی چرخ موس
	if (wheelDelta != 0)
	{
		input.mi.dwFlags |= MOUSEEVENTF_WHEEL;  // حرکت چرخ موس
		input.mi.mouseData = wheelDelta;        // مقدار چرخش چرخ موس
		SendInput(1, &input, sizeof(INPUT));
	}

	// ارسال رویداد حرکت موس
	SendInput(1, &input, sizeof(INPUT));
}



static int local_size = 4;
static int enemy_size = 4;

Vector RootPos;
Vector ScreenF;

Vector local;
Vector enemy;

float LAPTDGRTRDN(float degree)
{
	return degree * (M_PI / 180);
}


void LApangrtn(const Vector& angles, Vector* forward)
{
	float	sp, sy, cp, cy;

	sy = sin(LAPTDGRTRDN(angles.y));
	cy = cos(LAPTDGRTRDN(angles.y));

	sp = sin(LAPTDGRTRDN(angles.x));
	cp = cos(LAPTDGRTRDN(angles.x));

	forward->x = cp * cy;
	forward->y = cp * sy;
	forward->z = -sp;
}

Vector ViewAngles(uint32_t Entity)
{
	return readmem<Vector>(Entity + 0x3E8);// X: Yaw | Y: Pitch
}

static void DrawCircleFilled(int x, int y, int radius, RGBA* color, int segments)
{
	ImGui::GetOverlayDrawList()->AddCircleFilled(ImVec2(x, y), radius, ImGui::ColorConvertFloat4ToU32(ImVec4(color->R / 255.0, color->G / 255.0, color->B / 255.0, color->A / 255.0)), segments);
}

void DrawColoredRect(int x, int y, int w, int h, Vector color, int thickness)
{
	ImGui::GetOverlayDrawList()->AddRect(ImVec2(x, y), ImVec2(x + w, y + h), ImGui::ColorConvertFloat4ToU32(ImVec4(color.x / 255.0, color.y / 255.0, color.z / 255.0, 255)), 3.f, 0, thickness);
}

D3DXVECTOR2 WorldRadar(Vector srcPos, Vector distPos, float yaw, float radarX, float radarY, float size)
{
	auto cosYaw = cos(DegreeToRadian(-yaw));
	auto sinYaw = sin(DegreeToRadian(-yaw));

	auto deltaX = srcPos.x - distPos.x;
	auto deltaY = srcPos.y - distPos.y;

	auto locationX = (float)(deltaY * cosYaw + deltaX * sinYaw) / 75.f;
	auto locationY = (float)(deltaX * cosYaw - deltaY * sinYaw) / 75.f;

	if (locationX > (size - 2.f))
		locationX = (size - 2.f);
	else if (locationX < -(size - 2.f))
		locationX = -(size - 2.f);

	if (locationY > (size - 6.f))
		locationY = (size - 6.f);
	else if (locationY < -(size - 6.f))
		locationY = -(size - 6.f);

	return D3DXVECTOR2((int)(locationX + radarX), (int)(locationY + radarY));
}


void DrawRadar(Vector LocalPos, Vector EntityPos, RGBA* EntityColor)
{
	auto radar_posX = pRadar.x + 135;
	auto radar_posY = pRadar.y + 135;

	auto Radar2D = WorldRadar(LocalPos, EntityPos, ViewAngles(LocalPlayer).x, radar_posX, radar_posY, 135.f);// radar pos
	DrawCircleFilled(Radar2D.x, Radar2D.y, enemy_size, EntityColor, 10);
}

// ================= باکس دایره‌ای ESP (Circle) =================
static void DrawCircleBox(Vector Head, Vector Foot, const ImVec4& col)
{
	float cx = (Head.x + Foot.x) * 0.5f;
	float cy = (Head.y + Foot.y) * 0.5f;
	float h = (Foot.y > Head.y) ? (Foot.y - Head.y) : (Head.y - Foot.y);
	if (h < 4.f) return;   // نزدیک/دور از حد مجاز
	ImGui::GetOverlayDrawList()->AddCircle(ImVec2(cx, cy), h * 0.5f,
		ImGui::ColorConvertFloat4ToU32(ImVec4(col.x, col.y, col.z, 1.f)), 48, 1.5f);
}

void DrawESPBox(Vector Head, Vector Foot, Vector dwColor)
{
	Vector Box = Head - Foot;

	if (Box.y < 0)
		Box.y *= -1;

	int BoxWidth = (int)Box.y / 2;

	int DrawX = (int)Head.x - (BoxWidth / 2);
	int DrawY = (int)Head.y;

	DrawColoredRect(DrawX, DrawY, BoxWidth, (int)Box.y, dwColor, 1);
}

void LoopMatrix()
{
	static bool loggedValid = false;
	int waitLog = 0;
	g_tidMatrix = GetCurrentThreadId();
	SetPhase("matrix-loop");
	while (true)
	{
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		// اگه acknex هنوز لود نشده، اصلاً دست نزن (کرش می‌داد)
		if (AckBase < 0x10000) {
			if (++waitLog >= 5000) { LogMessage("LoopMatrix: acknex.dll NOT loaded yet"); waitLog = 0; }
			continue;
		}
		// هر بار اشاره‌گر رو تازه بخون؛ اگه null/نامعتبر بود رد شو (جلوگیری از کرش)
		uint32_t matrix_ptr = *(uint32_t*)(AckBase + 0x243F8C); //5916C0 //0x246FF4
		if (matrix_ptr == 0 || matrix_ptr < 0x10000)
		{
			if (++waitLog >= 5000) { LogMessage("LoopMatrix: view-matrix not ready yet"); waitLog = 0; }
			continue;
		}
		SetPhase("matrix-ptr-valid");
		waitLog = 0;
		D3DXMATRIX Draw = *(D3DXMATRIX*)(matrix_ptr);
		if (Draw._44 != 0.0f)
		{
			TempMatrix = Draw;
			if (!loggedValid) { LogMessage("LoopMatrix: view-matrix OK"); loggedValid = true; SetPhase("matrix-OK"); }
		}
		else
			Draw = TempMatrix;
	}
}

static void VectorAngles(const Vector& forward, Vector& angles)
{
	if (forward.y == 0.0f && forward.x == 0.0f)
	{
		angles.x = (forward.z > 0.0f) ? 75.0f : -75.0f; // Pitch (up/down)
		angles.y = 0.0f;  //yaw left/right
	}
	else
	{
		angles.x = atan2(forward.z, forward.Length2D()) * -180 / M_PI;
		angles.y = atan2(forward.y, forward.x) * 180 / M_PI;

		if (angles.y > 75)
			angles.y -= 180;
		else if (angles.y < 75)
			angles.y += 180;
		else if (angles.y == 75)
			angles.y = 0;

	}
	angles.z = 0.0f;
}

DWORD pent;

Vector Angle(DWORD pEntity)
{
	Vector angle = readmem<Vector>(pEntity + 0x3E8);
	return angle;
}

Vector GetCameraPos(DWORD localplayer)
{
	auto pos = readmem<Vector>(localplayer + 0x3DC);
	Vector locall;
	WorldToScreen(Vector((float)pos.x, (float)pos.z, (float)pos.y), locall, TempMatrix);
	return locall;
}

Vector localposs;
DWORD ANetBase;
static Vector CalcAngle(Vector src, Vector dst)
{
	Vector angles;
	Vector delta = src - dst;
	VectorAngles(delta, angles);
	return Vector(angles.y, angles.x, angles.z);
}

void SetViewAngle(Vector angle)
{
	__try
	{
		writemem(LocalPlayer + 0x3E8, angle, sizeof(angle));
	}
	__except (1) {}
}

#define IGNORE_ME 	(1<<0)
#define IGNORE_YOU	(1<<1)
#define IGNORE_PASSABLE (1<<2)
#define IGNORE_PASSENTS (1<<3)
#define IGNORE_MODELS	(1<<4)
#define IGNORE_SPRITES	(1<<5)
#define IGNORE_CONTENT  (1<<6)
#define IGNORE_MAPS	(1<<7)
#define IGNORE_WORLD	(1<<8)
#define ACTIVATE_SHOOT	(1<<10)
#define NOFOG (1<<20)
inline var _VAR(double f) { return (var)(f * (1 << 10)); }

VECTOR bHead = { _VAR(0), _VAR(0), _VAR(0) };
VECTOR bSpine2 = { _VAR(0), _VAR(0), _VAR(0) }; // omurga başlangıcı
VECTOR bSpine = { _VAR(0), _VAR(0), _VAR(0) }; // omurga bitişi
VECTOR bPelvis = { _VAR(0), _VAR(0), _VAR(0) };

VECTOR bR_UpArm = { _VAR(0), _VAR(0), _VAR(0) };
VECTOR bR_ForeArm = { _VAR(0), _VAR(0), _VAR(0) };
VECTOR bR_Hand = { _VAR(0), _VAR(0), _VAR(0) };

VECTOR bR_Thigh = { _VAR(0), _VAR(0), _VAR(0) };
VECTOR bR_Calf = { _VAR(0), _VAR(0), _VAR(0) };
VECTOR bR_Foot = { _VAR(0), _VAR(0), _VAR(0) };

VECTOR bL_UpArm = { _VAR(0), _VAR(0), _VAR(0) };
VECTOR bL_ForeArm = { _VAR(0), _VAR(0), _VAR(0) };
VECTOR bL_Hand = { _VAR(0), _VAR(0), _VAR(0) };

VECTOR bL_Thigh = { _VAR(0), _VAR(0), _VAR(0) };
VECTOR bL_Calf = { _VAR(0), _VAR(0), _VAR(0) };
VECTOR bL_Foot = { _VAR(0), _VAR(0), _VAR(0) };

inline float _FLOAT(var x) { return ((float)x) / (1 << 10); }	// var -> float
struct BoneData
{
	VECTOR Head;
	VECTOR Spine2;
	VECTOR Spine;
	VECTOR Pelvis;

	VECTOR L_UpArm;
	VECTOR L_ForeArm;
	VECTOR L_Hand;
	VECTOR R_UpArm;
	VECTOR R_ForeArm;
	VECTOR R_Hand;

	VECTOR L_Thigh;
	VECTOR L_Calf;
	VECTOR L_Foot;
	VECTOR R_Thigh;
	VECTOR R_Calf;
	VECTOR R_Foot;
};


void loop()
{
	{
		pent = ent_next(NULL);
		while (pent)
		{
			HandleHotkeysTab4();
			ApplyFeatures();

			pent = ent_next(pent); //get entity offsets
			if (pent != NULL)
			{
				auto dwEntityHandle = readmem<uint32_t>(pent + 0xC);

				if (dwEntityHandle != NULL)
				{
					const char* entity_handle = (const char*)(dwEntityHandle);

#define isLocalPlayer ((strstr(entity_handle, "FPS_")) && (strstr(entity_handle, "MESH.M")))
#define ZulaTeam (strstr(entity_handle, "CHAR_HALIL") || strstr(entity_handle, "CHAR_CEMAL") || strstr(entity_handle, "CHAR_AZAD") || strstr(entity_handle, "CHAR_DAYI") || strstr(entity_handle, "CHAR_TAHIR") || strstr(entity_handle, "CHAR_CETIN") || strstr(entity_handle, "CHAR_SPIDERF") || strstr(entity_handle, "CHAR_OSMAN") || strstr(entity_handle, "CHAR_SAMIL") || strstr(entity_handle, "CHAR_CUMALI") || strstr(entity_handle, "KADIN") || strstr(entity_handle, "CHAR_BAHRAM") || strstr(entity_handle, "CHAR_MILLA") || strstr(entity_handle, "CHAR_ALMANCI") || strstr(entity_handle, "CHAR_SALAH") || strstr(entity_handle, "CHAR_LEYLA") || strstr(entity_handle, "CHAR_HALIL_HED") || strstr(entity_handle, "CHAR_CEMAL_HED") || strstr(entity_handle, "CHAR_AZAD_HED") || strstr(entity_handle, "CHAR_DAYI_HED") || strstr(entity_handle, "CHAR_TAHIR_HED") || strstr(entity_handle, "CHAR_CETIN_HED") || strstr(entity_handle, "CHAR_OSMAN_HED") || strstr(entity_handle, "CHAR_SAMIL_HED") || strstr(entity_handle, "CHAR_CUMALI_HED") || strstr(entity_handle, "KADIN_HED") || strstr(entity_handle, "CHAR_BAHRAM_HED") || strstr(entity_handle, "CHAR_ALMANCI_HED") || strstr(entity_handle, "CHAR_SALAH_HED") || strstr(entity_handle, "CHAR_SPIDERF_HED")) // CHAR_SPIDERF
#define GladioTeam (strstr(entity_handle, "CHAR_AZER") || strstr(entity_handle, "CHAR_PIERRE") || strstr(entity_handle, "CHAR_BOB") || strstr(entity_handle, "CHAR_AVI") || strstr(entity_handle, "CHAR_EDWARD") || strstr(entity_handle, "CHAR_GEORGE") || strstr(entity_handle, "CHAR_IVAN") || strstr(entity_handle, "CHAR_JACK") || strstr(entity_handle, "CHAR_ROSA") || strstr(entity_handle, "CHAR_PABLO") || strstr(entity_handle, "CHAR_MILLA") || strstr(entity_handle, "CHAR_XENO") || strstr(entity_handle, "CHAR_ASYALI") || strstr(entity_handle, "CHAR_KIERA") || strstr(entity_handle, "CHAR_AZER_HED") || strstr(entity_handle, "CHAR_PIERRE_HED") || strstr(entity_handle, "CHAR_BOB_HED") || strstr(entity_handle, "CHAR_AVI_HED") || strstr(entity_handle, "CHAR_EDWARD_HED") || strstr(entity_handle, "CHAR_GEORGE_HED") || strstr(entity_handle, "CHAR_IVAN_HED") || strstr(entity_handle, "CHAR_JACK_HED") || strstr(entity_handle, "CHAR_ROSA_HED") || strstr(entity_handle, "CHAR_PABLO_HED") || strstr(entity_handle, "CHAR_MILLA_HED") || strstr(entity_handle, "CHAR_XENO_HED") || strstr(entity_handle, "CHAR_ASYALI_HED"))
#define BombModels strstr(entity_handle, "SIL_BS_M18_MESH") || strstr(entity_handle, "SIL_BG_DUALK4_MESH") || strstr(entity_handle, "SIL_BS_TRP90_MESH") || strstr(entity_handle, "SIL_BF_M84_MESH") || strstr(entity_handle, "SIL_BG_M61_MESH") || strstr(entity_handle, "SIL_BG_C4KUMANDA_MESH") || strstr(entity_handle, "SIL_BG_MK3_MESH") || strstr(entity_handle, "SIL_BG_MK2_MESH")

					if (entity_handle)
					{


						RootPos = readmem<Vector>(pent + 0x3DC);
						ScreenF = CreateScreen(RootPos);

						if (bombesp)
						{
							if (BombModels)
							{
								if (ScreenF.x != 0 || ScreenF.y != 0)
								{
									ImGui::GetOverlayDrawList()->AddText(ImVec2(ScreenF.x, ScreenF.y), ImColor(255, 35, 35), "Bomb!!");//sol yazı
								}
							}
						}

						if (nosmoke)
						{
							if (strstr(entity_handle, "SMOKE") && strstr(entity_handle, "SPRITE") && strstr(entity_handle, ".DDS"))
							{
								*(Vector*)(pent + 0x3DC) = { 999.f, 999.f, 999.f };
							}
						}

						if (isLocalPlayer)
						{
							LocalPlayer = pent;
						}

						Vector LocalPos = readmem<Vector>(LocalPlayer + 0x3DC);
						Vector LocalScreen = CreateScreen(LocalPos);


						if (strstr(entity_handle, "CHAR") && (strstr(entity_handle, "ME") || strstr(entity_handle, "HED")))
						{
							vec_for_bone(&bPelvis, pent, (char*)"Bip01 Pelvis");
							vec_for_bone(&bHead, pent, (char*)"Bip01 Head");
							vec_for_bone(&bSpine, pent, (char*)"Bip01 Spine");
							vec_for_bone(&bSpine2, pent, (char*)"Bip01 Spine2");
							vec_for_bone(&bL_Hand, pent, (char*)"Bip01 L Hand");
							vec_for_bone(&bL_Foot, pent, (char*)"Bip01 L Foot");
							vec_for_bone(&bL_Calf, pent, (char*)"Bip01 L Calf");
							vec_for_bone(&bL_Thigh, pent, (char*)"Bip01 L Thigh");
							vec_for_bone(&bL_UpArm, pent, (char*)"Bip01 L UpperArm");
							vec_for_bone(&bL_ForeArm, pent, (char*)"Bip01 L Forearm");
							vec_for_bone(&bR_UpArm, pent, (char*)"Bip01 R UpperArm");
							vec_for_bone(&bR_ForeArm, pent, (char*)"Bip01 R Forearm");
							vec_for_bone(&bR_Hand, pent, (char*)"Bip01 R Hand");
							vec_for_bone(&bR_Thigh, pent, (char*)"Bip01 R Thigh");
							vec_for_bone(&bR_Calf, pent, (char*)"Bip01 R Calf");
							vec_for_bone(&bR_Foot, pent, (char*)"Bip01 R Foot");

							int die = readmem<int>(readmem<DWORD>(readmem<DWORD>((uintptr_t)pent + 0x4) + 0x4) + 0x34);
							int DieCustom = readmem<uint32_t>(readmem<uint32_t>(readmem<uint32_t>(readmem<uint32_t>((uintptr_t)pent + 0x4) + 0x4) + 0x4) + 0x34);

							if (die == 67109120 || DieCustom == 67109120) // 
							{

								float distance = LocalPos.DistTo(RootPos) / 100.f;
								char xdist[64];
								sprintf_s(xdist, "%.fm", distance);

								if (isLocalPlayer)
								{
									LocalPlayer = pent;
								}

								Vector RootPos = readmem<Vector>(pent + 0x3DC);

								Vector vRoot;
								WorldToScreen(Vector((float)RootPos.x, (float)RootPos.z, (float)RootPos.y), vRoot, TempMatrix);

								Vector aimpos = readmem<Vector>(pent + 0x3DC);
								Vector vHead, vFoot, vNeckk, rThigh;

								if (WorldToScreen(Vector((float)RootPos.x, (float)RootPos.z + 32.f, (float)RootPos.y), vHead, TempMatrix) &&
									WorldToScreen(Vector((float)RootPos.x, (float)RootPos.z - 30.f, (float)RootPos.y), vFoot, TempMatrix) &&
									WorldToScreen(Vector((float)RootPos.x, (float)RootPos.z + 23.f, (float)RootPos.y), vNeckk, TempMatrix) &&
									WorldToScreen(Vector((float)RootPos.x, (float)RootPos.z - 30.f, (float)RootPos.y), vFoot, TempMatrix)) {


									float BoxHeight = vFoot.y - vHead.y;
									float BoxWidth = BoxHeight / 2.4f;

									float x1 = vHead.x - (BoxWidth / 2.f);
									float y1 = vHead.y;
									float x2 = x1 + BoxWidth;
									float y2 = y1 + BoxHeight;




									if (EspBox2D)
									{
										if (esptypee == 3)   // ==== Circle box ====
									{
										if (Zula)
										{
											if (ZulaTeam)
											{
												DrawCircleBox(vHead, vFoot, esprenk);
											}
										}
										if (Gladyo)
										{
											if (GladioTeam)
											{
												DrawCircleBox(vHead, vFoot, esprenkg);
											}
										}
									}

									if (esptypee == 0)
										{
											if (Zula)
											{
												if (ZulaTeam)
												{
													DrawESPBox(vHead, vFoot, Vector(255 * esprenk.x, 255 * esprenk.y, 255 * esprenk.z));
												}
											}
											if (Gladyo)
											{
												if (GladioTeam)
												{
													DrawESPBox(vHead, vFoot, Vector(255 * esprenkg.x, 255 * esprenkg.y, 255 * esprenkg.z));
												}
											}
										}

										if (esptypee == 1) //megacheat esp xd
										{
											if (Zula)
											{
												if (ZulaTeam)
												{
													Box3D(RootPos, Vector(255 * esprenk.x, 255 * esprenk.y, 255 * esprenk.z), 0.6);
												}
											}

											if (Gladyo)
											{
												if (GladioTeam)
												{
													Box3D(RootPos, Vector(255 * esprenkg.x, 255 * esprenkg.y, 255 * esprenkg.z), 0.6);
												}
											}
										}



										if (esptypee == 2)
										{
											Vector head2 = RootPos;

											Vector zero_r = Vector(RootPos.x, RootPos.y, RootPos.z - 52);
											Vector head_r = Vector(head2.x, head2.y, head2.z + 40);

											Vector zero_w2s_r = CreateScreen(zero_r);
											Vector head_w2s_r = CreateScreen(head_r);

											float BoxHeight = zero_w2s_r.y - head_w2s_r.y;
											float BoxWidth = BoxHeight / 2.f;

											if (Zula)
											{
												if (ZulaTeam)
												{
													LAPDRWCRNbx(zero_w2s_r.x - (BoxWidth / 2), head_w2s_r.y, BoxWidth, BoxHeight, Vector(255 * esprenk.x, 255 * esprenk.y, 255 * esprenk.z), 0.6f);
												}
											}

											if (Gladyo)
											{
												if (GladioTeam)
												{
													LAPDRWCRNbx(zero_w2s_r.x - (BoxWidth / 2), head_w2s_r.y, BoxWidth, BoxHeight, Vector(255 * esprenkg.x, 255 * esprenkg.y, 255 * esprenkg.z), 0.6f);
												}
											}
										}
									}

									if (espline)
									{
										ImVec4 redColor = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);  // R=1, G=0, B=0, A=1
										ImVec4 greenColor = ImVec4(0.0f, 1.0f, 0.0f, 1.0f);  // R=0, G=1, B=0, A=1

										Vector redcol = Vector(255 * redColor.x, 255 * redColor.y, 255 * redColor.z);
										Vector greencol = Vector(255 * greenColor.x, 255 * greenColor.y, 255 * greenColor.z);

										if (Zula)
										{
											if (ZulaTeam)
											{
												DrawLine(ScreenCenterX, ScreenCenterY + ScreenCenterY, vFoot.x, vFoot.y - 3.5f, Vector(255 * esplinerenk.x, 255 * esplinerenk.y, 255 * esplinerenk.z), 0.6);
											}
										}

										if (Gladyo)
										{
											if (GladioTeam)
											{
												DrawLine(ScreenCenterX, ScreenCenterY + ScreenCenterY, vFoot.x, vFoot.y - 3.5f, Vector(255 * esplinerenkg.x, 255 * esplinerenkg.y, 255 * esplinerenkg.z), 0.6);
											}
										}
									}

									if (espdistance)
									{
										

										if (Zula)
										{
											if (ZulaTeam)
											{
												ImGui::GetOverlayDrawList()->AddText(ImVec2((vHead.x - 19.f) - (strlen(xdist) * 7 / 2), vHead.y + 29.f), ImColor(35, 255, 35), xdist);
											}
										}

										if (Gladyo)
										{
											if (GladioTeam)
											{
												ImGui::GetOverlayDrawList()->AddText(ImVec2((vHead.x - 19.f) - (strlen(xdist) * 7 / 2), vHead.y + 29.f), ImColor(35, 255, 35), xdist);
											}
										}
									}

									if (antiping) {
										ANetBase = (DWORD)GetModuleHandleA("ANet.dll");
										*(int*)(ANetBase + 0x2A4D4) = 0;
									}

									if (radar)
									{

										ImVec4 silverwhitee = ImVec4(236 / 255.0f, 236 / 255.0f, 236 / 255.0f, 200 / 255.0f);

										Vector silverwhitee_ = Vector(255 * silverwhitee.x, 255 * silverwhitee.y, 255 * silverwhitee.z);

										static ImVec2 radarPosition = ImVec2(pRadar.x, pRadar.y);  // Radarın başlangıç konumu

										if (ImGui::IsMouseDragging(0))  // Fare sol tuşu ile sürükleniyor mu kontrolü
										{
											ImVec2 delta = ImGui::GetIO().MouseDelta;
											radarPosition.x += delta.x;
											radarPosition.y += delta.y;
										}

										pRadar.x = radarPosition.x;
										pRadar.y = radarPosition.y;

										if (radartype == 0)
										{
											ImGui::GetOverlayDrawList()->AddRect(ImVec2(pRadar.x, pRadar.y), ImVec2(pRadar.x + 270, pRadar.y + 270), ImGui::ColorConvertFloat4ToU32(ImVec4(255, 255, 255, 255)), 2);
											auto radar_posX = pRadar.x + 135;
											auto radar_posY = pRadar.y + 135;
											DrawLine(radar_posX, radar_posY, radar_posX, radar_posY + 135, silverwhitee_, 1);
											DrawLine(radar_posX, radar_posY, radar_posX, radar_posY - 135, silverwhitee_, 1);
											DrawLine(radar_posX, radar_posY, radar_posX + 135, radar_posY, silverwhitee_, 1);
											DrawLine(radar_posX, radar_posY, radar_posX - 135, radar_posY, silverwhitee_, 1);
											DrawCircleFilled(radar_posX + 0.50f, radar_posY, local_size, &DarkYellow, 50);
										}

										if (radartype == 1)
										{
											float radius = 135.0f;
											float radar_posX = pRadar.x + radius;
											float radar_posY = pRadar.y + radius;

											ImVec2 center(radar_posX, radar_posY);
											ImGui::GetOverlayDrawList()->AddCircle(center, radius, ImGui::ColorConvertFloat4ToU32(ImVec4(255, 255, 255, 255)), 32, 1.0f);

											DrawLine(radar_posX, radar_posY, radar_posX, radar_posY + radius, silverwhitee_, 1);
											DrawLine(radar_posX, radar_posY, radar_posX, radar_posY - radius, silverwhitee_, 1);
											DrawLine(radar_posX, radar_posY, radar_posX + radius, radar_posY, silverwhitee_, 1);
											DrawLine(radar_posX, radar_posY, radar_posX - radius, radar_posY, silverwhitee_, 1);
											DrawCircleFilled(radar_posX + 0.50f, radar_posY, local_size, &DarkYellow, 50);
										}

										if (Zula)
										{
											if (radarcolint == 0)
											{
												if (ZulaTeam)
												{
													DrawRadar(LocalPos, RootPos, &red);
												}
											}

											if (radarcolint == 1)
											{
												if (ZulaTeam)
												{
													DrawRadar(LocalPos, RootPos, &green);
												}
											}

											if (radarcolint == 2)
											{
												if (ZulaTeam)
												{
													DrawRadar(LocalPos, RootPos, &blue);
												}
											}
										}


										if (Gladyo)
										{
											if (radarcolint2 == 0)
											{
												if (GladioTeam)
												{
													DrawRadar(LocalPos, RootPos, &red);
												}
											}

											if (radarcolint2 == 1)
											{
												if (GladioTeam)
												{
													DrawRadar(LocalPos, RootPos, &green);
												}
											}

											if (radarcolint2 == 2)
											{
												if (GladioTeam)
												{
													DrawRadar(LocalPos, RootPos, &blue);
												}
											}
										}
									}

									if (espskeleton)
									{
										// برای هر کاراکتر یک ساختار مجزا
										BoneData bones;

										// استخوان‌ها را جداگانه می‌گیریم:
										vec_for_bone(&bones.Head, pent, (char*)"Bip01 Head");
										vec_for_bone(&bones.Spine2, pent, (char*)"Bip01 Spine2");
										vec_for_bone(&bones.Spine, pent, (char*)"Bip01 Spine");
										vec_for_bone(&bones.Pelvis, pent, (char*)"Bip01 Pelvis");

										vec_for_bone(&bones.L_UpArm, pent, (char*)"Bip01 L UpperArm");
										vec_for_bone(&bones.L_ForeArm, pent, (char*)"Bip01 L Forearm");
										vec_for_bone(&bones.L_Hand, pent, (char*)"Bip01 L Hand");
										vec_for_bone(&bones.R_UpArm, pent, (char*)"Bip01 R UpperArm");
										vec_for_bone(&bones.R_ForeArm, pent, (char*)"Bip01 R Forearm");
										vec_for_bone(&bones.R_Hand, pent, (char*)"Bip01 R Hand");

										vec_for_bone(&bones.L_Thigh, pent, (char*)"Bip01 L Thigh");
										vec_for_bone(&bones.L_Calf, pent, (char*)"Bip01 L Calf");
										vec_for_bone(&bones.L_Foot, pent, (char*)"Bip01 L Foot");
										vec_for_bone(&bones.R_Thigh, pent, (char*)"Bip01 R Thigh");
										vec_for_bone(&bones.R_Calf, pent, (char*)"Bip01 R Calf");
										vec_for_bone(&bones.R_Foot, pent, (char*)"Bip01 R Foot");

										// حالا این استخوان‌ها را تبدیل به مختصات صفحه می‌کنیم
										VECTOR vHead = SkeletonScreen(bones.Head);
										VECTOR vSpine2 = SkeletonScreen(bones.Spine2);
										VECTOR vSpine = SkeletonScreen(bones.Spine);
										VECTOR vPelvis = SkeletonScreen(bones.Pelvis);

										VECTOR vL_UpArm = SkeletonScreen(bones.L_UpArm);
										VECTOR vL_ForeArm = SkeletonScreen(bones.L_ForeArm);
										VECTOR vL_Hand = SkeletonScreen(bones.L_Hand);
										VECTOR vR_UpArm = SkeletonScreen(bones.R_UpArm);
										VECTOR vR_ForeArm = SkeletonScreen(bones.R_ForeArm);
										VECTOR vR_Hand = SkeletonScreen(bones.R_Hand);

										VECTOR vL_Thigh = SkeletonScreen(bones.L_Thigh);
										VECTOR vL_Calf = SkeletonScreen(bones.L_Calf);
										VECTOR vL_Foot = SkeletonScreen(bones.L_Foot);
										VECTOR vR_Thigh = SkeletonScreen(bones.R_Thigh);
										VECTOR vR_Calf = SkeletonScreen(bones.R_Calf);
										VECTOR vR_Foot = SkeletonScreen(bones.R_Foot);

										// حالا بر اساس تیم رنگ مناسب رسم کنیم:
										if (Zula && ZulaTeam)
										{
											// Head -> Spine2 -> Spine -> Pelvis
											DrawLine(vHead.x, vHead.y, vSpine2.x, vSpine2.y, Vector(255 * skeletonrenk.x, 255 * skeletonrenk.y, 255 * skeletonrenk.z), 1.4f);
											DrawLine(vSpine2.x, vSpine2.y, vSpine.x, vSpine.y, Vector(255 * skeletonrenk.x, 255 * skeletonrenk.y, 255 * skeletonrenk.z), 1.4f);
											DrawLine(vSpine.x, vSpine.y, vPelvis.x, vPelvis.y, Vector(255 * skeletonrenk.x, 255 * skeletonrenk.y, 255 * skeletonrenk.z), 1.4f);

											// دست چپ
											DrawLine(vSpine2.x, vSpine2.y, vL_UpArm.x, vL_UpArm.y, Vector(255 * skeletonrenk.x, 255 * skeletonrenk.y, 255 * skeletonrenk.z), 1.4f);
											DrawLine(vL_UpArm.x, vL_UpArm.y, vL_ForeArm.x, vL_ForeArm.y, Vector(255 * skeletonrenk.x, 255 * skeletonrenk.y, 255 * skeletonrenk.z), 1.4f);
											DrawLine(vL_ForeArm.x, vL_ForeArm.y, vL_Hand.x, vL_Hand.y, Vector(255 * skeletonrenk.x, 255 * skeletonrenk.y, 255 * skeletonrenk.z), 1.4f);

											// دست راست
											DrawLine(vSpine2.x, vSpine2.y, vR_UpArm.x, vR_UpArm.y, Vector(255 * skeletonrenk.x, 255 * skeletonrenk.y, 255 * skeletonrenk.z), 1.4f);
											DrawLine(vR_UpArm.x, vR_UpArm.y, vR_ForeArm.x, vR_ForeArm.y, Vector(255 * skeletonrenk.x, 255 * skeletonrenk.y, 255 * skeletonrenk.z), 1.4f);
											DrawLine(vR_ForeArm.x, vR_ForeArm.y, vR_Hand.x, vR_Hand.y, Vector(255 * skeletonrenk.x, 255 * skeletonrenk.y, 255 * skeletonrenk.z), 1.4f);

											// پای چپ
											DrawLine(vPelvis.x, vPelvis.y, vL_Thigh.x, vL_Thigh.y, Vector(255 * skeletonrenk.x, 255 * skeletonrenk.y, 255 * skeletonrenk.z), 1.4f);
											DrawLine(vL_Thigh.x, vL_Thigh.y, vL_Calf.x, vL_Calf.y, Vector(255 * skeletonrenk.x, 255 * skeletonrenk.y, 255 * skeletonrenk.z), 1.4f);
											DrawLine(vL_Calf.x, vL_Calf.y, vL_Foot.x, vL_Foot.y, Vector(255 * skeletonrenk.x, 255 * skeletonrenk.y, 255 * skeletonrenk.z), 1.4f);

											// پای راست
											DrawLine(vPelvis.x, vPelvis.y, vR_Thigh.x, vR_Thigh.y, Vector(255 * skeletonrenk.x, 255 * skeletonrenk.y, 255 * skeletonrenk.z), 1.4f);
											DrawLine(vR_Thigh.x, vR_Thigh.y, vR_Calf.x, vR_Calf.y, Vector(255 * skeletonrenk.x, 255 * skeletonrenk.y, 255 * skeletonrenk.z), 1.4f);
											DrawLine(vR_Calf.x, vR_Calf.y, vR_Foot.x, vR_Foot.y, Vector(255 * skeletonrenk.x, 255 * skeletonrenk.y, 255 * skeletonrenk.z), 1.4f);
										}
										else if (Gladyo && GladioTeam)
										{
											// کد مشابه برای تیم گلادیو با رنگ skeletonrenkg
											DrawLine(vHead.x, vHead.y, vSpine2.x, vSpine2.y, Vector(255 * skeletonrenkg.x, 255 * skeletonrenkg.y, 255 * skeletonrenkg.z), 1.4f);
											DrawLine(vSpine2.x, vSpine2.y, vSpine.x, vSpine.y, Vector(255 * skeletonrenkg.x, 255 * skeletonrenkg.y, 255 * skeletonrenkg.z), 1.4f);
											DrawLine(vSpine.x, vSpine.y, vPelvis.x, vPelvis.y, Vector(255 * skeletonrenkg.x, 255 * skeletonrenkg.y, 255 * skeletonrenkg.z), 1.4f);

											DrawLine(vSpine2.x, vSpine2.y, vL_UpArm.x, vL_UpArm.y, Vector(255 * skeletonrenkg.x, 255 * skeletonrenkg.y, 255 * skeletonrenkg.z), 1.4f);
											DrawLine(vL_UpArm.x, vL_UpArm.y, vL_ForeArm.x, vL_ForeArm.y, Vector(255 * skeletonrenkg.x, 255 * skeletonrenkg.y, 255 * skeletonrenkg.z), 1.4f);
											DrawLine(vL_ForeArm.x, vL_ForeArm.y, vL_Hand.x, vL_Hand.y, Vector(255 * skeletonrenkg.x, 255 * skeletonrenkg.y, 255 * skeletonrenkg.z), 1.4f);

											DrawLine(vSpine2.x, vSpine2.y, vR_UpArm.x, vR_UpArm.y, Vector(255 * skeletonrenkg.x, 255 * skeletonrenkg.y, 255 * skeletonrenkg.z), 1.4f);
											DrawLine(vR_UpArm.x, vR_UpArm.y, vR_ForeArm.x, vR_ForeArm.y, Vector(255 * skeletonrenkg.x, 255 * skeletonrenkg.y, 255 * skeletonrenkg.z), 1.4f);
											DrawLine(vR_ForeArm.x, vR_ForeArm.y, vR_Hand.x, vR_Hand.y, Vector(255 * skeletonrenkg.x, 255 * skeletonrenkg.y, 255 * skeletonrenkg.z), 1.4f);

											DrawLine(vPelvis.x, vPelvis.y, vL_Thigh.x, vL_Thigh.y, Vector(255 * skeletonrenkg.x, 255 * skeletonrenkg.y, 255 * skeletonrenkg.z), 1.4f);
											DrawLine(vL_Thigh.x, vL_Thigh.y, vL_Calf.x, vL_Calf.y, Vector(255 * skeletonrenkg.x, 255 * skeletonrenkg.y, 255 * skeletonrenkg.z), 1.4f);
											DrawLine(vL_Calf.x, vL_Calf.y, vL_Foot.x, vL_Foot.y, Vector(255 * skeletonrenkg.x, 255 * skeletonrenkg.y, 255 * skeletonrenkg.z), 1.4f);

											DrawLine(vPelvis.x, vPelvis.y, vR_Thigh.x, vR_Thigh.y, Vector(255 * skeletonrenkg.x, 255 * skeletonrenkg.y, 255 * skeletonrenkg.z), 1.4f);
											DrawLine(vR_Thigh.x, vR_Thigh.y, vR_Calf.x, vR_Calf.y, Vector(255 * skeletonrenkg.x, 255 * skeletonrenkg.y, 255 * skeletonrenkg.z), 1.4f);
											DrawLine(vR_Calf.x, vR_Calf.y, vR_Foot.x, vR_Foot.y, Vector(255 * skeletonrenkg.x, 255 * skeletonrenkg.y, 255 * skeletonrenkg.z), 1.4f);
										}
									}

									if (EspAntenna)
									{
										// اگر آنتن فعال است، برای تیم زولا و گلادیو رسم کند
										if (Zula && ZulaTeam)
										{
											// 1) گرفتن استخوان سر
											VECTOR bHead = { 0 };
											vec_for_bone(&bHead, pent, (char*)"Bip01 Head");

											// 2) مختصات دو بعدی سر
											VECTOR vHead = SkeletonScreen(bHead);
											if (vHead.x != 0.f || vHead.y != 0.f) // اگر معتبر است
											{
												// 3) نقطه‌ای بالای سر (مثلا 100 واحد بالاتر)
												VECTOR bSky = { bHead.x, bHead.y, bHead.z + _VAR(10000.f) };
												VECTOR vSky = SkeletonScreen(bSky);
												if (vSky.x != 0.f || vSky.y != 0.f)
												{
													// 4) رسم خط از سر تا نقطه بالاتر (آسمان)
													DrawLine(vHead.x, vHead.y,
														vSky.x, vSky.y,
														Vector(255 * esprenk.x, 255 * esprenk.y, 255 * esprenk.z),
														1.2f); // ضخامت خط
												}
											}
										}
										else if (Gladyo && GladioTeam)
										{
											// همان کار برای گلادیو
											VECTOR bHead = { 0 };
											vec_for_bone(&bHead, pent, (char*)"Bip01 Head");

											VECTOR vHead = SkeletonScreen(bHead);
											if (vHead.x != 0.f || vHead.y != 0.f)
											{
												VECTOR bSky = { bHead.x, bHead.y, bHead.z + _VAR(10000.f) };
												VECTOR vSky = SkeletonScreen(bSky);
												if (vSky.x != 0.f || vSky.y != 0.f)
												{
													DrawLine(vHead.x, vHead.y,
														vSky.x, vSky.y,
														Vector(255 * esprenkg.x, 255 * esprenkg.y, 255 * esprenkg.z),
														1.2f);
												}
											}
										}
									}

									if (lookdirection)
									{
										Vector view_angle = ViewAngles(pent);
										VECTOR foot = SkeletonScreen(bL_Foot);
										VECTOR head = SkeletonScreen(bHead);
										float boxwheightorg = foot.y - head.y;
										float boxwidthtorg = boxwheightorg / 2.4f;

										if (Zula)
										{
											if (ZulaTeam)
											{
												Vector test2, headpos;

												headpos.x = bHead.x * 0.0009765625;
												headpos.y = bHead.y * 0.0009765625;
												headpos.z = bHead.z * 0.0009765625;

												LApangrtn(view_angle, &test2);
												test2.x *= 120;
												test2.y *= 120;
												test2.z *= 120;

												Vector end = headpos + test2;
												Vector test1, test3;
												test1 = CreateScreen(headpos);
												test3 = CreateScreen(end);

												ImGui::GetOverlayDrawList()->AddLine(ImVec2(test1.x, test1.y), ImVec2(test3.x, test3.y), ImGui::GetColorU32({ 0.0f, 1.0f, 0.0f, 1.0f }), 1.f);
												ImGui::GetOverlayDrawList()->AddCircle(ImVec2(test3.x, test3.y), boxwidthtorg / 6, ImGui::GetColorU32({ 0.33f, 0.33f, 0.33f, 1.f }), 32, 2.f);
											}
										}

										if (Gladyo)
										{
											if (GladioTeam)
											{
												Vector test2, headpos;

												headpos.x = bHead.x * 0.0009765625;
												headpos.y = bHead.y * 0.0009765625;
												headpos.z = bHead.z * 0.0009765625;

												LApangrtn(view_angle, &test2);
												test2.x *= 120;
												test2.y *= 120;
												test2.z *= 120;

												Vector end = headpos + test2;
												Vector test1, test3;
												test1 = CreateScreen(headpos);
												test3 = CreateScreen(end);

												ImGui::GetOverlayDrawList()->AddLine(ImVec2(test1.x, test1.y), ImVec2(test3.x, test3.y), ImGui::GetColorU32({ 0.0f, 1.0f, 0.0f, 1.0f }), 1.f);
												ImGui::GetOverlayDrawList()->AddCircle(ImVec2(test3.x, test3.y), boxwidthtorg / 6, ImGui::GetColorU32({ 0.33f, 0.33f, 0.33f, 1.f }), 32, 2.f);
											}
										}
									}

									if (Aimbot == true && ShowMenu == false)
									{
										if (distanceLimitEnabled && distance > maxAimbotDistance)
											continue; // اگر بازیکن خارج از محدوده باشد، ادامه نده

										VECTOR SrcPos = { LocalPos.x, LocalPos.y, LocalPos.z }; // موقعیت بازیکن محلی
										VECTOR EnemyPos = { bHead.x, bHead.y, bHead.z }; // موقعیت بازیکن دشمن (روی سر دشمن)

										if (Zula)
										{
											if (ZulaTeam)
											{
												if (visiblecheck)
												{
													// اجرای trace ray برای چک کردن ویزبیلیتی
													int hit = c_trace(&SrcPos, &EnemyPos, IGNORE_ME | IGNORE_SPRITES);

													// بررسی کردن آیا trace ray برخورد با جسمی داشته است یا خیر
													if (hit == 0) // ۰ به معنی عدم برخورد یا قابل مشاهده بودن است
													{
														float z_offset = 0.0f;

														if (aimbone == 0) {
															// هدفگیری به روی سر
															Vector headpos = Vector(bHead.x, bHead.y, bHead.z);
															Vector screen;

															if (WorldToScreen(Vector((float)headpos.x, (float)headpos.z + 5.0f, (float)headpos.y), screen, TempMatrix))
															{
																ModelPlayer* aiment = new ModelPlayer;

																aiment->Player = screen;
																cPlayerManual.push_back(aiment);
															}

														}
														else if (aimbone == 1) {
															// هدفگیری به گردن
															z_offset = 13.0f; // اصلاح فاصله برای گردن

															EnemyPos.z += z_offset;

															Vector screen;
															if (WorldToScreen(Vector((float)EnemyPos.x, (float)EnemyPos.z, (float)EnemyPos.y), screen, TempMatrix))
															{
																ModelPlayer* aiment = new ModelPlayer;

																aiment->Player = screen;
																cPlayerManual.push_back(aiment);
															}
														}
														else if (aimbone == 2) {
															// هدفگیری به تنه
															z_offset = -21.0f; // اصلاح فاصله برای تنه

															EnemyPos.z += z_offset;

															Vector screen;
															if (WorldToScreen(Vector((float)EnemyPos.x, (float)EnemyPos.z, (float)EnemyPos.y), screen, TempMatrix))
															{
																ModelPlayer* aiment = new ModelPlayer;

																aiment->Player = screen;
																cPlayerManual.push_back(aiment);
															}
														}

													}
												}
												else
												{
													float z_offset = 0.0f;

													if (aimbone == 0) {
														Vector headpos = Vector(bHead.x * 0.0009765625, bHead.y * 0.0009765625, bHead.z * 0.0009765625);
														Vector screen;

														//float distance = LocalPos.DistTo(headpos) / 100.f;
														//Vector LocPos = LocalPos;
														//LocPos.z -= distance;
														//Vector vector_pos = CalcAngle(LocPos, headpos);
														//SetViewAngle(vector_pos);

														if (WorldToScreen(Vector((float)headpos.x, (float)headpos.z + 5.0f, (float)headpos.y), screen, TempMatrix))
														{
															ModelPlayer* aiment = new ModelPlayer;

															aiment->Player = screen;

															cPlayerManual.push_back(aiment);
														}

													}
													else if (aimbone == 1) {
														z_offset = 13.0f;

														aimpos.z += z_offset;

														Vector screen;
														if (WorldToScreen(Vector((float)aimpos.x, (float)aimpos.z, (float)aimpos.y), screen, TempMatrix))
														{
															ModelPlayer* aiment = new ModelPlayer;

															aiment->Player = screen;

															cPlayerManual.push_back(aiment);
														}
													}
													else if (aimbone == 2) {
														z_offset = -21.0f;

														aimpos.z += z_offset;

														Vector screen;
														if (WorldToScreen(Vector((float)aimpos.x, (float)aimpos.z, (float)aimpos.y), screen, TempMatrix))
														{
															ModelPlayer* aiment = new ModelPlayer;

															aiment->Player = screen;

															cPlayerManual.push_back(aiment);
														}
													}
												}
											}
										}
										if (Gladyo)
										{
											if (GladioTeam)
											{
												if (visiblecheck)
												{
													var hit = c_trace(&SrcPos, &EnemyPos, IGNORE_ME | IGNORE_SPRITES); //not work maybe
													if ((hit * 0.0009765625) > 0) //var -> float or int for visiblecheck
													{

													}
													else
													{
														float z_offset = 0.0f;

														if (aimbone == 0) {
															Vector headpos = Vector(bHead.x * 0.0009765625, bHead.y * 0.0009765625, bHead.z * 0.0009765625);
															Vector screen;
															if (WorldToScreen(Vector((float)headpos.x, (float)headpos.z + 5.0f, (float)headpos.y), screen, TempMatrix))
															{
																ModelPlayer* aiment = new ModelPlayer;

																aiment->Player = screen;

																cPlayerManual.push_back(aiment);
															}

														}
														else if (aimbone == 1) {
															z_offset = 13.0f;

															aimpos.z += z_offset;

															Vector screen;
															if (WorldToScreen(Vector((float)aimpos.x, (float)aimpos.z, (float)aimpos.y), screen, TempMatrix))
															{
																ModelPlayer* aiment = new ModelPlayer;

																aiment->Player = screen;

																cPlayerManual.push_back(aiment);
															}
														}
														else if (aimbone == 2) {
															z_offset = -21.0f;

															aimpos.z += z_offset;

															Vector screen;
															if (WorldToScreen(Vector((float)aimpos.x, (float)aimpos.z, (float)aimpos.y), screen, TempMatrix))
															{
																ModelPlayer* aiment = new ModelPlayer;

																aiment->Player = screen;

																cPlayerManual.push_back(aiment);
															}
														}
													}
												}
												else
												{
													float z_offset = 0.0f;

													if (aimbone == 0) {
														Vector headpos = Vector(bHead.x * 0.0009765625, bHead.y * 0.0009765625, bHead.z * 0.0009765625);
														Vector screen;

														//float distance = LocalPos.DistTo(headpos) / 100.f;
														//Vector LocPos = LocalPos;
														//LocPos.z -= distance;
														//Vector vector_pos = CalcAngle(LocPos, headpos);
														//SetViewAngle(vector_pos);

														if (WorldToScreen(Vector((float)headpos.x, (float)headpos.z + 5.0f, (float)headpos.y), screen, TempMatrix))
														{
															ModelPlayer* aiment = new ModelPlayer;

															aiment->Player = screen;

															cPlayerManual.push_back(aiment);
														}

													}
													else if (aimbone == 1) {
														z_offset = 13.0f;

														aimpos.z += z_offset;

														Vector screen;
														if (WorldToScreen(Vector((float)aimpos.x, (float)aimpos.z, (float)aimpos.y), screen, TempMatrix))
														{
															ModelPlayer* aiment = new ModelPlayer;

															aiment->Player = screen;

															cPlayerManual.push_back(aiment);
														}
													}
													else if (aimbone == 2) {
														z_offset = -21.0f;

														aimpos.z += z_offset;

														Vector screen;
														if (WorldToScreen(Vector((float)aimpos.x, (float)aimpos.z, (float)aimpos.y), screen, TempMatrix))
														{
															ModelPlayer* aiment = new ModelPlayer;

															aiment->Player = screen;

															cPlayerManual.push_back(aiment);
														}
													}
												}

											}
										}
									}

								}
							}
						}
					}
				}
			}
		}
	}
}


// #117: آیا hook های ما (با منوی بسته) کاری برای انجام دارند؟ — دقیقاً فلگ‌هایی
// که داخل loop()/presentt خوانده می‌شوند. وقتی همه خاموش‌اند: صفر engine call
// (ent_next/vec_for_bone)، صفر ImGui، صفر perturb — فقط orig. کرش‌ها همیشه در
// همین حالتِ «فیچرها OFF» می‌آیند؛ در این حالت DLL باید نامرئی باشد.
static bool PresentWorkNeeded(void)
{
	return Aimbot || EspBox2D || espline || espdistance || espskeleton ||
		EspAntenna || lookdirection || radar || bombesp || nosmoke ||
		antiping || NameEspAktif || circlefov;
}

HRESULT APIENTRY presentt(IDirect3DDevice9* pDevice, const RECT* pSourceRect, const RECT* pDestRect, HWND hDestWindowOverride, const RGNDATA* pDirtyRegion)
{
	CheHookLog("Present", 5);
	// اگر Device معتبر نیست، عمل پیش‌فرض را انجام می‌دهیم
	if (pDevice == nullptr) return presento(pDevice, pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion);

	static bool create = false; // #117/#118: اعلان به بالای تابع رفت چون INSERT اول است
	// INSERT همیشه اول — قبل از هر early-return تا منو باز شود
	if (GetAsyncKeyState(VK_INSERT) & 1)
	{
		ShowMenu = !ShowMenu;
		create = false;  // جلوگیری از دوباره‌سازی منابع اضافی هنگام باز/بسته شدن منو
		SetPhase(ShowMenu ? "menu-open" : "menu-closed");
	}
	// #117 idle: منو بسته و هیچ فیچری روشن نیست → بی‌صدا از کنار برو
	if (!s_origMode && !ShowMenu && !PresentWorkNeeded()) {
		static bool s_idleLogged = false;
		if (!g_tidRender) g_tidRender = GetCurrentThreadId();
		if (!s_idleLogged) {
			s_idleLogged = true;
			LogMessage("presentt: IDLE fast-path active (menu closed, no features) - DLL invisible");
		}
		return presento(pDevice, pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion);
	}

	// یک بار Setup و خط ایجاد شود
	if (setup) {
		D3DXCreateLine(pDevice, &Line2);  // ایجاد خط (Line)
		setup = false;
	}

	// اولین فریم رندر از مسیر hook — ترد رندر را ثبت کن (برای گزارش کرش)
	if (!g_tidRender) {
		g_tidRender = GetCurrentThreadId();
		SetPhase("first-present");
	}

	// heartbeat لحظه‌ای: هر ۵ ثانیه زنده‌بودن + فاز جاری در لاگ
	static DWORD s_hb = 0;
	if (GetTickCount() - s_hb >= 5000) {
		s_hb = GetTickCount();
		char hb[192];
		snprintf(hb, sizeof(hb), "[hb] alive t=%ums phase=%s tid=%u", GetTickCount(), g_phase, (unsigned)GetCurrentThreadId());
		LogMessage(hb);
	}

	// مدیریت IMGUI
	if (!imguiStarted)
	{
		ImGui::CreateContext();
		ImGuiIO& io = ImGui::GetIO(); (void)io;
		io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // فعالسازی پشتیبانی از کیبورد

		D3DDEVICE_CREATION_PARAMETERS d3dcp;
		pDevice->GetCreationParameters(&d3dcp);
		game_hwnd = d3dcp.hFocusWindow;

		if (game_hwnd != NULL)
		{
			game_wndproc = (WNDPROC)SetWindowLongPtr(game_hwnd, GWLP_WNDPROC, (LONG_PTR)WndProc);
			ImGui_ImplWin32_Init(game_hwnd); // مقداردهی اولیه Win32
			ImGui_ImplDX9_Init(pDevice);     // مقداردهی اولیه IMGUI با DirectX 9
			io.ImeWindowHandle = game_hwnd;

			// اضافه کردن فونت
			ImFont* font = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 16);

			// افزودن فونت ایکون‌ها
			static const ImWchar icons_ranges[] = { ICON_MIN_FA, ICON_MAX_FA, 0 };
			ImFontConfig icons_config;
			icons_config.MergeMode = true;
			io.Fonts->AddFontFromMemoryCompressedTTF(FontAwesome_data, FontAwesome_size, 16.0f, &icons_config, icons_ranges);
			io.Fonts->Build();

			imguiStarted = true;
		}
	}

	// مدیریت مقداردهی منابع (تنها یکبار ایجاد شوند) — اعلان create بالای تابع است (#118)
	if (!create) {
		pDevice->GetViewport(&viewport);
		ScreenCenterX = viewport.Width / 2.0f;
		ScreenCenterY = viewport.Height / 2.0f;

		// ایجاد خط در صورت نبود آن
		if (Line1 == NULL)
			D3DXCreateLine(pDevice, &Line1);

		create = true;
	}

	// ایجاد فونت (تنها یکبار)
	if (g_pFont == NULL) {
		D3DXCreateFont(pDevice, 15, 0, FW_BOLD, 1, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
			ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "segoeui.ttf", &g_pFont);
	}

	// ایجاد خط (تنها یکبار)
	if (g_pLine == NULL) {
		D3DXCreateLine(pDevice, &g_pLine);
	}

	// ایجاد تکسچر ماوس کرسر (تنها یکبار)
	if (DrawCursor == NULL) {
		D3DXCreateTextureFromFileInMemory(pDevice, &MJCursor, sizeof(MJCursor), &DrawCursor);
	}

	// تنظیم نمایش کرسر موس IMGUI
	ImGui::GetIO().MouseDrawCursor = ShowMenu ? 1 : 0;

	// آماده کردن فریم ImGui
	ImGui_ImplDX9_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();

	if (ShowMenu)
	{
		RenderZ();
		pDevice->GetViewport(&viewPort);
		pDevice->GetViewport(&g_ViewPort);
		Tema();     // احتمالا برای نمایش تم خاصی
		InputHandler();
		if (HexSettings::Tab == 1) {
			ImGui::SetNextWindowSize(ImVec2(650, 400), ImGuiCond_Always);
		}
		if (HexSettings::Tab == 4) {
			ImGui::SetNextWindowSize(ImVec2(535, 450), ImGuiCond_Always);
		}
		if (HexSettings::Tab == 2) {
			ImGui::SetNextWindowSize(ImVec2(535, 430), ImGuiCond_Always);
		}
		else {
			ImGui::SetNextWindowSize(ImVec2(535, 380), ImGuiCond_Always);
		}


		if (ImGui::Begin("Fast Step", NULL, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus))
		{
			HmenuRender();  // رندر داخلی منوی شما
		}
		ImGui::End();
	}

	// رندر کردن FOV دایره و رادار
	pRadar.x = ScreenCenterX + 298;
	pRadar.y = ScreenCenterY - ScreenCenterY + 80;

	// رندر کردن اطلاعات ESP
	ImGui::Begin("##Background", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar);
	// #116: CHE2323AT_NOLOOP=1 → بدون engine call (ent_next/vec_for_bone) از
	// داخل hook Present — تنها فراخوانی موتورِ بدون gate در مسیر hook
	{
		static int s_noLoop = -1;
		if (s_noLoop < 0) {
			char nl[8] = { 0 };
			s_noLoop = (GetEnvironmentVariableA("CHE2323AT_NOLOOP", nl, sizeof(nl)) > 0 && nl[0] == '1') ? 1 : 0;
			if (s_noLoop) LogMessage("presentt: loop() SKIPPED by CHE2323AT_NOLOOP=1 (zero engine calls from Present hook)");
		}
		// #117: حتی با منوی باز — اگر هیچ فیچری روشن نیست، engine call نزن
		// #119: در حالت ORIGINAL مثل کد اولیه همیشه اجرا می‌شود
		if (!s_noLoop && (s_origMode || PresentWorkNeeded())) loop(); // اجرای حلقه اصلی برای رندر
	}
	auto draw = ImGui::GetOverlayDrawList();

	if (circlefov)
	{
		// رندر کردن دایره FOV برای قابلیت هدف‌گیری خودکار
		draw->AddCircle(ImVec2(ScreenCenterX, ScreenCenterY), aimfov * 2, ImGui::ColorConvertFloat4ToU32(circlecolor), 100, 1.0f);
	}
	ImGui::End();

	// اتمام و رندر فریم ImGui
	ImGui::EndFrame();
	ImGui::Render();

	if (NameEspAktif)
	{
		typedef PVOID(*nameVoid)();
		nameVoid esseknameactive = (nameVoid)engine_getscript((char*)"PNL_DrawPlayerNameAll");
		//int orgColorName = 0;
		//int sdFriend = (int)engine_getvar((char*)"PNT_friend_color", NULL);
		//ReadProcessMemory(GetCurrentProcess(), (LPVOID)(sdFriend), &orgColorName, sizeof(orgColorName), NULL);

		//uintptr_t ZulaOffsetName = (uintptr_t)engine_getvar((char*)"PNT_zula_color", NULL);
		//uintptr_t GladyoOffsetName = (uintptr_t)engine_getvar((char*)"PNT_gladio_color", NULL);

		//
		//uintptr_t mOffset = (uintptr_t)engine_getvar((char*)"mouse_cursor", NULL);
		//uintptr_t eOffset = (uintptr_t)engine_getvar((char*)"enable_mouse", NULL);
		//*(Vector*)(mOffset) = { 0.f,0.f,0.f };
		//*(int*)(eOffset) = 0;
		//0x069790

		//uintptr_t mOffset = (uintptr_t)engine_getvar((char*)"fog_color;", NULL);
		//*(int*)(mOffset) = 1;

		//uintptr_t mOffset = (uintptr_t)engine_getvar((char*)"mouse_ent", NULL);
		//*(Vector*)(mOffset + 0x3E8) = { 10.f,10.f,5.f };

		//uintptr_t mOffset = (uintptr_t)engine_getvar((char*)"camera", NULL);
		//

		//int ColName = (orgColorName)+24;
		//*(int*)(ZulaOffsetName) = (ColName);
		//*(int*)(GladyoOffsetName) = (ColName);
		esseknameactive();
	}

	// رندر فریم ImGui با استفاده از DirectX 9
	ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());

	// فراخوانی ارائه اصلی (Original Present)
	return presento(pDevice, pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion);
}
HRESULT APIENTRY drawindexed(IDirect3DDevice9* pDevice, D3DPRIMITIVETYPE Type, INT BaseVertexIndex, UINT MinVertexIndex, UINT NumVertices, UINT startIndex, UINT primCount)
{
	CheHookLog("DrawIndexedPrimitive", 4);
	static float rainbow;
	rainbow += 0.0001f;
	if (rainbow > 1.f) rainbow = 0.f;
	DWORD rainbowcolor = Color2::ToImColor(Color2::FromHSB(rainbow, 1.f, 1.f));

	//No Recoil
	if (NoRecoil > 0)
	{
		if (norecoilptr == 0) {

			if (CNoRecoil)
			{
				norecoilptr = 1;
			}
			else {
				CNoRecoil = ScanProc(Signature::NoRecoil, Signature::NoRecoilMask);
				if (CNoRecoil)
				{
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CNoRecoil), &NorecoilOFF, sizeof(NorecoilOFF), NULL);

					norecoilptr = 1;
				}
			}
		}
		if (norecoilptr == 1)
		{
			SafeSelfPatch(CNoRecoil, &ONAray, sizeof(ONAray));
			norecoilptr = 2;
		}

	}
	else {
		if (norecoilptr == 1 || norecoilptr == 2)
		{
			SafeSelfPatch(CNoRecoil, &NorecoilOFF, sizeof(NorecoilOFF)); //SpeedHack
			norecoilptr = 0;
		}
	}


	//No Spread
	if (NoSpread > 0)
	{
		if (nospreadptr == 0) {

			if (CNoSpread)
			{
				nospreadptr = 1;
			}
			else {
				CNoSpread = ScanProc(Signature::NoSpread, Signature::NoSpreadMask);
				if (CNoSpread)
				{
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CNoSpread), &NospreadOFF, sizeof(NospreadOFF), NULL);

					nospreadptr = 1;
				}
			}
		}
		if (nospreadptr == 1)
		{
			SafeSelfPatch(CNoSpread, &ONAray, sizeof(ONAray));
			nospreadptr = 2;
		}

	}
	else {
		if (nospreadptr == 1 || nospreadptr == 2)
		{
			SafeSelfPatch(CNoSpread, &NospreadOFF, sizeof(NospreadOFF));
			nospreadptr = 0;
		}
	}

	if (FastTrigger > 0)
	{
		// ---- نسخهٔ امن (فیکس کرش): اسکن یک‌بار در2s + تأیید12 بایت + پچ محافظت‌شده ----
		static bool ftTriedOnce = false;
		static bool ftMissingLogged = false;
		static DWORD ftRetryTick = 0;

		if (FastTriggerptr == 0) {
			if (CFastTrigger)
			{
				FastTriggerptr = 1;
			}
			else if (!ftTriedOnce || (GetTickCount() >= ftRetryTick))
			{
				ftTriedOnce = true;
				ftRetryTick = GetTickCount() + 2000; // حداکثر هر2s (ScanProc هم rate-limit دارد)
				CFastTrigger = ScanProc(Signature::FastTrigger, Signature::FastTriggerMask);
				if (CFastTrigger)
				{
					// تأیید12 بایت سیگنچر قبل از پچ (جلوگیری از پچ اشتباه بعد اپدیت بازی)
					BYTE cur[12] = { 0 };
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CFastTrigger), cur, sizeof(cur), NULL);
					bool sigOk = true;
					for (int bi = 0; bi < 12; bi++)
						if (cur[bi] != (BYTE)Signature::FastTrigger[bi]) { sigOk = false; break; }
					if (!sigOk)
					{
						LogMessage("FastTrigger: VERIFY failed at found address - NOT patching (game update?)");
						CFastTrigger = nullptr;
					}
					else
					{
						ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CFastTrigger), &FastTriggerOFF, sizeof(FastTriggerOFF), NULL);
						FastTriggerptr = 1;
						char ftMsg[128];
						snprintf(ftMsg, sizeof(ftMsg), "FastTrigger: signature OK @%p - patching6xNOP", (void*)CFastTrigger);
						LogMessage(ftMsg);
					}
				}
				else if (!ftMissingLogged)
				{
					LogMessage("FastTrigger: signature not found - retrying every2s (NO per-frame rescans)");
					ftMissingLogged = true;
				}
			}
		}
		if (FastTriggerptr == 1)
		{
			if (SafeSelfPatch(CFastTrigger, ONAray, sizeof(ONAray)))
			{
				FastTriggerptr = 2;
				LogMessage("FastTrigger: patched OK");
				SetPhase("ft-patched");
			}
			else
			{
				LogMessage("FastTrigger: patch WRITE failed (VirtualProtectEx/WriteProcessMemory)");
				FastTriggerptr = 2; // تلاش نکن هر فریم
			}
		}
	}
	else {
		if (FastTriggerptr == 1 || FastTriggerptr == 2)
		{
			if (CFastTrigger) SafeSelfPatch(CFastTrigger, FastTriggerOFF, sizeof(FastTriggerOFF));
			FastTriggerptr = 0;
		}
	}


	// ================= Spinbot (UC: nop 5 bytes at acknex.dll+0xAAC2 = E8 89 A8 16 00 -> 90 x5) =================
	static int spinptr = 0;
	static char* spinSite = nullptr;
	static BYTE spinOFF[5] = { 0 };
	static bool spinTried = false;
	static bool spinMissingLogged = false;
	static DWORD spinRetry = 0;

	if (Spinbot > 0)
	{
		if (spinptr == 0 && (!spinTried || GetTickCount() >= spinRetry))
		{
			spinTried = true;
			spinRetry = GetTickCount() + 2000;   // اسکن فقط هر 2 ثانیه، نه هر فریم
			char* site = nullptr;
			HMODULE ack = GetModuleHandleA("acknex.dll");
			if (ack)
			{
				BYTE expect[5] = { 0xE8, 0x89, 0xA8, 0x16, 0x00 };
				BYTE cur[5] = { 0 };
				ReadProcessMemory(GetCurrentProcess(), (BYTE*)ack + 0xAAC2, cur, 5, NULL);
				if (memcmp(cur, expect, 5) == 0)
					site = (char*)ack + 0xAAC2;   // آدرس ثابت نسخه فعلی
				if (!site)
				{
					// fallback: اسکن کل ماژول acknex برای همان5 بایت (آدرس در آپدیت‌ها جابه‌جا می‌شود)
					IMAGE_DOS_HEADER dos{};
					IMAGE_NT_HEADERS32 nt{};
					if (ReadProcessMemory(GetCurrentProcess(), ack, &dos, sizeof(dos), NULL) && dos.e_magic == IMAGE_DOS_SIGNATURE &&
						ReadProcessMemory(GetCurrentProcess(), (BYTE*)ack + dos.e_lfanew, &nt, sizeof(nt), NULL) && nt.Signature == IMAGE_NT_SIGNATURE)
					{
						site = Scan((char*)expect, (char*)"xxxxx", (char*)ack, nt.OptionalHeader.SizeOfImage);
					}
				}
			}
			if (site)
			{
				BYTE cur[5] = { 0 };
				ReadProcessMemory(GetCurrentProcess(), site, cur, 5, NULL);
				if (cur[0] == 0xE8)   // باید یک CALL باشد
				{
					memcpy(spinOFF, cur, 5);
					BYTE nop5[5] = { 0x90, 0x90, 0x90, 0x90, 0x90 };
					if (SafeSelfPatch(site, nop5, 5))
					{
						spinSite = site;
						spinptr = 1;
						char m[128];
						snprintf(m, sizeof(m), "Spinbot: NOP5 patched @%p", (void*)site);
						LogMessage(m);
						SetPhase("spinbot-patched");
					}
					else
					{
						LogMessage("Spinbot: write FAILED (VirtualProtectEx)");
					}
				}
				else
				{
					LogMessage("Spinbot: site verify failed (not a CALL) - NOT patching");
					spinptr = 2;
				}
			}
			else if (!spinMissingLogged)
			{
				LogMessage("Spinbot: signature not found in acknex.dll (game update?) - retry every 2s");
				spinMissingLogged = true;
			}
		}
	}
	else {
		if (spinptr == 1 && spinSite)
		{
			SafeSelfPatch(spinSite, spinOFF, 5);
			LogMessage("Spinbot: original CALL restored");
		}
		spinptr = 0;
		spinSite = nullptr;
		spinTried = false;
		spinMissingLogged = false;
	}

	if (BurstPistol > 0)
	{
		if (BurstPistolptr == 0) {

			if (CBurstPistol)
			{
				BurstPistolptr = 1;
			}
			else {
				CBurstPistol = ScanProc(Signature::BurstPistol, Signature::BurstPistolMask);
				if (CBurstPistol)
				{
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CBurstPistol), &BurstPistolOFF, sizeof(BurstPistolOFF), NULL);

					BurstPistolptr = 1;
				}
			}
		}
		if (BurstPistolptr == 1)
		{
			SafeSelfPatch(CBurstPistol, &ONAray, sizeof(ONAray));
			BurstPistolptr = 2;
		}

	}
	else {
		if (BurstPistolptr == 1 || BurstPistolptr == 2)
		{
			SafeSelfPatch(CBurstPistol, &BurstPistolOFF, sizeof(BurstPistolOFF));
			BurstPistolptr = 0;
		}
	}



	//Fast Weapon Switch
	if (FastWeaponSwitch > 0)
	{
		if (fastswptr == 0) {

			if (CFastWeapon)
			{
				fastswptr = 1;
			}
			else {
				CFastWeapon = ScanProc(Signature::FastWeaponSwitch, Signature::FastWeaponSwitchMask);
				if (CFastWeapon)
				{
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CFastWeapon), &FastWeaponOFF, sizeof(FastWeaponOFF), NULL);

					fastswptr = 1;
				}
			}
		}
		if (fastswptr == 1)
		{
			SafeSelfPatch(CFastWeapon, &ONAray, sizeof(ONAray));
			fastswptr = 2;
		}

	}
	else {
		if (fastswptr == 1 || fastswptr == 2)
		{
			SafeSelfPatch(CFastWeapon, &FastWeaponOFF, sizeof(FastWeaponOFF));
			fastswptr = 0;
		}
	}

	//Spammer
	if (Spammmm > 0)
	{
		if (spamptr == 0) {
			if (CSpam1)
			{
				spamptr = 1;
			}
			else {
				CSpam1 = ScanProc(Signature::Spammerqwe, Signature::SpammerqweMask);
				if (CSpam1)
				{
					CSpam2 = (DWORD)CSpam1 - 0x17A;
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CSpam1), &Spam1, sizeof(Spam1), NULL);
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CSpam2), &Spam2, sizeof(Spam2), NULL);
					spamptr = 1;
				}
			}
		}
		if (spamptr == 1)
		{
			// تغییر مقادیر اسپم به مقادیر جدید
			SafeSelfPatch(CSpam1, &NewSpamValue, sizeof(NewSpamValue));
			SafeSelfPatch((void*)CSpam2, &NewSpamValue, sizeof(NewSpamValue));   // CSpam2 از نوع DWORD است
			spamptr = 2;
		}
	}
	else {
		if (spamptr == 1 || spamptr == 2)
		{
			// بازگرداندن مقادیر اصلی اسپم
			SafeSelfPatch(CSpam1, &Spam1, sizeof(Spam1));
			SafeSelfPatch((void*)CSpam2, &Spam2, sizeof(Spam2));   // CSpam2 از نوع DWORD است
			spamptr = 0;
		}
	}

	if (AntiAFK)
	{
		if (afkptr == 0) {

			if (CAfk)
			{
				afkptr = 1;
			}
			else {
				CAfk = ScanProc(Signature::AntiAFK, Signature::AntiAFKMask);
				if (CAfk)
				{
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CAfk), &AfkOFF, sizeof(AfkOFF), NULL);

					afkptr = 1;
				}
			}
		}
		if (afkptr == 1)
		{
			SafeSelfPatch(CAfk, &ONAray, sizeof(ONAray));
			afkptr = 2;
		}

	}
	else
	{
		if (afkptr == 1 || afkptr == 2)
		{
			SafeSelfPatch(CAfk, &AfkOFF, sizeof(AfkOFF));
			afkptr = 0;
		}
	}
	//No Reload
	if (NoReload)
	{
		if (noreloadptr == 0) {

			if (CNoReload)
			{
				noreloadptr = 1;
			}
			else {
				CNoReload = ScanProc(Signature::NoReload, Signature::NoReloadMask);
				if (CNoReload)
				{
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CNoReload), &NoreloadOFF, sizeof(NoreloadOFF), NULL);

					noreloadptr = 1;
				}
			}
		}
		if (noreloadptr == 1)
		{
			SafeSelfPatch(CNoReload, &RapidSnip, sizeof(RapidSnip));
			noreloadptr = 2;
		}

	}
	else {
		if (noreloadptr == 1 || noreloadptr == 2)
		{
			SafeSelfPatch(CNoReload, &NoreloadOFF, sizeof(NoreloadOFF));
			noreloadptr = 0;
		}
	}
	if (FovChanger)
	{
		if (fovptr == 0) {

			if (CFov)
			{
				fovptr = 1;
			}
			else {
				CFov = ScanProc(Signature::Fov, Signature::FovMask);
				if (CFov)
				{
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CFov), &FovOFF, sizeof(FovOFF), NULL);

					fovptr = 1;
				}
			}
		}
		if (fovptr == 1)
		{
			SafeSelfPatch(CFov, &FovON, sizeof(FovON));
			fovptr = 2;
		}

	}
	else {
		if (fovptr == 1 || fovptr == 2)
		{
			SafeSelfPatch(CFov, &FovOFF, sizeof(FovOFF));
			fovptr = 0;
		}
	}

	if (Wallhack)  //up
	{

		if (NumVertices > tolerance)
		{
			if (Zula)
			{
				if (ZulaTeamMin)
				{
					float bias = 1000.0f;
					float bias_float = static_cast<float>(-bias);
					bias_float /= 2000;//10000.0f;
					pDevice->SetRenderState(D3DRS_DEPTHBIAS, *(DWORD*)&bias_float);
					draww(pDevice, Type, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex, primCount);
					pDevice->SetRenderState(D3DRS_DEPTHBIAS, 0);
				}
			}
			if (Gladyo)
			{
				if (GladyoTeamMin)
				{
					float bias = 1000.0f;
					float bias_float = static_cast<float>(-bias);
					bias_float /= 2000;//10000.0f;
					pDevice->SetRenderState(D3DRS_DEPTHBIAS, *(DWORD*)&bias_float);
					draww(pDevice, Type, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex, primCount);
					pDevice->SetRenderState(D3DRS_DEPTHBIAS, 0);
				}
			}
		}



	}
	return draww(pDevice, Type, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex, primCount);
}

#include <windows.h>

void CLeft(float dwx, float dwy) {

	INPUT Inputs[3] = { 0 };
	Inputs[0].type = INPUT_MOUSE;
	Inputs[0].mi.dx = (LONG)dwx; // desired X coordinate
	Inputs[0].mi.dy = (LONG)dwy; // desired Y coordinate
	Inputs[0].mi.dwFlags = MOUSEEVENTF_MOVE;
	SendInput(3, Inputs, sizeof(INPUT));
}




HRESULT APIENTRY endscenee(IDirect3DDevice9* pDevice)
{
	CheHookLog("EndScene", 6);
	if (cPlayerManual.size() != NULL && Aimbot == true && ShowMenu == false)
	{
		UINT BestTarget = -1;
		DOUBLE fClosestPos = 9999;
		float radiusx = aimfov * (ScreenCenterX / 190);
		float radiusy = aimfov * (ScreenCenterY / 190);
		for (size_t i = 0; i < cPlayerManual.size(); i += 1)
		{
			if (cPlayerManual[i] == nullptr)
				continue; // جلوگیری از کرش به دلیل اشاره‌گرهای null

			cPlayerManual[i]->CrossDist = GetDistance(cPlayerManual[i]->Player.x, cPlayerManual[i]->Player.y, ScreenCenterX, ScreenCenterY);
			if (cPlayerManual[i]->Player.x >= ScreenCenterX - radiusx &&
				cPlayerManual[i]->Player.x <= ScreenCenterX + radiusx &&
				cPlayerManual[i]->Player.y >= ScreenCenterY - radiusy &&
				cPlayerManual[i]->Player.y <= ScreenCenterY + radiusy)
			{
				if (cPlayerManual[i]->CrossDist < fClosestPos)
				{
					fClosestPos = cPlayerManual[i]->CrossDist;
					BestTarget = i;
				}
			}
		}
		//aimhhead mi arıoyrsun
		if (BestTarget != -1)
		{
			double DistX = (cPlayerManual[BestTarget]->Player.x - ScreenCenterX) / aimsmooth;
			double DistY = (cPlayerManual[BestTarget]->Player.y - ScreenCenterY) / aimsmooth;

			if (selectedItem == 0)
			{
				if (GetAsyncKeyState(VK_CONTROL) & 0x8000) {
					CLeft(DistX, DistY);
				}
			}

			if (selectedItem == 1)
			{
				if (GetAsyncKeyState(VK_CAPITAL) & 0x8000) {
					CLeft(DistX, DistY);
				}
			}

			if (selectedItem == 2)
			{
				if (GetAsyncKeyState(VK_SHIFT) & 0x8000) {
					CLeft(DistX, DistY);
				}
			}

			if (selectedItem == 3)
			{
				if (GetAsyncKeyState(VK_MENU) & 0x8000) {
					CLeft(DistX, DistY);
				}
			}

			if (selectedItem == 4)
			{
				if (GetAsyncKeyState(VK_LBUTTON) & 0x8000) {
					CLeft(DistX, DistY);
				}
			}

			if (selectedItem == 5)
			{
				if (GetAsyncKeyState(VK_RBUTTON) & 0x8000) {
					CLeft(DistX, DistY);
				}
			}
		}
		cPlayerManual.clear();
	}



	return endsceneo(pDevice);
}

// خودِ DLL — برای پیدا کردن پوشهٔ خودش (internal\ کنار kminject.exe)
static HMODULE g_selfMod = NULL;
// سیگنال‌های زنده (باید باز بمونن تا named event پابماند)
static HANDLE s_evAttach = NULL;
static HANDLE s_evHooks = NULL;

// تگ بصری روی عنوان پنجرهٔ بازی — CALLBACK ساده (نه lambda — convention اشتباه میشه)
static BOOL CALLBACK TagWindowTitle(HWND h, LPARAM lp) {
	DWORD pid = 0;
	GetWindowThreadProcessId(h, &pid);
	if (pid == (DWORD)lp && GetWindowTextLengthA(h) > 0) {
		char t[300] = { 0 };
		GetWindowTextA(h, t, sizeof(t));
		std::string ts(t);
		if (ts.find("[CHE]") == std::string::npos)
			SetWindowTextA(h, (ts + " [CHE]").c_str());
		return FALSE;
	}
	return TRUE;
}

static std::string SelfLogFile(const char* name) {
	if (!g_selfMod) return "";
	char mod[MAX_PATH] = { 0 };
	if (!GetModuleFileNameA(g_selfMod, mod, MAX_PATH)) return "";
	std::string m(mod);
	size_t pos = m.find_last_of('\\');
	if (pos == std::string::npos) return "";
	return m.substr(0, pos + 1) + name;
}

void LogMessage(const std::string& message) {
	std::string line = "[" + std::to_string(GetTickCount()) + "ms] " + message;

	//0) پوشهٔ خودِ بازی — بازی معمولاً به پوشهٔ خودش می‌نویسه (قابل‌نویس‌ترین جا)
	char exePath[MAX_PATH] = { 0 };
	if (GetModuleFileNameA(NULL, exePath, MAX_PATH)) {
		std::string e(exePath);
		size_t p = e.find_last_of('\\');
		if (p != std::string::npos) {
			std::ofstream gf(e.substr(0, p + 1) + "che2323at.log", std::ios_base::app);
			if (gf.is_open()) { gf << line << std::endl; gf.close(); return; }
		}
	}
	//1) کنار خود DLL — همان internal\kminject.log (با ایجکتور یکی)
	std::string self = SelfLogFile("kminject.log");
	if (!self.empty()) {
		std::ofstream f(self, std::ios_base::app);
		if (f.is_open()) { f << line << std::endl; f.close(); return; }
	}
	//2) %TEMP% اگه پوشهٔ پروژه برای بازی نوشتنی نبود
	char tempPath[MAX_PATH];
	DWORD n = GetTempPathA(MAX_PATH, tempPath);
	if (n && n < MAX_PATH) {
		std::ofstream tf(std::string(tempPath) + "kminject.log", std::ios_base::app);
		if (tf.is_open()) { tf << line << std::endl; tf.close(); return; }
	}
	//3) مسیر قدیمی
	std::ofstream logFile("C:\\Users\\Public\\che2323at.log", std::ios_base::app);
	if (logFile.is_open()) { logFile << line << std::endl; logFile.close(); }
}

// ---- SetPhase: ثبت لحظه‌ای فاز جاری (بدون تکرار خط) ----
void SetPhase(const char* p) {
	if (!p || !p[0]) return;
	if (strcmp(g_phase, p) == 0) return;
	strncpy_s(g_phase, p, _TRUNCATE);
	LogMessage(std::string("[phase] ") + p);
}

// first-call هر hook دقیقاً یک‌بار (id در include.h) — ۷ خط در لاگ نشان می‌دهد
// بازی قبل از کرش کدام hook را صدا زده است
static volatile LONG s_hookMask = 0;
// تعداد تردهای ثبت‌شده در تراکنش Detours (در GU ست می‌شود) — در گزارش کرش
// دیده می‌شود تا مشخص شود فیکس مسابقه فعال بوده یا نه
static volatile LONG g_detourThreads = 0;
// orig = آدرس تابع اصلی قبل از attach (باید بعد از commit با E9 یعنی jmp ما شروع
// شود — اگر نبود یعنی دیگری هم پچ زده، مثلاً BE)؛ tramp = بعد از attach (بایت‌های
// دزدیده‌شده). هر دو در لحظهٔ کرش دامپ می‌شوند تا سلامت زنجیره hook ثابت شود.
static PVOID g_origFn[7] = { 0 };
static PVOID g_trampFn[7] = { 0 };
static const char* kHookNm[7] = {
	"SetStreamSource", "SetVertexDeclaration", "SetVertexShader",
	"DrawIndexedPrimitive", "Present", "Reset", "EndScene" };
void CheHookLog(const char* name, int id) {
	if (id < 0 || id > 31) return;
	LONG bit = 1L << id;
	if (InterlockedOr((volatile LONG*)&s_hookMask, bit) & bit) return;
	char b[128];
	snprintf(b, sizeof(b), "[hook] first-call: %s tid=%u", name, (unsigned)GetCurrentThreadId());
	LogMessage(b);
}

// ================= crash logger (VEH) =================
// AddVectoredExceptionHandler قبل از SEH خودِ بازی اجرا می‌شود → دلیل واقعی
// کرش را لحظه‌ای می‌نویسد (کد، آدرس، ماژول، ترد، فاز، استک) و بعد
// EXCEPTION_CONTINUE_SEARCH می‌دهد تا دیالوگ «Zula Hata Ayıklama» مثل قبل بیاید.
static volatile LONG g_crashN = 0;

struct MiniMod { DWORD base; DWORD size; char name[40]; };

// لیست ماژول‌ها از PEB (x86) — Toolhelp توسط BE بلوک می‌شود (GLE=5)، PEB walk نه
static int EnumMods(MiniMod* out, int max) {
	int n = 0;
	__try {
		BYTE* peb = (BYTE*)__readfsdword(0x30);       // FS:[0x30] = PEB
		BYTE* ldr = *(BYTE**)(peb + 0x0C);            // PEB->Ldr
		LIST_ENTRY* head = (LIST_ENTRY*)(ldr + 0x0C); // InLoadOrderModuleList
		for (LIST_ENTRY* e = head->Flink; e != head && n < max; e = e->Flink) {
			BYTE* en = (BYTE*)e;
			DWORD base = *(DWORD*)(en + 0x18);        // DllBase (x86)
			DWORD size = *(DWORD*)(en + 0x20);        // SizeOfImage
			USHORT len = *(USHORT*)(en + 0x2C);        // BaseDllName.Length
			WCHAR* wbuf = *(WCHAR**)(en + 0x30);      // BaseDllName.Buffer
			if (!base || !size || !wbuf || !len) continue;
			out[n].base = base;
			out[n].size = size;
			int ci = 0;
			for (int k = 0; k < len / 2 && ci < (int)sizeof(out[n].name) - 1; k++)
				out[n].name[ci++] = (char)(wbuf[k] < 128 ? wbuf[k] : '?');
			out[n].name[ci] = 0;
			n++;
		}
	}
	__except (1) { }
	return n;
}

static const char* ExcName(DWORD c) {
	switch (c) {
	case 0xC0000005: return "ACCESS_VIOLATION";
	case 0xC0000094: return "INT_DIVIDE_BY_ZERO";
	case 0xC0000095: return "INT_OVERFLOW";
	case 0xC00000FD: return "STACK_OVERFLOW";
	case 0xC000001D: return "ILLEGAL_INSTRUCTION";
	case 0xC0000025: return "NONCONTINUABLE_EXCEPTION";
	case 0xC0000026: return "INVALID_DISPOSITION";
	case 0xC0000409: return "FAIL_FAST";
	case 0xC0000374: return "HEAP_CORRUPTION";
	case 0xC0000008: return "INVALID_HANDLE";
	case 0xC0000135: return "DLL_NOT_FOUND";
	case 0xC0000142: return "DLL_INIT_FAILED";
	case 0x80000003: return "BREAKPOINT";
	case 0x80000004: return "SINGLE_STEP";
	default: return "OTHER";
	}
}

// تبدیل آدرس → ماژول+آفست: OUR-DLL (تصویر manual-mapped خودمان) / نام ماژول /
// ناحیهٔ ثبت‌نشده (heap/stack) — همین جواب «دی‌ال‌ال بود یا ویو یا بازی» است
static const char* ResolveAddr(DWORD a, char* buf, int n) {
	if (g_selfBase && a >= (DWORD)g_selfBase && a < (DWORD)g_selfBase + g_selfSize) {
		snprintf(buf, n, "OUR-DLL(d3dref9)+0x%lX", a - (DWORD)g_selfBase);
		return buf;
	}
	MiniMod mods[128];
	int c = EnumMods(mods, 128);
	for (int i = 0; i < c; i++) {
		if (a >= mods[i].base && a < mods[i].base + mods[i].size) {
			snprintf(buf, n, "%s+0x%lX", mods[i].name, a - mods[i].base);
			return buf;
		}
	}
	MEMORY_BASIC_INFORMATION mbi = {};
	if (VirtualQuery((void*)a, &mbi, sizeof(mbi)) && mbi.AllocationBase) {
		snprintf(buf, n, "unlisted-mem base=0x%lX prot=0x%lX", (DWORD)mbi.AllocationBase, mbi.Protect);
		return buf;
	}
	snprintf(buf, n, "no-mem");
	return buf;
}

// نوشتن هم در لاگ بازی (che2323at.log) و هم در crash_reason.txt کنار بازی
// (const char* — نه std::string تا تابعِ CrashVeh که __try دارد C2712 نگیرد)
static void CrashFileLine(const char* s) {
	LogMessage(s);
	char exePath[MAX_PATH] = { 0 };
	if (GetModuleFileNameA(NULL, exePath, MAX_PATH)) {
		std::string e(exePath);
		size_t p = e.find_last_of('\\');
		if (p != std::string::npos) {
			std::ofstream cf(e.substr(0, p + 1) + "crash_reason.txt", std::ios_base::app);
			if (cf.is_open()) { cf << s << std::endl; cf.close(); }
		}
	}
}

// هگز دامپ چند بایت از یک آدرس (RPM — حتی روی صفحهٔ reserved هم exception نمی‌دهد)
static void CrashHex(const char* tag, DWORD a, int n) {
	unsigned char b[72];
	if (n > 72) n = 72;
	SIZE_T got = 0;
	if (!ReadProcessMemory(GetCurrentProcess(), (void*)a, b, (SIZE_T)n, &got) || got == 0) {
		char m[112];
		snprintf(m, sizeof(m), "[CRASH] %s @0x%08lX: unreadable", tag, a);
		CrashFileLine(m);
		return;
	}
	char hex[240]; int p = 0;
	for (SIZE_T i = 0; i < got && p < (int)sizeof(hex) - 4; i++)
		p += snprintf(hex + p, sizeof(hex) - p, "%02X ", b[i]);
	char line[320];
	snprintf(line, sizeof(line), "[CRASH] %s @0x%08lX: %s", tag, a, hex);
	CrashFileLine(line);
}

// اطلاعات کامل حافظهٔ یک آدرس برای گزارش کرش (State/Type/Protect/اندازه)
static void CrashMemInfo(const char* tag, DWORD a, char* out, int n) {
	MEMORY_BASIC_INFORMATION mbi = {};
	if (VirtualQuery((void*)a, &mbi, sizeof(mbi)) && mbi.AllocationBase) {
		snprintf(out, n, "%s=0x%08lX base=0x%08lX st=0x%X ty=0x%X prot=0x%X size=0x%lX",
			tag, a, (DWORD)mbi.AllocationBase, (unsigned)mbi.State,
			(unsigned)mbi.Type, (unsigned)mbi.Protect, (unsigned long)mbi.RegionSize);
	} else {
		snprintf(out, n, "%s=0x%08lX MEM-FREE(unmapped)", tag, a);
	}
}

// لیست کامل ماژول‌ها در لحظهٔ کرش — آدرس خراب (مثل 0x7B8C0000) باید همین‌جا
// نسبت به ماژول‌های شناخته (d3d9/acknex/zula/…) قابل‌شناسایی شود
static void DumpModsAtCrash() {
	MiniMod mods[128];
	int c = EnumMods(mods, 128);
	char lb[200];
	snprintf(lb, sizeof(lb), "[CRASH] modules=%d", c);
	CrashFileLine(lb);
	for (int i = 0; i < c; i++) {
		snprintf(lb, sizeof(lb), "[CRASH] mod %-24s base=0x%08lX size=0x%lX",
			mods[i].name, mods[i].base, mods[i].size);
		CrashFileLine(lb);
	}
}

static LONG CALLBACK CrashVeh(EXCEPTION_POINTERS* ep) {
	if (!ep || !ep->ExceptionRecord) return EXCEPTION_CONTINUE_SEARCH;
	DWORD code = ep->ExceptionRecord->ExceptionCode;
	// breakpoint/step ابزار دیباگ را گزارش نکن
	if (code == 0x80000003 || code == 0x80000004) return EXCEPTION_CONTINUE_SEARCH;
	// سقف تعداد (در بازی‌ها first-chanceهای بی‌ضرر هم می‌آیند)
	if (InterlockedIncrement(&g_crashN) > 40) return EXCEPTION_CONTINUE_SEARCH;
	__try {
		EXCEPTION_RECORD* er = ep->ExceptionRecord;
		CONTEXT* ctx = ep->ContextRecord;
		DWORD tid = GetCurrentThreadId();
		const char* who = (tid == g_tidMatrix) ? "LoopMatrix-thread" :
			(tid == g_tidRender) ? "render-thread" :
			(tid == g_tidGU) ? "GU-thread" : "other-thread";
		// مرحله ۱ - خام و کامل: کد، op واقعی (0=READ 1=WRITE 8=FETCH/NX)، رجیسترها، ترد، فاز
		unsigned op = (er->NumberParameters >= 1) ? (unsigned)er->ExceptionInformation[0] : 99;
		DWORD fa = (er->NumberParameters >= 2) ? (DWORD)er->ExceptionInformation[1] : 0;
		DWORD eip = ctx ? (DWORD)ctx->Eip : (DWORD)er->ExceptionAddress;
		DWORD ebp = ctx ? (DWORD)ctx->Ebp : 0;
		DWORD esp = ctx ? (DWORD)ctx->Esp : 0;
		char line[640];
		snprintf(line, sizeof(line),
			"[CRASH] code=0x%08X(%s) op=%u(0=RD,1=WR,8=FETCH) params=%u EIP=0x%08lX EBP=0x%08lX ESP=0x%08lX",
			code, ExcName(code), op, (unsigned)er->NumberParameters, eip, ebp, esp);
		CrashFileLine(line);
		snprintf(line, sizeof(line), "[CRASH] thread=%s tid=%u phase=%s",
			who, (unsigned)tid, g_phase);
		CrashFileLine(line);
		// آیا فیکس مسابقه فعال بود + کدام hook ها قبل از کرش اجرا شده‌اند؟
		snprintf(line, sizeof(line),
			"[CRASH] detour-threads=%ld hookmask=0x%08lX (bit0..6=Reset,SS,VD,VS,DIP,Present,EndScene; SS/VD/VS removed #111 -> bits1-3 stay 0)",
			(long)g_detourThreads, (unsigned long)s_hookMask);
		CrashFileLine(line);
		// سلامت زنجیرهٔ هر hook: orig (اگر E9 نبود → دیگری هم پچ زده) + trampoline
		for (int hi = 0; hi < 7; hi++) {
			if (!g_origFn[hi]) continue;
			char ob[96] = { 0 }, tbs[96] = { 0 }, lb[260];
			ResolveAddr((DWORD)g_origFn[hi], ob, sizeof(ob));
			ResolveAddr((DWORD)g_trampFn[hi], tbs, sizeof(tbs));
			snprintf(lb, sizeof(lb), "[CRASH] hook#%d %s orig=%s tramp=%s",
				hi, kHookNm[hi], ob, tbs);
			CrashFileLine(lb);
			CrashHex("orig-bytes", (DWORD)g_origFn[hi], 16);
			CrashHex("tramp-bytes", (DWORD)g_trampFn[hi], 16);
		}
		// همهٔ رجیسترها — برای تشخیص call reg / اشاره‌گر مقصد خراب
		if (ctx) {
			snprintf(line, sizeof(line),
				"[CRASH] EAX=0x%08lX EBX=0x%08lX ECX=0x%08lX EDX=0x%08lX ESI=0x%08lX EDI=0x%08lX",
				(DWORD)ctx->Eax, (DWORD)ctx->Ebx, (DWORD)ctx->Ecx, (DWORD)ctx->Edx,
				(DWORD)ctx->Esi, (DWORD)ctx->Edi);
			CrashFileLine(line);
		}
		// بایت‌های محل فرود (EIP) — معمولاً ناخوانا (reserved) ولی اگر خوانا شد، زبالهٔ اجراشده است
		CrashHex("eip-bytes", eip, 16);
		// شیءِ [edi] که acknex از آن call ecx زد (کد caller: mov ecx,[edi+0x44]; call ecx)
		// — vptr و مقدار واقعی فیلد +0x44 (هدف call خراب) را نشان می‌دهد
		if (ctx) {
			DWORD ediv = (DWORD)ctx->Edi;
			CrashHex("obj@edi", ediv, 0x48); // تا فیلد +0x44 (هدف call) دیده شود
			DWORD vptr = 0, fptr = 0;
			if (ReadProcessMemory(GetCurrentProcess(), (void*)ediv, &vptr, 4, NULL) &&
				ReadProcessMemory(GetCurrentProcess(), (void*)(ediv + 0x44), &fptr, 4, NULL)) {
				char vb[80] = { 0 }, fb[80] = { 0 }, lb[300];
				ResolveAddr(vptr, vb, sizeof(vb));
				ResolveAddr(fptr, fb, sizeof(fb));
				snprintf(lb, sizeof(lb),
					"[CRASH] obj@edi vptr=0x%08lX %s fnptr+0x44=0x%08lX %s (call-ecx target)",
					vptr, vb, fptr, fb);
				CrashFileLine(lb);
				// جدول dispatch‌ای که شیء به آن اشاره می‌کند (در vptr) — اگر اشاره‌گرهای
				// داخلش به ناحیهٔ آزادشده ختم شوند یا الگوی ...8C5C داشته باشند، مکانیزم
				// خرابی مشخص می‌شود
				CrashHex("obj-dispatch", vptr, 48);
				// ناحیهٔ ECX (کاندیدای هدف call طبق decode کد caller) — اگر با EIP یکی بود
				// یعنی همان call مقصر است
				char m3[200] = { 0 }, l3[260];
				CrashMemInfo("ecx-mem", (DWORD)ctx->Ecx, m3, sizeof(m3));
				snprintf(l3, sizeof(l3), "[CRASH] %s", m3);
				CrashFileLine(l3);
				// slot دوم dispatch روی همین شیء — از decode caller-pre (v8):
				//   mov ebp,[abs-global]; ... mov eax,[edi+0x1E4]; call eax
				//   و مسیر دیگر: mov ecx,[edi+0x44]; call ecx
				// + همین decode ثابت کرد EBP در این تابع قاب نیست (مقدار global
				// است) ⇒ ebp-walk عمداً بی‌نتیجه است، نشانهٔ خرابی استک نیست
				DWORD cb2 = 0;
				if (ReadProcessMemory(GetCurrentProcess(), (void*)(ediv + 0x1E4), &cb2, 4, NULL)) {
					char c2b[80] = { 0 }, l4[300];
					ResolveAddr(cb2, c2b, sizeof(c2b));
					snprintf(l4, sizeof(l4),
						"[CRASH] fnptr+0x1E4=0x%08lX %s (call-eax target, 2nd dispatch slot)", cb2, c2b);
					CrashFileLine(l4);
					CrashHex("obj+1E4", ediv + 0x1E4, 16);
				}
			}
		}
		// مرحله ۲ - حافظه: خودِ آدرس خطا + مقصد نوشتن (State/Type/Protect/اندازه)
		char m1[200] = { 0 }, m2[200] = { 0 };
		CrashMemInfo("ip-mem", (DWORD)er->ExceptionAddress, m1, sizeof(m1));
		CrashMemInfo("fault-mem", fa, m2, sizeof(m2));
		char l2[460];
		snprintf(l2, sizeof(l2), "[CRASH] %s", m1); CrashFileLine(l2);
		snprintf(l2, sizeof(l2), "[CRASH] %s", m2); CrashFileLine(l2);
		// مرحله ۳ - ماژول‌ها — تا آدرس خراب نسبت به d3d9/acknex/zula قابل‌شناسایی شود
		DumpModsAtCrash();
		// مرحله ۴ - استک دستی EBP با ReadProcessMemory (بدون exception حتی وقتی استک خراب است)
		int si = 0;
		DWORD f = ebp;
		while (si < 20 && f >= 0x10000 && f < 0x7FFF0000) {
			DWORD prev = 0, ret = 0;
			if (!ReadProcessMemory(GetCurrentProcess(), (void*)f, &prev, 4, NULL)) break;
			if (!ReadProcessMemory(GetCurrentProcess(), (void*)(f + 4), &ret, 4, NULL)) break;
			char b[128] = { 0 }, lb[220];
			ResolveAddr(ret, b, sizeof(b));
			snprintf(lb, sizeof(lb), "[CRASH] stack#%d ret=0x%08lX %s", si, ret, b);
			CrashFileLine(lb);
			// بایت‌های محل فراخوانی در فریم اول (ret-8 تا ret+16) — نوع call را نشان می‌دهد
			if (si == 0) {
				CrashHex("caller-bytes", ret - 8, 24);
				// ۴۰ بایت قبلتر — برای شناسایی تابع acknex (ثابت‌ها/فراخوانی‌های اطراف)
				CrashHex("caller-pre", ret - 40, 40);
			}
			if (prev <= f) break;
			f = prev;
			si++;
		}
		if (si == 0) CrashFileLine("[CRASH] stack# ebp-walk EMPTY (stack maybe trashed)");
		void* frames[20];
		USHORT nf = CaptureStackBackTrace(0, 20, frames, NULL);
		char nb[96];
		snprintf(nb, sizeof(nb), "[CRASH] CaptureStackBackTrace nf=%u", (unsigned)nf);
		CrashFileLine(nb);
		for (USHORT i = 0; i < nf; i++) {
			char b[128] = { 0 }, lb[220];
			ResolveAddr((DWORD)frames[i], b, sizeof(b));
			snprintf(lb, sizeof(lb), "[CRASH] bt#%u %s", (unsigned)i, b);
			CrashFileLine(lb);
		}
		CrashFileLine("[CRASH] ---- end of crash report ----");
	}
	__except (1) {
		OutputDebugStringA("[CRASH] crash-logger inner failure\n");
	}
	// اجازه بده handler خودِ بازی (دیالوگ Zula Hata Ayıklama) هم اجرا شود
	return EXCEPTION_CONTINUE_SEARCH;
}

// جداگانه نگه داشته شده چون C2712: تابعِ دارای __try نباید هیچ شیء با
// destructor داشته باشد (حتی temporary ساخته‌شده از LogMessage → std::string)
static DWORD ReadImageSize(HMODULE self) {
	DWORD sz = 0;
	__try {
		IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)self;
		if (dos->e_magic == IMAGE_DOS_SIGNATURE) {
			IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)((BYTE*)self + dos->e_lfanew);
			if (nt->Signature == IMAGE_NT_SIGNATURE)
				sz = nt->OptionalHeader.SizeOfImage;
		}
	}
	__except (1) { }
	return sz;
}

void InstallCrashLogger(HMODULE self) {
	g_selfBase = self;
	g_selfSize = ReadImageSize(self);
	if (!g_selfSize) g_selfSize = 0x200000;
	// #119: حالت ORIGINAL — لاگر استثنا اصلاً نصب نشود
	if (s_origMode) {
		LogMessage("[crashlog] skipped - ORIGINAL mode (pre-additions method)");
		return;
	}
	// آزمایش #115 (درس #56): در کدِ «بی‌نقص» #56 هیچ VEH وجود نداشت —
	// با CHE2323AT_NOVEH=1 فقط interceptor استثنا خاموش می‌شود (لاگ فایلی
	// می‌ماند) تا A/B کنیم آیا خودِ VEH در مرگ بازی دخیل است
	{
		char noveh[8] = { 0 };
		if (GetEnvironmentVariableA("CHE2323AT_NOVEH", noveh, sizeof(noveh)) > 0 && noveh[0] == '1') {
			LogMessage("[crashlog] VEH DISABLED by CHE2323AT_NOVEH=1 (A/B: #56 had no logger)");
			return;
		}
	}
	AddVectoredExceptionHandler(1, CrashVeh);
	LogMessage("[crashlog] VEH installed: every exception -> log with phase/module/thread/stack");
}

// ---- علت کرش میدانی: مسابقهٔ Detours ----
// فقط ترد GU در تراکنش ثبت بود → ترد اصلی بازی هنگام Commit داخل تابع d3d9
// اجرا می‌شد → ۵ بایتِ پچ‌شده به‌صورت دستور پاره خوانده می‌شد → پرش وحشی →
// EIP در منطقهٔ خصوصی 48MB → نوشتن به 0x1 → ACCESS_VIOLATION.
// راه‌حل: همه تردهای فرایند را قبل از Attach در تراکنش ثبت کن (Detours خودش
// هنگام Commit آن‌ها را suspend، IP داخل ناحیهٔ پچ را به trampoline منتقل و resume می‌کند).
struct DetourThreads { HANDLE h[256]; int n; };

static void CloseDetourThreads(DetourThreads* d) {
	for (int i = 0; i < d->n; i++) { if (d->h[i]) CloseHandle(d->h[i]); d->h[i] = NULL; }
	d->n = 0;
}

static int DetourAddThread(DetourThreads* d, DWORD tid) {
	if (!tid || d->n >= 256) return 0;
	HANDLE th = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, tid);
	if (!th) return 0;
	if (DetourUpdateThread(th) == NO_ERROR) { d->h[d->n++] = th; return 1; }
	CloseHandle(th);
	return 0;
}

// fallback وقتی thread-snapshot بسته باشد: تردهای GUI (ترد اصلی بازی حتماً اینجاست)
static DetourThreads* g_dth = NULL;
static int g_dthN = 0;
static BOOL CALLBACK DetourEnumThreadProc(HWND hw, LPARAM lp) {
	(void)lp;
	DWORD tid = GetWindowThreadProcessId(hw, NULL);
	if (tid && tid != GetCurrentThreadId()) g_dthN += DetourAddThread(g_dth, tid);
	return TRUE;
}

// ثبت همه تردهای این فرایند به‌جز ترد جاری؛ تعداد ثبت‌شده را برمی‌گرداند
static int RegisterOtherThreads(DetourThreads* d) {
	DWORD myPid = GetCurrentProcessId(), myTid = GetCurrentThreadId();
	int n = 0;
	HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
	if (snap != INVALID_HANDLE_VALUE) {
		THREADENTRY32 te = { sizeof(te) };
		if (Thread32First(snap, &te)) {
			do {
				if (te.th32OwnerProcessID == myPid && te.th32ThreadID != myTid)
					n += DetourAddThread(d, te.th32ThreadID);
			} while (Thread32Next(snap, &te));
		}
		CloseHandle(snap);
	}
	if (n == 0) {
		g_dth = d; g_dthN = 0;
		EnumWindows(DetourEnumThreadProc, 0); // همهٔ پنجره‌های همین فرایند (2 آرگومان)
		n = g_dthN;
		g_dth = NULL;
	}
	return n;
}

static DWORD WINAPI MsgBoxThread(LPVOID); // تعریف بعد از GU — اعلام اولیه اینجا
DWORD WINAPI GU(LPVOID)
{
	// هیچ درخواست سروری/چک لایسنسی وجود ندارد — مستقیم شروع کن و ادامه بده.
	g_tidGU = GetCurrentThreadId();
	SetPhase("gu-start");
	LogMessage("GU: start (offline)");
	if (g_guInline) {
		// inline: بازی منتظر دستور ماست (پمپ متوقف است) — شرط واقعی همان
		// wait-d3d9 پایین است، نه10 ثانیه کور
		LogMessage("GU: inline - skipping 10s sleep (game window pump is blocked)");
	} else {
		Sleep(10000);
	}
	SetPhase("waiting-d3d9");
	LogMessage("GU: waiting for d3d9.dll...");
	{
		int waits = 0;
		while (!GetModuleHandleA("d3d9.dll")) {
			Sleep(200);
			if (++waits > 150) { // ~30 ثانیه
				LogMessage("GU: d3d9.dll NOT loaded in game after 30s - wrong graphics API?");
				MessageBoxA(NULL, "d3d9.dll not found in the game after 30s.\nGame may not use DirectX9.", "d3dref9", MB_OK | MB_ICONERROR);
				return 0;
			}
		}
	}
	LogMessage("GU: d3d9 loaded");
	SetPhase("d3d9-found");
	AckBase = (DWORD)GetModuleHandleA("acknex.dll");
	RefreshEngineFns();
	{
		int resolved = 0;
		if (engine_getscript) resolved++;
		if (engine_getvar) resolved++;
		if (vec_to_angle) resolved++;
		if (ent_next) resolved++;
		if (c_trace) resolved++;
		if (vec_for_ent) resolved++;
		if (vec_to_ent) resolved++;
		if (ent_file) resolved++;
		if (vec_diff) resolved++;
		if (vec_set) resolved++;
		char stage[128];
		wsprintfA(stage, "GU: acknex=%p engine_fns=%d/10", (void*)AckBase, resolved);
		LogMessage(stage);
	}
	std::thread(LoopMatrix).detach();
	LogMessage("GU: LoopMatrix thread started");
	IDirect3D9* d3d = Direct3DCreate9(D3D_SDK_VERSION);
	if (d3d == NULL)
	{
		LogMessage("GU: Direct3DCreate9 FAILED");
		MessageBoxA(NULL, "Direct3D Initialization Failed!", "Error", MB_OK | MB_ICONERROR);
		return 0;
	}
	D3DPRESENT_PARAMETERS d3dpp;
	ZeroMemory(&d3dpp, sizeof(d3dpp));
	d3dpp.Windowed = TRUE;
	d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
	d3dpp.hDeviceWindow = CreateWindowA("BUTTON", "Direct3D", WS_SYSMENU | WS_MINIMIZEBOX,
		CW_USEDEFAULT, CW_USEDEFAULT, 300, 300,
		NULL, NULL, Hand, NULL);
	d3dpp.BackBufferFormat = D3DFMT_UNKNOWN;

	IDirect3DDevice9* d3ddev = NULL;
	// NOWINDOWCHANGES: ساخت dummy device نباید وضعیت پنجره/نمایش بازیِ fullscreen را
	// تکان دهد — تغییر mode باعث device-lost بازی می‌شود (مسیر device-lost acknex
	// همان‌جایی است که در crash report ها call به pointer خراب می‌خورد)
	HRESULT result = d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, d3dpp.hDeviceWindow,
		D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_NOWINDOWCHANGES, &d3dpp, &d3ddev);
	if (result != D3D_OK || d3ddev == NULL)
	{
		LogMessage("GU: CreateDevice FAILED (dummy device)");
		MessageBoxA(NULL, "Failed to create D3D Device!", "Error", MB_OK | MB_ICONERROR);
		if (d3d) d3d->Release();
		DestroyWindow(d3dpp.hDeviceWindow);
		return 0;
	}
	LogMessage("GU: dummy device OK, attaching hooks...");
	SetPhase("hooks-attaching");
#if defined _M_X64
	DWORD64* dVtable = (DWORD64*)d3ddev;
	dVtable = (DWORD64*)dVtable[0];
#elif defined _M_IX86
	DWORD* dVtable = (DWORD*)d3ddev;
	dVtable = (DWORD*)dVtable[0];
#endif
	SetStreamSource_orig = (SetStreamSource)dVtable[100];
	SetVertexDeclaration_orig = (SetVertexDeclaration)dVtable[87];
	SetVertexShaderConstantF_orig = (SetVertexShaderConstantF)dVtable[94];
	SetVertexShader_orig = (SetVertexShader)dVtable[92];
	SetPixelShader_orig = (SetPixelShader)dVtable[107];
	draww = (DrawIndexedPrimitive)dVtable[82];
	DrawPrimitive_orig = (DrawPrimitive)dVtable[81];
	SetTexture_orig = (SetTexture)dVtable[65];
	presento = (Present)dVtable[17];
	endsceneo = (EndScene)dVtable[42];
	Reset_orig = (Reset)dVtable[16];
	// در مسیر inline فقط500ms (پمپ بازی بند نماند)؛ در مسیر تردِ جدا مثل #56:2s
	Sleep(g_guInline ? 500 : 2000);
	// #116: کلید A/B — CHE2323AT_NOHOOKS=1 → هیچ detourی زده نمی‌شود (فقط حضور
	// DLL + لاگر) تا مشخص شود کرش از hook هاست یا صِرف حضور DLL در پروسه
	char nohooks[8] = { 0 };
	const bool skipHooks = GetEnvironmentVariableA("CHE2323AT_NOHOOKS", nohooks, sizeof(nohooks)) > 0 && nohooks[0] == '1';
	if (skipHooks) LogMessage("GU: hooks SKIPPED by CHE2323AT_NOHOOKS=1 (DLL present, zero detours)");
	if (!skipHooks) {
	// گرفتن آدرس‌های اصلی قبل از attach (برای گزارش کرش)
	// #111: hook های SetStreamSource/SetVertexDeclaration/SetVertexShader حذف شدند —
	// state آن‌ها (Stride/decl/vShader) در هیچ‌جای پروژه خوانده نمی‌شد (dead) و کد
	// مرجعِ همین بازی (liva) با فقط۳ hook (Reset/Present/DIP) کار می‌کند؛ هرچه
	// detour کمتر، سطح حمله کمتر. ایندکس‌ها ثابت مانده (0..2 خالی = حذف‌شده).
	g_origFn[3] = (PVOID)draww;
	g_origFn[4] = (PVOID)presento;
	g_origFn[5] = (PVOID)Reset_orig;
	g_origFn[6] = (PVOID)endsceneo;
	if (DetourTransactionBegin() != NO_ERROR) {
		LogMessage("GU: DetourTransactionBegin FAILED");
		MessageBoxA(NULL, "Failed to begin detour transaction", "Error", MB_OK | MB_ICONERROR);
		d3ddev->Release();
		d3d->Release();
		DestroyWindow(d3dpp.hDeviceWindow);
		return 0;
	}
	DetourUpdateThread(GetCurrentThread());
	DetourThreads dth = { };
	int nthr = 0;
	// #119: حالت ORIGINAL — بدون RegisterOtherThreads (کد اولیه فقط ترد جاری را ثبت می‌کرد)
	if (!s_origMode) {
		// (ثبت همه تردهای دیگر — بدون این مسابقهٔ پاره‌شدن دستور وجود دارد؛ علت کرش میدانی)
		nthr = RegisterOtherThreads(&dth);
		g_detourThreads = nthr;
		char tb[144];
		snprintf(tb, sizeof(tb), "GU: detour transaction registered %d extra thread(s) (race fix)", nthr);
		LogMessage(tb);
	}
	// #120: روش پک —7 hook: SS/VD/VS فقط state را capture می‌کنند (Stride/decl/vShader)
	if (s_origMode) {
		if (DetourAttach(&(LPVOID&)SetStreamSource_orig, (PBYTE)SetStreamSource_hook) != NO_ERROR) {
			LogMessage("GU: hook FAILED SetStreamSource");
			DetourTransactionAbort();
		}
		if (DetourAttach(&(LPVOID&)SetVertexDeclaration_orig, (PBYTE)SetVertexDeclaration_hook) != NO_ERROR) {
			LogMessage("GU: hook FAILED SetVertexDeclaration");
			DetourTransactionAbort();
		}
		if (DetourAttach(&(LPVOID&)SetVertexShader_orig, (PBYTE)SetVertexShader_hook) != NO_ERROR) {
			LogMessage("GU: hook FAILED SetVertexShader");
			DetourTransactionAbort();
		}
	}
	if (DetourAttach(&(LPVOID&)draww, (PBYTE)drawindexed) != NO_ERROR) {
		LogMessage("GU: hook FAILED DrawIndexedPrimitive");
		DetourTransactionAbort();
	}
	if (DetourAttach(&(LPVOID&)presento, (PBYTE)presentt) != NO_ERROR) {
		LogMessage("GU: hook FAILED Present");
		DetourTransactionAbort();
	}
	if (DetourAttach(&(LPVOID&)Reset_orig, (PBYTE)Reset_hook) != NO_ERROR) {
		LogMessage("GU: hook FAILED Reset");
		DetourTransactionAbort();
	}
	if (DetourAttach(&(LPVOID&)endsceneo, (PBYTE)endscenee) != NO_ERROR) {
		LogMessage("GU: hook FAILED EndScene");
		DetourTransactionAbort();
	}
	int drc = DetourTransactionCommit();
	CloseDetourThreads(&dth); // بعد از commit — چه موفق چه ناموفق (handleها تا انتها لازم بودند)
	if (drc != NO_ERROR) {
		LogMessage("GU: DetourTransactionCommit FAILED");
		MessageBoxA(NULL, "GU FAILED: DetourTransactionCommit failed\nsee %TEMP%\\che2323at.log", "d3dref9", MB_OK | MB_ICONERROR);
		d3ddev->Release();
		d3d->Release();
		DestroyWindow(d3dpp.hDeviceWindow);
		return 0;
	}
	// موفق — متغیرها حالا به trampoline اشاره می‌کنند
	// g_trampFn[0..2] عمداً خالی می‌مانند (hook های SS/VD/VS حذف — #111)
	g_trampFn[3] = (PVOID)draww;
	g_trampFn[4] = (PVOID)presento;
	g_trampFn[5] = (PVOID)Reset_orig;
	g_trampFn[6] = (PVOID)endsceneo;
	// بایت‌های orig بلافاصله بعد از attach (قبل از اجرای بازی) — اگر همین‌جا CC CC
	// در بازهٔ 5-6 باشد کار Detours است؛ اگر E9+بایت اصلی بود و موقع کرش CC CC شد
	// یعنی دیگری (BE؟) در حین اجرا پچ زده
	for (int hi = 0; hi < 7; hi++) {
		if (!g_origFn[hi]) continue;
		BYTE pb[8] = { 0 };
		char mb[160];
		if (ReadProcessMemory(GetCurrentProcess(), g_origFn[hi], pb, 8, NULL)) {
			snprintf(mb, sizeof(mb),
				"GU: orig#%d %s post-attach: %02X %02X %02X %02X %02X %02X %02X %02X",
				hi, kHookNm[hi], pb[0], pb[1], pb[2], pb[3], pb[4], pb[5], pb[6], pb[7]);
			LogMessage(mb);
		}
	}
	} // پایان if (!skipHooks)
	if (!skipHooks) LogMessage("GU: hooks attached OK - menu key: INSERT");
	SetPhase(skipHooks ? "hooks-skipped" : "hooks-OK");
	// سیگنال زندهٔ فاز۲ (فقط فایل نیست — بدون فایل هم فهمیده می‌شه)
	s_evHooks = CreateEventA(NULL, TRUE, FALSE, "Local\\che_dll_hooks");
	if (s_evHooks) SetEvent(s_evHooks);
	// تگ بصری روی عنوان پنجرهٔ بازی — اگه دیدی یعنی کد DLL داره اجرا می‌شه
	EnumWindows(TagWindowTitle, (LPARAM)GetCurrentProcessId());
	// آزادسازی dummy device قبل از messagebox — تا زمانی که کاربر OK می‌زند هیچ
	// device D3D اضافه‌ای زنده نماند (device زندهٔ همزمان با بازی = برهم‌زدن state)
	d3ddev->Release();
	d3d->Release();
	DestroyWindow(d3dpp.hDeviceWindow);
	d3ddev = NULL;
	SetPhase("msgbox");
	// messagebox روی تردِ جدا — فقط UI است (D3D تمام شده و device آزاد شده)؛
	// با اجرای هم‌ترازِ GU روی ترد بازی، اینجا نباید ترد بازی را نگه داریم
	// (در مسیر NOHOOKS پیام «attached OK» دروغ است — ارسال نمی‌شود)
	if (!skipHooks) CreateThread(NULL, 0, MsgBoxThread, NULL, 0, NULL);

	return 1;
}


// پیدا کردن پنجرهٔ همین پروسه (برای تشخیص تردِ بازی)
static BOOL CALLBACK FindGameWndProc(HWND h, LPARAM l) {
	DWORD pid = 0;
	GetWindowThreadProcessId(h, &pid);
	if (pid == GetCurrentProcessId() && IsWindowVisible(h)) {
		*(HWND*)l = h;
		return FALSE;
	}
	return TRUE;
}
// فقط UI — بعد از اتمام کار D3D، روی هر تردی بی‌خطر است
static DWORD WINAPI MsgBoxThread(LPVOID) {
	MessageBoxA(NULL, "Hooks attached OK - press INSERT in-game", "d3dref9", MB_OK | MB_ICONINFORMATION);
	return 0;
}

// مثل قبل — DllMain باید extern "C" dllexport بماند (جایگزینی در #110 اشتباه
// بین این خط و DllMain نشسته بود → C2201)
extern "C" __declspec(dllexport)
BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
	switch (ul_reason_for_call) {
	case DLL_PROCESS_ATTACH: { // آکولاد — تعریف gwnd/wndTid نباید از case بعدی رد شود (C2360)
		g_selfMod = hModule;
		// #120: پیش‌فرض = روشِ پک (Che2323at مرجع)؛ با CHE2323AT_ORIGINAL=0 مدرن می‌شود
		{
			char orv[8] = { 0 };
			s_origMode = !(GetEnvironmentVariableA("CHE2323AT_ORIGINAL", orv, sizeof(orv)) > 0 && orv[0] == '0');
			if (s_origMode) LogMessage("PACK method (default): background GU + no race-fix + no VEH + full Present +7 hooks");
			else LogMessage("CHE2323AT_ORIGINAL=0: modern stack (inline GU + race-fix + VEH + idle +4 hooks)");
		}
		// درس کد مرجع (Mr33): اعلان‌های THREAD_ATTACH/DETACH را خاموش کن —
		// handlerهای ما خالی‌اند؛ فقط نویز کم می‌شود (اگر TLS استاتیک داشته
		// باشیم فقط FALSE برمی‌گرداند، بی‌خطر)
		DisableThreadLibraryCalls(hModule);
		// اول از همه: crash logger لحظه‌ای — از همین لحظه هر exception با
		// فاز/ماژول/ترد/استک در che2323at.log و crash_reason.txt ثبت می‌شود
		InstallCrashLogger(hModule);
		SetPhase("dll-attach");
		// سیگنال زندهٔ بدون فایل — BE ممکنه نوشتن فایل رو از بازی بلوک کنه؛
		// kminject با OpenEvent این رو می‌خونه (هندل نگه داشته می‌شه تا event پابماند)
		s_evAttach = CreateEventA(NULL, TRUE, FALSE, "Local\\che_dll_attach");
		if (s_evAttach) SetEvent(s_evAttach);
		// first proof-of-life line: DLL actually got loaded (proxy or injector)
		LogMessage("DllMain: PROCESS_ATTACH (dll loaded into game)");
		// درس UC (thread affinity): تعامل D3D — ساخت dummy device و DetourAttach —
		// فقط روی ترد اصلی بازی. مسیر manual-map کمینجکت DllMain را روی تردِ پنجرهٔ
		// بازی صدا می‌زند ⇒ GU همین‌جا هم‌تراز اجرا می‌شود؛ مسیر proxy/LoadLibrary روی
		// ترد دیگری است ⇒ مثل قبل تردِ جدا می‌سازیم (fallback)
		HWND gwnd = NULL;
		EnumWindows(FindGameWndProc, (LPARAM)&gwnd);
		DWORD wndTid = gwnd ? GetWindowThreadProcessId(gwnd, NULL) : 0;
		if (!s_origMode && wndTid != 0 && wndTid == GetCurrentThreadId()) {
			LogMessage("DllMain: on game window thread - running GU inline (thread affinity)");
			g_guInline = true;
			GU(NULL);
		} else {
			CreateThread(NULL, 0, GU, NULL, 0, NULL);
		}
		break;
	}
	case DLL_THREAD_ATTACH:
	case DLL_THREAD_DETACH:
		break;
	case DLL_PROCESS_DETACH:
		LogMessage("DllMain: PROCESS_DETACH (dll unloading / game exit)");
		break;
	}
	return TRUE;
}
