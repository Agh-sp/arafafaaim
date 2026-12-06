
#define ZulaTeamMin (NumVertices == 4937 /*--# بهروز #--*/) || (NumVertices == 4856 /*--# اسرافیل #--*/) || (NumVertices == 6127 /*--# مرتضی #--*/) || (NumVertices == 5216 /*--# مراد #--*/) || (NumVertices == 5295 /*--# ارسلان #--*/) || (NumVertices == 4848 /*--# امید و چنگیز #--*/) || (NumVertices == 4660 /*--# بابک #--*/) || (NumVertices == 5389 /*--# ندا #--*/) || (NumVertices == 5322 /*--# جاوید #--*/) || (NumVertices == 7066 /*--# لیلا #--*/) || (NumVertices == 5554 /*--# شهرام #--*/)

/*----# ++ Number in Gladyo #----*/
#define GladyoTeamMin (NumVertices == 5359 /*--# حامد #--*/) || (NumVertices == 6564 /*--# حمید #--*/) || (NumVertices == 6914 /*--# فریدون #--*/) || (NumVertices == 5637 /*--# علیرضا #--*/) || (NumVertices == 6695 /*--# شاهین #--*/) || (NumVertices == 5416 /*--# خسرو #--*/) || (NumVertices == 5812 /*--# داوود #--*/) || (NumVertices == 4725 /*--# ال پاترول #--*/) || (NumVertices == 5557 /*--# لنا اصف #--*/) || (NumVertices == 5803 /*--# سارا #--*/) || (NumVertices == 5196 /*--# هانزو #--*/) || (NumVertices == 11286 /*--# مالک #--*/) || (NumVertices == 6579 /*--# سوفیا #--*/)


BYTE AfkOFF[6];
char* CAfk = 0;
int afkptr = 0;

BYTE Spam1[6];
char* CSpam1 = 0;
int spamptr = 0;
BYTE Spam2[6];
DWORD CSpam2;
BYTE FakeOFF[6];
char* CFake = 0;
int fakeptr = 0;
BYTE NorecoilOFF[6];
char* CNoRecoil = 0;
int norecoilptr = 0;

BYTE NospreadOFF[6];
char* CNoSpread = 0;
int nospreadptr = 0;

BYTE FastWeaponOFF[6];
char* CFastWeapon = 0;
int fastswptr = 0;
BYTE FovOFF[35];
char* CFov = 0;
int fovptr = 0;
BYTE LaserOFF[6];
char* CLaser = 0;
int laserptr = 0;

BYTE NoreloadOFF[6];
char* CNoReload = 0;
int noreloadptr = 0;

BYTE FastRelOFF[6];
char* CFastRel = 0;
int fastrelptr = 0;

BYTE RapidOFF[6];
BYTE RapidON[] = { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
char* CRapid = 0;
int rapidptr = 0;

BYTE BurstPistolOFF[6];
char* CBurstPistol = 0;
int BurstPistolptr = 0;

BYTE FastTriggerOFF[6];
char* CFastTrigger = 0;
int FastTriggerptr = 0;



BYTE FastRelON[] = { 0xF7,0xEA,0x0F,0xAC,0xD0,0x09 };
BYTE RapidSnip[] = { 0x90 , 0x90 };
BYTE ONSpeed[] = { 0x00 ,0x00 ,0x20 ,0x41 };
BYTE ONAray[] = { 0x90 , 0x90 , 0x90 , 0x90 , 0x90 , 0x90 };
BYTE ONFake[] = { 0x90 , 0x90 };
BYTE jeneye[] = { 0x74 };
BYTE jeye[] = { 0x75 };
BYTE FovON[] = { 0xF7,0xEA,0x0F,0xAC,0xD0,0x09,0x83,0xD0,0x00,0x89,0x85,0x14,0x01,0x00,0x00,0x8B,0x85,0x14,0x01,0x00,0x00,0x8B,0x95,0x08,0x00,0x00,0x00,0xF7,0xEA,0x0F,0xAC,0xD0,0x0A,0x83,0xD0 };
BYTE ONAra2y[] = { 0x74 };
BYTE NewSpamValue[] = { 0x40, 0x9C, 0x00, 0x00, 0x40, 0x9C, 0x00, 0x00 };

namespace Signature
{


    /*---------# No Recoil #--------- update*/
    char NoRecoil[] = "\xDC\x8D\x60\x00\x00\x00\xDD\x9D\x70\x00\x00\x00\xE8\x08\x00\x00\x00";
    char NoRecoilMask[] = "xxxxxxxxxxxxxxxxx";

    /*---------# No Spread #--------- update*/
    char NoSpread[] = "\xDD\x85\x98\x03\x00\x00\xDC\x85\x90\x03\x00\x00\xDD\x9D\xA0\x03\x00\x00\xE8";
    char NoSpreadMask[] = "xxxxxxxxxxxxxxxxxxx";

    /*---------# No Reload #---------*/
    char NoReload[] = "\x8B\xB5\x0C\x02\x00\x00\x8B\x06\x89\x85\x14\x02\x00\x00\x8B\xC3\x05\xF4\xAB\x84\x01\x89\x85\x18\x02\x00\x00"; // 8B B5 0C 02 00 00 8B 06 89 85 14 02 00 00 8B C3 05 F4 AB 84 01 89 85 18 02 00 00
    char NoReloadMask[] = "xxxxxxxxxxxxxxxxxxxxxxxxxxx";

    /*---------# Fast Weapon Switch #---------*/
    char FastWeaponSwitch[] = "\x8B\x85\x40\x00\x00\x00\x8B\x8D\x88\x12\x00\x00";
    char FastWeaponSwitchMask[] = "xxxxxxxxxxxx";

    /*---------# Spammer #---------*/
    char Spammerqwe[] = "\x28\x00\x00\x00\x78\x00\x00\x33";
    char SpammerqweMask[] = "xxxxxxxx";

    /*---------# Anti AFK #---------*/
    char AntiAFK[] = "\xDB\x83\xB8\x90\x01\x00\xDC\x30\xDD\x9D\x54\x00\x00\x00\xDD\x85\x54\x00\x00\x00\xDC\x9B";
    char AntiAFKMask[] = "xx????xxxxxxxxxxxxxxxx";

    /*---------# Fov #---------*/
    char Fov[] = "\xF7\xEA\x0F\xAC\xD0\x0A\x83\xD0\x00\x89\x85\x14\x01\x00\x00\x8B\x85\x14\x01\x00\x00\x8B\x95\x08\x00\x00\x00\xF7\xEA\x0F\xAC\xD0\x0A\x83\xD0";
    char FovMask[] = "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx";

    /*---------# Laser #---------*/
    char Laser[] = "\x75\x05\xE9\x25\x02\x00\x00\xB9";
    char LaserMask[] = "xxxxxxxx";

    char BurstPistol[] = "\x89\x83\x10\x17\xE0\x01\x8B\x88\x20\xBF\x00\x02";
    char BurstPistolMask[] = "xxxxxxxxxxxx";

    char FastTrigger[] = "\x89\x95\x34\x00\x00\x00\x8B\x83\x74\xC4\x06\x02"; //up
    char FastTriggerMask[] = "xxxxxxxxxxxx";
}