#include "main.h"
#include "enc.h"
#include "icons.h"
#include <Windows.h> 
#include <iostream>
#include <Windows.h>
#include <Windows.h>
#include <mmsystem.h>  // برای استفاده از PlaySound
#include <iostream>

// متغیر برای بررسی وضعیت چک‌باکس
bool PlayMusic = false;
bool musicPlaying = false;
std::string musicCommand;
const char PauseHeightSignature[] = "\x89\x85\x58\x00\x00\x00\x8B\x85\x04\x00\x00\x00\x8B\x95\x08\x00\x00\x00\xF7\xEA\x0F\xAC\xD0\x0A\x83\xD0\x00\x89\x85\x5C\x00\x00\x00";
const char PauseHeightMask[] = "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx";


BYTE OriginalPauseHeightBytes[32];
BYTE PauseHeightBytes[] = { 0x89, 0x85, 0x58, 0x00, 0x00, 0x00, 0x8B, 0x85, 0x04, 0x00, 0x00, 0x00, 0x8B, 0x95, 0x08, 0x00, 0x00, 0x00, 0xF7, 0xEA, 0x0F, 0xAC, 0xD0, 0xFF, 0x83, 0xD0, 0x00, 0x89, 0x85, 0x5C, 0x00, 0x00, 0x00 };


char* CPauseHeight = 0;

int pauseHeightPtr = 0;


bool PauseHeight = false;

bool FastReload = false;
bool FixReload = false;
int FastReloadLevel = 1;

char FastReloadSignature[] = "\x8B\x85\xBC\x05\x00\x00\x8B\x93\x38\xFC\x86\x01\xF7\xEA\x0F\xAC\xD0\x0A\x83\xD0\x00";
char FastReloadMask[] = "xxxxxxxxxxxxxxxxxxxxx";

char FastReloadLevel1[] = "\x8B\x85\xBC\x05\x00\x00\x8B\x93\x38\xFC\x86\x01\xF7\xEA\x0F\xAC\xD0\x09\x83\xD0\x00";
char FastReloadLevel2[] = "\x8B\x85\xBC\x05\x00\x00\x8B\x93\x38\xFC\x86\x01\xF7\xEA\x0F\xAC\xD0\x08\x83\xD0\x00";
char FastReloadLevel3[] = "\x8B\x85\xBC\x05\x00\x00\x8B\x93\x38\xFC\x86\x01\xF7\xEA\x0F\xAC\xD0\x07\x83\xD0\x00";
char FastReloadLevel4[] = "\x8B\x85\xBC\x05\x00\x00\x8B\x93\x38\xFC\x86\x01\xF7\xEA\x0F\xAC\xD0\x06\x83\xD0\x00";
char FastReloadLevel5[] = "\x8B\x85\xBC\x05\x00\x00\x8B\x93\x38\xFC\x86\x01\xF7\xEA\x0F\xAC\xD0\x05\x83\xD0\x00";

char ReloadFixTarget[] = "\x00\x85\xC0\x05\x00\x00\x8B\x85\x0C\x00\x00\x00\x8B\x8D\xC0\x05\x00\x00\x03\xC1\x89\x85\x0C\x00\x00\x00\x8B\x83\xD8\xBF\x06\x02\xC1\xE0\x0A";
char ReloadFixWith[] = "\x89\x85\xC0\x05\x00\x00\x8B\x85\x0C\x00\x00\x00\x8B\x8D\xC0\x05\x00\x00\x03\xC1\x89\x85\x0C\x00\x00\x00\x8B\x83\xD8\xBF\x06\x02\xC1\xE0\x0A";
char ReloadFixMask[] = "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx";
char* ReloadFixAddress = nullptr;
BYTE OriginalReloadFixBytes[32]; // اضافه کردن متغیر برای ذخیره‌ی بایت‌های اصلی

// ... [کدهای قبلی شما بدون تغییر باقی می‌مانند]

int fixreloadptr = 0; // اضافه کردن وضعیت برای Fix Reload
char* CurrentFastReload = nullptr;
char* CFastReload = nullptr;

int fastreloadptr = 0;


bool SpeedHack = false;
bool FastKnife = false;
int SpeedPercentage = 1;
int FastKnifeLevel = 1;


char SpeedHackSignature[] = "\x8B\x85\x74\x09\x00\x00\x8B\x95\x78\x09\x00\x00\xF7\xEA\x0F\xAC\xD0\x0A\x83\xD0\x00";
char SpeedHackMask[] = "xxxxxxxxxxxxxxxxxxxxx";

char FastKnifeSignature[] = "\x89\x85\x10\x01\x00\x00\x8B\x85\xF4\x00\x00\x00\x8B\x95\x10\x01\x00\x00\xF7\xEA\x0F\xAC\xD0\x0A\x83\xD0\x00";
char FastKnifeMask[] = "xxxxxxxxxxxxxxxxxxxxxxxxxxx";

char SpeedHackLevel1[] = "\x8B\x85\x74\x09\x00\x00\x8B\x95\x78\x09\x00\x00\xF7\xEA\x0F\xAC\xD0\x09\x83\xD0\x00";
char SpeedHackLevel2[] = "\x8B\x85\x74\x09\x00\x00\x8B\x95\x78\x09\x00\x00\xF7\xEA\x0F\xAC\xD0\x08\x83\xD0\x00";
char SpeedHackLevel3[] = "\x8B\x85\x74\x09\x00\x00\x8B\x95\x78\x09\x00\x00\xF7\xEA\x0F\xAC\xD0\x07\x83\xD0\x00";
char SpeedHackLevel4[] = "\x8B\x85\x74\x09\x00\x00\x8B\x95\x78\x09\x00\x00\xF7\xEA\x0F\xAC\xD0\x06\x83\xD0\x00";
char SpeedHackLevel5[] = "\x8B\x85\x74\x09\x00\x00\x8B\x95\x78\x09\x00\x00\xF7\xEA\x0F\xAC\xD0\x05\x83\xD0\x00";

char FastKnifeLevel1[] = "\x89\x85\x10\x01\x00\x00\x8B\x85\xF4\x00\x00\x00\x8B\x95\x10\x01\x00\x00\xF7\xEA\x0F\xAC\xD0\x09\x83\xD0\x00";
char FastKnifeLevel2[] = "\x89\x85\x10\x01\x00\x00\x8B\x85\xF4\x00\x00\x00\x8B\x95\x10\x01\x00\x00\xF7\xEA\x0F\xAC\xD0\x08\x83\xD0\x00";
char FastKnifeLevel3[] = "\x89\x85\x10\x01\x00\x00\x8B\x85\xF4\x00\x00\x00\x8B\x95\x10\x01\x00\x00\xF7\xEA\x0F\xAC\xD0\x07\x83\xD0\x00";
char FastKnifeLevel4[] = "\x89\x85\x10\x01\x00\x00\x8B\x85\xF4\x00\x00\x00\x8B\x95\x10\x01\x00\x00\xF7\xEA\x0F\xAC\xD0\x06\x83\xD0\x00";
char FastKnifeLevel5[] = "\x89\x85\x10\x01\x00\x00\x8B\x85\xF4\x00\x00\x00\x8B\x95\x10\x01\x00\x00\xF7\xEA\x0F\xAC\xD0\x05\x83\xD0\x00";

char NoOpSignature[] = "\x8D\x85\x14\x01\x00\x00\x89\x85\x34\x00\x00\x00\x8B\x83\x84\xD1\x06\x02\xC1\xE0\x0A";
char NoOppSignature[] = "\x90\x90\x90\x90\x90\x90\x89\x85\x34\x00\x00\x00\x8B\x83\x84\xD1\x06\x02\xC1\xE0\x0A";
char NoOpMask[] = "xxxxxxxxxxxxxxxxxxxxx";
char* ReplaceqAddress = nullptr;

char ReplaceTarget[] = "\x8B\x85\x7C\x09\x00\x00\x50\xE8\x42\x06\x2A\xFF\x81\xC4\x04\x00\x00\x00";
char ReplaceWith[] = "\x90\x90\x90\x90\x90\x90\x50\xE8\x42\x06\x2A\xFF\x81\xC4\x04\x00\x00\x00";
char ReplaceMask[] = "xxxxxxxxxxxxxxxxxx";
char ReplaceKnifeTarget[] = "\x8B\x85\x14\x01\x00\x00\x89\x85\x34\x00\x00\x00\x8B\x83\x84\xD1\x06\x02\xC1\xE0\x0A";
char ReplaceKnifeWith[] = "\x90\x90\x90\x90\x90\x90\x89\x85\x34\x00\x00\x00\x8B\x83\x84\xD1\x06\x02\xC1\xE0\x0A";
char ReplaceKnifeMask[] = "xxxxxxxxxxxxxxxxxxxxx";
char* ReplaceAddressSpeed = nullptr;
char* ReplaceAddressKnife = nullptr;

char* CurrentSpeedHack = nullptr;
char* CSpeedHack = nullptr;
int speedhackptr = 0;

char* CurrentFastKnife = nullptr;
char* CFastKnife = nullptr;
int fastknifeptr = 0;

void UpdateSpeedHackOffset(int level) {
	switch (level) {
	case 1:
		CurrentSpeedHack = SpeedHackLevel1;
		break;
	case 2:
		CurrentSpeedHack = SpeedHackLevel2;
		break;
	case 3:
		CurrentSpeedHack = SpeedHackLevel3;
		break;
	case 4:
		CurrentSpeedHack = SpeedHackLevel4;
		break;
	case 5:
		CurrentSpeedHack = SpeedHackLevel5;
		break;
	default:
		CurrentSpeedHack = SpeedHackLevel1;
		break;
	}
}

void UpdateFastKnifeOffset(int level) {
	switch (level) {
	case 1:
		CurrentFastKnife = FastKnifeLevel1;
		break;
	case 2:
		CurrentFastKnife = FastKnifeLevel2;
		break;
	case 3:
		CurrentFastKnife = FastKnifeLevel3;
		break;
	case 4:
		CurrentFastKnife = FastKnifeLevel4;
		break;
	case 5:
		CurrentFastKnife = FastKnifeLevel5;
		break;
	default:
		CurrentFastKnife = FastKnifeLevel1;
		break;
	}
}

void UpdateFastReloadOffset(int level) {
	switch (level) {
	case 1:
		CurrentFastReload = FastReloadLevel1;
		break;
	case 2:
		CurrentFastReload = FastReloadLevel2;
		break;
	case 3:
		CurrentFastReload = FastReloadLevel3;
		break;
	case 4:
		CurrentFastReload = FastReloadLevel4;
		break;
	case 5:
		CurrentFastReload = FastReloadLevel5;
		break;
	default:
		CurrentFastReload = FastReloadLevel1;
		break;
	}
}

bool CheckHotkeyPressed(int keyCode) {
	return (GetAsyncKeyState(keyCode) & 0x8000);
}
ImVec4 esprenk = ImVec4(0.7f, 0.0f, 0.0f, 1.0f);
ImVec4 esprenkg = ImVec4(0.0f, 1.0f, 1.0f, 1.0f);

ImVec4 skeletonrenk = ImVec4(0.7f, 0.0f, 0.0f, 1.0f);
ImVec4 skeletonrenkg = ImVec4(0.0f, 1.0f, 1.0f, 1.0f);

ImVec4 esplinerenk = ImVec4(1.0f, 0.7137f, 0.7569f, 1.0f);
ImVec4 esplinerenkg = ImVec4(0.0f, 1.0f, 1.0f, 1.0f);
namespace HexSettings
{
	static int Tab = 0;
}
static ImVec4 primaryColor = ImVec4(0.0f, 0.5f, 0.8f, 1.0f);
static ImVec4 secondary1Color = ImVec4(0.8f, 0.2f, 0.2f, 1.0f);
static ImVec4 highlightColor = ImVec4(0.2f, 1.0f, 0.4f, 1.0f);
static bool enableAnimation = true;
static float animationSpeed = 1.0f;
static bool enableShadow = true;
static float shadowOpacity = 0.5f;
static bool roundedCorners = true;
static float cornerRadius = 5.0f;

bool showFixReloadCheckbox = true;
int esptypee = 0;
int aimbone = 0;
bool SilentAim = false; // #164: نوشتنِ زاویه به‌جای حرکتِ ماوس
static bool nosmoke = false;
static bool fakelag = false;
static bool EspBox2D = false;
static bool skeleton = false;
static bool bombesp = false;
static bool radar = false;
static bool noflash = false;
const char* boxOptions[3] = { "Flat", "Wireframe", "Corner" };
const char* boneOptions[3] = { "Head", "Chest", "Legs" };
const char* radarShapes[2] = { "Circle", "Hexagon" };
int radarShapeType = 0;
RGBA mainColor = { 128, 128, 255, 255 };
RGBA secondaryColor = { 128, 255, 128, 255 };

ImU32 boxCornerColorA = IM_COL32(0, 128, 255, 255);
ImU32 boxCornerColorB = IM_COL32(255, 128, 0, 255);
const char* radarColors[3] = { "Magenta", "Cyan", "Yellow" };
int radarPrimaryColor = 0;
int radarSecondaryColor = 0;
const char* box[3] = { "2D", "3D", "Corner" };
const char* bones[3] = { "Head", "Neck", "Body" }; // #166: مطابق z_offset واقعی تو کد
const char* radars[2] = { "Square", "Circle" };
int radartype = 0;

const char* radarcol[3] = { "Red", "Green", "Blue" };
int radarcolint = 0;
int radarcolint2 = 0;

static bool espskeleton = false;
static bool espline = false;
static bool espdistance = false;

RGBA selectedColor = { 255, 0, 0, 255 };
RGBA selectedColor2 = { 255, 0, 0, 255 };

ImU32 cornerColor = IM_COL32(255, 0, 0, 255);
ImU32 cornerColor2 = IM_COL32(255, 0, 0, 255);
bool UseAimbotRange = false; // فعال یا غیرفعال بودن محدوده فاصله
float AimbotRange = 100.0f; // محدوده فاصله ایم‌بات به متر
static bool lookdirection = false;
bool HotkeyEnabled = false; // وضعیت فعال بودن هات‌کی
static bool radarpos = false;

namespace HexSet
{
	static int HexTab = 0;
}
static ImVec4 primary5Color = ImVec4(0.7f, 0.6f, 0.0f, 1.0f); // Gold
static ImVec4 secondary5Color = ImVec4(0.9f, 0.9f, 0.9f, 1.0f); // Soft White
static ImVec4 highlight5Color = ImVec4(0.8f, 0.2f, 0.2f, 1.0f); // Soft Red
void Tema() {
	ImGuiStyle* style = &ImGui::GetStyle();

	// تنظیم مقادیر کلی استایل
	style->WindowBorderSize = 1;
	style->WindowRounding = 10.0f;
	style->FrameRounding = 6.0f;
	style->GrabRounding = 4.0f;
	style->ScrollbarRounding = 8.0f;
	style->FramePadding = ImVec2(10, 8);
	style->ItemSpacing = ImVec2(12, 8);

	// پالتِ بنفش و سفید — لوکس (#164)
	ImVec4 backgroundColor = ImColor(28, 16, 48, 255);      // بنفشِ خیلی تیره (پس‌زمینه)
	ImVec4 textColor = ImColor(255, 255, 255, 255);        // سفیدِ خالص
	ImVec4 frameBgColor = ImColor(58, 36, 104, 255);       // بنفشِ متوسط (چک‌باکس/ورودی)
	ImVec4 frameBgHoveredColor = ImColor(78, 50, 140, 255);
	ImVec4 frameBgActiveColor = ImColor(100, 66, 176, 255);

	style->Colors[ImGuiCol_Text] = textColor;
	style->Colors[ImGuiCol_TextDisabled] = ImColor(196, 180, 255, 255); // یاسی روشن
	style->Colors[ImGuiCol_WindowBg] = backgroundColor;
	style->Colors[ImGuiCol_ChildBg] = backgroundColor;
	style->Colors[ImGuiCol_PopupBg] = ImColor(36, 22, 64, 255);
	style->Colors[ImGuiCol_Border] = ImColor(139, 92, 246, 180); // حاشیهٔ بنفش
	style->Colors[ImGuiCol_BorderShadow] = ImColor(0, 0, 0, 0);
	style->Colors[ImGuiCol_FrameBg] = frameBgColor;
	style->Colors[ImGuiCol_FrameBgHovered] = frameBgHoveredColor;
	style->Colors[ImGuiCol_FrameBgActive] = frameBgActiveColor;

	// دکمه‌ها: بنفشِ غنی + متنِ سفید
	style->Colors[ImGuiCol_Button] = ImColor(124, 58, 237, 255);
	style->Colors[ImGuiCol_ButtonHovered] = ImColor(139, 92, 246, 255);
	style->Colors[ImGuiCol_ButtonActive] = ImColor(109, 40, 217, 255);

	// هدرها / سکشن‌ها
	style->Colors[ImGuiCol_Header] = ImColor(109, 40, 217, 255);
	style->Colors[ImGuiCol_HeaderHovered] = ImColor(124, 58, 237, 255);
	style->Colors[ImGuiCol_HeaderActive] = ImColor(139, 92, 246, 255);

	// اسلایدرها: یاسی روشن تا سفید
	style->Colors[ImGuiCol_SliderGrab] = ImColor(167, 139, 250, 255);
	style->Colors[ImGuiCol_SliderGrabActive] = ImColor(237, 233, 254, 255);

	// تب‌ها
	style->Colors[ImGuiCol_Tab] = ImColor(60, 36, 110, 255);
	style->Colors[ImGuiCol_TabHovered] = ImColor(139, 92, 246, 255);
	style->Colors[ImGuiCol_TabActive] = ImColor(124, 58, 237, 255);

	// جزئیاتِ سفید/بنفش
	style->Colors[ImGuiCol_CheckMark] = ImColor(255, 255, 255, 255); // تیکِ سفید
	style->Colors[ImGuiCol_Separator] = ImColor(139, 92, 246, 160);
	style->Colors[ImGuiCol_SeparatorHovered] = ImColor(167, 139, 250, 255);
	style->Colors[ImGuiCol_SeparatorActive] = ImColor(196, 180, 255, 255);
	style->Colors[ImGuiCol_TitleBg] = ImColor(24, 14, 44, 255);
	style->Colors[ImGuiCol_TitleBgActive] = ImColor(58, 36, 104, 255);
	style->Colors[ImGuiCol_TitleBgCollapsed] = ImColor(24, 14, 44, 200);
	style->Colors[ImGuiCol_ScrollbarBg] = ImColor(28, 16, 48, 255);
	style->Colors[ImGuiCol_ScrollbarGrab] = ImColor(109, 40, 217, 255);
	style->Colors[ImGuiCol_ScrollbarGrabHovered] = ImColor(139, 92, 246, 255);
	style->Colors[ImGuiCol_ScrollbarGrabActive] = ImColor(167, 139, 250, 255);
	style->Colors[ImGuiCol_ModalWindowDimBg] = ImColor(10, 6, 20, 160);
	style->Colors[ImGuiCol_PlotHistogram] = ImColor(167, 139, 250, 255);
	style->Colors[ImGuiCol_NavHighlight] = ImColor(167, 139, 250, 255);
}
#include <Windows.h>
#include <vector>
#include <iostream>

// ---------------------- ساختار هات‌کی ----------------------
struct FeatureHotkey {
	bool* featurePtr;    // اشاره به متغیر بولین قابلیت
	bool  waitingForKey; // آیا منتظر ثبت کلید جدید است؟
	int   key;           // کد کلیدی که به عنوان هات‌کی تنظیم شده
};


// آرایه‌ی هات‌کی‌های تب ۴
static FeatureHotkey hotkeysTab4[] = {
	{ &antiping,     false, 0 },
	{ &FastTrigger,  false, 0 },
	{ &SpeedHack,    false, 0 },
	{ &FastKnife,    false, 0 },
	{ &FastReload,   false, 0 },
	{ &FixReload,    false, 0 },
	{ &PauseHeight,  false, 0 },
};

// ---------------------- تابع مدیریت هات‌کی‌ها ----------------------
// این تابع باید در حلقه اصلی (یا هر فریم) صدا شود
void HandleHotkeysTab4()
{
	// برای جلوگیری از تکرار toggle موقع نگه داشتن کلید، وضعیت قبلی هر کلید را ذخیره می‌کنیم.
	static SHORT prevKeyStates[0xFF] = { 0 };

	// تعداد ویژگی‌های تب ۴ را حساب می‌کنیم (۷ عدد در این مثال)
	const int featureCount = sizeof(hotkeysTab4) / sizeof(hotkeysTab4[0]);

	for (int i = 0; i < featureCount; i++)
	{
		auto& hk = hotkeysTab4[i];

		// اگر در حالت waitingForKey باشیم، به محض اینکه کاربر یکی از کلیدها را فشار دهد آن را ست می‌کنیم
		if (hk.waitingForKey)
		{
			for (int vkey = 0x01; vkey <= 0xFE; vkey++)
			{
				// اگر کاربر همین الآن کلیدی را فشار داده
				if (GetAsyncKeyState(vkey) & 0x8000)
				{
					hk.key = vkey;      // ست کردن کلید
					hk.waitingForKey = false;
					std::cout << "[Info] Hotkey set: Feature " << i << " => VK code: 0x" << std::hex << vkey << std::endl;
					break;
				}
			}
		}
		else
		{
			// اگر هات‌کی تعریف شده باشد (hk.key != 0) و کلید را فشار دهند، toggle انجام می‌شود
			if (hk.key != 0)
			{
				SHORT currentState = GetAsyncKeyState(hk.key);
				// از edge detection استفاده می‌کنیم تا فقط یک‌بار toggle شود
				if ((currentState & 0x8000) && !(prevKeyStates[hk.key] & 0x8000))
				{
					// برعکس کردن وضعیت آن قابلیت
					*(hk.featurePtr) = !(*(hk.featurePtr));
					std::cout << "[Toggle] Feature " << i << " changed to " << *(hk.featurePtr) << std::endl;
				}
				prevKeyStates[hk.key] = currentState;
			}
		}
	}
}

void ApplyFeatures() {
	if (SpeedHack) {
		if (speedhackptr == 0) {
			if (CSpeedHack) {
				speedhackptr = 1;
			}
			else {
				CSpeedHack = ScanProc(SpeedHackSignature, SpeedHackMask);
				LogAobOnce("CSpeedHack", CSpeedHack); // #163
				if (CSpeedHack) {
					char OriginalBytes[22];
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CSpeedHack), OriginalBytes, sizeof(OriginalBytes), NULL);
					ReplaceAddressSpeed = ScanProc(ReplaceTarget, ReplaceMask);
					LogAobOnce("ReplaceAddressSpeed", ReplaceAddressSpeed); // #163
					speedhackptr = 1;
				}
			}
		}

		if (speedhackptr == 1) {
			UpdateSpeedHackOffset(SpeedPercentage);
			SafeSelfPatch(CSpeedHack, CurrentSpeedHack, 22, "SpeedHack");

			if (ReplaceAddressSpeed) {
				SafeSelfPatch(ReplaceAddressSpeed, ReplaceWith, sizeof(ReplaceWith) - 1, "SpeedHack Replace");
			}

			speedhackptr = 2;
		}
	}
	else {
		if (speedhackptr == 1 || speedhackptr == 2) {
			char OriginalBytes[] = "\x8B\x85\x74\x09\x00\x00\x8B\x95\x78\x09\x00\x00\xF7\xEA\x0F\xAC\xD0\x0A\x83\xD0\x00";
			SafeSelfPatch(CSpeedHack, OriginalBytes, 22, "SpeedHack restore");
			if (ReplaceAddressSpeed)
				SafeSelfPatch(ReplaceAddressSpeed, ReplaceTarget, sizeof(ReplaceTarget) - 1, "SpeedHack Replace restore");

			speedhackptr = 0;
		}
	}

	if (FastKnife) {
		if (fastknifeptr == 0) {
			if (CFastKnife) {
				fastknifeptr = 1;
			}
			else {
				CFastKnife = ScanProc(FastKnifeSignature, FastKnifeMask);
				LogAobOnce("CFastKnife", CFastKnife); // #163
				if (CFastKnife) {
					ReplaceAddressKnife = ScanProc(ReplaceKnifeTarget, ReplaceKnifeMask);
					LogAobOnce("ReplaceAddressKnife", ReplaceAddressKnife); // #163

					fastknifeptr = 1;
				}
			}
		}

		if (fastknifeptr == 1) {
			UpdateFastKnifeOffset(FastKnifeLevel);
			SafeSelfPatch(CFastKnife, CurrentFastKnife, 28, "FastKnife");

			if (ReplaceAddressKnife) {
				SafeSelfPatch(ReplaceAddressKnife, ReplaceKnifeWith, sizeof(ReplaceKnifeWith) - 1, "FastKnife Replace");
			}

			fastknifeptr = 2;
		}
	}
	else {
		if (fastknifeptr == 1 || fastknifeptr == 2) {
			char OriginalBytes[] = "\x89\x85\x10\x01\x00\x00\x8B\x85\xF4\x00\x00\x00\x8B\x95\x10\x01\x00\x00\xF7\xEA\x0F\xAC\xD0\x0A\x83\xD0\x00";
			SafeSelfPatch(CFastKnife, OriginalBytes, 28, "FastKnife restore");
			if (ReplaceAddressKnife)
				SafeSelfPatch(ReplaceAddressKnife, ReplaceKnifeTarget, sizeof(ReplaceKnifeTarget) - 1, "FastKnife Replace restore");

			fastknifeptr = 0;
		}
	}

	if (FastReload) {
		if (fastreloadptr == 0) {
			if (CFastReload) {
				fastreloadptr = 1;
			}
			else {
				CFastReload = ScanProc(FastReloadSignature, FastReloadMask);
				LogAobOnce("CFastReload", CFastReload); // #163
				if (CFastReload) {
					fastreloadptr = 1;
				}
			}
		}

		if (fastreloadptr == 1) {
			UpdateFastReloadOffset(FastReloadLevel);
			SafeSelfPatch(CFastReload, CurrentFastReload, 22, "FastReload");
			fastreloadptr = 2;
		}
	}
	else {
		if (fastreloadptr == 1 || fastreloadptr == 2) {
			char OriginalBytes[] = "\x8B\x85\xBC\x05\x00\x00\x8B\x93\x38\xFC\x86\x01\xF7\xEA\x0F\xAC\xD0\x0A\x83\xD0\x00";
			SafeSelfPatch(CFastReload, OriginalBytes, 22, "FastReload restore");

			fastreloadptr = 0;
		}
	}


	if (PauseHeight) {
		if (pauseHeightPtr == 0) {
			if (CPauseHeight) {
				pauseHeightPtr = 1;
			}
			else {

				CPauseHeight = ScanProc(const_cast<char*>(PauseHeightSignature), const_cast<char*>(PauseHeightMask));
				LogAobOnce("CPauseHeight", CPauseHeight); // #163

				if (CPauseHeight) {
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CPauseHeight), &OriginalPauseHeightBytes, sizeof(OriginalPauseHeightBytes), NULL);
					pauseHeightPtr = 1;
				}
			}
		}

		if (pauseHeightPtr == 1) {
			SafeSelfPatch(CPauseHeight, PauseHeightBytes, sizeof(PauseHeightBytes), "PauseHeight");
			pauseHeightPtr = 2;
		}
	}
	else {
		if (pauseHeightPtr == 1 || pauseHeightPtr == 2) {

			SafeSelfPatch(CPauseHeight, OriginalPauseHeightBytes, sizeof(OriginalPauseHeightBytes), "PauseHeight restore");
			pauseHeightPtr = 0;
		}
	}



}

#include <mmsystem.h>  // برای استفاده از PlaySound و mciSendString
#include <Windows.h>
#include <mmsystem.h>  // برای استفاده از PlaySound و mciSendString
#include <iostream>
#include <string>

bool distanceLimitEnabled = false; 
float maxAimbotDistance = 20.0f;  

extern bool visiblecheck;
extern bool g_dbgLog; // #163: لاگِ جامعِ دیباگ — تعریف در main.cpp // #157: تعریف در main.cpp — چک‌باکسِ تب Aimbot

void HmenuRender() {

	ImGui::TextColored(ImVec4(0.95f, 0.78f, 0.25f, 1.0f), "%s  //  internal build %s", CHEAT_NAME, CHEAT_VERSION);
	ImGui::Separator();

	ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12, 6));
	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10, 8));

	ImGui::BeginChild("##LeftTabs", ImVec2(150, 0), true);
	if (ImGui::Button("ESP", ImVec2(-1, 40))) HexSettings::Tab = 1;
	if (ImGui::Button("Aimbot", ImVec2(-1, 40))) HexSettings::Tab = 2;
	if (ImGui::Button("Misc", ImVec2(-1, 40))) HexSettings::Tab = 3;
	if (ImGui::Button("B22", ImVec2(-1, 40))) HexSettings::Tab = 4;
	if (ImGui::Button("coloring", ImVec2(-1, 40))) HexSettings::Tab = 5;
	ImGui::EndChild();

	ImGui::SameLine();

	ImGui::BeginChild("##RightContent", ImVec2(0, 0), true);

	if (HexSettings::Tab == 1) {
		ImGui::Separator();
		ImGui::Columns(2, nullptr, false);
		ImGui::Checkbox("Box ESP", &EspBox2D);
		ImGui::Checkbox("Wallhack", &Wallhack);
		ImGui::Checkbox("Skeleton ESP", &espskeleton);
		ImGui::Checkbox("Look Direction", &lookdirection);
		ImGui::Checkbox("Line ESP", &espline);
		ImGui::Checkbox("Distance ESP", &espdistance);
		ImGui::Checkbox("Play Music", &PlayMusic);
		if (PlayMusic && !musicPlaying) {
			// پخش موزیک با استفاده از mciSendString
			musicCommand = "open \"C:\\Windows\\1.mp3\" type mpegvideo alias myMusic";
			if (mciSendStringA(musicCommand.c_str(), NULL, 0, NULL) == 0) {
				musicCommand = "play myMusic repeat";
				if (mciSendStringA(musicCommand.c_str(), NULL, 0, NULL) == 0) {
					musicPlaying = true;
					std::cout << "[Info] Music started playing!" << std::endl;
				}
				else {
					std::cout << "[Error] Failed to play music!" << std::endl;
				}
			}
			else {
				std::cout << "[Error] Failed to open music file!" << std::endl;
			}
		}
		else if (!PlayMusic && musicPlaying) {
			// توقف موزیک
			musicCommand = "close myMusic";
			if (mciSendStringA(musicCommand.c_str(), NULL, 0, NULL) == 0) {
				musicPlaying = false;
				std::cout << "[Info] Music stopped!" << std::endl;
			}
			else {
				std::cout << "[Error] Failed to stop music!" << std::endl;
			}
		}
	
		ImGui::NextColumn();
		ImGui::Combo("Box Type", &esptypee, box, IM_ARRAYSIZE(box));
		ImGui::Checkbox("Name ESP", &NameEspAktif);
		ImGui::Checkbox("Bomb Warning", &bombesp);
		ImGui::Checkbox("No Smoke", &nosmoke);
		ImGui::Checkbox("Radar ESP", &radar);
		ImGui::Checkbox("ESP Antenna", &EspAntenna);
		
		ImGui::Combo("RDR_Type", &radartype, radars, IM_ARRAYSIZE(radars));
		if (ImGui::Combo("Team", &currentHexesT, Hexteams, IM_ARRAYSIZE(Hexteams))) RefreshTeamFilter();
		if (ImGui::Combo("My Team", &currentMyTeam, MyTeamNames, IM_ARRAYSIZE(MyTeamNames))) RefreshTeamFilter();
		ImGui::Checkbox("Enemy Only", &EnemyOnly); // #165
		ImGui::Checkbox("Include Unknown Models", &IncludeUnknown); // #165
		const int myTeamNow = GetEffectiveMyTeam();
		ImGui::TextDisabled("Targeting: %s", myTeamNow == TEAM_ZULA ? "Zula (enemy: Gladio)" : myTeamNow == TEAM_GLADIO ? "Gladio (enemy: Zula)" : "unknown - set My Team");
	}
	if (HexSettings::Tab == 2) // Aimbot Tab
	{
		ImGui::Separator();
		ImGui::Checkbox("Enable Aimbot", &Aimbot);
		ImGui::Combo("Aim Key", &selectedItem, aimkey, IM_ARRAYSIZE(aimkey));
		ImGui::Combo("Aim Position", &aimbone, bones, IM_ARRAYSIZE(bones));
		ImGui::Spacing();
		ImGui::Checkbox("Draw Aim FOV", &circlefov);
		ImGui::ColorEdit4("Circle Fov", (float*)&circlecolor, ImGuiColorEditFlags_NoInputs);
		ImGui::SliderFloat("Aim FOV", &aimfov, 0, 360);
		ImGui::SliderFloat("Aim Smooth", &aimsmooth, 1.0f, 10.0f); // #166: دیگه زیر ۱ اورشوت نمیدهد
		ImGui::Checkbox("Enable Distance Limit", &distanceLimitEnabled);
		if (distanceLimitEnabled)
		{
			ImGui::SliderFloat("Max Distance", &maxAimbotDistance, 10.0f, 500.0f, "%.1f");
		}
		ImGui::Checkbox("Visible Check", &visiblecheck); // #157
		ImGui::Combo("Aim Priority", &aimPriority, AimPriorityNames, IM_ARRAYSIZE(AimPriorityNames)); // #166
		ImGui::Checkbox("Ignore Passable Objects", &IgnorePassable); // #166
		ImGui::SliderFloat("Lock Tolerance (px)", &aimLockTolerance, 2.f, 60.f); // #166
		if (ImGui::Checkbox("Aim Full (lock + fast fire)", &AimFull)) { // #165
			if (AimFull) { Aimbot = true; AutoLock = true; AutoFire = true; RefreshTeamFilter(); }
			DbgLog(AimFull ? "EVT: aim-full ON" : "EVT: aim-full OFF");
		}
		ImGui::SliderInt("Fire Delay (ms)", &AimFullFireMs, 15, 250); // #165
		ImGui::TextDisabled("Aim Full: no Aim Key, no Visible Check, Smooth = 1.0");
		ImGui::Checkbox("Auto Lock", &AutoLock);
		ImGui::Checkbox("Auto Shoot", &AutoFire);
		ImGui::Checkbox("Silent Aimbxt (no crosshair move)", &SilentAim); // #166: زاویه مینویسد، شکست → برگشت به ماوس
		if (ImGui::Combo("Aim Team", &currentAimTeam, Hexteams, IM_ARRAYSIZE(Hexteams))) RefreshTeamFilter();
	}
	if (HexSettings::Tab == 3) // Misc Tab
	{
		ImGui::Separator();
		ImGui::Checkbox("No Recoil", &NoRecoil);
		ImGui::Checkbox(("No Spread"), &NoSpread);
		ImGui::Checkbox(("No Weapon Swap"), &FastWeaponSwitch);
		ImGui::Checkbox(("Spam Limit Unlocker"), &Spammmm);
		ImGui::Checkbox(("Anti AFK"), &AntiAFK);
		ImGui::Checkbox(("Fov Changer"), &FovChanger);
		if (ImGui::Checkbox("Debug Log", &g_dbgLog)) { // #163
			DbgLog(g_dbgLog ? "EVT: debug-log ON" : "EVT: debug-log OFF");
			if (g_dbgLog) DbgSnapshot(); // لحظهٔ روشن کردن — اولین SNAP همان لحظه
		}
		ImGui::Checkbox("Entity List (dump to text)", &EntityListLog); // #165
		ImGui::SameLine();
		if (ImGui::Button("Reload characters.txt")) ReloadCharacterOverrides();
		ImGui::TextDisabled("entity_list.txt + characters.txt next to the game exe");
		ImGui::Columns(1);  // بازگشت به حالت تک‌ستونی
	}
	if (HexSettings::Tab == 4) {


		ImGui::Separator();
		ImGui::Checkbox("Ping Changer", &antiping);
		ImGui::SameLine();
		if (ImGui::Button("Set Hotkey##PingChanger")) {
			hotkeysTab4[0].waitingForKey = true;
			hotkeysTab4[0].key = 0; // ریست هات‌کی قبلی (اختیاری)
		}
		ImGui::SameLine();
		if (ImGui::Button("Clear Hotkey##PingChanger")) {
			hotkeysTab4[0].key = 0; // حذف هات‌کی فعلی
		}

		// -------- FastTrigger --------
		ImGui::Checkbox("FastTrigger", &FastTrigger);
		ImGui::SameLine();
		if (ImGui::Button("Set Hotkey##FastTrigger")) {
			hotkeysTab4[1].waitingForKey = true;
			hotkeysTab4[1].key = 0;
		}
		ImGui::SameLine();
		if (ImGui::Button("Clear Hotkey##FastTrigger")) {
			hotkeysTab4[1].key = 0;
		}
		// -------- SpeedHack --------
		ImGui::Checkbox("SpeedHack", &SpeedHack);
		ImGui::SameLine();
		if (ImGui::Button("Set Hotkey##SpeedHack")) {
			hotkeysTab4[2].waitingForKey = true;
			hotkeysTab4[2].key = 0;
		}
		ImGui::SameLine();
		if (ImGui::Button("Clear Hotkey##SpeedHack")) {
			hotkeysTab4[2].key = 0;
		}

		if (SpeedHack) {
			ImGui::SliderInt("Speed Level (1-5)", &SpeedPercentage, 1, 5);
		}
		// -------- FastKnife --------
		ImGui::Checkbox("FastKnife", &FastKnife);
		ImGui::SameLine();
		if (ImGui::Button("Set Hotkey##FastKnife")) {
			hotkeysTab4[3].waitingForKey = true;
			hotkeysTab4[3].key = 0;
		}
		ImGui::SameLine();
		if (ImGui::Button("Clear Hotkey##FastKnife")) {
			hotkeysTab4[3].key = 0;
		}

		if (FastKnife) {
			ImGui::SliderInt("FastKnife Level (1-5)", &FastKnifeLevel, 1, 5);
		}
		// -------- Fast Reload --------
		ImGui::Checkbox("Fast Reload", &FastReload);
		ImGui::SameLine();
		if (ImGui::Button("Set Hotkey##FastReload")) {
			hotkeysTab4[4].waitingForKey = true;
			hotkeysTab4[4].key = 0;
		}
		ImGui::SameLine();
		if (ImGui::Button("Clear Hotkey##FastReload")) {
			hotkeysTab4[4].key = 0;
		}

		if (FastReload) {
			ImGui::SliderInt("Fast Reload Level (1-5)", &FastReloadLevel, 1, 5);
		}




		ImGui::Checkbox("Fix Reload", &FixReload);


		if (FixReload) {
			if (!ReloadFixAddress) {
				ReloadFixAddress = ScanProc(ReloadFixTarget, ReloadFixMask);
				LogAobOnce("ReloadFixAddress", ReloadFixAddress); // #163
			}

			if (ReloadFixAddress) {
				SafeSelfPatch(ReloadFixAddress, ReloadFixWith, sizeof(ReloadFixWith) - 1, "ReloadFix");
			}
		}


		// -------- Pause Height --------
		ImGui::Checkbox("Pause Height", &PauseHeight);
		ImGui::SameLine();
		if (ImGui::Button("Set Hotkey##PauseHeight")) {
			hotkeysTab4[6].waitingForKey = true;
			hotkeysTab4[6].key = 0;
		}
		ImGui::SameLine();
		if (ImGui::Button("Clear Hotkey##PauseHeight")) {
			hotkeysTab4[6].key = 0;
		}

		ImGui::Columns(1);


	}
	if (HexSettings::Tab == 5) {
		ImGui::Separator();
		ImGui::ColorEdit4("Esp Color (Zula Team)", (float*)&esprenk, ImGuiColorEditFlags_NoInputs);
		ImGui::ColorEdit4("Esp Color (Gladio Team)", (float*)&esprenkg, ImGuiColorEditFlags_NoInputs);
		ImGui::ColorEdit4("Zula Skeleton Color", (float*)&skeletonrenk, ImGuiColorEditFlags_NoInputs);
		ImGui::ColorEdit4("Gladio Skeleton Color", (float*)&skeletonrenkg, ImGuiColorEditFlags_NoInputs);
		ImGui::ColorEdit4("Esp Line Color (Zula Team)", (float*)&esplinerenk, ImGuiColorEditFlags_NoInputs);
		ImGui::ColorEdit4("Esp Line Color (Gladio Team)", (float*)&esplinerenkg, ImGuiColorEditFlags_NoInputs);
		if (Zula)
		{
			ImGui::Combo("Radar Zula Color", &radarcolint, radarcol, IM_ARRAYSIZE(radarcol));
		}

		if (Gladyo)
		{
			ImGui::Combo("Radar Gladyo Color", &radarcolint2, radarcol, IM_ARRAYSIZE(radarcol));
		}

		ImGui::Columns(1);





	}

	ImGui::EndChild();

	ImGui::PopStyleVar(2);
}