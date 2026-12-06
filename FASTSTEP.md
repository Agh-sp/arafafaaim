# FAST STEP — لیست کامل قابلیت‌ها و افست‌ها

> داکیومنت فنی پروژه (قبل‌تر با نام «Zula Tracker»). منو با کلید **INSERT** باز/بسته می‌شه.
> اسکنر امضاها: بازه `0x20000000 – 0x40000000`، فقط **صفحات اجرایی** (R/RX/RWX)،
> حداکثر8 ترد، **محدودیت تکرار شکست: هر2 ثانیه1 بار** (فیکس کرش)، پچ با
> `VirtualProtectEx` موقت (SafeSelfPatch) + تأیید بایت‌ها.

---

##1. قابلیت‌ها بر اساس تب

### تب ESP
| قابلیت | متغیر | توضیح |
|---|---|---|
| Box ESP | `EspBox2D` | کادر دور بازیکن + کامبوی `Box Type` |
| Wallhack | `Wallhack` | نوشتن `1` در `*(BYTE*)(entity+4 →+4 →+0x10D)` |
| Skeleton ESP | `espskeleton` | اسکلت با رنگ تیمی |
| Look Direction | `lookdirection` | خط جهت نگاه |
| Line ESP | `espline` | خط از پایین صفحه تا بازیکن |
| Distance ESP | `espdistance` | نمایش فاصله |
| Play Music | `PlayMusic` | پخش `C:\Windows\1.mp3` با mciSendString |
| Name ESP | `NameEspAktif` | نام بازیکن (اسکریپت `PNL_DrawPlayerNameAll`) |
| Bomb Warning | `bombesp` | هشدار مدل‌های بمب (`SIL_BS_*`, `SIL_BG_*`, `SIL_BF_*`) |
| No Smoke | `nosmoke` | حذف دود |
| Radar ESP | `radar` + `RDR_Type` | رادار با انتخاب نوع |
| ESP Antenna | `EspAntenna` | آنتن عمودی |
| Team | `Zula`/`Gladyo` | فیلتر تیم (All / Zula / Gladio) |

### تب Aimbot
| قابلیت | متغیر |
|---|---|
| Enable Aimbot | `Aimbot` |
| Aim Key / Aim Bone | کامبو (`aimkey`, `aimbone`) |
| Circle Fov + رنگ | `circlefov`, `circlecolor` |
| Aim FOV (0-360) / Smooth (0.3-5) | `aimfov`, `aimsmooth` |
| Distance Limit + Max Distance | `distanceLimitEnabled`, `maxAimbotDistance` |

### تب Misc
| قابلیت | متغیر |
|---|---|
| No Recoil | `NoRecoil` |
| No Spread | `NoSpread` |
| No Weapon Swap | `FastWeaponSwitch` |
| Spam Limit Unlocker | `Spammmm` |
| Anti AFK | `AntiAFK` |
| Fov Changer | `FovChanger` |

### تب B22 (با هات‌کی Set/Clear)
| قابلیت | متغیر | سطح |
|---|---|---|
| Ping Changer | `antiping` | — |
| **FastTrigger** | `FastTrigger` | — |
| SpeedHack | `SpeedHack` | Level1-5 |
| FastKnife | `FastKnife` | Level1-5 |
| Fast Reload | `FastReload` | Level1-5 |
| Fix Reload | `FixReload` | — |
| Pause Height | `PauseHeight` | — |

### تب coloring
رنگ‌های ESP/اسکلت/لاین برای تیم‌های Zula و Gladio + کامبوی رنگ رادار.

---

##2. امضاها (Signature) — همان «افست‌های پچ»

### Cheats.h (`namespace Signature`)
| فیچر | بایت‌ها (hex) | ماسک | پچ |
|---|---|---|---|
| **FastTrigger** | `89 95 34 00 00 00 8B 83 74 C4 06 02` | ×12 | NOP×6 |
| NoRecoil | `DC 8D 60 00 00 00 DD 9D 70 00 00 00 E8 08 00 00 00` | ×17 | NOP×6 |
| NoSpread | `DD 85 98 03 00 00 DC 85 90 03 00 00 DD 9D A0 03 00 00 E8` | ×19 | NOP×6 |
| NoReload | `8B B5 0C 02 00 00 8B 06 89 85 14 02 00 00 8B C3 05 F4 AB 84 01 89 85 18 02 00 00` | ×27 | `RapidSnip` |
| FastWeaponSwitch | `8B 85 40 00 00 00 8B 8D 88 12 00 00` | ×12 | NOP×6 |
| Spammerqwe | `28 00 00 00 78 00 00 33` | ×8 | `40 9C 00 00 40 9C 00 00` + آدرس دوم = `CSpam1 − 0x17A` |
| AntiAFK | `DB 83 B8 90 01 00 00 DC 30 DD 9D 54 00 00 00 DD 85 54 00 00 00 DC 9B` | `xx????xxxxxxxxxxxxxxxx` | NOP×6 |
| Fov | `F7 EA 0F AC D0 0A 83 D0 00 89 85 14 01 00 00 8B 85 14 01 00 00 8B 95 08 00 00 00 F7 EA 0F AC D0 0A 83 D0` | ×35 | `FovON` (مقسوم `0A→09`) |
| Laser | `75 05 E9 25 02 00 00 B9` | ×8 | (laserdot) |
| BurstPistol | `89 83 10 17 E0 01 8B 88 20 BF 00 02` | ×12 | NOP×6 |

### Theme.h (امضاهای درون‌خطی)
| فیچر | بایت‌ها | پچ |
|---|---|---|
| SpeedHack | `8B 85 74 09 00 00 8B 95 78 09 00 00 F7 EA 0F AC D0 0A 83 D0 00` ×21 | Level1-5: بایت17 = `09 08 07 06 05` |
| SpeedHack Replace | `8B 85 7C 09 00 00 50 E8 42 06 2A FF 81 C4 04 00 00 00` ×18 | NOP×6 اول |
| FastKnife | `89 85 10 01 00 00 8B 85 F4 00 00 00 8B 95 10 01 00 00 F7 EA 0F AC D0 0A 83 D0 00` ×27 | Level1-5: بایت23 = `09..05` |
| FastReload | `8B 85 BC 05 00 00 8B 93 38 FC 86 01 F7 EA 0F AC D0 0A 83 D0 00` ×21 | Level1-5: بایت17 = `09..05` |
| PauseHeight | `89 85 58 00 00 00 8B 85 04 00 00 00 8B 95 08 00 00 00 F7 EA 0F AC D0 0A 83 D0 00 89 85 5C 00 00 00` ×32 | بایت23 `0A → FF` |
| Fix Reload | `00 85 C0 05 00 00 8B 85 0C 00 00 00 8B 8D C0 05 00 00 03 C1 89 85 0C 00 00 00 8B 83 D8 BF 06 02 C1 E0 0A` ×37 | بایت اول `00 → 89` |
| NoOp/NoOpp | `8D 85 14 01 00 00 89 85 34 00 00 00 8B 83 84 D1 06 02 C1 E0 0A` ×21 | نسخه NOP‌شده |

---

##3. افست‌های حافظه (بازی / ماژول‌ها)

| آدرس | معنی |
|---|---|
| `acknex.dll + 0x243F8C` | اشاره‌گر view-matrix برای تبدیل3D→2D (قدیمی: `0x246FF4`) |
| `Entity + 0xC` | اشاره‌گر رشتهٔ نام/هندل (تشخیص تیم با `CHAR_*`، لوکال با `FPS_*`+`MESH.M`) |
| `Entity + 0x3E8` | بردار چرخش — X=Yaw، Y=Pitch (خواندن aim + نوشتن روی `LocalPlayer+0x3E8`) |
| `Entity + 0x3DC` | بردار موقعیت (ریشه/جعبهٔ ESP/هدف aim) |
| `Entity +0x4 → +0x4 → +0x34` | وضعیت زنده/مرده (int) — زنجیرهٔ دوم `+0x4` → `DieCustom` |
| `Entity +0x4 → +0x4 → +0x10D` | بایت کنترل رسم از پشت دیوار (Wallhack: مقدار `1`) |
| `ANet.dll + 0x2A4D4` | `int = 0` برای Ping Changer |
| `CSpam1 − 0x17A` | آدرس دوم محدودیت اسپم (`CSpam2`) |
| لیست انتیتی‌ها | از طریق `ent_next()` موتور acknex |
| اسکریپت‌های موتور | `engine_getscript("PNL_DrawPlayerNameAll")`, `engine_getvar(...)` |

---

##4. نکات فنی / فیکس‌های اخیر

1. **فیکس کرش FastTrigger** (دو ریشه):
   - قبلاً اگر امضا پیدا نمی‌شد، **هر DrawIndexedPrimitive** (صدها/ثانیه) کل512MB رو با8 ترد اسکن می‌کرد → freeze/کرش. حالا: rate-limit هر2s + لاگ یک‌بار.
   - پچ خالی `WriteProcessMemory` روی صفحات RX شکست می‌خورد → حالا **SafeSelfPatch** (VirtualProtectEx موقت) برای **همه29 پچ**.
   - قبل از پچ FastTrigger، **12 بایت سیگنچر تأیید** می‌شود + آدرس در `che2323at.log` لاگ می‌شود.
2. **اسکنر** حالا صفحات `PAGE_EXECUTE_READ` را هم می‌بیند (قبلاً فقط RWX).
3. **اسم منو:** `Fast Step` (و برند FAST STEP در سایدبار).
4. لاگ‌های مربوطه در `C:\Users\Public\che2323at.log`:
   - `FastTrigger: signature OK @0x... - patching6xNOP`
   - `FastTrigger: patched OK`
   - `FastTrigger: signature not found - retrying every2s` ← یعنی امضا بعد اپدیت بازی عوض شده
   - `FastTrigger: VERIFY failed at found address - NOT patching` ← یعنی match اشتباه بود

---

##5. به‌روزرسانی امضا بعد از آپدیت بازی

اگر خط `signature not found` آمد:
1. بازی رو در Cheat Engine باز کن، دنبال همون pattern بگرد (یا bytes قبل/بعد محل قبلی رو از disassembly پیدا کن).
2. بایت‌های جدید رو بده تا در `Cheats.h`/`Theme.h` جایگزین بشه.
3. بعد از هر آپدیت zula احتمالاً امضاهای **FastTrigger / NoRecoil / NoSpread** تغییر کن (بیشترین وابستگی به کد داخلی بازی).
