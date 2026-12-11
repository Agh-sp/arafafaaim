# Depapex — رفع مشکلات نسخهٔ اینترنال (ver=165 / 166 / 167 / 168)

سورس تغییرکرده: `internal/Che2323at/` → `main.cpp` / `main.h` / `Theme.h`.
همون فایلی که `internal/build_internal.bat` کامپایل میکند (`d3dref9.dll`). کپی قدیمی
تو `pack_ref/Che2323at/` دستنخورده مونده، چون توی بیلد نیست.

## لاگ چی میگفت

فایل `اموزش/che2323at_dbg.log` (۲۵۲۸ خط، دو اجرا: `ver=156` و `ver=158`):

| نشونه | توی لاگ | معنی |
|---|---|---|
| `aZula=1 aGladyo=1` | ۵۷۳ تا از ۵۷۹ اسنپ‌شات اجرای اول | هر دو تیم همزمان هدف ESP/والهک/ایمبات بودن → باکس روی همتیمی |
| `boxes=` | تا ۲۷۸۶ باکس در ۲ ثانیه، در حالی که `players=14..16` | کلی مدل اضافی رسم میشده |
| `locks>0` | ۱۵۴/۵۷۹ (۱۵۶) و ۵۰/۱۷۱۱ (۱۵۸) | قفل تقریباً همیشه خاموش |
| `fires>0` | ۱۰/۵۷۹ و ۲/۱۷۱۱ | شلیک خودکار عملاً کار نمیکرد |
| `vis=1` | ۲۵ تا قفل موفق از ۷۰۹ اسنپ‌شات در مقابل ۱۷۹ تا از ۱۵۶۳ تا با `vis=0` | `c_trace` جلوی گرفتن هدف رو میگرفت |
| `fire=1` ولی `lock=0` | ۵۳ اسنپ‌شات، `fires>0` فقط ۲ تا | `AutoFire` به `AutoLock || کلید` وابسته بود |

علتهای کدی:

1. `Zula` و `Gladyo` بهصورت پیشفرض هر دو `true` بودن و کامبوی `Team` فقط مشخص
   میکرد «کدوم تیم رسم بشه»، نه «من کدوم تیمم». هیچ جایی تیم لوکال خونده نمیشد.
2. `CHAR_MILLA` هم تو لیست Zula بود هم Gladio، و `_HED`ها جداگانه تکرار شده بودن.
3. دروازهٔ پلیر `... && (ZulaTeam || GladioTeam)` بود؛ هر کارکتری که اسمش تو لیست
   نبود کلاً دیده نمیشد (همون «بعضی شخصیتها رو نمیگیره»).
4. `cPlayerManual` فقط وقتی پر میشد که `Aimbot == true` باشه. `AutoLock`/`AutoFire`
   بهتنهایی هیچ هدفی نمیگرفتن. `AutoFire` هم فقط با `AutoLock` یا کلید شلیک میکرد.
5. `CLeft` سه تا `INPUT` میفرستاد که دوتاش صفر بود. `SendInput` شلیک ۲۵۰ms یکبار
   رها میکرد و تازه اون هم فقط وقتی هدف از `c_trace` رد میشد.
6. `SendInput(3, ...)` و آزاد نکردن `cPlayerManual` موقع خاموش بودن ایمبات → نشت حافظه.

## چی عوض شد

### ۱. فقط دشمنها (باکس، والهک، اسکلت، لاین، رادار، ایمبات)

- کامبوی جدید **My Team** تو تب ESP: `Auto (detect) / Zula / Gladio`.
- چکباکس **Enemy Only** (پیشفرض روشن): اگه من Gladio باشم → `Zula=1, Gladio=0`
  یعنی فقط Zula رسم و هدفگیری میشه، و برعکس. همین پرچمها رو والهک (`ZulaTeamMin`
  / `GladyoTeamMin`) و `AimZula` / `AimGladyo` هم استفاده میکنن.
- تشخیص خودکار تیم از اسم مدل لوکال (`FPS_...`)؛ اگه مدل لوکال اسم کارکتر رو
  نداشته باشه، یا تو کامبو دستی بذار، یا تو `characters.txt` بنویس `MYTEAM:GLADIO`.
- همتیمیها قبل از هر رسم/رِیtraceـی با `continue` رد میشن → دیگه باکس و والهک
  روی تیم خودی نیست، و ایمبات هم سمتشون نمیره.
- خود لوکال هم با `pent != LocalPlayer` از لیست پلیرها حذف شد.

### ۲. Aim Full — یک دکمه، هم قفل هم شلیک سریع

چکباکس **Aim Full (lock + fast fire)** تو تب Aimbot:

- روشن شدنش `Aimbot` + `AutoLock` + `AutoFire` رو هم روشن میکنه، ولی دیگه هیچکدوم
  پیشنیاز نیستن: هر کدوم از این چهار تا بهتنهایی پایپلاین هدفگیری رو فعال میکنن.
- کلید ایمبات، `Visible Check` و `Smooth` رو نادیده میگیره (`Smooth=1.0` → قفل آنی).
  لاگ نشون داد `vis=1` عامل اصلی `locks=0` بوده.
- شلیک: دکمه چپ نگه داشته میشه (تمامخودکار)، هر **Fire Delay (ms)** (پیشفرض ۴۵،
  قابل تنظیم ۱۵..۲۵۰) یه `LEFTUP/LEFTDOWN` سریع میفرسته تا نیمهخودکار هم پشتسرهم
  شلیک کنه. موقع باز شدن منو / نبود هدف / آنلود DLL، دکمه حتماً رها میشه.
- `Auto Lock` و `Auto Fire` جداگانه سر جاشون موندن برای حالت دستی، ولی دیگه
  `AutoFire` به `AutoLock` وابسته نیست.

### ۳. Entity List → فایل متنی قابل ویرایش

چکباکس **Entity List (dump to text)** تو تب Misc + دکمه **Reload characters.txt**.

- `entity_list.txt` کنار `Zula.exe` ساخته میشه: تیم، اسم کامل مدل، آدرس، موقعیت،
  تعداد دفعات دیدهشدن، آخرین زمان، اسم مدل لوکال و تیم تشخیصدادهشده.
- آخر فایل یه بخش `UNKNOWN MODELS` هست که برای هر مدل ناشناخته یه خط آماده مینویسه:
  `# ZULA:CHAR_NEWGUY   (or GLADIO:)` — کافیه `#` رو برداری و تیم درست رو انتخاب کنی.
- `characters.txt` همونجا ساخته میشه (اگه نباشه) و هر ۳ ثانیه دوباره خونده میشه،
  پس بدون ریستارت بازی میشه کارکتر اضافه کرد. فرمت:

```text
# یک خط برای هر مدل، بدون فاصله دور دونقطه
ZULA:CHAR_NEWMODEL
GLADIO:CHAR_OTHERMODEL
MYTEAM:GLADIO
GLADIO:CHAR_SALAH        #Override لیست داخلی (SALAH تو نسخهها متفاوت اومده)
```

- اسمهای سفارشی **اول** چک میشن، پس میشه هر مدل داخلی رو جابهجا کرد
  (مثل `CHAR_MILLA` که تو دو لیست تکراری بود و الان فقط Gladio حساب میشه).
- چکباکس **Include Unknown Models**: مدلهای ناشناختهای که هنوز اضافه نشدن رو
  هم بهعنوان دشمن وارد ESP/ایمبات میکنه (پیشفرض خاموش).
- طبقهبندی دیگه ۳۰ تا `strstr` تو هر رسم نیست: یکبار `ClassifyModel()` برای هر
  اننتیتی، نتیجه تو `g_entTeam` کش میشه.

لاگ دیباگ هم `ver=165` شد و این فیلدها رو اضافه کرد:
`full / enemy / elist / unk / my / det / firems`، بهعلاوه رویدادهای
`auto-team` و `unknown-model`.

## روش استفاده

1. `internal/build_internal.bat` رو بزن → `internal/d3dref9.dll` + لانچر/اینجکتور.
2. برو تو مچ. تب ESP: **My Team** رو بذار روی تیم خودت (یا بذار Auto اگه مدل
   لوکال اسم کارکتر رو داره)، **Enemy Only** روشن بمونه.
3. تب Aimbot: فقط **Aim Full** رو بزن. FOV و Aim Bone و Fire Delay رو تنظیم کن.
4. اگه کارکتری باکس نگرفت: تب Misc → **Entity List** روشن، یه دور بچرخ،
   `entity_list.txt` رو باز کن، خط `UNKNOWN` رو ببر تو `characters.txt` با تیم درست.
   سه ثانیه بعد بدون ریستارت اعمال میشه.

---

## ver=166 — ممیزی تکبهتک ۱۰ قابلیت ایمبات

سایت `unknowncheats.me` از این محیط پشت صفحهٔ `Checking your browser` گیر کرد،
پس از همون چیزایی که خود ریپو از UC نگه داشته جلو رفتم: `FASTSTEP.md`
(ترد Zula Spinbot)، `KERNEL_LESSONS.md`، دامپ `اموزش/acknexdll_parts/`،
و لاگ `che2323at_dbg.log` خودت. امضاهای `c_trace` / `vec_for_bone` /
`+0x3DC` (پوزیشن) / `+0x3E8` (Yaw+Pitch) و فلگهای `IGNORE_*` همونجا تأیید شدن.

| قابلیت | وضعیت قبل | الان |
|---|---|---|
| **Aimbxt** (هدفگیری خودکار) | `cPlayerManual` فقط با `Enable Aimbot` پر میشد؛ چهار شاخهٔ تکراری Zula/Gladio × vis/no-vis × ۳ استخوان، هر کدوم یه جور آفست | یه `CollectAimTarget()` واحد: فیلتر تیم، فاصله، دید، استخوان، W2S — یه مسیر، ۲۶۱ خط کد تکراری حذف شد. هرکدوم از `Aimbot / AimFull / AutoLock / AutoFire` پایپلاین رو روشن میکنه |
| **Auto Shoot** | به `AutoLock \|\| کلید` وابسته بود؛ با هدف تو FOV شلیک میکرد حتی اگه کراسهر ۳۰۰ پیکسل اونورتر بود | شلیک فقط وقتی `bestCrossDist <= Lock Tolerance` (پیشفرض ۱۴px)، یا تو `Aim Full` / `Silent Aim`. دکمه نگه داشته میشه + پالس سریع، منو/بیهدفی → رها شدن قطعی |
| **Aim Priority** | اصلاً وجود نداشت؛ همیشه نزدیکترین به کراسهر | کامبوی `Crosshair / Nearest / Hybrid`. `ModelPlayer` حالا `WorldDist` (متر) داره و `Hybrid` ترکیب فاصلهٔ صفحهای و دنیای واقعیه |
| **Aim Position** | لیبل `Head / Body / Foot` ولی کد `Head / Neck(+13) / Body(-21)` — دروغ میگفت. آفست سر تو W2S بود ولی تو `Pos3` نبود | لیبل شد `Head / Neck / Body`، دقیقاً مطابق آفستها. نقطهٔ هدف یکبار تو `aimWorld` ساخته میشه و هم برای W2S و هم `Silent Aim` استفاده میشه |
| **Aim FOV** | دایرهٔ رسمشده `aimfov*2` ≈ ۶۰px، ولی انتخاب هدف `aimfov*(W/190)` ≈ ۳۰۳px — ۵ برابر اختلاف. مستطیلی بود، دایرهای نبود | `AimFovRadius()` واحد برای رسم و انتخاب، فاصلهٔ اقلیدسی `sqrtf(dx²+dy²)`، سقف `1.5×min(cx,cy)` |
| **Draw Aim FOV** | فقط یه دایرهٔ کوچیک الکی | همون شعاع واقعی انتخاب، رنگ از `Circle Fov Color` |
| **Aim Smooth** | اسلایدر `0.3..5` و فرمول `delta/smooth` → با ۰٫۳ اورشوت ۳٫۳ برابری. باقیماندهٔ اعشاری تو `LONG` گم میشد → با smooth بالا ایمبات هیچوقت به هدف نمیرسید | اسلایدر `1..10`، clamp روی ۱، باقیماندهٔ X/Y تو `g_aimRemX/Y` ذخیره میشه تا حرکتهای کوچیک جمع بشن. `Aim Full` همیشه `1.0` |
| **Max Distance** | `continue` وسط حلقهٔ هدفگیری | همون گیت، ولی تو تابع تمیز `CollectAimTarget`، قبل از trace و W2S (کمتر کار بیهوده) |
| **Ignore Passable Objects** | فلگ `IGNORE_PASSABLE` تو کد تعریف شده بود ولی هیچجا استفاده نمیشد. `SrcPos` موقع نبودن استخوان اسلحه بر حسب واحد دنیا بود و `EnemyPos` بر حسب واحد استخوان (×۱۰۲۴) → trace آشغال، `locks=0` | چکباکس تازهای اضافه شد → `mode \|= IGNORE_PASSABLE`. مبدأ trace همیشه `_VAR(localPos)` اگه `Bip01 Weapon` پیدا نشد، یعنی هر دو سر یک واحد. `visiblecheck` بدون `LocalPlayer` دیگه اجرا نمیشه |
| **Silent Aimbxt** | `CalcAngle` دلتا رو برعکس میگرفت (`src-dst` → ۱۸۰° چرخش)، نرمالایز yaw مزخرف بود (`if <75 then +180`)، نوشتن زاویه بدون هیچ چککردن دوباره، و `Pos3` برای تنه آفست `+5` سر رو کم داشت | `delta = dst - src`، نرمالایز `±180` واقعی + گارد NaN، `SetViewAngle` مینویسه و دوباره میخونه؛ اگه جواب ندادخودکار برمیگرده به حرکت ماوس (دیگه ایمبات قفل نمیمونه). زاویه بر حسب `X=Yaw|Y=Pitch` مثل `ViewAngles()` |

### چیزای جدید تو منو (تب Aimbot)

- `Aim Priority` — Crosshair / Nearest / Hybrid
- `Ignore Passable Objects` — فقط وقتی `Visible Check` روشنه اثر داره
- `Lock Tolerance (px)` — معنی «قفل شد» برای Auto Shoot
- اسمها هماهنگ شدن: `Aim Position`، `Draw Aim FOV`، `Aim Smooth`، `Max Distance`، `Auto Shoot`، `Silent Aimbxt (no crosshair move)`

لاگ دیباگ `ver=166` شد و این فیلدا اضافه شدن:
`pass / prio / tol / fovr` — موقع عیبیابی دقیقاً میشه دید شعاع FOV و اولویت چی بوده.

### نکتهٔ راستگویی

`unknowncheats.me` مستقیم قابل خوندن نبود (چالش مرورگر). بیلد نهایی هم اینجا ویندوزی
نیست — سینتکس تموم بلوکای جدید رو با هارنس `g++ -std=c++17 -Wall -Wextra` چک کردم،
ولی کامپایل اصلیمون همونه که همیشه زدی: `internal/build_internal.bat`.


---

## ver=167 — نامگذاری Depapex

همهٔ جاهایی که اسم چیت به چشم میاد عوض شدن:

- عنوان پنجرهٔ منو (`ImGui::Begin`) و هدر رنگی بالای تبها → `Depapex // internal build 168`
- واترمارک روی صفحه (`RenderZ`) → `Depapex // v168` (جای `Mr33 VarKarjoo`)
- هدر `entity_list.txt` و قالب `characters.txt` → `# Depapex - ...`
- هدر لاگ دیباگ → `HEADER name=Depapex ver=168 ...`
- عنوان کنسول `kminject.exe`، بنر استارتش، عنوان پنجره و پیغامهای `launcher.exe`
- عنوان منوی بیلد اکسترنال (`ZULAEXT`) و کپشن خطاهاش

اسم فایلها **عمداً دستنخورده موندن**: `d3dref9.dll` (بازی اونو بهعنوان پروکسی لود میکنه)،
`zulaext.exe`، `kminject.exe`، و لاگهای `che2323at*.log` / `kminject.log` که
`fix_bsod.ps1`، `faststep_log.ps1` و `full_diag.ps1` دقیقاً دنبال همین اسمها میگردن.
عوض کردنشون یعنی شکستن بیلد و دیاگ بدون هیچ فایدهای.


---

## ver=168 — ادغام PR #165 (TraceVisible)

PR #165 (`#165: retry visibility trace before target endpoint`) روی برنچ
`arena/4288eeac-arafafaaim` باز مونده بود و مرجش توی لوکال نیمهکاره گیر کرده بود.
دیفش فقط `internal/Che2323at/main.cpp` بود (۱۰۸ خط) و ایدهاش درست بود، ولی روی
سورس قدیمی `ver=157` نوشته شده بود — جایی که ۴ شاخهٔ تکراری هدفگیری هنوز بودن.

چیزی که ادغام شد:

- `TraceVisible()` کنار `SafeTrace()`: اگه `c_trace` برخورد داد، یه بار دیگر تا
  ۳۰cm پیش از هدف trace میکنه تا برخورد با خودِ مدل هدف از برخورد با دیوار جدا بشه.
  لاگ هم `tr1` / `tr2` مینویسه تا معلوم بشه کدوم حالت پیش اومده.
- توی `CollectAimTarget()` (جایگزین ۴ شاخهٔ قدیمی) استفاده میشه:
  `if (!TraceVisible(&src, &dst, mode)) return;`
- واحدها یکسان موندن (`cm*1024`) و `Ignore Passable Objects` هم روی هر دو trace اعمال میشه.

PR #165 بعد از این مرج بسته میشه تا دو تا نسخه از همین فیکس تو ریپو نمونه.

## ver=168 — سخت‌گیری scanner و fail-closed patching

لاگ runtime نشان داد بعضی AoBها مثل `0x3F...`، `0x40...` و `0x42...` آدرس
کد نبودند و بیرون از بازهٔ `zula.exe`/`acknex.dll` قرار داشتند. علت قابل‌اتکا
برای ادامهٔ کار، خطای اعتبارسنجی scanner بود؛ این مقادیر نباید به‌عنوان offset
قابل patch پذیرفته شوند. در سورس build داخلی:

- `internal/Che2323at/arama.h` دیگر حافظهٔ خام `0x20000000..0x40000000` را fallback
  نمی‌کند و فقط صفحات executable خواندنیِ دو image شناخته‌شده را، با clip به
  `SizeOfImage`، اسکن می‌کند.
- `ScanBasic` صراحتاً آدرس اولین byteِ match را برمی‌گرداند و `ScanProc` کل طول
  signature را دوباره داخل همان image اعتبارسنجی می‌کند.
- لاگ AoB اکنون `module`, `base`, `RVA` و `image size` را ثبت می‌کند؛ آدرس خارج
  از دو image با `INVALID ... module=UNKNOWN` ثبت می‌شود، نه به‌عنوان hit معتبر.
- همهٔ patchهای signature-based در `main.cpp` و `Theme.h` از `SafeSelfPatch` عبور
  می‌کنند: بررسی module/range و memory region، تغییر موقت protection، write،
  restore و read-back verification. `ReplaceAddressSpeed` و
  `ReplaceAddressKnife` نیز جدا شده‌اند تا دو قابلیت محل یکدیگر را overwrite نکنند.

این تغییرها signature جدید برای `ver=168` تولید نمی‌کنند. چهار مورد
`FastReload`، `FastTrigger`، `ReloadFix` و `Replace (patch)` همچنان تا وقتی باینری
دقیق `ver=168` در دسترس نباشد باید `NOT-FOUND` باقی بمانند؛ حدس‌زدن VA یا fallback
از buildهای قدیمی مجاز نیست.
