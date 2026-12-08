#include "Theme.h"
#include "Renderer.h"
#include "W2S.h"
#include "Aimbot.h"
#include <algorithm>

// ========== Color definitions ==========
ImVec4 esprenk = ImVec4(0.7f, 0.0f, 0.0f, 1.0f);
ImVec4 esprenkg = ImVec4(0.0f, 1.0f, 1.0f, 1.0f);
ImVec4 skeletonrenk = ImVec4(0.7f, 0.0f, 0.0f, 1.0f);
ImVec4 skeletonrenkg = ImVec4(0.0f, 1.0f, 1.0f, 1.0f);
ImVec4 esplinerenk = ImVec4(1.0f, 0.7137f, 0.7569f, 1.0f);
ImVec4 esplinerenkg = ImVec4(0.0f, 1.0f, 1.0f, 1.0f);

// ========== Feature flags ==========
bool EspBox2D = false;
bool espskeleton = false;
bool espline = false;
bool espdistance = false;
bool lookdirection = false;
bool EspAntenna = false;
bool bombesp = false;
bool radar = false;
bool Aimbot = false;
bool Zula = true;
bool Gladyo = true;

// ========== Aimbot settings ==========
int aimbone = 0;
float aimfov = 60.0f;
float aimsmooth = 2.0f;
int selectedItem = 0;
const char* aimkey[] = { "Ctrl", "Capslock", "Shift", "Alt", "LMB", "RMB" };
const char* bones[] = { "Head", "Body", "Foot" };

// ========== Misc features ==========
static bool antiping = false;
static bool FastTrigger = false;
static bool SpeedHack = false;
static bool FastKnife = false;
static bool FastReload = false;
static bool FixReload = false;
static bool PauseHeight = false;
static bool Wallhack = false;
static bool NoRecoil = false;
static bool NoSpread = false;
static bool FastWeaponSwitch = false;
static bool AntiAFK = false;
static bool FovChanger = false;
static bool NameEspAktif = false;
static bool nosmoke = false;
static bool circlefov = false;
static bool Spammmm = false;
static int SpeedPercentage = 1;
static int FastKnifeLevel = 1;
static int FastReloadLevel = 1;

// ========== Hotkey system ==========
FeatureHotkey hotkeysTab4[] = {
    { &antiping,     false, 0 },
    { &FastTrigger,  false, 0 },
    { &SpeedHack,    false, 0 },
    { &FastKnife,    false, 0 },
    { &FastReload,   false, 0 },
    { &FixReload,    false, 0 },
    { &PauseHeight,  false, 0 },
};

void HandleHotkeysTab4()
{
    static SHORT prevKeyStates[0xFF] = { 0 };
    const int featureCount = sizeof(hotkeysTab4) / sizeof(hotkeysTab4[0]);

    for (int i = 0; i < featureCount; i++)
    {
        auto& hk = hotkeysTab4[i];

        if (hk.waitingForKey)
        {
            for (int vkey = 0x01; vkey <= 0xFE; vkey++)
            {
                if (GetAsyncKeyState(vkey) & 0x8000)
                {
                    hk.key = vkey;
                    hk.waitingForKey = false;
                    break;
                }
            }
        }
        else
        {
            if (hk.key != 0)
            {
                SHORT currentState = GetAsyncKeyState(hk.key);
                if ((currentState & 0x8000) && !(prevKeyStates[hk.key] & 0x8000))
                {
                    *(hk.featurePtr) = !(*(hk.featurePtr));
                }
                prevKeyStates[hk.key] = currentState;
void Tema()
{
    ImGuiStyle* style = &ImGui::GetStyle();
    style->WindowBorderSize = 1;
    style->WindowRounding = 10.0f;
    style->FrameRounding = 6.0f;
    style->GrabRounding = 4.0f;
    style->ScrollbarRounding = 8.0f;
    style->FramePadding = ImVec2(10, 8);
    style->ItemSpacing = ImVec2(12, 8);

    ImVec4 backgroundColor = ImColor(50, 50, 60, 255);
    ImVec4 textColor = ImColor(255, 255, 240, 255);
    ImVec4 frameBgColor = ImColor(60, 60, 70, 255);
    ImVec4 frameBgHoveredColor = ImColor(80, 80, 100, 255);
    ImVec4 frameBgActiveColor = ImColor(100, 100, 120, 255);

    style->Colors[ImGuiCol_Text] = textColor;
    style->Colors[ImGuiCol_WindowBg] = backgroundColor;
    style->Colors[ImGuiCol_FrameBg] = frameBgColor;
    style->Colors[ImGuiCol_FrameBgHovered] = frameBgHoveredColor;
    style->Colors[ImGuiCol_FrameBgActive] = frameBgActiveColor;

    style->Colors[ImGuiCol_Button] = ImColor(90, 150, 200, 255);
    style->Colors[ImGuiCol_ButtonHovered] = ImColor(100, 170, 220, 255);
    style->Colors[ImGuiCol_ButtonActive] = ImColor(70, 130, 180, 255);

    style->Colors[ImGuiCol_Header] = ImColor(70, 120, 180, 255);
    style->Colors[ImGuiCol_HeaderHovered] = ImColor(80, 140, 200, 255);
    style->Colors[ImGuiCol_HeaderActive] = ImColor(90, 160, 220, 255);

    style->Colors[ImGuiCol_SliderGrab] = ImColor(255, 120, 80, 255);
    style->Colors[ImGuiCol_SliderGrabActive] = ImColor(255, 140, 100, 255);

    style->Colors[ImGuiCol_Tab] = ImColor(100, 150, 200, 180);
    style->Colors[ImGuiCol_TabHovered] = ImColor(120, 170, 220, 200);
    style->Colors[ImGuiCol_TabActive] = ImColor(140, 190, 240, 255);
}
            }
        }
    }
}namespace HexSettings { static int Tab = 1; }
static int esptypee = 0;
static int currentHexesT = 0;
const char* Hexteams[] = { "All", "Zula", "Gladyo" };
const char* box[] = { "2D", "3D", "Corner" };
static ImVec4 circlecolor = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);

void RenderMenu(LPDIRECT3DDEVICE9 pDevice)
{
    static bool ShowMenu = false;
    static bool imguiStarted = false;

    if (GetAsyncKeyState(VK_INSERT) & 1)
    {
        ShowMenu = !ShowMenu;
        Sleep(150);
    }

    if (!imguiStarted)
    {
        ImGui::CreateContext();
        ImGui_ImplDX9_Init(pDevice);
        imguiStarted = true;
    }

    ImGui_ImplDX9_NewFrame();
    ImGui::NewFrame();

    Tema();

    if (ShowMenu)
    {
        ImGui::SetNextWindowSize(ImVec2(535, 340), ImGuiCond_Always);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12, 6));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10, 8));

        ImGui::BeginChild("##LeftTabs", ImVec2(150, 0), true);
        if (ImGui::Button("ESP", ImVec2(-1, 40))) HexSettings::Tab = 1;
        if (ImGui::Button("Aimbot", ImVec2(-1, 40))) HexSettings::Tab = 2;
        if (ImGui::Button("Misc", ImVec2(-1, 40))) HexSettings::Tab = 3;
        if (ImGui::Button("coloring", ImVec2(-1, 40))) HexSettings::Tab = 5;
        ImGui::EndChild();

        ImGui::SameLine();
        ImGui::BeginChild("##RightContent", ImVec2(0, 0), true);

        if (HexSettings::Tab == 1)
        {
            ImGui::Separator();
            ImGui::Columns(2, nullptr, false);
            ImGui::Checkbox("Box ESP", &EspBox2D);
            ImGui::Checkbox("Wallhack", &Wallhack);
            ImGui::Checkbox("Skeleton ESP", &espskeleton);
            ImGui::Checkbox("Look Direction", &lookdirection);
            ImGui::Checkbox("Line ESP", &espline);
            ImGui::Checkbox("Distance ESP", &espdistance);
            ImGui::Checkbox("ESP Antenna", &EspAntenna);
            ImGui::Checkbox("Bomb Warning", &bombesp);
            ImGui::Checkbox("Radar ESP", &radar);
            ImGui::NextColumn();
            ImGui::Combo("Box Type", &esptypee, box, IM_ARRAYSIZE(box));
            ImGui::Checkbox("Name ESP", &NameEspAktif);
            ImGui::Combo("Team", &currentHexesT, Hexteams, IM_ARRAYSIZE(Hexteams));
        }
        if (HexSettings::Tab == 2)
        {
            ImGui::Separator();
            ImGui::Checkbox("Enable Aimbot", &Aimbot);
            ImGui::Combo("Aim Key", &selectedItem, aimkey, IM_ARRAYSIZE(aimkey));
            ImGui::Combo("Aim Bone", &aimbone, bones, IM_ARRAYSIZE(bones));
            ImGui::Checkbox("Circle Fov", &circlefov);
            ImGui::ColorEdit4("Circle Fov", (float*)&circlecolor, ImGuiColorEditFlags_NoInputs);
            ImGui::SliderFloat("Aim FOV", &aimfov, 0, 360);
            ImGui::SliderFloat("Smooth", &aimsmooth, 0.300f, 5.0f);
        }
        if (HexSettings::Tab == 3)
        {
            ImGui::Separator();
            ImGui::Checkbox("No Recoil", &NoRecoil);
            ImGui::Checkbox("No Spread", &NoSpread);
            ImGui::Checkbox("No Weapon Swap", &FastWeaponSwitch);
            ImGui::Checkbox("Anti AFK", &AntiAFK);
            ImGui::Checkbox("Fov Changer", &FovChanger);
        }
        if (HexSettings::Tab == 4)
        {
            ImGui::Separator();
            ImGui::Checkbox("Ping Changer", &antiping);
            ImGui::SameLine();
            if (ImGui::Button("Set Hotkey##Ping")) { hotkeysTab4[0].waitingForKey = true; hotkeysTab4[0].key = 0; }
            ImGui::SameLine();
            if (ImGui::Button("Clear##Ping")) { hotkeysTab4[0].key = 0; }

            ImGui::Checkbox("FastTrigger", &FastTrigger);
            ImGui::SameLine();
            if (ImGui::Button("Set Hotkey##FT")) { hotkeysTab4[1].waitingForKey = true; hotkeysTab4[1].key = 0; }
            ImGui::SameLine();
            if (ImGui::Button("Clear##FT")) { hotkeysTab4[1].key = 0; }

            ImGui::Checkbox("SpeedHack", &SpeedHack);
            ImGui::SameLine();
            if (ImGui::Button("Set Hotkey##SH")) { hotkeysTab4[2].waitingForKey = true; hotkeysTab4[2].key = 0; }
            ImGui::SameLine();
            if (ImGui::Button("Clear##SH")) { hotkeysTab4[2].key = 0; }

            if (SpeedHack)
                ImGui::SliderInt("Speed Level (1-5)", &SpeedPercentage, 1, 5);

            ImGui::Checkbox("FastKnife", &FastKnife);
            ImGui::SameLine();
            if (ImGui::Button("Set Hotkey##FK")) { hotkeysTab4[3].waitingForKey = true; hotkeysTab4[3].key = 0; }
            ImGui::SameLine();
            if (ImGui::Button("Clear##FK")) { hotkeysTab4[3].key = 0; }

            if (FastKnife)
                ImGui::SliderInt("FastKnife Level (1-5)", &FastKnifeLevel, 1, 5);

            ImGui::Checkbox("Fast Reload", &FastReload);
            ImGui::SameLine();
            if (ImGui::Button("Set Hotkey##FR")) { hotkeysTab4[4].waitingForKey = true; hotkeysTab4[4].key = 0; }
            ImGui::SameLine();
            if (ImGui::Button("Clear##FR")) { hotkeysTab4[4].key = 0; }

            if (FastReload)
                ImGui::SliderInt("Fast Reload Level (1-5)", &FastReloadLevel, 1, 5);

            ImGui::Checkbox("Fix Reload", &FixReload);
            ImGui::Checkbox("Pause Height", &PauseHeight);
            ImGui::SameLine();
            if (ImGui::Button("Set Hotkey##PH")) { hotkeysTab4[6].waitingForKey = true; hotkeysTab4[6].key = 0; }
            ImGui::SameLine();
            if (ImGui::Button("Clear##PH")) { hotkeysTab4[6].key = 0; }

            ImGui::Columns(1);
        }
        if (HexSettings::Tab == 5)
        {
            ImGui::Separator();
            ImGui::ColorEdit4("Esp Color (Zula)", (float*)&esprenk, ImGuiColorEditFlags_NoInputs);
            ImGui::ColorEdit4("Esp Color (Gladio)", (float*)&esprenkg, ImGuiColorEditFlags_NoInputs);
            ImGui::ColorEdit4("Zula Skeleton", (float*)&skeletonrenk, ImGuiColorEditFlags_NoInputs);
            ImGui::ColorEdit4("Gladio Skeleton", (float*)&skeletonrenkg, ImGuiColorEditFlags_NoInputs);
        }

        HandleHotkeysTab4();

        ImGui::EndChild();
        ImGui::PopStyleVar(2);
    }

    ImGui::Render();
    ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
}