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
#include <dbghelp.h> // #127: MiniDumpWriteDump
#include <intrin.h> // #132: __readfsdword برای PEB-walk در گزارش TXT
#include <thread>
#include <tlhelp32.h> // #137: snapshot تردها براي DetourUpdateThread همه
#include <iostream>
#include "Cursor.h"
#include <windows.h>
#include <wininet.h>
#include <string>
#include <windows.h>
#include <wininet.h>
#include <iostream>
#include <fstream>
#include <windows.h>
#include <wininet.h>
#include <fstream>
#include <string>
#include <map>
#include <cctype>
#include <utility>

#pragma comment(lib, "wininet.lib")
#pragma comment(lib, "wininet.lib")
LPDIRECT3DTEXTURE9 DrawCursor;

const char* entity_handle;
uint32_t LocalPlayer = NULL;
#define isLocalPlayer ((strstr(entity_handle, "FPS_")) && (strstr(entity_handle, "MESH.M")))
#define isPlayer (strstr(entity_handle, "CHAR") && (strstr(XorString, "MESH.MD") || strstr(entity_handle, "HED")))
// ===================== #165: طبقهبندي مدلها، فيلتر تيم، خروجي متني =====================
// قبلاً ZulaTeam/GladioTeam دو ماکروي ~30 تايي strstr بودند که بهازاي هر رسم دوباره
// اجرا ميشدند و CHAR_MILLA تو هر دو ليست بود. حالا يک بار طبقهبندي ميکنيم.
static int g_entTeam = TEAM_UNKNOWN;       // تيمِ entity فعلي
static int g_detectedTeam = TEAM_UNKNOWN;  // تيم لوکال از روي مدل FPS_*
static int g_fileMyTeam = TEAM_UNKNOWN;    // MYTEAM: داخل characters.txt
static char g_localModel[64] = { 0 };

static const char* const kBuiltinZula[] = {
    "CHAR_HALIL", "CHAR_CEMAL", "CHAR_AZAD", "CHAR_DAYI", "CHAR_TAHIR",
    "CHAR_CETIN", "CHAR_SPIDERF", "CHAR_OSMAN", "CHAR_SAMIL", "CHAR_CUMALI",
    "KADIN", "CHAR_BAHRAM", "CHAR_ALMANCI", "CHAR_SALAH", "CHAR_LEYLA"
};
static const char* const kBuiltinGladio[] = {
    "CHAR_AZER", "CHAR_PIERRE", "CHAR_BOB", "CHAR_AVI", "CHAR_EDWARD",
    "CHAR_GEORGE", "CHAR_IVAN", "CHAR_JACK", "CHAR_ROSA", "CHAR_PABLO",
    "CHAR_MILLA", "CHAR_XENO", "CHAR_ASYALI", "CHAR_KIERA"
};
static std::vector<std::string> g_customZula, g_customGladio;

static std::string UpperAscii(std::string v)
{
    for (char& c : v) c = (char)std::toupper((unsigned char)c);
    return v;
}
static std::string TrimAscii(const std::string& v)
{
    const char* ws = " \t\r\n";
    const size_t b = v.find_first_not_of(ws);
    if (b == std::string::npos) return "";
    return v.substr(b, v.find_last_not_of(ws) - b + 1);
}
static bool MatchAny(const char* h, const std::vector<std::string>& names)
{
    for (const std::string& n : names)
        if (!n.empty() && strstr(h, n.c_str())) return true;
    return false;
}
static int ClassifyModel(const char* h)
{
    if (!h || !*h) return TEAM_UNKNOWN;
    if (MatchAny(h, g_customZula))   return TEAM_ZULA;
    if (MatchAny(h, g_customGladio)) return TEAM_GLADIO;
    for (const char* n : kBuiltinZula)   if (strstr(h, n)) return TEAM_ZULA;
    for (const char* n : kBuiltinGladio) if (strstr(h, n)) return TEAM_GLADIO;
    return TEAM_UNKNOWN;
}
static bool IsCharacterModel(const char* h)
{
    return h && strstr(h, "CHAR") && (strstr(h, "ME") || strstr(h, "HED"));
}
static bool IsDumpCandidate(const char* h)
{
    return h && (strstr(h, "CHAR") || strstr(h, "FPS_") || strstr(h, "HED"));
}
#define ZulaTeam   (g_entTeam == TEAM_ZULA)
#define GladioTeam (g_entTeam == TEAM_GLADIO)

int GetDetectedTeam() { return g_detectedTeam; }
static int EffectiveMyTeam()
{
    if (currentMyTeam == TEAM_ZULA || currentMyTeam == TEAM_GLADIO) return currentMyTeam;
    if (g_fileMyTeam != TEAM_UNKNOWN) return g_fileMyTeam;
    return g_detectedTeam;
}
int GetEffectiveMyTeam() { return EffectiveMyTeam(); }

// #166: دایرهٔ رسمشده و محدودهٔ انتخاب هدف باید دقیقاً یکی باشند.
// قبلاً رسم aimfov*2 (≈60px) بود ولی انتخاب aimfov*(W/190) (≈303px) — ۵ برابر اختلاف.
static float AimFovRadius()
{
	const float r = aimfov * (ScreenCenterX / 190.f);
	const float cap = (ScreenCenterX < ScreenCenterY ? ScreenCenterX : ScreenCenterY) * 1.5f;
	return (r > cap) ? cap : r;
}

void RefreshTeamFilter()
{
    const int my = EffectiveMyTeam();
    const bool enemyOnly = EnemyOnly && my != TEAM_UNKNOWN;
    bool z = (currentHexesT == 0 || currentHexesT == 1);
    bool g = (currentHexesT == 0 || currentHexesT == 2);
    if (enemyOnly) { z = z && (my == TEAM_GLADIO); g = g && (my == TEAM_ZULA); }
    Zula = z; Gladyo = g;
    bool az = (currentAimTeam == 0 || currentAimTeam == 1);
    bool ag = (currentAimTeam == 0 || currentAimTeam == 2);
    if (enemyOnly) { az = az && (my == TEAM_GLADIO); ag = ag && (my == TEAM_ZULA); }
    AimZula = az; AimGladyo = ag;
}

static std::string GameDirFile(const char* name)
{
    char exe[MAX_PATH] = { 0 };
    if (!GetModuleFileNameA(NULL, exe, MAX_PATH)) return "";
    const std::string path(exe);
    const size_t slash = path.find_last_of('\\');
    if (slash == std::string::npos) return "";
    return path.substr(0, slash + 1) + name;
}

struct EntityRecord
{
    uint32_t addr;
    int team;
    float x, y, z;
    unsigned long long seen;
    DWORD lastTick;
};
static std::map<std::string, EntityRecord> g_entityRecords;
static DWORD g_lastDumpTick = 0, g_lastReloadTick = 0;
static bool g_dumpDirty = false, g_elPrev = false;

static std::string ModelToken(const char* h)
{
    const char* p = strstr(h, "CHAR_");
    if (!p) p = h;
    std::string v(p);
    size_t cut = v.size();
    const size_t mesh = v.find("_MESH");
    const size_t hed = v.find("_HED");
    const size_t dot = v.find('.');
    if (mesh != std::string::npos) cut = mesh;
    if (hed != std::string::npos && hed < cut) cut = hed;
    if (dot != std::string::npos && dot < cut) cut = dot;
    v.resize(cut);
    return v;
}

static void NoteEntity(const char* h, uint32_t addr)
{
    if (!EntityListLog || !IsDumpCandidate(h)) return;
    const Vector p = readmem<Vector>(addr + 0x3DC);
    auto ins = g_entityRecords.emplace(std::string(h),
        EntityRecord{ addr, g_entTeam, p.x, p.y, p.z, 0, GetTickCount() });
    EntityRecord& r = ins.first->second;
    if (ins.second)
    {
        g_dumpDirty = true;
        if (g_entTeam == TEAM_UNKNOWN)
            DbgLog((std::string("EVT: unknown-model ") + h).c_str());
    }
    r.addr = addr; r.team = g_entTeam;
    r.x = p.x; r.y = p.y; r.z = p.z;
    r.seen++; r.lastTick = GetTickCount();
}

static void WriteEntityList()
{
    const std::string path = GameDirFile("entity_list.txt");
    if (path.empty()) return;
    std::ofstream f(path, std::ios::trunc);
    if (!f.is_open()) return;
    const int my = EffectiveMyTeam();
    f << "# " << CHEAT_NAME << " - entity list (ver=" << CHEAT_VERSION << ")\n";
    f << "# local model : " << (g_localModel[0] ? g_localModel : "?") << "\n";
    f << "# my team     : " << (my == TEAM_ZULA ? "ZULA" : my == TEAM_GLADIO ? "GLADIO" : "UNKNOWN")
      << "  auto=" << (g_detectedTeam == TEAM_ZULA ? "ZULA" : g_detectedTeam == TEAM_GLADIO ? "GLADIO" : "UNKNOWN")
      << "  file=" << (g_fileMyTeam == TEAM_ZULA ? "ZULA" : g_fileMyTeam == TEAM_GLADIO ? "GLADIO" : "-") << "\n";
    f << "# enemy only  : " << (EnemyOnly ? "ON" : "OFF") << "\n";
    f << "# TEAM | MODEL | ADDRESS | POS | SEEN | LAST(ms)\n\n";
    for (const auto& kv : g_entityRecords)
    {
        const EntityRecord& r = kv.second;
        const char* team = r.team == TEAM_ZULA ? "ZULA" : r.team == TEAM_GLADIO ? "GLADIO" : "UNKNOWN";
        char line[512];
        snprintf(line, sizeof(line), "[%-7s] %-40s 0x%08X (%.0f,%.0f,%.0f) seen=%llu last=%lu\n",
            team, kv.first.c_str(), r.addr, r.x, r.y, r.z, r.seen, r.lastTick);
        f << line;
    }
    f << "\n# --- UNKNOWN MODELS: copy into characters.txt, pick the right team ---\n";
    int unknown = 0;
    for (const auto& kv : g_entityRecords)
    {
        if (kv.second.team != TEAM_UNKNOWN) continue;
        f << "# ZULA:" << ModelToken(kv.first.c_str()) << "   (or GLADIO:)\n";
        unknown++;
    }
    if (!unknown) f << "# (none)\n";
    f << "\n# characters.txt:  ZULA:CHAR_NAME / GLADIO:CHAR_NAME / MYTEAM:ZULA|GLADIO\n";
    g_dumpDirty = false;
}

void ReloadCharacterOverrides()
{
    std::vector<std::string> z, g;
    int fileTeam = TEAM_UNKNOWN;
    const std::string cfg = GameDirFile("characters.txt");
    if (!cfg.empty())
    {
        std::ifstream f(cfg);
        if (!f.is_open())
        {
            std::ofstream out(cfg);
            if (out.is_open())
                out << "# " << CHEAT_NAME << " - custom character list\n"
                    << "# one per line, no spaces around ':'\n"
                    << "# ZULA:CHAR_NEWMODEL\n"
                    << "# GLADIO:CHAR_NEWMODEL\n"
                    << "# MYTEAM:GLADIO     (when Auto cannot read your FPS_ model)\n"
                    << "# lines starting with # are ignored; edits reload every 3 seconds\n";
        }
        else
        {
            std::string line;
            while (std::getline(f, line))
            {
                const std::string t = TrimAscii(line);
                if (t.empty() || t[0] == '#' || t[0] == ';') continue;
                const std::string up = UpperAscii(t);
                if (up.compare(0, 5, "ZULA:") == 0)
                {
                    const std::string n = UpperAscii(TrimAscii(t.substr(5)));
                    if (!n.empty()) z.push_back(n);
                }
                else if (up.compare(0, 7, "GLADIO:") == 0)
                {
                    const std::string n = UpperAscii(TrimAscii(t.substr(7)));
                    if (!n.empty()) g.push_back(n);
                }
                else if (up.compare(0, 7, "MYTEAM:") == 0)
                {
                    const std::string v = UpperAscii(TrimAscii(t.substr(7)));
                    if (v.compare(0, 4, "ZULA") == 0) fileTeam = TEAM_ZULA;
                    else if (v.compare(0, 6, "GLADIO") == 0) fileTeam = TEAM_GLADIO;
                }
            }
        }
    }
    const bool changed = (z != g_customZula) || (g != g_customGladio) || (fileTeam != g_fileMyTeam);
    g_customZula = std::move(z);
    g_customGladio = std::move(g);
    g_fileMyTeam = fileTeam;
    if (changed)
    {
        if (g_localModel[0])
        {
            const int lt = ClassifyModel(g_localModel);
            if (lt != TEAM_UNKNOWN && lt != g_detectedTeam) g_detectedTeam = lt;
        }
        char b[192];
        snprintf(b, sizeof(b), "EVT: characters.txt zula=%u gladi=%u myteam=%d",
            (unsigned)g_customZula.size(), (unsigned)g_customGladio.size(), g_fileMyTeam);
        DbgLog(b);
        g_dumpDirty = true;
        RefreshTeamFilter();
    }
}

static void EntityListTick()
{
    if (!EntityListLog) { g_elPrev = false; return; }
    const DWORD now = GetTickCount();
    if (!g_elPrev || now - g_lastReloadTick >= 3000)
    {
        g_lastReloadTick = now;
        ReloadCharacterOverrides();
    }
    g_elPrev = true;
    if (g_dumpDirty || now - g_lastDumpTick >= 1000)
    {
        g_lastDumpTick = now;
        WriteEntityList();
    }
}
// ===================== پايان #165 =====================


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
	Vector Pos3;      // #164: موقعیت 3بعدی هدف برای Silent Aim
	float WorldDist = 9999.f; // #166: فاصلهٔ واقعی (متر) برای Aim Priority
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




static ImVec2 pRadar;

VECTOR* vec_for_bone(VECTOR* temp, DWORD ent, const char* bonename) {

	// #144: GetProcAddress به‌ازای هر فراخوانی ≈ 11k بار در هر فریمِ لابی — کشِ یک‌باره
	static FARPROC v30 = NULL;
	if (!v30) v30 = GetProcAddress(GetModuleHandleA("acknex.dll"), (LPCSTR)"vec_for_bone");
	if (v30) ((void(__cdecl*)(VECTOR*, DWORD, const char*))v30)(temp, ent, (char*)bonename);
	else if (temp) { temp->x = 0; temp->y = 0; temp->z = 0; } // رفتارِ سابق (AV → صفر)
	return temp;
}

// #138: صداهای موتور پشت SEH — entity هنگام تعویض رَاند/لود مچ ممکن است
// هم‌زمان آزاد شود (TOCTOU): AV داخل ent_next/vec_for_bone/c_trace = کرش بازی.
// درس UC («تا لود مچ صبر کن / چک پوینتر»): اینجا با رد کردنِ همان فریم جواب می‌دهد.
static DWORD SafeEntNext(DWORD e)
{
	__try { return ent_next(e); }
	__except (1) { return 0; } // AV → حلقهٔ انتیتی تمام می‌شود، فریم رد می‌شود
}
static void SafeBone(VECTOR* out, DWORD ent, const char* name)
{
	__try { vec_for_bone(out, ent, (char*)name); }
	__except (1) { if (out) { out->x = 0; out->y = 0; out->z = 0; } }
}
// #163: شمارنده‌های لاگِ دیباگ — DbgSnapshot هر2s می‌خواند و ریست می‌کند
static int g_dbgAlive = 0, g_dbgBox = 0, g_dbgTrace = 0, g_dbgVis = 0, g_dbgLock = 0, g_dbgFire = 0;
bool g_dbgLog = false; // چک‌باکسِ «Debug Log» تب Misc — Theme.h با extern می‌بیند
double g_dbgFrm = -1.0, g_dbgPres = -1.0; // آخرین frm/pres از بلوک FPS برای SNAP
static void DbgToggles(); // تعریف در انتهای فایل — قبل از فراخوانی در بلوک FPS
static var SafeTrace(VECTOR* a, VECTOR* b, var mode)
{
	g_dbgTrace++;
	__try { var r0 = c_trace(a, b, mode); if (r0 <= 0) g_dbgVis++; return r0; }
	__except (1) { return 1; } // خطا = «دیده نمی‌شود» — محافظه‌کارانه aim رد می‌شود
}

// #168 (از PR #165): c_trace به خودِ مدل هدف هم مثبت میدهد، پس «برخورد» همیشه یعنی
// «دیده نمی‌شود» نیست. اگه برخورد شد، یک بار دیگر تا ۳۰cm پیش از هدف trace میکنیم
// تا برخورد با خودِ هدف از برخورد با دیوار جدا شود. واحدها cm*1024.
static var g_dbgTrace1 = -1, g_dbgTrace2 = -1;
static bool TraceVisible(VECTOR* from, VECTOR* target, var mode)
{
	if (!from || !target) { g_dbgTrace1 = g_dbgTrace2 = 1; return false; }
	const var first = SafeTrace(from, target, mode);
	g_dbgTrace1 = first;
	g_dbgTrace2 = -1;
	if (first <= 0) return true;

	const double dx = (double)target->x - (double)from->x;
	const double dy = (double)target->y - (double)from->y;
	const double dz = (double)target->z - (double)from->z;
	const double length = sqrt(dx * dx + dy * dy + dz * dz);
	if (length <= 1.0) return false;
	const double backoff = (length * 0.25 < 30.0 * 1024.0) ? length * 0.25 : 30.0 * 1024.0;
	const double scale = (length - backoff) / length;
	VECTOR stop = {
		(var)(from->x + dx * scale),
		(var)(from->y + dy * scale),
		(var)(from->z + dz * scale)
	};
	const var second = SafeTrace(from, &stop, mode);
	g_dbgTrace2 = second;
	return second <= 0;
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

	ImGui::Begin(CHEAT_NAME, nullptr,
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoInputs);

	// متن‌ها
	const char* mainText = CHEAT_NAME "  //  v" CHEAT_VERSION;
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
static VECTOR g_visWep = { 0, 0, 0 };   // #157: استخوان Bip01 Weapon بازیکن محلی — منبع trace ویزیبل‌چک (روشِ VenGeFul125)
static bool g_visWepOk = false;          // پیدا نشد → false → SrcPos = LocalPos (رفتار قبلی)
static bool g_afDown = false;            // #158: وضعیت فشردن LMBِ AutoFire
static DWORD g_afTick = 0;               // #158: زمانِ آخرین DOWN — چرخهٔ 250ms برای نیمه‌خودکار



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

void DrawESPBox(Vector Head, Vector Foot, Vector dwColor)
{
	g_dbgBox++; // #163
	Vector Box = Head - Foot;

	if (Box.y < 0)
		Box.y *= -1;

	int BoxWidth = (int)Box.y / 2;

	int DrawX = (int)Head.x - (BoxWidth / 2);
	int DrawY = (int)Head.y;

	DrawColoredRect(DrawX, DrawY, BoxWidth, (int)Box.y, dwColor, 1);
}

// #123/#125: بررسی خوانا بودن حافظه قبل از دسترسی‌های خام (strstr / نوشتن مستقیم / ماتریس)
static bool IsMemReadable(const void* p, size_t n)
{
	if (!p || n == 0) return false;
	MEMORY_BASIC_INFORMATION mbi;
	if (VirtualQuery(p, &mbi, sizeof(mbi)) != sizeof(mbi)) return false;
	if (mbi.State != MEM_COMMIT) return false;
	DWORD prot = mbi.Protect & 0xFF;
	if (prot == PAGE_NOACCESS || prot == 0) return false;
	const unsigned char* end = (const unsigned char*)p + n;
	const unsigned char* mend = (const unsigned char*)mbi.BaseAddress + mbi.RegionSize;
	return end <= mend;
}

// #126: خوانا ≠ نوشتن‌پذیر — PAGE_READONLY از IsMemReadable رد می‌شود ولی write روش AV می‌زند
static bool IsMemWritable(const void* p, size_t n)
{
	if (!p || n == 0) return false;
	MEMORY_BASIC_INFORMATION mbi;
	if (VirtualQuery(p, &mbi, sizeof(mbi)) != sizeof(mbi)) return false;
	if (mbi.State != MEM_COMMIT) return false;
	if (mbi.Protect & PAGE_GUARD) return false;
	DWORD prot = mbi.Protect & 0xFF;
	if (prot == PAGE_READONLY || prot == PAGE_EXECUTE || prot == PAGE_NOACCESS || prot == 0) return false;
	const unsigned char* end = (const unsigned char*)p + n;
	const unsigned char* mend = (const unsigned char*)mbi.BaseAddress + mbi.RegionSize;
	return end <= mend;
}

// #150: probeِ ۱ بایتیِ زیر SEH به‌جای VirtualQuery روی pent — لاگ ver=149 نشان داد
// VirtualQuery روی آدرس‌های لیستِ انتیتی ≈700µs هر فریم است (vq ≈94% از body) در حالی که
// همان تابع روی آدرسِ handle سریع می‌ماند. دسترسی‌های بعدیِ pent همه RPM/SEH/IsMemWritable هستند.
static bool ProbeRead(const void* p)
{
	if (!p) return false;
	__try { volatile unsigned char c = *(const unsigned char*)p; (void)c; return true; }
	__except (1) { return false; }
}

// #125: خواندن u32 کاملاً زیر SEH — سوراخ #123 این بود که خودِ خواندن آفست بیرون __try بود
static uint32_t ReadU32Safe(uint32_t addr)
{
	__try { return *(uint32_t*)addr; }
	__except (1) { return 0; }
}

// #152: کپیِ امنِ نام زیر SEH — جایگزین IsMemReadable (=VirtualQuery ≈35µs هر entity؛ لاگ ver=151:
// com≈21ms ≈ کلِ هزینهٔ همین چکِ همیشه‌فعال بود، نه readmem و نه RootPos — #150/#151 مقصر را عوض کرده بودند).
// خروجی یکسان با #123: ناخوانا → false → entity رد می‌شود؛ strstr روی بافرِ ختم‌شده = بدون AV.
static bool ProbeCopy(char* dst, const void* src)
{
	if (!dst || !src) return false;
	__try { memcpy(dst, src, 63); dst[63] = '\0'; return true; }
	__except (1) { return false; }
}

// #152: نوشتنِ Vector زیر SEH — به‌جای IsMemWritable (VirtualQuery)؛ صفحهٔ فقط‌خواندنی → AV گرفته می‌شود (حفاظتِ #126 پابرجاست)
static void WriteVecSafe(uintptr_t addr, const Vector& v)
{
	__try { *(Vector*)addr = v; }
	__except (1) {}
}


void LoopMatrix()
{
	while (true)
	{
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		if (!AckBase) continue;
		// #125: پک0x243F8C می‌خواند؛ مرجع SmokePremium (کارکن)0x246FF4 — هر دو را امتحان می‌کنیم
		uint32_t matrix_ptr = ReadU32Safe(AckBase + 0x243F8C); //5916C0
		if (!IsMemReadable((const void*)matrix_ptr, sizeof(D3DXMATRIX)))
			matrix_ptr = ReadU32Safe(AckBase + 0x246FF4); // فعال در SmokePremium V2
		if (!IsMemReadable((const void*)matrix_ptr, sizeof(D3DXMATRIX))) continue;
		__try
		{
			D3DXMATRIX Draw = *(D3DXMATRIX*)(matrix_ptr);
			if (Draw._44 != 0.0f)
				TempMatrix = Draw;
		}
		__except (1) {} // آدرس خراب → این ترد کل پروسه را نکشد
	}
}

static void VectorAngles(const Vector& forward, Vector& angles)
{
	if (forward.y == 0.0f && forward.x == 0.0f)
	{
		angles.x = (forward.z > 0.0f) ? 89.9f : -89.9f; // Pitch (up/down)
		angles.y = 0.0f;  //yaw left/right
	}
	else
	{
		angles.x = atan2(forward.z, forward.Length2D()) * -180 / M_PI;
		angles.y = atan2(forward.y, forward.x) * 180 / M_PI;

		if (!std::isfinite(angles.y)) angles.y = 0.f;
		while (angles.y > 180.f) angles.y -= 360.f;
		while (angles.y < -180.f) angles.y += 360.f;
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
	VectorAngles(dst - src, angles); // #166: قبلاً src-dst بود → ۱۸۰ درجه برعکس
	return Vector(angles.y, angles.x, angles.z); // X=Yaw | Y=Pitch (همان ViewAngles)
}

// #166: برگرداندن نتیجه — اگه نوشتن جواب نداد، ایمبات به حرکت ماوس برمیگردد
static bool SetViewAngle(Vector angle)
{
	if (!LocalPlayer) return false;
	writemem(LocalPlayer + 0x3E8, angle, sizeof(angle));
	const Vector check = readmem<Vector>(LocalPlayer + 0x3E8);
	return (fabsf(check.x - angle.x) < 1.0f && fabsf(check.y - angle.y) < 1.0f);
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

// #147: کشِ استخوانِ espskeleton per-entity — refresh هر8 فریم
// 16 فراخوانی موتور ≈ 8.8ms به‌ازای هر بازیکن × ~20 بازیکن ≈ 180ms+ هر فریم
struct SkelCacheEnt { DWORD pent; DWORD frame; BoneData data; };
static SkelCacheEnt g_skelCache[64];
static DWORD g_loopFrame = 0;


// #142: تعداد entityِ آخرین فریم — برای لاگ FPS-timing
static int g_loopEnts = 0;
	// #144: پرچم in-match از ANet+0x2D5F4 (1=مچ، 0=لابی — همان منبعِ #138)
	// gateِ walk در loop() + فیلد inm در لاگِ FPS-timing
static uint32_t g_inmatch = 0;
	// #145: زمانِ جمع‌شدهٔ SafeEntNext در هر فریم — در لاگ nxt/body جدا می‌شود
static double g_tNextMs = 0;
// #148: تایمرهای زیربخشِ body — com (مسیر مشترک هر entity) / bone (فراخوانی استخوان) / play (بلوک دروازه)
static double g_tComMs = 0;
static double g_tBoneMs = 0;
static double g_tPlayMs = 0;
static int g_pEnts = 0;
// #149: تایمرهای کامل — با تقسیم دقیق body هیچ بخشِ ناشناخته‌ای نماند
static double g_tHkMs = 0;   // HandleHotkeysTab4
static double g_tFtMs = 0;   // ApplyFeatures
static double g_tStMs = 0;   // بعد از ApplyFeatures تا شروعِ while (inmatch + اولین ent_next + LocalPos)
static double g_tVqMs = 0;   // هزینهٔ هر تکرارِ حلقه خارج از com/play (IsMemReadable و ...)
static double g_qMarkMs = 0; // لبهٔ شروعِ st
static double g_tDrwMs = 0; // #153: زمانِ drawindexed — بین دو Present جمع، هنگام چاپ خوانده و ریست می‌شود
static double g_tEndMs = 0; // #153: زمانِ endscenee
static LARGE_INTEGER g_qfN = { 0 };
// #166: چهار شاخهٔ تکراری (Zula/Gladio × vis/no-vis × ۳ استخوان) → یک مسیر واحد.
// تمام فیلترها (تیم، فاصله، دید، استخوان) اینجا اعمال میشوند.
static void CollectAimTarget(uint32_t entity, const Vector& localPos,
                             const VECTOR& headBone, float distanceMeters)
{
    const bool teamOk = (g_entTeam == TEAM_ZULA && AimZula) ||
                        (g_entTeam == TEAM_GLADIO && AimGladyo) ||
                        (g_entTeam == TEAM_UNKNOWN && AimZula && AimGladyo);
    if (!teamOk) return;
    if (distanceLimitEnabled && distanceMeters > maxAimbotDistance) return;

    if (visiblecheck && !AimFull && LocalPlayer)
    {
        // c_trace واحد ثابت ۱/۱۰۲۴ میخواهد؛ SrcPos همیشه همهمقیاس EnemyPos شود
        VECTOR src = g_visWepOk ? g_visWep
                                : VECTOR{ _VAR(localPos.x), _VAR(localPos.y), _VAR(localPos.z) };
        VECTOR dst = headBone;
        var mode = IGNORE_ME | IGNORE_SPRITES | NOFOG;
        if (IgnorePassable) mode |= IGNORE_PASSABLE;
        if (!TraceVisible(&src, &dst, mode)) return;
    }

    constexpr float kBoneToWorld = 0.0009765625f; // 1/1024
    Vector aimWorld;
    if (aimbone == 0) // سر
        aimWorld = Vector(headBone.x * kBoneToWorld, headBone.y * kBoneToWorld,
                          headBone.z * kBoneToWorld + 5.f);
    else // گردن / تنه
    {
        aimWorld = readmem<Vector>(entity + 0x3DC);
        aimWorld.z += (aimbone == 1) ? 13.f : -21.f;
    }
    if (!aimWorld.IsValid()) return;

    Vector screen; // مختصات موتور: (x, ارتفاع=z, عمق=y)
    if (!WorldToScreen(Vector(aimWorld.x, aimWorld.z, aimWorld.y), screen, TempMatrix)) return;

    ModelPlayer* target = new ModelPlayer;
    target->Player = screen;
    target->Pos3 = aimWorld;
    target->WorldDist = distanceMeters;
    target->CrossDist = 0.f;
    cPlayerManual.push_back(target);
}

void loop()
{
	{
	RefreshTeamFilter();
	EntityListTick();
	g_loopEnts = 0;
	g_loopFrame++;
	g_tComMs = 0; g_tBoneMs = 0; g_tPlayMs = 0; g_pEnts = 0; // #148: ریست در ابتدای هر فریم (لابی هم صفر چاپ شود)
	g_tHkMs = 0; g_tFtMs = 0; g_tStMs = 0; g_tVqMs = 0; g_qMarkMs = 0; // #149
	if (!g_qfN.QuadPart) QueryPerformanceFrequency(&g_qfN); // #149: فرکانس قبل از تایمرهای pre-walk
		// #123: یک‌بار در هر فریم — قبلاً به‌ازای هر entity اجرا می‌شد (صدها بار در فریم)
		{ LARGE_INTEGER hk0, hk1; QueryPerformanceCounter(&hk0); // #149
		HandleHotkeysTab4();
		QueryPerformanceCounter(&hk1); g_tHkMs = (hk1.QuadPart - hk0.QuadPart) * 1000.0 / (double)g_qfN.QuadPart; }
		{ LARGE_INTEGER ft0, ft1; QueryPerformanceCounter(&ft0); // #149
		ApplyFeatures();
		QueryPerformanceCounter(&ft1); g_tFtMs = (ft1.QuadPart - ft0.QuadPart) * 1000.0 / (double)g_qfN.QuadPart;
		g_qMarkMs = ft1.QuadPart * 1000.0 / (double)g_qfN.QuadPart; }
		// #144: در لابی پیمایش entity بی‌اثر و مرگبار است:
		// 705 اشاره‌گر کهنه × SafeBone(16) ≈ 11k فراخوانی موتور ≈ 500ms هر فریم ← FPS:2..5.
		// hotkeys/ApplyFeatures بالا اجرا شدند؛ walk فقط داخل مچ لازم است.
		g_inmatch = 0xFFFFFFFFu; // ناشناخته (ANet لود نیست) → walk ادامه یابد (رفتار قبل)
		{
			uint32_t anet = (uint32_t)(ULONG_PTR)GetModuleHandleA("ANet.dll");
			if (anet && IsMemReadable((const void*)(anet + 0x2D5F4), 4))
				g_inmatch = *(const uint32_t*)(anet + 0x2D5F4);
		}
		if (g_inmatch == 0) return; // لابیِ قطعی (0) → walk skip؛ مچ(1)/ناشناخته → walk

		pent = SafeEntNext(NULL);
		g_tNextMs = 0;
		Vector LocalPos = readmem<Vector>(LocalPlayer + 0x3DC); // #148: یک‌بار در فریم (قبلاً به‌ازای هر entity)
		if (visiblecheck && LocalPlayer) { // #157: منبع trace = استخوان اسلحه — هر دو انتها در واحدِ استخوان (ثابت) ✓
			SafeBone(&g_visWep, LocalPlayer, "Bip01 Weapon");
			g_visWepOk = (g_visWep.x != 0.f || g_visWep.y != 0.f); // گاردِ thread: MyPos.x/y != 0
		}
		int walkCap = 0; // #145: سقفِ پیمایش — جلوی لیستِ خراب/بی‌انتها (2048 ≫ لیست واقعی)
		{ LARGE_INTEGER st1; QueryPerformanceCounter(&st1); // #149
		g_tStMs = st1.QuadPart * 1000.0 / (double)g_qfN.QuadPart - g_qMarkMs; }
		while (pent && walkCap < 2048)
		{
			walkCap++;
			LARGE_INTEGER qc0, qp0; int inGate = 0, hasC0 = 0; // #148
			LARGE_INTEGER qa, qb; // #145: فقط زمانِ SafeEntNext — body در لاگ = loop − nxt
			if (!g_qfN.QuadPart) QueryPerformanceFrequency(&g_qfN);
			QueryPerformanceCounter(&qa);
			pent = SafeEntNext(pent); //get entity offsets
			QueryPerformanceCounter(&qb);
			g_tNextMs += (qb.QuadPart - qa.QuadPart) * 1000.0 / (double)g_qfN.QuadPart;
			if (pent != NULL && ProbeRead((const void*)pent)) // #150: به‌جای VirtualQuery (~700µs/entity — لاگ ver=149)
			{
				g_loopEnts++;
				QueryPerformanceCounter(&qc0); hasC0 = 1; // #148
				g_tVqMs += (qc0.QuadPart - qb.QuadPart) * 1000.0 / (double)g_qfN.QuadPart; // #149
				auto dwEntityHandle = readmem<uint32_t>(pent + 0xC);

				char hbuf[64]; // #152: کپیِ SEH به‌جای VirtualQuery — علتِ اصلیِ com≈21ms در ver=151
				if (dwEntityHandle != NULL && ProbeCopy(hbuf, (const void*)dwEntityHandle)) // #123: ناخوانا → رد؛ strstr روی بافرِ ختم‌شده
				{
					const char* entity_handle = hbuf;
					g_entTeam = ClassifyModel(entity_handle);
					NoteEntity(entity_handle, pent);
					if (EnemyOnly && g_entTeam != TEAM_UNKNOWN && g_entTeam == EffectiveMyTeam() && !isLocalPlayer)
						continue; // #165: همتيمي — نه باکس، نه والهک، نه ايمبات

#define BombModels strstr(entity_handle, "SIL_BS_M18_MESH") || strstr(entity_handle, "SIL_BG_DUALK4_MESH") || strstr(entity_handle, "SIL_BS_TRP90_MESH") || strstr(entity_handle, "SIL_BF_M84_MESH") || strstr(entity_handle, "SIL_BG_M61_MESH") || strstr(entity_handle, "SIL_BG_C4KUMANDA_MESH") || strstr(entity_handle, "SIL_BG_MK3_MESH") || strstr(entity_handle, "SIL_BG_MK2_MESH")

					if (entity_handle)
					{


						if (bombesp)
						{
							if (BombModels)
							{
								RootPos = readmem<Vector>(pent + 0x3DC); // #151: فقط برای entityهای بمب
								ScreenF = CreateScreen(RootPos);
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
								WriteVecSafe(pent + 0x3DC, Vector{ 999.f, 999.f, 999.f }); // #152: نوشتن زیر SEH — VirtualQuery حذف
							}
						}

						if (isLocalPlayer)
						{
							LocalPlayer = pent;
							if (strcmp(g_localModel, entity_handle) != 0)
							{
								strcpy_s(g_localModel, entity_handle);
								const int localTeam = ClassifyModel(entity_handle);
								if (localTeam != TEAM_UNKNOWN && localTeam != g_detectedTeam)
								{
									g_detectedTeam = localTeam;
									char teamBuf[192];
									snprintf(teamBuf, sizeof(teamBuf), "EVT: auto-team %s from %s",
										localTeam == TEAM_ZULA ? "ZULA" : "GLADIO", g_localModel);
									DbgLog(teamBuf);
									RefreshTeamFilter();
								}
							}
						}


						// #145: فقط بازیکنِ واقعی (لیست تیم‌ها) — SafeBone×16 به‌ازای هر entityِ غیرتیمی ≈ 1ms هدر بود
						if (IsCharacterModel(entity_handle) && pent != LocalPlayer && (g_entTeam != TEAM_UNKNOWN || IncludeUnknown))
						{
							g_pEnts++; inGate = 1; // #148
							QueryPerformanceCounter(&qp0);
							g_tComMs += (qp0.QuadPart - qc0.QuadPart) * 1000.0 / (double)g_qfN.QuadPart;
							{ LARGE_INTEGER qbb0; QueryPerformanceCounter(&qbb0); // #148
							SafeBone(&bHead, pent, (char*)"Bip01 Head");
							if (lookdirection) SafeBone(&bL_Foot, pent, (char*)"Bip01 L Foot");
							LARGE_INTEGER qbb1; QueryPerformanceCounter(&qbb1);
							g_tBoneMs += (qbb1.QuadPart - qbb0.QuadPart) * 1000.0 / (double)g_qfN.QuadPart; }

							int die = readmem<int>(readmem<DWORD>(readmem<DWORD>((uintptr_t)pent + 0x4) + 0x4) + 0x34);
							int DieCustom = readmem<uint32_t>(readmem<uint32_t>(readmem<uint32_t>(readmem<uint32_t>((uintptr_t)pent + 0x4) + 0x4) + 0x4) + 0x34);

							if ((die == 67109120 || DieCustom == 67109120) && ((g_dbgAlive++, 1))) // #163: شمارشِ زنده‌ها // 
							{
								Vector RootPos = readmem<Vector>(pent + 0x3DC); // #151: جلوتر آمد — هم distance هم رسم‌ها

								float distance = LocalPos.DistTo(RootPos) / 100.f;
								char xdist[64];
								sprintf_s(xdist, "%.fm", distance);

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
										if (ANetBase && IsMemWritable((const void*)(ANetBase + 0x2A4D4), sizeof(int))) // #123/#126: load نشده یا فقط‌خواندنی → write نکن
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
										{ // #147: کش per-entity — refresh هر8 فریم
											SkelCacheEnt* sc = NULL;
											for (int si = 0; si < 64 && !sc; si++) if (g_skelCache[si].pent == pent) sc = &g_skelCache[si];
											if (!sc) {
												for (int si = 0; si < 64 && !sc; si++) if (g_skelCache[si].pent == 0) sc = &g_skelCache[si];
												if (!sc) { DWORD oldAge = 0; for (int si = 0; si < 64; si++) { DWORD age = g_loopFrame - g_skelCache[si].frame; if (!sc || age >= oldAge) { sc = &g_skelCache[si]; oldAge = age; } } }
												sc->pent = pent; sc->frame = g_loopFrame - 8; // تازه → همین فریم refresh شود
											}
											if (g_loopFrame - sc->frame >= 8) {
											LARGE_INTEGER qsk0; QueryPerformanceCounter(&qsk0); // #148
												sc->frame = g_loopFrame;
										SafeBone(&sc->data.Head, pent, (char*)"Bip01 Head");
										SafeBone(&sc->data.Spine2, pent, (char*)"Bip01 Spine2");
										SafeBone(&sc->data.Spine, pent, (char*)"Bip01 Spine");
										SafeBone(&sc->data.Pelvis, pent, (char*)"Bip01 Pelvis");
										SafeBone(&sc->data.L_UpArm, pent, (char*)"Bip01 L UpperArm");
										SafeBone(&sc->data.L_ForeArm, pent, (char*)"Bip01 L Forearm");
										SafeBone(&sc->data.L_Hand, pent, (char*)"Bip01 L Hand");
										SafeBone(&sc->data.R_UpArm, pent, (char*)"Bip01 R UpperArm");
										SafeBone(&sc->data.R_ForeArm, pent, (char*)"Bip01 R Forearm");
										SafeBone(&sc->data.R_Hand, pent, (char*)"Bip01 R Hand");
										SafeBone(&sc->data.L_Thigh, pent, (char*)"Bip01 L Thigh");
										SafeBone(&sc->data.L_Calf, pent, (char*)"Bip01 L Calf");
										SafeBone(&sc->data.L_Foot, pent, (char*)"Bip01 L Foot");
										SafeBone(&sc->data.R_Thigh, pent, (char*)"Bip01 R Thigh");
										SafeBone(&sc->data.R_Calf, pent, (char*)"Bip01 R Calf");
										SafeBone(&sc->data.R_Foot, pent, (char*)"Bip01 R Foot");
											LARGE_INTEGER qsk1; QueryPerformanceCounter(&qsk1); g_tBoneMs += (qsk1.QuadPart - qsk0.QuadPart) * 1000.0 / (double)g_qfN.QuadPart;
											}
											bones = sc->data;
										}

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
											SafeBone(&bHead, pent, (char*)"Bip01 Head");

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
											SafeBone(&bHead, pent, (char*)"Bip01 Head");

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

									if ((Aimbot || AimFull || AutoLock || AutoFire) && ShowMenu == false)
										CollectAimTarget(pent, LocalPos, bHead, distance);

								}
							}
						}
					}
				}
			}
		{ LARGE_INTEGER qce; QueryPerformanceCounter(&qce); // #148
		if (inGate) g_tPlayMs += (qce.QuadPart - qp0.QuadPart) * 1000.0 / (double)g_qfN.QuadPart;
		else if (hasC0) g_tComMs += (qce.QuadPart - qc0.QuadPart) * 1000.0 / (double)g_qfN.QuadPart;
		else g_tVqMs += (qce.QuadPart - qb.QuadPart) * 1000.0 / (double)g_qfN.QuadPart; }
		}
	}
}


// #143: اعلانِ LogMessage — تعریفِ بدنه در انتهای فایل (~2211) است؛
// فراخوانیِ FPS-timing داخل presentt پیش از آن می‌آید، پس اعلان لازم است
void LogMessage(const std::string& message);

HRESULT APIENTRY presentt(IDirect3DDevice9* pDevice, const RECT* pSourceRect, const RECT* pDestRect, HWND hDestWindowOverride, const RGNDATA* pDirtyRegion)
{
	// اگر Device معتبر نیست، عمل پیش‌فرض را انجام می‌دهیم
	if (pDevice == nullptr) return presento(pDevice, pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion);

	// #142: زمان‌سنجی فریم — هر2 ثانیه یک‌بار در لاگ تا مقصرِ FPS از لاگ مشخص شود
	static LARGE_INTEGER qf = { 0 }, q0, q1, q2, q3, q4, q5, qA, qB; // #149: qA/qB دورِ دقیقِ loop()
	static DWORD qLastLog = 0;
	if (!qf.QuadPart) QueryPerformanceFrequency(&qf);
	QueryPerformanceCounter(&q0);

	// یک بار Setup و خط ایجاد شود
	if (setup) {
		D3DXCreateLine(pDevice, &Line2);  // ایجاد خط (Line)
		setup = false;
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

	// مدیریت مقداردهی منابع (تنها یکبار ایجاد شوند)
	static bool create = false;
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

	// بررسی وجود کلید INSERT برای نمایش/پنهان کردن منو
	if (GetAsyncKeyState(VK_INSERT) & 1)
	{
		ShowMenu = !ShowMenu;
		create = false;  // جلوگیری از دوباره‌سازی منابع اضافی هنگام باز/بسته شدن منو
	}

	// آماده کردن فریم ImGui
	ImGui_ImplDX9_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();

	QueryPerformanceCounter(&q1);
	if (ShowMenu)
	{
		RenderZ();
		pDevice->GetViewport(&viewPort);
		pDevice->GetViewport(&g_ViewPort);
		Tema();     // احتمالا برای نمایش تم خاصی
		InputHandler();
		// #157: یک اندازهٔ ثابت برای همهٔ تب‌ها — زنجیرهٔ قبلی (elseِ آخر برنده بود)
		// باعث پرشِ اندازه هنگام تعویض تب می‌شد و Tab1/Tab4 هرگز اعمال نمی‌شدند.
		ImGui::SetNextWindowSize(ImVec2(650, 430), ImGuiCond_Always);


		if (ImGui::Begin(CHEAT_NAME, NULL, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus))
		{
			HmenuRender();  // رندر داخلی منوی شما
		}
		ImGui::End();
	}

	QueryPerformanceCounter(&q2);
	// رندر کردن FOV دایره و رادار
	pRadar.x = ScreenCenterX + 298;
	pRadar.y = ScreenCenterY - ScreenCenterY + 80;

	// رندر کردن اطلاعات ESP
	ImGui::Begin("##Background", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar);
	QueryPerformanceCounter(&qA); // #149
	loop();  // اجرای حلقه اصلی برای رندر
	QueryPerformanceCounter(&qB); // #149
	auto draw = ImGui::GetOverlayDrawList();

	if (circlefov)
	{
		// رندر کردن دایره FOV برای قابلیت هدف‌گیری خودکار
		draw->AddCircle(ImVec2(ScreenCenterX, ScreenCenterY), AimFovRadius(), ImGui::ColorConvertFloat4ToU32(circlecolor), 100, 1.0f);
	}
	ImGui::End();

	// اتمام و رندر فریم ImGui
	QueryPerformanceCounter(&q3);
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
		if (engine_getscript && esseknameactive) esseknameactive(); // #123: بدون null-check صدا زده می‌شد (اگر اسکریپت نبود → call NULL)
	}

	// رندر فریم ImGui با استفاده از DirectX 9
	ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
	QueryPerformanceCounter(&q4);

	// فراخوانی ارائه اصلی (Original Present)
	// #142: خلاصهٔ زمانِ فریم در لاگ (هر2 ثانیه):
	//   orig بالا  → خودِ بازی/دستگاه کند است (نه مال ما)
	//   loop بالا  → حلقهٔ entity/اسکن‌ها/فراخوانی موتور (ents همان تعداد entity است)
	//   menu بالا  → رندر منو · imgui بالا → رندر overlay/NameEsp
	QueryPerformanceCounter(&q5);
	// #153: خودِ Present اصلی (همگام‌سازی GPU/swap) قبلاً هیچ‌جا اندازه‌گیری نمی‌شد —
	// به‌همین‌دلیل لاگ ver=152 می‌گفت total=0.5ms ولی FPS واقعی 60-80 بود (باقی‌مانده همین‌جا + drawindexed بود).
	LARGE_INTEGER pr0, pr1;
	QueryPerformanceCounter(&pr0);
	HRESULT presHr = presento(pDevice, pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion);
	QueryPerformanceCounter(&pr1);
	auto toMs = [](LARGE_INTEGER a, LARGE_INTEGER b, LARGE_INTEGER freq) {
		return (b.QuadPart - a.QuadPart) * 1000.0 / (double)freq.QuadPart;
	};
	double presMs = toMs(pr0, pr1, qf);
	// #153: میانگینِ زمانِ فریم بین دو لاگ (1000/frm = FPS واقعی)
	static LARGE_INTEGER prevQ0 = { 0 };
	static double frmSum = 0.0; static int frmN = 0;
	if (prevQ0.QuadPart) { frmSum += toMs(prevQ0, q0, qf); frmN++; }
	prevQ0 = q0;
	{
		DWORD nowMs = GetTickCount();
		if (qLastLog == 0 || nowMs - qLastLog >= 2000)
		{
			qLastLog = nowMs;
			double frmAvg = frmN ? frmSum / frmN : 0.0;
			frmSum = 0.0; frmN = 0;
			char tl[768]; // #149/#153
			double lpMs = toMs(qA, qB, qf); // #149: مدتِ دقیقِ خودِ loop()
			double begMs = toMs(q2, q3, qf) - lpMs; // #149: بیرونِ loop (ImGui::Begin/End + رادار)
			double othMs = (lpMs - g_tNextMs) - (g_tHkMs + g_tFtMs + g_tStMs + g_tVqMs + g_tComMs + g_tPlayMs); // #149: باید ≈0 شود
			snprintf(tl, sizeof(tl),
				"FPS-timing: total=%.1f misc=%.1f menu=%.1f loop=%.1f imgui=%.1f orig=%.1f ents=%d menuOpen=%d inm=%lu nxt=%.1f body=%.1f lp=%.1f beg=%.1f hk=%.1f feat=%.1f st=%.1f vq=%.1f com=%.1f play=%.1f bone=%.1f pents=%d oth=%.1f frm=%.1f drw=%.1f end=%.1f pres=%.1f wh=%d nm=%d ver=168",
				toMs(q0, q5, qf), toMs(q0, q1, qf), toMs(q1, q2, qf),
				toMs(q2, q3, qf), toMs(q3, q4, qf), toMs(q4, q5, qf),
				g_loopEnts, ShowMenu ? 1 : 0, (unsigned long)g_inmatch,
				g_tNextMs, toMs(q2, q3, qf) - g_tNextMs,
				lpMs, begMs, g_tHkMs, g_tFtMs, g_tStMs, g_tVqMs,
				g_tComMs, g_tPlayMs, g_tBoneMs, g_pEnts, othMs,
				frmAvg, g_tDrwMs, g_tEndMs, presMs, Wallhack ? 1 : 0, NameEspAktif ? 1 : 0);
			LogMessage(tl);
			// #163: لاگِ جامعِ دیباگ — HEADER یک‌بار · TOGGLES هر2s · SNAP فقط با چک‌باکس Debug Log
			{
				static bool hdrDone = false;
				if (!hdrDone) { hdrDone = true; DbgHeader(); }
				g_dbgFrm = frmAvg; g_dbgPres = presMs;
				DbgToggles();
				if (g_dbgLog) DbgSnapshot();
				else { g_dbgAlive = g_dbgBox = g_dbgTrace = g_dbgVis = g_dbgLock = g_dbgFire = 0; }
				static bool pMenu = false;
				static uint32_t pInm = 0xFFFFFFFFu;
				static uint32_t pLp = 0;
				if (ShowMenu != pMenu) { pMenu = ShowMenu; DbgLog(pMenu ? "EVT: menu OPEN" : "EVT: menu CLOSE"); }
				if (g_inmatch != pInm) { char eb[80]; snprintf(eb, sizeof(eb), "EVT: inmatch %lu -> %lu", (unsigned long)pInm, (unsigned long)g_inmatch); pInm = g_inmatch; DbgLog(eb); }
				if (LocalPlayer != pLp) { char eb[80]; snprintf(eb, sizeof(eb), "EVT: LocalPlayer 0x%X -> 0x%X", pLp, LocalPlayer); pLp = LocalPlayer; DbgLog(eb); }
			}
		}
		g_tDrwMs = 0; g_tEndMs = 0; // #153: ریستِ هر فریم
	}
	return presHr;
}
HRESULT APIENTRY drawindexed(IDirect3DDevice9* pDevice, D3DPRIMITIVETYPE Type, INT BaseVertexIndex, UINT MinVertexIndex, UINT NumVertices, UINT startIndex, UINT primCount)
{
	LARGE_INTEGER dw0; QueryPerformanceCounter(&dw0); // #153
	static LARGE_INTEGER dwf = { 0 }; if (!dwf.QuadPart) QueryPerformanceFrequency(&dwf);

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
				LogAobOnce("CNoRecoil", CNoRecoil); // #163
				if (CNoRecoil)
				{
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CNoRecoil), &NorecoilOFF, sizeof(NorecoilOFF), NULL);

					norecoilptr = 1;
				}
			}
		}
		if (norecoilptr == 1)
		{
			SafeSelfPatch(CNoRecoil, ONAray, sizeof(ONAray), "NoRecoil");
			norecoilptr = 2;
		}

	}
	else {
		if (norecoilptr == 1 || norecoilptr == 2)
		{
			SafeSelfPatch(CNoRecoil, NorecoilOFF, sizeof(NorecoilOFF), "NoRecoil"); // restore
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
				LogAobOnce("CNoSpread", CNoSpread); // #163
				if (CNoSpread)
				{
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CNoSpread), &NospreadOFF, sizeof(NospreadOFF), NULL);

					nospreadptr = 1;
				}
			}
		}
		if (nospreadptr == 1)
		{
			SafeSelfPatch(CNoSpread, ONAray, sizeof(ONAray), "NoSpread");
			nospreadptr = 2;
		}

	}
	else {
		if (nospreadptr == 1 || nospreadptr == 2)
		{
			SafeSelfPatch(CNoSpread, NospreadOFF, sizeof(NospreadOFF), "NoSpread");
			nospreadptr = 0;
		}
	}

	if (FastTrigger > 0)
	{
		if (FastTriggerptr == 0) {

			if (CFastTrigger)
			{
				FastTriggerptr = 1;
			}
			else {
				CFastTrigger = ScanProc(Signature::FastTrigger, Signature::FastTriggerMask);
				LogAobOnce("CFastTrigger", CFastTrigger); // #163
				if (CFastTrigger)
				{
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CFastTrigger), &FastTriggerOFF, sizeof(FastTriggerOFF), NULL);

					FastTriggerptr = 1;
				}
			}
		}
		if (FastTriggerptr == 1)
		{
			SafeSelfPatch(CFastTrigger, ONAray, sizeof(ONAray), "FastTrigger");
			FastTriggerptr = 2;
		}

	}
	else {
		if (FastTriggerptr == 1 || FastTriggerptr == 2)
		{
			SafeSelfPatch(CFastTrigger, FastTriggerOFF, sizeof(FastTriggerOFF), "FastTrigger");
			FastTriggerptr = 0;
		}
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
				LogAobOnce("CBurstPistol", CBurstPistol); // #163
				if (CBurstPistol)
				{
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CBurstPistol), &BurstPistolOFF, sizeof(BurstPistolOFF), NULL);

					BurstPistolptr = 1;
				}
			}
		}
		if (BurstPistolptr == 1)
		{
			SafeSelfPatch(CBurstPistol, ONAray, sizeof(ONAray), "BurstPistol");
			BurstPistolptr = 2;
		}

	}
	else {
		if (BurstPistolptr == 1 || BurstPistolptr == 2)
		{
			SafeSelfPatch(CBurstPistol, BurstPistolOFF, sizeof(BurstPistolOFF), "BurstPistol");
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
				LogAobOnce("CFastWeapon", CFastWeapon); // #163
				if (CFastWeapon)
				{
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CFastWeapon), &FastWeaponOFF, sizeof(FastWeaponOFF), NULL);

					fastswptr = 1;
				}
			}
		}
		if (fastswptr == 1)
		{
			SafeSelfPatch(CFastWeapon, ONAray, sizeof(ONAray), "FastWeaponSwitch");
			fastswptr = 2;
		}

	}
	else {
		if (fastswptr == 1 || fastswptr == 2)
		{
			SafeSelfPatch(CFastWeapon, FastWeaponOFF, sizeof(FastWeaponOFF), "FastWeaponSwitch");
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
				LogAobOnce("CSpam1", CSpam1); // #163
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
			SafeSelfPatch(CSpam1, NewSpamValue, sizeof(NewSpamValue), "Spam");
			SafeSelfPatch((void*)(uintptr_t)CSpam2, NewSpamValue, sizeof(NewSpamValue), "Spam");
			spamptr = 2;
		}
	}
	else {
		if (spamptr == 1 || spamptr == 2)
		{
			// بازگرداندن مقادیر اصلی اسپم
			SafeSelfPatch(CSpam1, Spam1, sizeof(Spam1), "Spam");
			SafeSelfPatch((void*)(uintptr_t)CSpam2, Spam2, sizeof(Spam2), "Spam");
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
				LogAobOnce("CAfk", CAfk); // #163
				if (CAfk)
				{
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CAfk), &AfkOFF, sizeof(AfkOFF), NULL);

					afkptr = 1;
				}
			}
		}
		if (afkptr == 1)
		{
			SafeSelfPatch(CAfk, ONAray, sizeof(ONAray), "AntiAFK");
			afkptr = 2;
		}

	}
	else
	{
		if (afkptr == 1 || afkptr == 2)
		{
			SafeSelfPatch(CAfk, AfkOFF, sizeof(AfkOFF), "AntiAFK");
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
				LogAobOnce("CNoReload", CNoReload); // #163
				if (CNoReload)
				{
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CNoReload), &NoreloadOFF, sizeof(NoreloadOFF), NULL);

					noreloadptr = 1;
				}
			}
		}
		if (noreloadptr == 1)
		{
			SafeSelfPatch(CNoReload, RapidSnip, sizeof(RapidSnip), "NoReload");
			noreloadptr = 2;
		}

	}
	else {
		if (noreloadptr == 1 || noreloadptr == 2)
		{
			SafeSelfPatch(CNoReload, NoreloadOFF, sizeof(NoreloadOFF), "NoReload");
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
				LogAobOnce("CFov", CFov); // #163
				if (CFov)
				{
					ReadProcessMemory(GetCurrentProcess(), (LPVOID)(CFov), &FovOFF, sizeof(FovOFF), NULL);

					fovptr = 1;
				}
			}
		}
		if (fovptr == 1)
		{
			SafeSelfPatch(CFov, FovON, sizeof(FovON), "Fov");
			fovptr = 2;
		}

	}
	else {
		if (fovptr == 1 || fovptr == 2)
		{
			SafeSelfPatch(CFov, FovOFF, sizeof(FovOFF), "Fov");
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
	{ LARGE_INTEGER dw1; QueryPerformanceCounter(&dw1); g_tDrwMs += (dw1.QuadPart - dw0.QuadPart) * 1000.0 / (double)dwf.QuadPart; } // #153
	return draww(pDevice, Type, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex, primCount);
}

#include <windows.h>

static double g_aimRemX = 0.0, g_aimRemY = 0.0; // #166: باقیماندهٔ اعشاری حرکت ماوس

void CLeft(float dwx, float dwy) {
	g_dbgLock++; // #163
	INPUT input = { 0 };
	input.type = INPUT_MOUSE;
	input.mi.dx = (LONG)dwx;
	input.mi.dy = (LONG)dwy;
	input.mi.dwFlags = MOUSEEVENTF_MOVE;
	SendInput(1, &input, sizeof(INPUT));
}

static void ReleaseAutoFire()
{
	if (!g_afDown) return;
	INPUT up = { 0 }; up.type = INPUT_MOUSE; up.mi.dwFlags = MOUSEEVENTF_LEFTUP;
	SendInput(1, &up, sizeof(INPUT));
	g_afDown = false;
}

HRESULT APIENTRY endscenee(IDirect3DDevice9* pDevice)
{
	LARGE_INTEGER en0; QueryPerformanceCounter(&en0); // #153
	static LARGE_INTEGER enf = { 0 }; if (!enf.QuadPart) QueryPerformanceFrequency(&enf);
	bool afLocked = false;
	bool keyHeld = false;
	if (selectedItem == 0) keyHeld = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
	else if (selectedItem == 1) keyHeld = (GetAsyncKeyState(VK_CAPITAL) & 0x8000) != 0;
	else if (selectedItem == 2) keyHeld = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
	else if (selectedItem == 3) keyHeld = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
	else if (selectedItem == 4) keyHeld = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
	else if (selectedItem == 5) keyHeld = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;

	const bool aimOn = (Aimbot || AimFull || AutoLock || AutoFire) && !ShowMenu;
	const bool act = AimFull || AutoLock || keyHeld || AutoFire;
	const float fovRadius = AimFovRadius();

	UINT BestTarget = (UINT)-1;
	double bestScore = 1e300;
	float bestCrossDist = 1e9f;

	if (!cPlayerManual.empty() && aimOn)
	{
		for (size_t i = 0; i < cPlayerManual.size(); i++)
		{
			ModelPlayer* target = cPlayerManual[i];
			if (!target) continue;
			const float dx = target->Player.x - ScreenCenterX;
			const float dy = target->Player.y - ScreenCenterY;
			target->CrossDist = sqrtf(dx * dx + dy * dy); // #166: دایرهای، مثل دایرهٔ رسمشده
			if (target->CrossDist > fovRadius) continue;

			double score = 0.0;
			if (aimPriority == 1)      score = target->WorldDist;                          // نزدیکترین دشمن
			else if (aimPriority == 2) score = (double)target->CrossDist + (double)target->WorldDist * 2.0;
			else                       score = target->CrossDist;                          // نزدیکترین به کراسهر
			if (score < bestScore)
			{
				bestScore = score;
				BestTarget = (UINT)i;
				bestCrossDist = target->CrossDist;
			}
		}

		if (BestTarget != (UINT)-1 && act)
		{
			afLocked = true;
			const ModelPlayer* target = cPlayerManual[BestTarget];
			const double dx = target->Player.x - ScreenCenterX;
			const double dy = target->Player.y - ScreenCenterY;
			bool aimedSilently = false;
			if (SilentAim)
			{
				const Vector lp3 = LocalPlayer ? readmem<Vector>(LocalPlayer + 0x3DC) : Vector{ 0.f, 0.f, 0.f };
				aimedSilently = SetViewAngle(CalcAngle(lp3, target->Pos3));
				g_aimRemX = g_aimRemY = 0.0;
			}
			if (!aimedSilently)
			{
				// #166: smooth زیر ۱ قبلاً ۳٫۳ برابر اورشوت میداد؛ باقیماندهٔ اعشاری هم
				// تو int گم میشد و با smooth بالا ایمبات هیچوقت به هدف نمیرسید.
				const double smoothing = AimFull ? 1.0 : (double)(aimsmooth < 1.f ? 1.f : aimsmooth);
				const double wantX = dx / smoothing + g_aimRemX;
				const double wantY = dy / smoothing + g_aimRemY;
				const LONG moveX = (LONG)wantX;
				const LONG moveY = (LONG)wantY;
				g_aimRemX = wantX - (double)moveX;
				g_aimRemY = wantY - (double)moveY;
				if (moveX || moveY) CLeft((float)moveX, (float)moveY);
			}
		}
	}
	for (ModelPlayer* target : cPlayerManual) delete target;
	cPlayerManual.clear();

	// #166: Auto Shoot فقط وقتی قفل واقعاً روی هدف نشسته (یا Aim Full / Silent Aim)
	const bool onTarget = afLocked && (AimFull || SilentAim || bestCrossDist <= aimLockTolerance);
	const bool firing = (AimFull || AutoFire) && onTarget && act && !ShowMenu;
	if (firing)
	{
		const DWORD period = (DWORD)(AimFull ? AimFullFireMs : 250);
		const DWORD now = GetTickCount();
		if (!g_afDown)
		{
			INPUT down = { 0 }; down.type = INPUT_MOUSE; down.mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
			SendInput(1, &down, sizeof(INPUT));
			g_afDown = true;
			g_afTick = now;
			g_dbgFire++;
		}
		else if (now - g_afTick >= period)
		{
			INPUT pulse[2] = { 0 };
			pulse[0].type = INPUT_MOUSE; pulse[0].mi.dwFlags = MOUSEEVENTF_LEFTUP;
			pulse[1].type = INPUT_MOUSE; pulse[1].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
			SendInput(2, pulse, sizeof(INPUT));
			g_afTick = now;
			g_dbgFire++;
		}
	}
	else ReleaseAutoFire();

	{ LARGE_INTEGER en1; QueryPerformanceCounter(&en1); g_tEndMs = (en1.QuadPart - en0.QuadPart) * 1000.0 / (double)enf.QuadPart; } // #153
	return endsceneo(pDevice);
}

// #121: لاگ‌نویسی مثل نسخهٔ کاریِ خودمان (کنار بازی / کنار DLL / TEMP / Public)
static std::string SelfLogFile(const char* name) {
	if (!Hand) return "";
	char mod[MAX_PATH] = { 0 };
	if (!GetModuleFileNameA(Hand, mod, MAX_PATH)) return "";
	std::string m(mod);
	size_t pos = m.find_last_of('\\');
	if (pos == std::string::npos) return "";
	return m.substr(0, pos + 1) + name;
}

// #137: وضعيت مالكيت/unload — قبل از GU/UnhookEverything تعريف شود (C2065)
static HANDLE g_ownerMutex = NULL;
static bool   g_ownerHere = false;
static bool   g_hooksLive = false;

void LogMessage(const std::string& message) {
	std::string line = "[" + std::to_string(GetTickCount()) + "ms] " + message;
	char exePath[MAX_PATH] = { 0 };
	if (GetModuleFileNameA(NULL, exePath, MAX_PATH)) {
		std::string e(exePath);
		size_t p = e.find_last_of('\\');
		if (p != std::string::npos) {
			std::ofstream gf(e.substr(0, p + 1) + "che2323at.log", std::ios_base::app);
			if (gf.is_open()) { gf << line << std::endl; gf.close(); return; }
		}
	}
	std::string self = SelfLogFile("kminject.log");
	if (!self.empty()) {
		std::ofstream f(self, std::ios_base::app);
		if (f.is_open()) { f << line << std::endl; f.close(); return; }
	}
	char tempPath[MAX_PATH];
	DWORD n = GetTempPathA(MAX_PATH, tempPath);
	if (n && n < MAX_PATH) {
		std::ofstream tf(std::string(tempPath) + "kminject.log", std::ios_base::app);
		if (tf.is_open()) { tf << line << std::endl; tf.close(); }
	}
	std::ofstream logFile("C:\\Users\\Public\\che2323at.log", std::ios_base::app);
	if (logFile.is_open()) { logFile << message << std::endl; logFile.close(); }
}
// ===================== #163: لاگِ جامعِ دیباگ =====================
// فایل: che2323at_dbg.log کنارِ خودِ بازی (هدر لاگها برند Depapex دارد). همیشه: HEADER(یک‌بار) · TOGGLES(فقط هنگام تغییر) · رویدادها.
// با چک‌باکس Debug Log: SNAP هر2s (entityها/trace/aimbot/ماتریس/فریم) + SNAP فوری هنگام روشن کردن.
void DbgLog(const std::string& message)
{
	std::string line = "[DBG " + std::to_string(GetTickCount()) + "ms] " + message;
	char exePath[MAX_PATH] = { 0 };
	if (GetModuleFileNameA(NULL, exePath, MAX_PATH)) {
		std::string e(exePath);
		size_t p = e.find_last_of('\\');
		if (p != std::string::npos) {
			std::ofstream gf(e.substr(0, p + 1) + "che2323at_dbg.log", std::ios_base::app);
			if (gf.is_open()) { gf << line << std::endl; return; }
		}
	}
	std::ofstream pub("C:\\\\Users\\\\Public\\\\che2323at_dbg.log", std::ios_base::app);
	if (pub.is_open()) pub << line << std::endl;
}

void DbgHeader()
{
	char b[1024];
	HMODULE zula = GetModuleHandleA(NULL);
	HMODULE anet = GetModuleHandleA("ANet.dll");
	HMODULE d3 = GetModuleHandleA("d3d9.dll");
	ScanModuleInfo zulaInfo;
	ScanModuleInfo acknexInfo;
	const bool zulaOk = GetKnownModuleInfo(zula, "zula.exe", zulaInfo);
	const bool acknexOk = GetKnownModuleInfo((HMODULE)AckBase, "acknex.dll", acknexInfo);
	uint32_t m1 = AckBase ? ReadU32Safe(AckBase + 0x243F8C) : 0;
	uint32_t m2 = AckBase ? ReadU32Safe(AckBase + 0x246FF4) : 0;
	int eCt = GetProcAddress((HMODULE)AckBase, "c_trace") ? 1 : 0;
	int eVb = GetProcAddress((HMODULE)AckBase, "vec_for_bone") ? 1 : 0;
	int eEn = GetProcAddress((HMODULE)AckBase, "ent_next") ? 1 : 0;
	int eGv = GetProcAddress((HMODULE)AckBase, "engine_getvar") ? 1 : 0;
	snprintf(b, sizeof(b),
		"HEADER name=Depapex ver=168 pid=%lu zula=%p zula_size=0x%lX acknex=%p acknex_size=0x%lX ANet=%p d3d9=%p mtx1=%p mtx2=%p exp(c_trace=%d vec_for_bone=%d ent_next=%d engine_getvar=%d) inm=%lu",
		GetCurrentProcessId(), (void*)zula,
		(unsigned long)(zulaOk ? zulaInfo.size : 0), (void*)AckBase,
		(unsigned long)(acknexOk ? acknexInfo.size : 0), (void*)anet, (void*)d3,
		(void*)(uintptr_t)m1, (void*)(uintptr_t)m2, eCt, eVb, eEn, eGv,
		(unsigned long)g_inmatch);
	DbgLog(b);
}

void DbgSnapshot()
{
	char b[760];
	uint32_t lp = LocalPlayer;
	Vector lv;
	if (lp) lv = readmem<Vector>(lp + 0x3DC);
	else { lv.x = 0.f; lv.y = 0.f; lv.z = 0.f; }
	uint32_t mp = AckBase ? ReadU32Safe(AckBase + 0x243F8C) : 0;
	int mok = (mp && IsMemReadable((const void*)mp, sizeof(D3DXMATRIX))) ? 1 : 0;
	snprintf(b, sizeof(b),
		"SNAP ver=168 inm=%lu menu=%d lp=0x%X pos=(%.0f,%.0f,%.0f) ents=%d players=%d alive=%d boxes=%d trace=%d vis=%d tr1=%ld tr2=%ld locks=%d fires=%d mtx=%d vpx=%u vpy=%u frm=%.1f pres=%.1f",
		(unsigned long)g_inmatch, ShowMenu ? 1 : 0, lp, lv.x, lv.y, lv.z,
		g_loopEnts, g_pEnts, g_dbgAlive, g_dbgBox, g_dbgTrace, g_dbgVis, g_dbgTrace1, g_dbgTrace2, g_dbgLock, g_dbgFire,
		mok, (unsigned)g_ViewPort.Width, (unsigned)g_ViewPort.Height, g_dbgFrm, g_dbgPres);
	DbgLog(b);
	g_dbgTrace1 = g_dbgTrace2 = -1;
	g_dbgAlive = g_dbgBox = g_dbgTrace = g_dbgVis = g_dbgLock = g_dbgFire = 0;
}

static void DbgToggles()
{
	static char last[700] = "";
	char b[700];
	snprintf(b, sizeof(b),
		"box=%d wall=%d skel=%d look=%d line=%d name=%d dist=%d radar=%d ant=%d bomb=%d smoke=%d aim=%d aZula=%d aGladyo=%d lock=%d fire=%d silent=%d vis=%d fovC=%d norecoil=%d nospread=%d wswap=%d spam=%d afk=%d fovCh=%d ping=%d ftrig=%d speed=%d knife=%d reload=%d full=%d enemy=%d elist=%d unk=%d my=%d det=%d firems=%d pass=%d prio=%d tol=%d fovr=%d",
		EspBox2D ? 1 : 0, Wallhack ? 1 : 0, espskeleton ? 1 : 0, lookdirection ? 1 : 0,
		espline ? 1 : 0, NameEspAktif ? 1 : 0, espdistance ? 1 : 0, radar ? 1 : 0,
		EspAntenna ? 1 : 0, bombesp ? 1 : 0, nosmoke ? 1 : 0, Aimbot ? 1 : 0,
		AimZula ? 1 : 0, AimGladyo ? 1 : 0, AutoLock ? 1 : 0, AutoFire ? 1 : 0, SilentAim ? 1 : 0,
		visiblecheck ? 1 : 0, circlefov ? 1 : 0, NoRecoil ? 1 : 0, NoSpread ? 1 : 0,
		FastWeaponSwitch ? 1 : 0, Spammmm ? 1 : 0, AntiAFK ? 1 : 0, FovChanger ? 1 : 0,
		antiping ? 1 : 0, FastTrigger ? 1 : 0, SpeedHack ? 1 : 0, FastKnife ? 1 : 0, FastReload ? 1 : 0,
		AimFull ? 1 : 0, EnemyOnly ? 1 : 0, EntityListLog ? 1 : 0, IncludeUnknown ? 1 : 0,
		GetEffectiveMyTeam(), g_detectedTeam, AimFullFireMs,
		IgnorePassable ? 1 : 0, aimPriority, (int)aimLockTolerance, (int)AimFovRadius());
	if (strcmp(b, last) != 0) {
		strcpy_s(last, b);
		DbgLog((std::string("TOGGLES: ") + b).c_str());
	}
}

// هر الگوی AoB فقط یک‌بار لاگ می‌شود (ScanProc کش می‌کند ولی هر فریم دوباره صدا زده می‌شود)
void LogAobOnce(const char* name, char* addr)
{
	static const char* seen[48];
	static int nSeen = 0;
	for (int i = 0; i < nSeen; i++) if (seen[i] == name) return;
	if (nSeen < 48) seen[nSeen++] = name;

	char b[384];
	if (!addr)
	{
		snprintf(b, sizeof(b), "AoB %-16s = NOT-FOUND", name);
	}
	else
	{
		ScanModuleInfo module;
		if (GetKnownModuleForAddress(addr, 1, module))
		{
			const uintptr_t rva = reinterpret_cast<uintptr_t>(addr) - module.base;
			snprintf(b, sizeof(b),
				"AoB %-16s = 0x%p module=%s RVA=0x%lX base=0x%p image=0x%lX",
				name, (void*)addr, module.name, (unsigned long)rva,
				(void*)module.base, (unsigned long)module.size);
		}
		else
		{
			// Keep an address in the log for diagnosis, but make it explicit that
			// it is not a patchable match.  Never silently label it as an AoB hit.
			snprintf(b, sizeof(b), "AoB %-16s = INVALID address=0x%p module=UNKNOWN", name, (void*)addr);
		}
	}
	DbgLog(b);
}

// Fail-closed patch primitive for all AoB sites.  A scanner result is useful
// only when the complete write range is still inside a known PE image and a
// committed memory region.  Protection is changed only for the write and the
// bytes are read back before reporting success.
bool SafeSelfPatch(void* address, const void* bytes, SIZE_T size, const char* feature)
{
	const char* label = feature ? feature : "unknown";
	if (!address || !bytes || size == 0 || size > 0x1000)
	{
		char line[192];
		snprintf(line, sizeof(line), "PATCH %s rejected: invalid arguments", label);
		DbgLog(line);
		return false;
	}

	ScanModuleInfo module;
	if (!GetKnownModuleForAddress(address, size, module))
	{
		char line[256];
		snprintf(line, sizeof(line), "PATCH %s rejected: address=0x%p outside zula.exe/acknex.dll",
			label, address);
		DbgLog(line);
		return false;
	}

	const uintptr_t begin = reinterpret_cast<uintptr_t>(address);
	if (size > (std::numeric_limits<uintptr_t>::max)() - begin)
		return false;
	const uintptr_t end = begin + static_cast<uintptr_t>(size);

	MEMORY_BASIC_INFORMATION mbi = {};
	if (VirtualQuery(address, &mbi, sizeof(mbi)) != sizeof(mbi))
	{
		char line[192];
		snprintf(line, sizeof(line), "PATCH %s rejected: VirtualQuery failed @0x%p", label, address);
		DbgLog(line);
		return false;
	}

	const uintptr_t regionBegin = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
	const uintptr_t regionSize = static_cast<uintptr_t>(mbi.RegionSize);
	const uintptr_t regionEnd = (regionSize <= (std::numeric_limits<uintptr_t>::max)() - regionBegin)
		? regionBegin + regionSize : 0;
	const DWORD protection = mbi.Protect & 0xFF;
	if (mbi.State != MEM_COMMIT || (mbi.Protect & PAGE_GUARD) || protection == PAGE_NOACCESS ||
		protection == 0 || regionEnd == 0 || begin < regionBegin || end > regionEnd)
	{
		char line[256];
		snprintf(line, sizeof(line), "PATCH %s rejected: memory range is not one committed region @0x%p",
			label, address);
		DbgLog(line);
		return false;
	}

	DWORD oldProtection = 0;
	if (!VirtualProtect(address, size, PAGE_EXECUTE_READWRITE, &oldProtection))
	{
		char line[192];
		snprintf(line, sizeof(line), "PATCH %s rejected: VirtualProtect failed @0x%p", label, address);
		DbgLog(line);
		return false;
	}

	SIZE_T written = 0;
	const BOOL writeOk = WriteProcessMemory(GetCurrentProcess(), address, bytes, size, &written);
	FlushInstructionCache(GetCurrentProcess(), address, size);
	DWORD restoreProtection = 0;
	const BOOL restoreOk = VirtualProtect(address, size, oldProtection, &restoreProtection);

	std::vector<BYTE> actual(size);
	SIZE_T read = 0;
	const BOOL readOk = ReadProcessMemory(GetCurrentProcess(), address, actual.data(), size, &read);
	const bool verified = writeOk && written == size && restoreOk && readOk && read == size &&
		memcmp(actual.data(), bytes, size) == 0;
	if (!verified)
	{
		char line[320];
		snprintf(line, sizeof(line),
			"PATCH %s failed: write=%d/%lu restore=%d verify=%d module=%s RVA=0x%lX",
			label, writeOk ? 1 : 0, (unsigned long)written, restoreOk ? 1 : 0,
			verified ? 1 : 0, module.name,
			(unsigned long)(begin - module.base));
		DbgLog(line);
		return false;
	}
	return true;
}

// #140: IAT خودمان را با حقیقتِ داخلِ بازی پر می‌کنیم. کمینجکت (درایورِ walk-free،
// فقط اسمِ اِکسِ اصلی را جواب می‌دهد — GLE=1168) نمی‌تواند base های dll را ببیند و
// ممکن است آدرسِ محلیِ خودش را در IAT نوشته باشد. GetModuleHandle/GetProcAddress
// داخلِ خودِ بازی همیشه درست‌اند — باید قبل از اولین استفاده اجرا شود:
// Direct3DCreate9 / هوک‌ها / MiniDumpWriteDump.
static void PatchOurImports()
{
	if (!Hand) return;
	BYTE* img = (BYTE*)Hand;
	IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)img;
	if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;
	IMAGE_NT_HEADERS32* nt = (IMAGE_NT_HEADERS32*)(img + dos->e_lfanew);
	if (nt->Signature != IMAGE_NT_SIGNATURE) return;
	DWORD ilt = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
	if (!ilt) return;
	int patched = 0, missing = 0;
	for (IMAGE_IMPORT_DESCRIPTOR* desc = (IMAGE_IMPORT_DESCRIPTOR*)(img + ilt); desc->Name; desc++)
	{
		const char* mod = (const char*)(img + desc->Name);
		HMODULE hm = GetModuleHandleA(mod);
		if (!hm) { missing++; continue; }
		DWORD* thunks = desc->OriginalFirstThunk
			? (DWORD*)(img + desc->OriginalFirstThunk) : (DWORD*)(img + desc->FirstThunk);
		DWORD* iat = (DWORD*)(img + desc->FirstThunk);
		DWORD oldProt = 0;
		VirtualProtect(iat, 0x2000, PAGE_EXECUTE_READWRITE, &oldProt); // best-effort
		for (DWORD t = 0; thunks[t]; t++)
		{
			FARPROC p = NULL;
			if (thunks[t] & IMAGE_ORDINAL_FLAG32)
				p = GetProcAddress(hm, MAKEINTRESOURCEA(thunks[t] & 0xFFFF));
			else {
				IMAGE_IMPORT_BY_NAME* ibn = (IMAGE_IMPORT_BY_NAME*)(img + (thunks[t] & 0x7FFFFFFF));
				p = GetProcAddress(hm, ibn->Name);
			}
			if (p && (DWORD)(ULONG_PTR)p != iat[t]) {
				iat[t] = (DWORD)(ULONG_PTR)p;
				patched++;
			}
		}
	}
	LogMessage("IAT-patch: " + std::to_string(patched) + " slot(s) corrected, "
		+ std::to_string(missing) + " module(s) not loaded yet");
}

DWORD WINAPI GU(LPVOID)
{
	// #121: license/kill-switch block removed - a dead server would ExitProcess the game
	Sleep(1000); // #124: از10ثانیه (یادگار بلوک لایسنسِ حذف‌شده) به1ثانیه
	while (!GetModuleHandleA("d3d9.dll")) {
		Sleep(200);
	}
	AckBase = (DWORD)GetModuleHandleA("acknex.dll");
	LogMessage("GU: d3d9 loaded, acknex resolved");
	// #140: ماژول‌هایی که کمینجکت هنگام map ندید (هنوز لود نشده بودند) را همین‌جا
	// از داخلِ بازی لود/صبر می‌کنیم، بعد کل IAT را با حقیقتِ بازی اصلاح می‌کنیم.
	// GU روی تردِ جدا می‌رود (CreateThread داخل DllMain → Sleep(1000) اول) پس
	// loader lock آزاد است و LoadLibrary امن است.
	if (!GetModuleHandleA("d3dx9_43.dll")) LoadLibraryA("d3dx9_43.dll");
	if (!GetModuleHandleA("dbghelp.dll")) LoadLibraryA("dbghelp.dll");
	for (int i = 0; i < 25 && (!GetModuleHandleA("d3dx9_43.dll") || !GetModuleHandleA("dbghelp.dll")); i++)
		Sleep(200); // حداکثر5ثانیه — اگر LoadLibrary هم نشد، بازی خودش لودشان می‌کند
	PatchOurImports();
	ReloadCharacterOverrides(); // #165: اسمهاي اضافهشده تو characters.txt
	std::thread(LoopMatrix).detach();
	IDirect3D9* d3d = Direct3DCreate9(D3D_SDK_VERSION);
	if (d3d == NULL)
	{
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
	HRESULT result = d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, d3dpp.hDeviceWindow,
		D3DCREATE_SOFTWARE_VERTEXPROCESSING, &d3dpp, &d3ddev);
	if (result != D3D_OK || d3ddev == NULL)
	{
		MessageBoxA(NULL, "Failed to create D3D Device!", "Error", MB_OK | MB_ICONERROR);
		if (d3d) d3d->Release();
		DestroyWindow(d3dpp.hDeviceWindow);
		return 0;
	}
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
	LogMessage("GU: vtable decoded (Present=17 EndScene=42)");
	Sleep(500); // #124
	LogMessage("GU: attaching 7 detours...");
	if (DetourTransactionBegin() != NO_ERROR) {
		MessageBoxA(NULL, "Failed to begin detour transaction", "Error", MB_OK | MB_ICONERROR);
		d3ddev->Release();
		d3d->Release();
		DestroyWindow(d3dpp.hDeviceWindow);
		return 0;
	}
	DetourUpdateThread(GetCurrentThread());
	if (DetourAttach(&(LPVOID&)SetStreamSource_orig, (PBYTE)SetStreamSource_hook) != NO_ERROR) {
		OutputDebugStringA("Failed to hook SetStreamSource\n");
		DetourTransactionAbort();
	}
	if (DetourAttach(&(LPVOID&)SetVertexDeclaration_orig, (PBYTE)SetVertexDeclaration_hook) != NO_ERROR) {
		OutputDebugStringA("Failed to hook SetVertexDeclaration\n");
		DetourTransactionAbort();
	}
	if (DetourAttach(&(LPVOID&)SetVertexShader_orig, (PBYTE)SetVertexShader_hook) != NO_ERROR) {
		OutputDebugStringA("Failed to hook SetVertexShader\n");
		DetourTransactionAbort();
	}
	if (DetourAttach(&(LPVOID&)draww, (PBYTE)drawindexed) != NO_ERROR) {
		OutputDebugStringA("Failed to hook DrawIndexedPrimitive\n");
		DetourTransactionAbort();
	}
	if (DetourAttach(&(LPVOID&)presento, (PBYTE)presentt) != NO_ERROR) {
		OutputDebugStringA("Failed to hook Present\n");
		DetourTransactionAbort();
	}
	if (DetourAttach(&(LPVOID&)Reset_orig, (PBYTE)Reset_hook) != NO_ERROR) {
		OutputDebugStringA("Failed to hook Reset\n");
		DetourTransactionAbort();
	}
	if (DetourAttach(&(LPVOID&)endsceneo, (PBYTE)endscenee) != NO_ERROR) {
		OutputDebugStringA("Failed to hook EndScene\n");
		DetourTransactionAbort();
	}
	if (DetourTransactionCommit() != NO_ERROR) {
		OutputDebugStringA("Failed to commit detour transaction\n");
		d3ddev->Release();
		d3d->Release();
		DestroyWindow(d3dpp.hDeviceWindow);
		return 0;
	}

	g_hooksLive = true; // #137: فقط وقتی واقعاً attach شد — UnhookEverything حق ندارد detach نزند
	// #121: سیگنال hooks-OK برای probe کمینجکت (ایونت Local\che_dll_hooks)
	{
		HANDLE he = CreateEventA(NULL, TRUE, FALSE, "Local\\che_dll_hooks");
		if (he) SetEvent(he);
	}
	LogMessage("hooks-OK:7 hooks attached (pack structure)");

	d3ddev->Release();
	d3d->Release();
	DestroyWindow(d3dpp.hDeviceWindow);

	return 1;
}


// #137: آزادسازی آبجکت‌های وابسته به دستگاه — UC301579/65979: قبل از Reset حتماً
// آزاد کن؛ بازسازی تنبل در presentt (چک‌های NULL) فقط روی دستگاهِ سالم انجام می‌شود.
// نگه‌داشتنِ آبجکتِ دستگاهِ قدیمی بعد از Reset (alt-tab/رزولوشن) = AV در اولین Draw.
void ReleaseD3DXObjects()
{
	__try
	{
		if (Line1) { Line1->Release(); Line1 = NULL; }
		if (Line2) { Line2->Release(); Line2 = NULL; }
		if (g_pLine) { g_pLine->Release(); g_pLine = NULL; }
		if (g_pFont) { g_pFont->Release(); g_pFont = NULL; }
		if (DrawCursor) { DrawCursor->Release(); DrawCursor = NULL; }
	}
	__except (1) {}
	setup = true; // تا presentt دوباره Line2 را بسازد
}
// #127/#130/#132: مدرکِ کرش — سه لایه:
//  [1] گزارشِ TXT با بافرِ استک و WriteFile — بدون heap، بدون dbghelp → همیشه ساخته می‌شود.
//     (علتِ فایلِ0 بایتِ #127: MiniDumpWriteDump/LogMessage روی خودِ تردِ کرش → قفل/خرابیِ heap =
//     خشکیدن یا مرگِ بی‌لاگ. داخلِ فیلتر دیگر هیچ heap/dbghelp نیست.)
//  [2] minidump در تردِ جدا (CrashDumpWorker) با سقفِ8 ثانیه — قفلِ heap فریز نمی‌دهد؛
//     فایلِ .part تا کامل شدن rename نمی‌شود (دامپِ ناقص دیگر «0 بایتِ گمراه‌کننده» نیست).
//  [3] ثبت با SetUnhandledExceptionFilter (top-levelِ پروسه، فقط استثنایِ دست‌نخورده) از طریق
//     GetProcAddress (headerها gate شده‌اند — C3861).
#define CRASH_MAX_MODS 128 // #135:64 کافی نبود — d3dref9/ANet از لیست می‌برید شدند
#define CRASH_MAX_HITS 40

struct CrashMod { uint32_t base; uint32_t size; char name[48]; };
static CrashMod g_crashMods[CRASH_MAX_MODS];
static volatile LONG g_crashModN = 0;
static EXCEPTION_POINTERS g_epCopy; // فقط pointerها کپی می‌شود؛ اهداف در تردِ کرش‌اند و آن ترد زیر Sleep می‌خوابد
static DWORD g_crashTid = 0;
static char g_crashBase[MAX_PATH] = { 0 }; // بدون پسوند — فیلتر می‌سازد، worker می‌خواند
static HANDLE g_dumpReq = NULL;
static volatile LONG g_dumpPhase = 0; // 0=در انتظار 1=درخواست شد 2=تمام
static LONG (WINAPI* g_oldFilter)(PEXCEPTION_POINTERS) = NULL; // #134: فیلترِ قبلیِ خودِ بازی

static const char* CrashModOf(uint32_t addr, uint32_t* rva)
{
	for (LONG i = 0; i < g_crashModN; i++)
		if (addr >= g_crashMods[i].base && addr < g_crashMods[i].base + g_crashMods[i].size)
		{
			if (rva) *rva = addr - g_crashMods[i].base;
			return g_crashMods[i].name;
		}
	return NULL;
}

// لیستِ ماژول‌ها از PEB (x86: FS:[0x30]) — بدون heap؛ فقط از داخلِ __tryِ CrashWriteTxt صدا زده می‌شود
static void CrashCollectMods()
{
	g_crashModN = 0;
	uint32_t peb = __readfsdword(0x30);
	if (!peb) return;
	uint32_t ldr = *(uint32_t*)(peb + 0x0C);
	if (!ldr) return;
	uint32_t head = ldr + 0x14; // InMemoryOrderModuleList
	uint32_t flink = *(uint32_t*)head;
	for (int i = 0; i < CRASH_MAX_MODS && flink && flink != head; i++)
	{
		uint32_t e = flink - 0x08; // InMemoryOrderLinks در LDR+0x08
		uint32_t base = *(uint32_t*)(e + 0x18);
		uint32_t size = *(uint32_t*)(e + 0x20); // SizeOfImage (x86)
		if (base && size >= 0x1000 && size < 0x40000000u)
		{
			CrashMod& m = g_crashMods[g_crashModN];
			m.base = base;
			m.size = size;
			uint32_t buf = *(uint32_t*)(e + 0x30); // BaseDllName.Buffer
			int n = (int)(*(uint16_t*)(e + 0x2C)) / 2; // Length (بایت)
			if (n > 47) n = 47;
			if (n < 0) n = 0;
			for (int c = 0; c < n; c++)
			{
				unsigned int w = ((const unsigned short*)buf)[c];
				m.name[c] = (w >= 32 && w < 127) ? (char)w : '?';
			}
			m.name[n] = 0;
			if (!m.name[0]) wsprintfA(m.name, "mod%d", g_crashModN);
			g_crashModN++;
		}
		flink = *(uint32_t*)flink;
	}
}

// گزارشِ TXT — کاملاً POD (فقط بافرِ استک + WriteFile)؛ کل بدنه زیر SEH تا هرگز کرش را بدتر نکند
static void CrashWriteTxt(PEXCEPTION_POINTERS ep, const char* base)
{
	__try
	{
		char path[MAX_PATH], line[640];
		DWORD w = 0;
		wsprintfA(path, "%s.txt", base);
		HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
		if (h == INVALID_HANDLE_VALUE) return;
		CrashCollectMods();
		wsprintfA(line, "=== zula crash report (#132 in-DLL) ===\r\n"); WriteFile(h, line, lstrlenA(line), &w, NULL);
		wsprintfA(line, "uptime: %lu ms | modules: %ld\r\n", GetTickCount(), g_crashModN); WriteFile(h, line, lstrlenA(line), &w, NULL);
		// #135: وضعیتِ فیچرها در لحظهٔ کرش — برای رد کردن/محکوم کردنِ نوشتن‌های ما بدونِ تستِ دستی
		// #138: پرچم in-match از ANet+0x2D5F4 (UC Zula thread: 1=مچ، 0=لابی —
		// صداهای موتور بیرون از مچ کرش می‌دهند) — برای فهمِ بعدیِ همین گزارش.
		uint32_t anetB = (uint32_t)(ULONG_PTR)GetModuleHandleA("ANet.dll");
		uint32_t inmatch = 0xFFFFFFFFu; // 4294967295 = نامشخص (ANet لود نیست/نخوانده)
		if (anetB && IsMemReadable((const void*)(anetB + 0x2D5F4), 4))
			inmatch = *(const uint32_t*)(anetB + 0x2D5F4);
		wsprintfA(line, "features: antiping=%d nosmoke=%d aim=%d nameesp=%d wallhack=%d esp2d=%d radar=%d inmatch=%lu\r\n",
			antiping ? 1 : 0, nosmoke ? 1 : 0, Aimbot ? 1 : 0, NameEspAktif ? 1 : 0,
			Wallhack ? 1 : 0, EspBox2D ? 1 : 0, radar ? 1 : 0, (unsigned long)inmatch);
		WriteFile(h, line, lstrlenA(line), &w, NULL);
		if (ep && ep->ExceptionRecord)
		{
			uint32_t ea = (uint32_t)(ULONG_PTR)ep->ExceptionRecord->ExceptionAddress;
			uint32_t rva = 0;
			const char* mn = CrashModOf(ea, &rva);
			wsprintfA(line, "ExceptionCode: 0x%08lX\r\nExceptionAddress: 0x%08lX -> %s+0x%X\r\n",
				(unsigned long)ep->ExceptionRecord->ExceptionCode, ea, mn ? mn : "?", rva);
			WriteFile(h, line, lstrlenA(line), &w, NULL);
			if (ep->ExceptionRecord->ExceptionCode == 0xC0000005 && ep->ExceptionRecord->NumberParameters >= 2)
			{
				uint32_t fa = (uint32_t)(ULONG_PTR)ep->ExceptionRecord->ExceptionInformation[1];
				uint32_t frva = 0;
				const char* fmn = CrashModOf(fa, &frva);
				wsprintfA(line, "AV: %s at 0x%08lX -> %s+0x%X\r\n",
					ep->ExceptionRecord->ExceptionInformation[0] ? "WRITE" : "READ", fa, fmn ? fmn : "?", frva);
				WriteFile(h, line, lstrlenA(line), &w, NULL);
			}
		}
		if (ep && ep->ContextRecord)
		{
			wsprintfA(line, "Eip=0x%08lX Esp=0x%08lX Ebp=0x%08lX\r\n",
				(unsigned long)ep->ContextRecord->Eip, (unsigned long)ep->ContextRecord->Esp, (unsigned long)ep->ContextRecord->Ebp);
			WriteFile(h, line, lstrlenA(line), &w, NULL);
		}
		for (LONG i = 0; i < g_crashModN; i++)
		{
			wsprintfA(line, "mod: %s base=0x%08lX size=0x%08lX\r\n",
				g_crashMods[i].name, (unsigned long)g_crashMods[i].base, (unsigned long)g_crashMods[i].size);
			WriteFile(h, line, lstrlenA(line), &w, NULL);
		}
		// اسکنِ استک: کلماتی که داخلِ ماژول‌اند = کاندیدای return-address
		// (ebp این کدِ بازی گلوبال است — frame-walk ممکن نیست؛ PR #114)
		if (ep && ep->ContextRecord)
		{
			uint32_t sp = ep->ContextRecord->Esp & ~3u;
			int hits = 0;
			for (uint32_t a = sp; a < sp + 0x4000 && hits < CRASH_MAX_HITS; a += 4)
			{
				if (!IsMemReadable((const void*)a, 4)) continue;
				uint32_t v = *(uint32_t*)a;
				uint32_t rva = 0;
				const char* mn = CrashModOf(v, &rva);
				if (mn)
				{
					wsprintfA(line, "stack: %s+0x%X\r\n", mn, rva);
					WriteFile(h, line, lstrlenA(line), &w, NULL);
					hits++;
				}
			}
		}
		wsprintfA(line, "=== end ===\r\n"); WriteFile(h, line, lstrlenA(line), &w, NULL);
		CloseHandle(h);
	}
	__except (1) {} // گزارش best-effort است — هرگز خودش کرش را بدتر نکند
}

// تردِ جدا برای dbghelp — اگر heapِ تردِ کرش قفل باشد اینجا هم می‌خشکد، ولی فیلتر بعد از8 ثانیه
// رها می‌شود (فریز نمی‌دهد) و TXT ساخته‌شده سرِ جایش است
static DWORD WINAPI CrashDumpWorker(LPVOID)
{
	for (;;)
	{
		WaitForSingleObject(g_dumpReq, INFINITE);
		if (!g_crashBase[0]) { InterlockedExchange(&g_dumpPhase, 2); continue; }
		char part[MAX_PATH], fin[MAX_PATH];
		wsprintfA(part, "%s.dmp.part", g_crashBase);
		wsprintfA(fin, "%s.dmp", g_crashBase);
		HANDLE h = CreateFileA(part, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
		if (h != INVALID_HANDLE_VALUE)
		{
			MINIDUMP_EXCEPTION_INFORMATION mei;
			mei.ThreadId = g_crashTid;
			mei.ExceptionPointers = &g_epCopy;
			mei.ClientPointers = FALSE;
			MINIDUMP_TYPE type = (MINIDUMP_TYPE)(
				MiniDumpWithThreadInfo |
				MiniDumpWithIndirectlyReferencedMemory |
				MiniDumpWithUnloadedModules);
			BOOL ok = MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), h, type, &mei, NULL, NULL);
			if (!ok) {
				char em[96];
				wsprintfA(em, "CrashDump: MiniDumpWriteDump FAILED GLE=%lu", GetLastError());
				LogMessage(em); // #136: چرا دامپ ناقص می‌شد؟ علت را لاگ کن
			}
			CloseHandle(h);
			DeleteFileA(fin);
			if (ok && MoveFileA(part, fin)) { /* کامل شد */ }
			else DeleteFileA(part); // ناقص → پاک، نه0 بایتِ گمراه‌کننده
		}
		InterlockedExchange(&g_dumpPhase, 2);
	}
	return 0;
}

static LONG CALLBACK CrashDumpWriter(PEXCEPTION_POINTERS ep)
{
	static volatile LONG done = 0;
	if (InterlockedCompareExchange(&done, 1, 0) != 0)
		return g_oldFilter ? g_oldFilter(ep) : EXCEPTION_CONTINUE_SEARCH; // فقط یک‌بار + #134 زنجیره
	char dir[MAX_PATH] = { 0 };
	if (!GetTempPathA(MAX_PATH, dir))
		return g_oldFilter ? g_oldFilter(ep) : EXCEPTION_CONTINUE_SEARCH; // #134
	SYSTEMTIME st;
	GetLocalTime(&st);
	wsprintfA(g_crashBase, "%szula_crash_%04d-%02d-%02d_%02d-%02d-%02d",
		dir, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
	CrashWriteTxt(ep, g_crashBase); // لایهٔ1: همیشه — بدون heap/dbghelp
	if (g_dumpReq && ep && ep->ExceptionRecord && ep->ContextRecord) // لایهٔ2: دامپِ جدا
	{
		g_epCopy = *ep;
		g_crashTid = GetCurrentThreadId();
		InterlockedExchange(&g_dumpPhase, 1);
		SetEvent(g_dumpReq);
		for (int i = 0; i < 80 && g_dumpPhase != 2; i++) // حداکثر8 ثانیه
			Sleep(100);
	}
	// #134: فیلترِ قبلیِ بازی را زنجیره بزن — رفتارِ اصلیِ بازی (پیام/گزارشِ خودش) حفظ شود
	if (g_oldFilter)
		return g_oldFilter(ep);
	return EXCEPTION_CONTINUE_SEARCH; // بدون فیلترِ قبلی: رفتارِ پیش‌فرضِ سیستم (WER)
}

// #137: بازکردنِ ایمنِ هوک‌ها (مکملِ پین) — سه درس از منبع:
//  [1] microsoft/Detours#364: همهٔ تردهای در حال اجرا را DetourUpdateThread کن
//      (فقط تردِ خودِ ما کافی نیست — تردِ دیگری وسطِ تابعِ هدف = کرش بعد از unload).
//  [2] UC csgo-unload: بازگرداندنِ WndProc کور = race — فقط اگر هنوز مالکیم برگردان.
//  [3] detach فقط وقتی واقعاً وصل است (g_hooksLive)؛ کپیِ دومِ DLL مالک نیست.
static void UnhookEverything(){
	// #158: رها کردن LMBِ AutoFire قبل از هر چیز — دکمه گیر نکند
	if (g_afDown)
	{
		INPUT afI = { 0 }; afI.type = INPUT_MOUSE; afI.mi.dwFlags = MOUSEEVENTF_LEFTUP;
		SendInput(1, &afI, sizeof(INPUT));
		g_afDown = false;
	}
	if (g_hooksLive)
	{
		__try
		{
			if (DetourTransactionBegin() == NO_ERROR) {
				DetourUpdateThread(GetCurrentThread());
				HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
				if (snap != INVALID_HANDLE_VALUE)
				{
					THREADENTRY32 te;
					te.dwSize = sizeof(te);
					DWORD selfPid = GetCurrentProcessId();
					DWORD selfTid = GetCurrentThreadId();
					if (Thread32First(snap, &te))
					{
						do
						{
							if (te.th32OwnerProcessID == selfPid && te.th32ThreadID != selfTid)
							{
								HANDLE th = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, te.th32ThreadID);
								if (th)
								{
									DetourUpdateThread(th);
									CloseHandle(th);
								}
							}
						} while (Thread32Next(snap, &te));
					}
					CloseHandle(snap);
				}
				DetourDetach(&(LPVOID&)SetStreamSource_orig, (PBYTE)SetStreamSource_hook);
				DetourDetach(&(LPVOID&)SetVertexDeclaration_orig, (PBYTE)SetVertexDeclaration_hook);
				DetourDetach(&(LPVOID&)SetVertexShader_orig, (PBYTE)SetVertexShader_hook);
				DetourDetach(&(LPVOID&)draww, (PBYTE)drawindexed);
				DetourDetach(&(LPVOID&)presento, (PBYTE)presentt);
				DetourDetach(&(LPVOID&)Reset_orig, (PBYTE)Reset_hook);
				DetourDetach(&(LPVOID&)endsceneo, (PBYTE)endscenee);
				DetourTransactionCommit();
			}
		}
		__except (1) {}
		g_hooksLive = false;
	}
	if (game_hwnd && game_wndproc) {
		if ((WNDPROC)GetWindowLongPtr(game_hwnd, GWLP_WNDPROC) == WndProc)
			SetWindowLongPtr(game_hwnd, GWLP_WNDPROC, (LONG_PTR)game_wndproc);
		game_wndproc = NULL;
	}
	if (g_ownerMutex) {
		CloseHandle(g_ownerMutex);
		g_ownerMutex = NULL;
	}
	g_ownerHere = false;
}

extern "C" __declspec(dllexport) BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
	switch (ul_reason_for_call) {
	case DLL_PROCESS_ATTACH: { // آکولاد — محلی‌ها از case بعدی رد نشوند (C2360)
		Hand = hModule;
		DisableThreadLibraryCalls(hModule);
		// #136: پینِ image — شل‌کدِ fallback (FreeLibrary با اسم d3dref9.dll) حق ندارد
		// کپیِ زندهٔ هوک‌شده را unmap کند؛ refcount هرگز به صفر نمی‌رسد.
		{
			HMODULE hPin = NULL;
			if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
				(LPCWSTR)&DllMain, &hPin))
				LogMessage("DllMain: module pinned (FreeLibrary-safe)");
			else
				LogMessage("DllMain: pin FAILED (GetModuleHandleExW)");
		}
		// #121: سیگنال DllMain-attach برای probe کمینجکت (ایونت Local\che_dll_attach)
		HANDLE ea = CreateEventA(NULL, TRUE, FALSE, "Local\\che_dll_attach");
		if (ea) SetEvent(ea);
		LogMessage("DllMain: PROCESS_ATTACH (pack structure)");
		// #137: مالکیت تکی — کپی دوم (تزریق مجدد) نباید دوباره هوک بزند؛
		// زنجیرهٔ detour روی کدِ کپیِ قبلی = کرش (الگوی UC unload).
		g_ownerMutex = CreateMutexA(NULL, FALSE, "Local\\che2323at_owner");
		if (g_ownerMutex && GetLastError() == ERROR_ALREADY_EXISTS)
		{
			LogMessage("DllMain: duplicate load - hooks skipped (previous copy owns the hooks)");
			CloseHandle(g_ownerMutex);
			g_ownerMutex = NULL;
			return TRUE;
		}
		g_ownerHere = true;
		// #130/#131: ثبتِ سراسریِ top-level filter — GetProcAddress تا به gate بودنِ headerها (WINVER) وابسته نباشیم.
		// #131: امضای درست: SetUnhandledExceptionFilter(LPTOP_LEVEL_EXCEPTION_FILTER) → LPTOP_LEVEL_EXCEPTION_FILTER
		// یعنی «گیرنده» خودش pointer به filter است — typedef قبلی «filterِ خام» بود و C2664 می‌داد.
		typedef LONG (WINAPI* FilterFn)(PEXCEPTION_POINTERS); // همان امضای CrashDumpWriter
		typedef FilterFn (WINAPI* SetFilterFn)(FilterFn);       // خودِ SetUnhandledExceptionFilter
		HMODULE k32f = GetModuleHandleA("kernel32.dll");
		SetFilterFn setFilter = k32f ? (SetFilterFn)GetProcAddress(k32f, "SetUnhandledExceptionFilter") : NULL;
		if (setFilter)
		{
			g_oldFilter = setFilter(CrashDumpWriter); // #134: overwrite نکن — فیلترِ قبلیِ بازی برگردد و زنجیره شود
			g_dumpReq = CreateEventA(NULL, FALSE, FALSE, NULL); // #132: سیگنالِ تردِ جدا برای dbghelp
			if (g_dumpReq)
			{
				HANDLE wt = CreateThread(NULL, 0, CrashDumpWorker, NULL, 0, NULL);
				if (wt) CloseHandle(wt);
				else LogMessage("CrashDump: worker thread FAILED");
			}
			else LogMessage("CrashDump: dump event FAILED");
			LogMessage("CrashDump: unhandled-exception filter installed");
		}
		else
			LogMessage("CrashDump: SetUnavailable (GetProcAddress kernel32 failed)");
		CreateThread(NULL, 0, GU, NULL, 0, NULL);
		break;
	}
	case DLL_THREAD_ATTACH:
	case DLL_THREAD_DETACH:
		break;
	case DLL_PROCESS_DETACH:
		// #136/#137: فقط unloadِ دینامیک (lpReserved==NULL) و فقط نسخهٔ مالک؛
		// pin این مسیر را عملاً غیرفعال می‌کند (شل‌کد FreeLibrary نمی‌تواند unmap کند).
		if (lpReserved == NULL && g_ownerHere)
			UnhookEverything();
		break;
	}
	return TRUE;
}