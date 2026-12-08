# arafaFaim / zulaext

پروژه overlay داخلی (Internal DLL) برای بازی Zula با ImGui + DirectX9.
نسخه بازسازی‌شده و فیکس‌شده با ادغام الگوهای Che2323at و آموزش UnknownCheats.

## قابلیت‌ها
- ESP Box (2D) و خط ESP
- Aimbot با انتخاب goalbone (سر/سینه/پا) و smoothing
- سkeleeton placeholder
- منوی ImGui با کلید Insert
- هات‌کی قابل تنظیم (Edge detection)
- پاترن اسکینر برای یافتن آدرس‌های D3D
- مستقیماً داخل پروسه بازی اجرا می‌شود (Internal)

## آدرس‌های تایید شده (از UnknownCheats)
- Entity List: acknex.dll + 0x265E6C
- Position: pEntity + 0x3DC
- Next Entity: pEntity + 0x4
- Name Handle: pEntity + 0xC
- matViewProj: acknex.dll + 0x243F8C

## ساخت (Build)
Visual Studio 2019/2022
→ پروژه Dynamic-Link Library (DLL)
→ Configuration: Release | Platform: Win32 (x86)
→ Character Set: Multi-Byte (NOT Unicode)
→ کتابخانه‌ها: d3d9.lib, d3dx9.lib, winmm.lib
→ فایل‌های .cpp و .h را به پروژه اضافه کنید و Build بزنید.

## BattleEye ⚠️
این پروژه Internal DLL است. با این حال، BattleEye ممکن است دسترسی به حافظه را مسدود کند.
برای کارکرد کامل، ممکن است نیاز به Kernel R/W driver یا bypass باشد.

## تزریق (Injection)
خروجی DLL را با Injector معتبر به بازی تزریق کنید.