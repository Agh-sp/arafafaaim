# Nexus Launcher + Admin Panel

این پوشه یک لانچر وب و پنل مدیریت کامل است که ظاهر اصلی آن از [dark-login-template](https://github.com/muthhukumar/dark-login-template) گرفته شده و تصویر ورودی با `public/assets/launcher-art.jpg` جایگزین شده است.

زبان‌های رابط کاربری:

- English
- Türkçe
- فارسی با پشتیبانی RTL

## امکانات

- صفحه ورود با همان ساختار `container / wraper / image--container / login-container__main` قالب اصلی.
- احراز هویت سمت سرور با hash امن `scrypt`؛ رمز عبور خام در فایل ذخیره نمی‌شود.
- ساخت اکانت فقط توسط ادمین.
- تاریخ انقضا و تمدید با روز.
- اگر اکانت وجود نداشته باشد، غیرفعال باشد یا تمدیدش تمام شده باشد، login و تمام endpointهای لانچر مسدود می‌شوند.
- متن خطای مربوط به نبود اکانت/پایان تمدید در هر سه زبان نمایش داده می‌شود.
- پنل ادمین برای دیدن کاربران آنلاین، وضعیت، زمان انقضا، ساخت اکانت، تمدید، غیرفعال‌سازی، تغییر رمز و حذف.
- heartbeat هر ۶۰ ثانیه برای نمایش آنلاین بودن کاربر.
- audit log ساده برای login، ساخت کاربر، تمدید و عملیات مدیریتی.
- تنظیم نام محصول و آدرس مقصد لانچ از داخل پنل.
- API جدا برای لانچر دسکتاپ: `POST /api/launcher/login` توکن نشست برمی‌گرداند و `POST /api/launcher/heartbeat` و `POST /api/launcher/authorize` دسترسی را بررسی می‌کنند.
- ذخیرهٔ پایدار در `data/store.json` با نوشتن atomic. برای یک نصب تک‌سرور کوچک مناسب است؛ برای چند سرور بهتر است storage را به PostgreSQL/Redis منتقل کنید.

## اجرای محلی

نیازمندی: Node.js نسخهٔ ۱۸ یا جدیدتر.

```bash
cd launcher
npm install
npm start
```

بعد در مرورگر باز کنید:

```text
http://localhost:3000
```

اگر در اجرای اول متغیرهای ادمین تنظیم نشده باشند، اکانت آزمایشی زیر ساخته می‌شود:

```text
username: admin
password: ChangeMe!168
```

این رمز فقط برای تست است و قبل از استفادهٔ واقعی حتماً باید با `ADMIN_PASSWORD` عوض شود. متغیرهای محیطی فقط هنگام **اولین ساخت** فایل `data/store.json` seed می‌شوند؛ برای seed دوباره باید فایل data را با احتیاط و بعد از backup حذف کنید.

## تنظیمات محیطی

```bash
cp .env.example .env
```

Node به صورت خودکار `.env` را نمی‌خواند. در لینوکس می‌توانید قبل از اجرا export کنید یا از PM2 با `--env` استفاده کنید. نمونهٔ سریع:

```bash
export NODE_ENV=production
export ADMIN_USERNAME=admin
export ADMIN_PASSWORD='یک-رمز-طولانی-و-تصادفی'
export PRODUCT_NAME='NEXUS LAUNCHER'
export LAUNCH_URL='https://example.com/launch'
npm start
```

`LAUNCH_URL` مقصدی است که بعد از تأیید اکانت از دکمهٔ لانچ باز می‌شود. اگر آن را خالی بگذارید، ادمین می‌تواند بعداً در پنل تنظیم کند. مرورگر نمی‌تواند فایل `.exe` را مستقیماً از سرور اجرا کند؛ برای لانچر ویندوزی باید برنامهٔ دسکتاپ خودش API را صدا بزند یا مقصد، installer/download/URL امن باشد.

## اتصال لانچر دسکتاپ به API

لانچر دسکتاپ باید URL سرور را در تنظیماتش داشته باشد و password را فقط روی HTTPS ارسال کند.

ورود:

```http
POST https://YOUR-DOMAIN/api/launcher/login
Content-Type: application/json

{
  "username": "user1",
  "password": "user-password",
  "language": "fa"
}
```

پاسخ موفق شامل `sessionToken` و `expiresAt` است. آن token را در header بفرستید:

```http
POST https://YOUR-DOMAIN/api/launcher/status
Authorization: Bearer SESSION_TOKEN
```

برای نمایش آنلاین بودن، هر کمتر از ۵ دقیقه heartbeat بفرستید:

```http
POST https://YOUR-DOMAIN/api/launcher/heartbeat
Authorization: Bearer SESSION_TOKEN
```

و قبل از مرحلهٔ واقعی لانچ، مجوز بگیرید:

```http
POST https://YOUR-DOMAIN/api/launcher/authorize
Authorization: Bearer SESSION_TOKEN
```

اگر تمدید منقضی یا اکانت غیرفعال شده باشد، پاسخ `403` با کد `SUBSCRIPTION_EXPIRED` می‌آید. اگر حساب وجود نداشته باشد یا رمز اشتباه باشد، پاسخ خطادار می‌آید و لانچر نباید به مرحلهٔ بعد برود.

## استقرار روی VPS لینوکس با PM2 و Nginx

۱. روی سرور Node.js ۱۸+ نصب کنید و پروژه را clone/copy کنید:

```bash
git clone YOUR_REPOSITORY_URL
cd YOUR_REPOSITORY/launcher
npm ci --omit=dev
```

۲. متغیرهای محیطی را در سرویس یا shell سرور تنظیم کنید. `ADMIN_PASSWORD` را حتماً قبل از اولین start تعیین کنید و مقدار `COOKIE_SECURE=true` باشد وقتی HTTPS دارید.

۳. با PM2 اجرا کنید:

```bash
npm install --global pm2
pm2 start server.js --name nexus-launcher
pm2 save
pm2 startup
```

۴. Nginx را به پورت داخلی ۳۰۰۰ proxy کنید و HTTPS را با Let’s Encrypt فعال کنید. نمونهٔ server block:

```nginx
server {
    listen 443 ssl http2;
    server_name launcher.example.com;

    # ssl_certificate و ssl_certificate_key را اینجا قرار دهید.

    location / {
        proxy_pass http://127.0.0.1:3000;
        proxy_http_version 1.1;
        proxy_set_header Host $host;
        proxy_set_header X-Real-IP $remote_addr;
        proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
        proxy_set_header X-Forwarded-Proto $scheme;
    }
}
```

پورت ۳۰۰۰ را عمومی نکنید؛ فقط Nginx باید از بیرون قابل دسترسی باشد. از `data/store.json` backup بگیرید و دسترسی فایل را محدود کنید:

```bash
chmod 700 data
chmod 600 data/store.json
```

## اجرای Docker

```bash
cd launcher
cp .env.example .env
# ADMIN_PASSWORD و مقدارهای واقعی را در .env بگذارید
docker build -t nexus-launcher .
docker run -d \
  --name nexus-launcher \
  --restart unless-stopped \
  --env-file .env \
  -p 127.0.0.1:3000:3000 \
  -v "$PWD/data:/app/data" \
  nexus-launcher
```

سپس همان Nginx را جلوی `127.0.0.1:3000` قرار دهید.

## ساختار مهم

```text
launcher/
  server.js                 API، احراز هویت، سشن و پنل ادمین
  public/index.html         صفحهٔ اصلی SPA
  public/app.js             ورود، لانچر و پنل سه‌زبانه
  public/main.css           استایل قالب dark-login-template و responsive UI
  public/assets/launcher-art.jpg  تصویر پیوست‌شدهٔ کاربر
  data/store.json           اطلاعات runtime؛ در Git commit نمی‌شود
```

این پروژه جایگزین HTTPS، backup و مدیریت secret در سرور واقعی نیست. قبل از استفادهٔ عمومی، رمز seed را تغییر دهید، HTTPS بگذارید و حداقل یک backup دوره‌ای از `data/store.json` داشته باشید.
