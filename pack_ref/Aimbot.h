#pragma once
#include <Windows.h>
#include "W2S.h"

class Aimbot
{
public:
    static void Run();

private:
    static float GetDistance(float x1, float y1, float x2, float y2);
};