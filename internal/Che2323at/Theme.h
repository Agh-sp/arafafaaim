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
char* ReplaceAddress = nullptr;
char* ReplaceAddressSpeed = nullptr;   // جدا شد: بازیابی هنگام OFF (قبلا مشترک و بدون restore بود)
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
const char* box[4] = { "2D", "3D", "Corner", "Circle" };
const char* bones[3] = { "Head", "Body", "Foot" };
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
	// ================= FAST STEP — تم مدرن: ذغالی تیره + نارنجی زولا =================
	ImGuiStyle* style = &ImGui::GetStyle();
	ImVec4* c = style->Colors;

	// ---- هندسی ----
	style->WindowBorderSize = 1.0f;
	style->WindowRounding = 8.0f;
	style->ChildRounding = 6.0f;
	style->PopupRounding = 6.0f;
	style->FrameRounding = 4.0f;
	style->GrabRounding = 4.0f;
	style->ScrollbarRounding = 6.0f;
	style->TabRounding = 6.0f;
	style->ScrollbarSize = 11.0f;
	style->WindowPadding = ImVec2(12, 12);
	style->FramePadding = ImVec2(11, 7);
	style->ItemSpacing = ImVec2(10, 8);
	style->ItemInnerSpacing = ImVec2(7, 5);

	// ---- پالت رنگ ----
	const ImVec4 bg          = ImVec4(0.075f, 0.082f, 0.100f, 0.97f); // پس‌زمینه اصلی
	const ImVec4 child       = ImVec4(0.098f, 0.108f, 0.130f, 1.00f); // کودک‌ها (سایدبار/محتوا)
	const ImVec4 popup       = ImVec4(0.086f, 0.094f, 0.114f, 0.99f);
	const ImVec4 border      = ImVec4(0.240f, 0.260f, 0.310f, 0.55f);
	const ImVec4 text        = ImVec4(0.930f, 0.940f, 0.950f, 1.00f);
	const ImVec4 textDis     = ImVec4(0.470f, 0.500f, 0.550f, 1.00f);
	const ImVec4 frame       = ImVec4(0.125f, 0.140f, 0.170f, 1.00f);
	const ImVec4 frameH      = ImVec4(0.165f, 0.185f, 0.225f, 1.00f);
	const ImVec4 frameA      = ImVec4(0.210f, 0.235f, 0.280f, 1.00f);
	const ImVec4 accent      = ImVec4(1.000f, 0.550f, 0.200f, 1.00f); // نارنجی زولا
	const ImVec4 accentH     = ImVec4(1.000f, 0.650f, 0.350f, 1.00f);
	const ImVec4 accentA     = ImVec4(0.860f, 0.470f, 0.150f, 1.00f);
	const ImVec4 btn         = ImVec4(0.145f, 0.160f, 0.200f, 1.00f);
	const ImVec4 btnH        = ImVec4(0.195f, 0.220f, 0.265f, 1.00f);
	const ImVec4 btnA        = ImVec4(0.240f, 0.270f, 0.330f, 1.00f);
	const ImVec4 header      = ImVec4(0.165f, 0.190f, 0.235f, 1.00f);
	const ImVec4 titleBg     = ImVec4(0.110f, 0.120f, 0.145f, 1.00f);
	const ImVec4 titleActive = ImVec4(0.720f, 0.340f, 0.090f, 1.00f); // نوار عنوان نارنجی
	const ImVec4 sep         = ImVec4(0.240f, 0.260f, 0.310f, 0.70f);
	const ImVec4 scrollBg    = ImVec4(0.090f, 0.100f, 0.120f, 0.85f);
	const ImVec4 scrollG     = ImVec4(0.300f, 0.330f, 0.390f, 0.90f);
	const ImVec4 scrollGH    = ImVec4(0.380f, 0.420f, 0.500f, 1.00f);
	const ImVec4 tooltip     = ImVec4(0.100f, 0.110f, 0.130f, 0.96f);

	// ---- اعمال رنگ‌ها ----
	c[ImGuiCol_Text]                 = text;
	c[ImGuiCol_TextDisabled]         = textDis;
	c[ImGuiCol_WindowBg]             = bg;
	c[ImGuiCol_ChildBg]              = child;
	c[ImGuiCol_PopupBg]              = popup;
	c[ImGuiCol_Border]               = border;
	c[ImGuiCol_BorderShadow]         = ImVec4(0, 0, 0, 0);
	c[ImGuiCol_FrameBg]              = frame;
	c[ImGuiCol_FrameBgHovered]       = frameH;
	c[ImGuiCol_FrameBgActive]        = frameA;
	c[ImGuiCol_TitleBg]              = titleBg;
	c[ImGuiCol_TitleBgActive]        = titleActive;
	c[ImGuiCol_TitleBgCollapsed]     = titleBg;
	c[ImGuiCol_MenuBarBg]            = child;
	c[ImGuiCol_ScrollbarBg]          = scrollBg;
	c[ImGuiCol_ScrollbarGrab]        = scrollG;
	c[ImGuiCol_ScrollbarGrabHovered] = scrollGH;
	c[ImGuiCol_ScrollbarGrabActive]  = accent;
	c[ImGuiCol_CheckMark]            = accent;
	c[ImGuiCol_SliderGrab]           = accent;
	c[ImGuiCol_SliderGrabActive]     = accentH;
	c[ImGuiCol_Button]               = btn;
	c[ImGuiCol_ButtonHovered]        = btnH;
	c[ImGuiCol_ButtonActive]         = btnA;
	c[ImGuiCol_Header]               = header;
	c[ImGuiCol_HeaderHovered]        = btnH;
	c[ImGuiCol_HeaderActive]         = accentA;
	c[ImGuiCol_Separator]            = sep;
	c[ImGuiCol_SeparatorHovered]     = accent;
	c[ImGuiCol_SeparatorActive]      = accentA;
	c[ImGuiCol_ResizeGrip]           = btn;
	c[ImGuiCol_ResizeGripHovered]    = btnH;
	c[ImGuiCol_ResizeGripActive]     = accentA;
	c[ImGuiCol_Tab]                  = btn;
	c[ImGuiCol_TabHovered]           = btnH;
	c[ImGuiCol_TabActive]            = accentA;
	c[ImGuiCol_TabUnfocused]         = btn;
	c[ImGuiCol_TabUnfocusedActive]   = header;
	c[ImGuiCol_PlotHistogram]        = accent;
	c[ImGuiCol_PlotHistogramHovered] = accentH;
	c[ImGuiCol_TextSelectedBg]       = ImVec4(accent.x, accent.y, accent.z, 0.35f);
	c[ImGuiCol_DragDropTarget]       = accent;
	c[ImGuiCol_NavHighlight]         = accent;
	c[ImGuiCol_NavWindowingHighlight]= ImVec4(1, 1, 1, 0.70f);
	c[ImGuiCol_TooltipBg]            = tooltip;
	c[ImGuiCol_ModalWindowDimBg]     = ImVec4(0, 0, 0, 0.55f);
}
#include <Windows.h>
#include <vector>
#include <iostream>
#include "aramaold.h"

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
				if (CSpeedHack) {
					char OriginalBytes[22];
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CSpeedHack), OriginalBytes, sizeof(OriginalBytes), NULL);
					ReplaceAddressSpeed = ScanProc(ReplaceTarget, ReplaceMask);
					speedhackptr = 1;
				}
			}
		}

		if (speedhackptr == 1) {
			UpdateSpeedHackOffset(SpeedPercentage);
			SafeSelfPatch(CSpeedHack, CurrentSpeedHack, 22);

			if (ReplaceAddressSpeed) {
				SafeSelfPatch(ReplaceAddressSpeed, ReplaceWith, sizeof(ReplaceWith) - 1);
			}

			speedhackptr = 2;
		}
	}
	else {
		if (speedhackptr == 1 || speedhackptr == 2) {
			char OriginalBytes[] = "\x8B\x85\x74\x09\x00\x00\x8B\x95\x78\x09\x00\x00\xF7\xEA\x0F\xAC\xD0\x0A\x83\xD0\x00";
			SafeSelfPatch(CSpeedHack, OriginalBytes, 22);
			if (ReplaceAddressSpeed) {
				BYTE origR[18] = {0x8B,0x85,0x7C,0x09,0x00,0x00,0x50,0xE8,0x42,0x06,0x2A,0xFF,0x81,0xC4,0x04,0x00,0x00,0x00};
				SafeSelfPatch(ReplaceAddressSpeed, origR, 18);
				ReplaceAddressSpeed = nullptr;
			}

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
				if (CFastKnife) {
					ReplaceAddressKnife = ScanProc(const_cast<char*>("\x8B\x85\x14\x01\x00\x00\x89\x85\x34\x00\x00\x00\x8B\x83\x84\xD1\x06\x02\xC1\xE0\x0A"), const_cast<char*>("xxxxxxxxxxxxxxxxxxxxx"));

					fastknifeptr = 1;
				}
			}
		}

		if (fastknifeptr == 1) {
			UpdateFastKnifeOffset(FastKnifeLevel);
			SafeSelfPatch(CFastKnife, CurrentFastKnife, 28);

			if (ReplaceAddressKnife) {
				char ReplaceWith[] = "\x90\x90\x90\x90\x90\x90\x89\x85\x34\x00\x00\x00\x8B\x83\x84\xD1\x06\x02\xC1\xE0\x0A";
				SafeSelfPatch(ReplaceAddressKnife, ReplaceWith, sizeof(ReplaceWith) - 1);
			}

			fastknifeptr = 2;
		}
	}
	else {
		if (fastknifeptr == 1 || fastknifeptr == 2) {
			char OriginalBytes[] = "\x89\x85\x10\x01\x00\x00\x8B\x85\xF4\x00\x00\x00\x8B\x95\x10\x01\x00\x00\xF7\xEA\x0F\xAC\xD0\x0A\x83\xD0\x00";
			SafeSelfPatch(CFastKnife, OriginalBytes, 28);
			if (ReplaceAddressKnife) {
				BYTE origK[21] = {0x8B,0x85,0x14,0x01,0x00,0x00,0x89,0x85,0x34,0x00,0x00,0x00,0x8B,0x83,0x84,0xD1,0x06,0x02,0xC1,0xE0,0x0A};
				SafeSelfPatch(ReplaceAddressKnife, origK, 21);
				ReplaceAddressKnife = nullptr;
			}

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
				if (CFastReload) {
					fastreloadptr = 1;
				}
			}
		}

		if (fastreloadptr == 1) {
			UpdateFastReloadOffset(FastReloadLevel);
			SafeSelfPatch(CFastReload, CurrentFastReload, 22);
			fastreloadptr = 2;
		}
	}
	else {
		if (fastreloadptr == 1 || fastreloadptr == 2) {
			char OriginalBytes[] = "\x8B\x85\xBC\x05\x00\x00\x8B\x93\x38\xFC\x86\x01\xF7\xEA\x0F\xAC\xD0\x0A\x83\xD0\x00";
			SafeSelfPatch(CFastReload, OriginalBytes, 22);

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

				if (CPauseHeight) {
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CPauseHeight), &OriginalPauseHeightBytes, sizeof(OriginalPauseHeightBytes), NULL);
					pauseHeightPtr = 1;
				}
			}
		}

		if (pauseHeightPtr == 1) {
			SafeSelfPatch(CPauseHeight, PauseHeightBytes, sizeof(PauseHeightBytes));
			pauseHeightPtr = 2;
		}
	}
	else {
		if (pauseHeightPtr == 1 || pauseHeightPtr == 2) {

			SafeSelfPatch(CPauseHeight, OriginalPauseHeightBytes, sizeof(OriginalPauseHeightBytes));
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

void HmenuRender() {

	ImVec2 defaultSize = ImVec2(535, 340);
	ImGui::SetNextWindowSize(defaultSize, ImGuiCond_Always);
	ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12, 6));
	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10, 8));

	ImGui::BeginChild("##LeftTabs", ImVec2(150, 0), true);
	// ---- برند FAST STEP ----
	ImGui::Dummy(ImVec2(0, 4));
	ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.00f, 0.55f, 0.20f, 1.00f));
	ImGui::Text("  FAST STEP");
	ImGui::PopStyleColor();
	ImGui::Spacing();
	// ---- دکمه‌های تب با هایلایت نارنجی برای تب فعال ----
	auto TabBtn = [](const char* label, int id) {
		bool act = (HexSettings::Tab == id);
		if (act) {
			ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(1.00f, 0.55f, 0.20f, 1.00f));
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.00f, 0.65f, 0.35f, 1.00f));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.86f, 0.47f, 0.15f, 1.00f));
			ImGui::PushStyleColor(ImGuiCol_Text,          ImVec4(0.10f, 0.10f, 0.10f, 1.00f));
		}
		if (ImGui::Button(label, ImVec2(-1, 40))) HexSettings::Tab = id;
		if (act) ImGui::PopStyleColor(4);
	};
	TabBtn("ESP", 1);
	TabBtn("Aimbot", 2);
	TabBtn("Misc", 3);
	TabBtn("B22", 4);
	TabBtn("coloring", 5);
	ImGui::EndChild();

	ImGui::SameLine();

	ImGui::BeginChild("##RightContent", ImVec2(0, 0), true);

	if (HexSettings::Tab == 1) {
		defaultSize = ImVec2(650, 400);  // مثلاً کمی عریض‌تر و بلندتر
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
		if (ImGui::Combo("Team", &currentHexesT, Hexteams, IM_ARRAYSIZE(Hexteams))) {
			Zula = (currentHexesT == 0 || currentHexesT == 1);
			Gladyo = (currentHexesT == 0 || currentHexesT == 2);
		}
	}
	if (HexSettings::Tab == 2) // Aimbot Tab
	{
		ImGui::Separator();
		ImGui::Checkbox("Enable Aimbot", &Aimbot);
		ImGui::Combo("Aim Key", &selectedItem, aimkey, IM_ARRAYSIZE(aimkey));
		ImGui::Combo("Aim Bone", &aimbone, bones, IM_ARRAYSIZE(bones));
		ImGui::Spacing();
		ImGui::Checkbox("Circle Fov", &circlefov);
		ImGui::ColorEdit4("Circle Fov", (float*)&circlecolor, ImGuiColorEditFlags_NoInputs);
		ImGui::SliderFloat("Aim FOV", &aimfov, 0, 360);
		ImGui::SliderFloat("Smooth", &aimsmooth, 0.300, 5);
		ImGui::Checkbox("Enable Distance Limit", &distanceLimitEnabled);
		if (distanceLimitEnabled)
		{
			ImGui::SliderFloat("Max Aimbot Distance", &maxAimbotDistance, 10.0f, 500.0f, "%.1f");
		}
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
		ImGui::Checkbox(("Spinbot"), &Spinbot);   // UC: nop 5 bytes (acknex+0xAAC2)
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
			}

			if (ReloadFixAddress) {
				SafeSelfPatch(ReloadFixAddress, ReloadFixWith, sizeof(ReloadFixWith) - 1);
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
