#pragma once
#include <Windows.h>
#include <d3d9.h>
#include <d3dx9.h>
#include <vector>

struct ScreenPlayer
{
    D3DXVECTOR3 pos;      // world position
    D3DXVECTOR2 screen;   // projected screen position
    bool visible;
    bool isZula;
};

class W2S
{
public:
    static void UpdatePlayers(LPDIRECT3DDEVICE9 pDevice);
    static std::vector<ScreenPlayer>& GetPlayers();

private:
    static std::vector<ScreenPlayer> s_players;
};