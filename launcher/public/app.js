(() => {
  const translations = {
    en: {
      brand: 'NEXUS // LAUNCHER',
      secureAccess: 'Secure access gateway',
      loginEyebrow: 'Private access',
      loginTitle: 'Welcome back.',
      loginDescription: 'Sign in with the account created by your administrator to continue to the launcher.',
      username: 'Username',
      usernamePlaceholder: 'Enter your username',
      password: 'Password',
      passwordPlaceholder: 'Enter your password',
      forgotPassword: 'Forgot your password?',
      contactAdmin: 'Contact your administrator',
      signIn: 'Sign in',
      signingIn: 'Checking access…',
      noAccount: 'Do not have an account?',
      adminCreatesAccounts: 'Accounts are created by an administrator.',
      secureConnection: 'Protected connection',
      launchEyebrow: 'Mission control',
      welcome: 'Welcome back, {name}',
      launcherSubtitle: 'Your access is verified. Start the launcher when you are ready.',
      active: 'Active',
      expired: 'Expired',
      disabled: 'Disabled',
      online: 'Online',
      offline: 'Offline',
      readyToLaunch: 'Ready to launch',
      launchDescription: 'Your subscription is active. The launcher will authorize the next step through the server before opening your configured target.',
      authorizeLaunch: 'Authorize & launch',
      authorizing: 'Authorizing…',
      launchNotConfigured: 'Your account is valid, but the launch target has not been configured by the administrator yet.',
      launchAuthorized: 'Access authorized. The launch target is opening.',
      accountDetails: 'Account details',
      subscription: 'Subscription',
      expires: 'Expires',
      remaining: 'Time remaining',
      days: '{count} days',
      day: '{count} day',
      unlimited: 'Unlimited',
      lastLogin: 'Last login',
      never: 'Not yet',
      securityNote: 'Access is checked on every protected request. Expired accounts cannot continue to the launcher.',
      dashboard: 'Launcher',
      adminPanel: 'Admin panel',
      signOut: 'Sign out',
      adminEyebrow: 'Control center',
      adminTitle: 'Account management',
      adminSubtitle: 'Create accounts, monitor online sessions, and extend access without touching the launcher code.',
      refresh: 'Refresh',
      totalUsers: 'Total users',
      activeUsers: 'Active subscriptions',
      onlineUsers: 'Online now',
      expiringSoon: 'Expiring in 7 days',
      createAccount: 'Create user account',
      createAccountDescription: 'Only accounts created here can pass the launcher access check.',
      displayName: 'Display name',
      optional: 'Optional',
      newUsername: 'Username',
      newPassword: 'Temporary password',
      duration: 'Subscription days',
      notes: 'Notes',
      notesPlaceholder: 'Internal note for this account',
      createUser: 'Create user',
      creating: 'Creating…',
      launcherSettings: 'Launcher settings',
      launcherSettingsDescription: 'Set the URL that opens after a valid launch authorization.',
      productName: 'Product name',
      launchTarget: 'Launch target URL',
      launchTargetPlaceholder: 'https://your-domain.example/download-or-launch',
      saveSettings: 'Save settings',
      saving: 'Saving…',
      userAccounts: 'User accounts',
      user: 'User',
      role: 'Role',
      status: 'Status',
      accessUntil: 'Access until',
      actions: 'Actions',
      administrator: 'Administrator',
      extend: 'Extend',
      disable: 'Disable',
      enable: 'Enable',
      resetPassword: 'Reset password',
      delete: 'Delete',
      noUsers: 'No user accounts have been created yet.',
      auditLog: 'Recent activity',
      noActivity: 'No activity yet.',
      system: 'System',
      userCreated: 'User created',
      subscriptionExtended: 'Subscription extended',
      userDisabled: 'User disabled',
      userEnabled: 'User enabled',
      passwordReset: 'Password reset',
      userDeleted: 'User deleted',
      launchAuthorizedAudit: 'Launch authorized',
      loginAudit: 'Login',
      logoutAudit: 'Logout',
      settingsUpdated: 'Settings updated',
      enterDays: 'How many days should be added?',
      enterNewPassword: 'Enter a new password (8+ characters):',
      confirmDelete: 'Delete this user and invalidate their sessions?',
      actionDone: 'Change saved.',
      invalidForm: 'Please complete the required fields.',
      copied: 'Saved.',
      loading: 'Loading…',
      language: 'Language',
      english: 'English',
      turkish: 'Türkçe',
      persian: 'فارسی',
      roleUser: 'User',
      accountRequired: 'You do not have an account or your subscription has expired.',
      sessionExpired: 'Your session or subscription has expired. Please sign in again.',
      serverError: 'The server could not complete that request.',
      contactHint: 'If you need access, ask an administrator to create or renew your account.',
    },
    tr: {
      brand: 'NEXUS // LAUNCHER',
      secureAccess: 'Güvenli erişim geçidi',
      loginEyebrow: 'Özel erişim',
      loginTitle: 'Tekrar hoş geldin.',
      loginDescription: 'Launcher’a devam etmek için yöneticiniz tarafından oluşturulan hesapla giriş yapın.',
      username: 'Kullanıcı adı',
      usernamePlaceholder: 'Kullanıcı adınızı girin',
      password: 'Parola',
      passwordPlaceholder: 'Parolanızı girin',
      forgotPassword: 'Parolanızı mı unuttunuz?',
      contactAdmin: 'Yöneticinizle iletişime geçin',
      signIn: 'Giriş yap',
      signingIn: 'Erişim kontrol ediliyor…',
      noAccount: 'Hesabınız yok mu?',
      adminCreatesAccounts: 'Hesaplar yönetici tarafından oluşturulur.',
      secureConnection: 'Korumalı bağlantı',
      launchEyebrow: 'Kontrol merkezi',
      welcome: 'Tekrar hoş geldin, {name}',
      launcherSubtitle: 'Erişimin doğrulandı. Hazır olduğunda launcher’ı başlat.',
      active: 'Aktif',
      expired: 'Süresi doldu',
      disabled: 'Devre dışı',
      online: 'Çevrimiçi',
      offline: 'Çevrimdışı',
      readyToLaunch: 'Başlatmaya hazır',
      launchDescription: 'Aboneliğiniz aktif. Launcher, yapılandırılmış hedefi açmadan önce sonraki adımı sunucu üzerinden doğrular.',
      authorizeLaunch: 'Yetkilendir ve başlat',
      authorizing: 'Yetkilendiriliyor…',
      launchNotConfigured: 'Hesabınız geçerli ancak başlatma hedefi henüz yönetici tarafından yapılandırılmadı.',
      launchAuthorized: 'Erişim yetkilendirildi. Başlatma hedefi açılıyor.',
      accountDetails: 'Hesap bilgileri',
      subscription: 'Abonelik',
      expires: 'Bitiş',
      remaining: 'Kalan süre',
      days: '{count} gün',
      day: '{count} gün',
      unlimited: 'Sınırsız',
      lastLogin: 'Son giriş',
      never: 'Henüz yok',
      securityNote: 'Her korumalı istekte erişim kontrol edilir. Süresi dolan hesaplar launcher’a devam edemez.',
      dashboard: 'Launcher',
      adminPanel: 'Yönetim paneli',
      signOut: 'Çıkış yap',
      adminEyebrow: 'Kontrol merkezi',
      adminTitle: 'Hesap yönetimi',
      adminSubtitle: 'Hesap oluşturun, çevrimiçi oturumları izleyin ve launcher koduna dokunmadan erişimi uzatın.',
      refresh: 'Yenile',
      totalUsers: 'Toplam kullanıcı',
      activeUsers: 'Aktif abonelik',
      onlineUsers: 'Şu an çevrimiçi',
      expiringSoon: '7 günde sona erecek',
      createAccount: 'Kullanıcı hesabı oluştur',
      createAccountDescription: 'Yalnızca burada oluşturulan hesaplar launcher erişim kontrolünü geçebilir.',
      displayName: 'Görünen ad',
      optional: 'İsteğe bağlı',
      newUsername: 'Kullanıcı adı',
      newPassword: 'Geçici parola',
      duration: 'Abonelik günü',
      notes: 'Notlar',
      notesPlaceholder: 'Bu hesap için dahili not',
      createUser: 'Kullanıcı oluştur',
      creating: 'Oluşturuluyor…',
      launcherSettings: 'Launcher ayarları',
      launcherSettingsDescription: 'Geçerli yetkilendirmeden sonra açılacak URL’yi belirleyin.',
      productName: 'Ürün adı',
      launchTarget: 'Başlatma hedefi URL',
      launchTargetPlaceholder: 'https://alan-adiniz.example/launch',
      saveSettings: 'Ayarları kaydet',
      saving: 'Kaydediliyor…',
      userAccounts: 'Kullanıcı hesapları',
      user: 'Kullanıcı',
      role: 'Rol',
      status: 'Durum',
      accessUntil: 'Erişim tarihi',
      actions: 'İşlemler',
      administrator: 'Yönetici',
      extend: 'Uzat',
      disable: 'Devre dışı bırak',
      enable: 'Etkinleştir',
      resetPassword: 'Parolayı sıfırla',
      delete: 'Sil',
      noUsers: 'Henüz kullanıcı hesabı oluşturulmadı.',
      auditLog: 'Son hareketler',
      noActivity: 'Henüz hareket yok.',
      system: 'Sistem',
      userCreated: 'Kullanıcı oluşturuldu',
      subscriptionExtended: 'Abonelik uzatıldı',
      userDisabled: 'Kullanıcı devre dışı',
      userEnabled: 'Kullanıcı etkin',
      passwordReset: 'Parola sıfırlandı',
      userDeleted: 'Kullanıcı silindi',
      launchAuthorizedAudit: 'Launcher yetkilendirildi',
      loginAudit: 'Giriş',
      logoutAudit: 'Çıkış',
      settingsUpdated: 'Ayarlar güncellendi',
      enterDays: 'Kaç gün eklensin?',
      enterNewPassword: 'Yeni parola girin (en az 8 karakter):',
      confirmDelete: 'Bu kullanıcı silinsin ve oturumları geçersiz kılınsın mı?',
      actionDone: 'Değişiklik kaydedildi.',
      invalidForm: 'Gerekli alanları doldurun.',
      copied: 'Kaydedildi.',
      loading: 'Yükleniyor…',
      language: 'Dil',
      english: 'English',
      turkish: 'Türkçe',
      persian: 'فارسی',
      roleUser: 'Kullanıcı',
      accountRequired: 'Hesabınız yok veya aboneliğinizin süresi dolmuş.',
      sessionExpired: 'Oturumunuzun veya aboneliğinizin süresi doldu. Tekrar giriş yapın.',
      serverError: 'Sunucu isteği tamamlayamadı.',
      contactHint: 'Erişim için yöneticinizden hesap oluşturmasını veya yenilemesini isteyin.',
    },
    fa: {
      brand: 'NEXUS // LAUNCHER',
      secureAccess: 'درگاه دسترسی امن',
      loginEyebrow: 'دسترسی خصوصی',
      loginTitle: 'خوش برگشتی.',
      loginDescription: 'برای ادامه به لانچر، با اکانتی که مدیر ساخته است وارد شوید.',
      username: 'نام کاربری',
      usernamePlaceholder: 'نام کاربری را وارد کنید',
      password: 'رمز عبور',
      passwordPlaceholder: 'رمز عبور را وارد کنید',
      forgotPassword: 'رمز عبور را فراموش کرده‌اید؟',
      contactAdmin: 'با مدیر تماس بگیرید',
      signIn: 'ورود',
      signingIn: 'در حال بررسی دسترسی…',
      noAccount: 'اکانت ندارید؟',
      adminCreatesAccounts: 'اکانت‌ها توسط مدیر ساخته می‌شوند.',
      secureConnection: 'اتصال محافظت‌شده',
      launchEyebrow: 'مرکز کنترل',
      welcome: 'خوش برگشتی، {name}',
      launcherSubtitle: 'دسترسی شما تأیید شد. هر وقت آماده بودید لانچر را اجرا کنید.',
      active: 'فعال',
      expired: 'منقضی',
      disabled: 'غیرفعال',
      online: 'آنلاین',
      offline: 'آفلاین',
      readyToLaunch: 'آماده اجرا',
      launchDescription: 'اشتراک شما فعال است. قبل از باز کردن مقصد تنظیم‌شده، مرحله بعد از طریق سرور تأیید می‌شود.',
      authorizeLaunch: 'تأیید و اجرا',
      authorizing: 'در حال تأیید…',
      launchNotConfigured: 'اکانت شما معتبر است، اما مقصد اجرا هنوز توسط مدیر تنظیم نشده است.',
      launchAuthorized: 'دسترسی تأیید شد. مقصد اجرا در حال باز شدن است.',
      accountDetails: 'جزئیات اکانت',
      subscription: 'اشتراک',
      expires: 'تاریخ انقضا',
      remaining: 'زمان باقی‌مانده',
      days: '{count} روز',
      day: '{count} روز',
      unlimited: 'نامحدود',
      lastLogin: 'آخرین ورود',
      never: 'هنوز انجام نشده',
      securityNote: 'در هر درخواست محافظت‌شده دسترسی بررسی می‌شود. اکانت منقضی نمی‌تواند به لانچر ادامه دهد.',
      dashboard: 'لانچر',
      adminPanel: 'پنل مدیریت',
      signOut: 'خروج',
      adminEyebrow: 'مرکز کنترل',
      adminTitle: 'مدیریت اکانت‌ها',
      adminSubtitle: 'اکانت بسازید، کاربران آنلاین را ببینید و بدون تغییر کد لانچر، دسترسی را تمدید کنید.',
      refresh: 'به‌روزرسانی',
      totalUsers: 'کل کاربران',
      activeUsers: 'اشتراک‌های فعال',
      onlineUsers: 'آنلاین فعلی',
      expiringSoon: 'انقضا تا ۷ روز',
      createAccount: 'ساخت اکانت کاربر',
      createAccountDescription: 'فقط اکانت‌هایی که از اینجا ساخته شوند، از بررسی دسترسی لانچر عبور می‌کنند.',
      displayName: 'نام نمایشی',
      optional: 'اختیاری',
      newUsername: 'نام کاربری',
      newPassword: 'رمز عبور موقت',
      duration: 'روزهای اشتراک',
      notes: 'یادداشت',
      notesPlaceholder: 'یادداشت داخلی برای این اکانت',
      createUser: 'ساخت کاربر',
      creating: 'در حال ساخت…',
      launcherSettings: 'تنظیمات لانچر',
      launcherSettingsDescription: 'آدرسی را تنظیم کنید که بعد از تأیید موفق لانچ باز می‌شود.',
      productName: 'نام محصول',
      launchTarget: 'آدرس مقصد اجرا',
      launchTargetPlaceholder: 'https://domain.example/launch',
      saveSettings: 'ذخیره تنظیمات',
      saving: 'در حال ذخیره…',
      userAccounts: 'اکانت‌های کاربران',
      user: 'کاربر',
      role: 'نقش',
      status: 'وضعیت',
      accessUntil: 'دسترسی تا',
      actions: 'عملیات',
      administrator: 'مدیر',
      extend: 'تمدید',
      disable: 'غیرفعال کردن',
      enable: 'فعال کردن',
      resetPassword: 'تغییر رمز',
      delete: 'حذف',
      noUsers: 'هنوز اکانتی ساخته نشده است.',
      auditLog: 'فعالیت‌های اخیر',
      noActivity: 'هنوز فعالیتی ثبت نشده است.',
      system: 'سیستم',
      userCreated: 'کاربر ساخته شد',
      subscriptionExtended: 'اشتراک تمدید شد',
      userDisabled: 'کاربر غیرفعال شد',
      userEnabled: 'کاربر فعال شد',
      passwordReset: 'رمز تغییر کرد',
      userDeleted: 'کاربر حذف شد',
      launchAuthorizedAudit: 'لانچ تأیید شد',
      loginAudit: 'ورود',
      logoutAudit: 'خروج',
      settingsUpdated: 'تنظیمات به‌روز شد',
      enterDays: 'چند روز اضافه شود؟',
      enterNewPassword: 'رمز جدید را وارد کنید (حداقل ۸ کاراکتر):',
      confirmDelete: 'این کاربر حذف و همه نشست‌هایش باطل شود؟',
      actionDone: 'تغییر ذخیره شد.',
      invalidForm: 'فیلدهای ضروری را کامل کنید.',
      copied: 'ذخیره شد.',
      loading: 'در حال بارگذاری…',
      language: 'زبان',
      english: 'English',
      turkish: 'Türkçe',
      persian: 'فارسی',
      roleUser: 'کاربر',
      accountRequired: 'اکانت ندارید یا تمدید شما به پایان رسیده است.',
      sessionExpired: 'نشست یا اشتراک شما منقضی شده است. دوباره وارد شوید.',
      serverError: 'سرور نتوانست درخواست را کامل کند.',
      contactHint: 'برای دسترسی، از مدیر بخواهید اکانت شما را بسازد یا تمدید کند.',
    },
  };

  const state = {
    language: localStorage.getItem('nexus-language') || 'en',
    user: null,
    config: { productName: 'NEXUS LAUNCHER', launchConfigured: false },
    view: 'launcher',
    admin: null,
    heartbeat: null,
  };

  if (!translations[state.language]) state.language = 'en';

  const $ = (selector, root = document) => root.querySelector(selector);
  const $$ = (selector, root = document) => [...root.querySelectorAll(selector)];

  function t(key, vars = {}) {
    let value = (translations[state.language] && translations[state.language][key]) || translations.en[key] || key;
    Object.entries(vars).forEach(([name, replacement]) => {
      value = value.replaceAll(`{${name}}`, String(replacement));
    });
    return value;
  }

  function escapeHtml(value) {
    return String(value ?? '')
      .replaceAll('&', '&amp;')
      .replaceAll('<', '&lt;')
      .replaceAll('>', '&gt;')
      .replaceAll('"', '&quot;')
      .replaceAll("'", '&#039;');
  }

  function locale() {
    return { en: 'en-US', tr: 'tr-TR', fa: 'fa-IR' }[state.language] || 'en-US';
  }

  function formatDate(value) {
    if (!value) return t('never');
    const date = new Date(value);
    if (Number.isNaN(date.getTime())) return t('never');
    return new Intl.DateTimeFormat(locale(), { dateStyle: 'medium', timeStyle: 'short' }).format(date);
  }

  function formatRemaining(user) {
    if (user.remainingDays === null || user.role === 'admin') return t('unlimited');
    return user.remainingDays === 1 ? t('day', { count: 1 }) : t('days', { count: user.remainingDays });
  }

  function statusText(status) {
    return t({ active: 'active', expired: 'expired', disabled: 'disabled' }[status] || 'offline');
  }

  function statusBadge(user) {
    const status = user.status || 'offline';
    return `<span class="status-badge status-badge--${escapeHtml(status)}">${escapeHtml(statusText(status))}</span>`;
  }

  function languageSwitcher() {
    return `<div class="language-switcher" aria-label="${escapeHtml(t('language'))}">
      <button type="button" data-language="en" class="${state.language === 'en' ? 'is-active' : ''}">EN</button>
      <button type="button" data-language="tr" class="${state.language === 'tr' ? 'is-active' : ''}">TR</button>
      <button type="button" data-language="fa" class="${state.language === 'fa' ? 'is-active' : ''}">فا</button>
    </div>`;
  }

  function applyDocumentLanguage() {
    document.documentElement.lang = state.language;
    document.documentElement.dir = state.language === 'fa' ? 'rtl' : 'ltr';
  }

  async function api(url, options = {}) {
    const request = { credentials: 'same-origin', ...options, headers: { Accept: 'application/json', ...(options.headers || {}) } };
    if (request.body && typeof request.body !== 'string') {
      request.headers['Content-Type'] = 'application/json';
      request.body = JSON.stringify(request.body);
    }
    const response = await fetch(url, request);
    const data = await response.json().catch(() => ({}));
    if (!response.ok) {
      const error = new Error(data.message || t('serverError'));
      Object.assign(error, data, { status: response.status });
      throw error;
    }
    return data;
  }

  function showToast(message, type = 'success') {
    const root = $('#toast-root');
    if (!root) return;
    const toast = document.createElement('div');
    toast.className = `toast toast--${type}`;
    toast.textContent = message;
    root.appendChild(toast);
    window.setTimeout(() => toast.remove(), 4200);
  }

  function handleProtectedError(error) {
    if (error && (error.status === 401 || error.status === 403)) {
      stopHeartbeat();
      state.user = null;
      state.admin = null;
      state.view = 'launcher';
      render();
      showToast(t('sessionExpired'), 'error');
      return true;
    }
    return false;
  }

  function renderLogin(errorMessage = '') {
    $('#app').innerHTML = `<div class="container">
      <div class="wraper">
        <div class="image--container">
          <div class="art-caption">
            <div class="art-caption__eyebrow">NEXUS / 168</div>
            <h2>Stay sharp. Stay connected.</h2>
            <p>One verified account. One protected launch path.</p>
          </div>
        </div>
        <main class="login-container__main">
          <div class="login-topbar">
            <div class="brand">NEXUS <span>// LAUNCHER</span></div>
            ${languageSwitcher()}
          </div>
          <div class="login-copy">
            <p class="eyebrow">${escapeHtml(t('loginEyebrow'))}</p>
            <h1 class="login-container__title">${escapeHtml(t('loginTitle'))}</h1>
            <p>${escapeHtml(t('loginDescription'))}</p>
          </div>
          <form id="login-form" class="login-form" novalidate>
            <div class="form-field">
              <label for="identity">${escapeHtml(t('username'))}</label>
              <input id="identity" name="identity" type="text" placeholder="${escapeHtml(t('usernamePlaceholder'))}" autocomplete="username" required autofocus />
            </div>
            <div class="form-field">
              <label for="password">${escapeHtml(t('password'))}</label>
              <input id="password" name="password" type="password" placeholder="${escapeHtml(t('passwordPlaceholder'))}" autocomplete="current-password" required />
            </div>
            <div class="forgot-password">
              <a href="#contact" data-contact="true">${escapeHtml(t('forgotPassword'))}</a>
              <span></span>
            </div>
            <div id="login-error" class="inline-alert">${escapeHtml(errorMessage)}</div>
            <button class="login-form__button" type="submit" data-login-button>${escapeHtml(t('signIn'))}</button>
            <div class="newuser__sign-in">${escapeHtml(t('noAccount'))} <a href="#contact" data-contact="true">${escapeHtml(t('contactAdmin'))}</a></div>
          </form>
          <div class="login-footnote">${escapeHtml(t('secureConnection'))}</div>
        </main>
      </div>
    </div>`;

    bindLanguageButtons();
    $('#login-form').addEventListener('submit', async (event) => {
      event.preventDefault();
      const form = event.currentTarget;
      const identity = form.identity.value.trim();
      const password = form.password.value;
      const errorBox = $('#login-error');
      const button = $('[data-login-button]');
      if (!identity || !password) {
        errorBox.textContent = t('invalidForm');
        return;
      }
      errorBox.textContent = '';
      button.disabled = true;
      button.textContent = t('signingIn');
      try {
        const result = await api('/api/auth/login', { method: 'POST', body: { username: identity, password, language: state.language } });
        state.user = result.user;
        state.view = result.user.role === 'admin' ? 'admin' : 'launcher';
        state.config.launchConfigured = Boolean(result.launchConfigured);
        render();
        startHeartbeat();
        if (state.view === 'admin') loadAdminOverview();
      } catch (error) {
        errorBox.textContent = error.message || t('serverError');
        button.disabled = false;
        button.textContent = t('signIn');
      }
    });

    $$('[data-contact]').forEach((link) => link.addEventListener('click', (event) => {
      event.preventDefault();
      showToast(t('contactHint'), 'error');
    }));
  }

  function renderShell() {
    const isAdmin = state.user && state.user.role === 'admin';
    const activeView = isAdmin && state.view === 'admin' ? 'admin' : 'launcher';
    $('#app').innerHTML = `<div class="app-shell">
      <aside class="app-sidebar">
        <div class="sidebar__topbar"><div class="brand">NEXUS <span>// LAUNCHER</span></div></div>
        <nav class="sidebar-nav" aria-label="Navigation">
          <button type="button" data-view="launcher" class="${activeView === 'launcher' ? 'is-active' : ''}"><span class="nav-icon">↗</span><span>${escapeHtml(t('dashboard'))}</span></button>
          ${isAdmin ? `<button type="button" data-view="admin" class="${activeView === 'admin' ? 'is-active' : ''}"><span class="nav-icon">◆</span><span>${escapeHtml(t('adminPanel'))}</span></button>` : ''}
        </nav>
        <div class="sidebar-profile">
          <div><div class="sidebar-profile__name">${escapeHtml(state.user.displayName || state.user.username)}</div><div class="sidebar-profile__role">${escapeHtml(isAdmin ? t('administrator') : t('roleUser'))}</div></div>
          <button type="button" class="ghost-button" data-logout>${escapeHtml(t('signOut'))}</button>
        </div>
      </aside>
      <main class="workspace">
        <header class="workspace-topbar">
          <div class="workspace-topbar__copy"><strong>${escapeHtml(state.config.productName || 'NEXUS LAUNCHER')}</strong>${escapeHtml(t('secureAccess'))}</div>
          ${languageSwitcher()}
        </header>
        <div class="workspace-content" id="workspace-content">${activeView === 'admin' ? renderAdminContent() : renderLauncherContent()}</div>
      </main>
    </div>`;

    bindLanguageButtons();
    $$('[data-view]').forEach((button) => button.addEventListener('click', async () => {
      state.view = button.dataset.view;
      if (state.view === 'admin') state.admin = null;
      renderShell();
      if (state.view === 'admin') await loadAdminOverview();
    }));
    $('[data-logout]').addEventListener('click', logout);
    bindLauncherEvents();
    bindAdminEvents();
  }

  function renderLauncherContent() {
    const user = state.user;
    const expiresLabel = user.expiresAt ? formatDate(user.expiresAt) : t('unlimited');
    return `<div class="page-heading">
      <div><h1>${escapeHtml(t('welcome', { name: user.displayName || user.username }))}</h1><p>${escapeHtml(t('launcherSubtitle'))}</p></div>
      ${statusBadge(user)}
    </div>
    <section class="launch-hero">
      <div class="launch-hero__copy">
        <p class="eyebrow">${escapeHtml(t('launchEyebrow'))}</p>
        <h2>${escapeHtml(t('readyToLaunch'))}</h2>
        <p>${escapeHtml(t('launchDescription'))}</p>
        <button type="button" class="primary-button" data-authorize-launch>${escapeHtml(t('authorizeLaunch'))}</button>
      </div>
    </section>
    <div class="dashboard-grid">
      <section class="surface-card">
        <h3>${escapeHtml(t('accountDetails'))}</h3>
        <div class="detail-list">
          <div class="detail-row"><span>${escapeHtml(t('username'))}</span><strong>${escapeHtml(user.username)}</strong></div>
          <div class="detail-row"><span>${escapeHtml(t('subscription'))}</span><strong>${escapeHtml(statusText(user.status))}</strong></div>
          <div class="detail-row"><span>${escapeHtml(t('expires'))}</span><strong>${escapeHtml(expiresLabel)}</strong></div>
          <div class="detail-row"><span>${escapeHtml(t('remaining'))}</span><strong>${escapeHtml(formatRemaining(user))}</strong></div>
        </div>
      </section>
      <section class="surface-card">
        <h3>${escapeHtml(t('securityNote').split('.')[0])}</h3>
        <p>${escapeHtml(t('securityNote'))}</p>
        <div class="detail-list">
          <div class="detail-row"><span>${escapeHtml(t('lastLogin'))}</span><strong>${escapeHtml(formatDate(user.lastLoginAt))}</strong></div>
          <div class="detail-row"><span>${escapeHtml(t('secureConnection'))}</span><strong><span class="pill pill--online">${escapeHtml(t('online'))}</span></strong></div>
        </div>
      </section>
    </div>`;
  }

  function adminStat(label, value, hint) {
    return `<div class="stat-card"><div class="stat-card__label">${escapeHtml(label)}</div><div class="stat-card__value">${escapeHtml(value)}</div><div class="stat-card__hint">${escapeHtml(hint)}</div></div>`;
  }

  function renderAdminContent() {
    if (!state.admin) return `<div class="loading-state">${escapeHtml(t('loading'))}</div>`;
    const { stats, settings, users, audit } = state.admin;
    const nonAdmins = users.filter((user) => user.role !== 'admin');
    return `<div class="page-heading">
      <div><p class="eyebrow">${escapeHtml(t('adminEyebrow'))}</p><h1>${escapeHtml(t('adminTitle'))}</h1><p>${escapeHtml(t('adminSubtitle'))}</p></div>
      <button type="button" class="secondary-button" data-refresh-admin>${escapeHtml(t('refresh'))}</button>
    </div>
    <div class="stat-grid">
      ${adminStat(t('totalUsers'), stats.totalUsers, t('userAccounts'))}
      ${adminStat(t('activeUsers'), stats.activeUsers, t('active'))}
      ${adminStat(t('onlineUsers'), stats.onlineUsers, t('online'))}
      ${adminStat(t('expiringSoon'), stats.expiringSoon, t('remaining'))}
    </div>
    <div class="admin-grid">
      <section class="surface-card">
        <h2>${escapeHtml(t('createAccount'))}</h2>
        <p>${escapeHtml(t('createAccountDescription'))}</p>
        <form id="create-user-form" class="form-grid" novalidate>
          <div><label class="field-label" for="new-display-name">${escapeHtml(t('displayName'))} <small>(${escapeHtml(t('optional'))})</small></label><input class="field-input" id="new-display-name" name="displayName" type="text" /></div>
          <div><label class="field-label" for="new-username">${escapeHtml(t('newUsername'))}</label><input class="field-input" id="new-username" name="username" type="text" pattern="[a-zA-Z0-9_.-]{3,40}" required /></div>
          <div><label class="field-label" for="new-password">${escapeHtml(t('newPassword'))}</label><input class="field-input" id="new-password" name="password" type="password" minlength="8" required /></div>
          <div><label class="field-label" for="new-duration">${escapeHtml(t('duration'))}</label><input class="field-input" id="new-duration" name="durationDays" type="number" min="1" max="3650" value="30" required /></div>
          <div class="full-width"><label class="field-label" for="new-notes">${escapeHtml(t('notes'))}</label><textarea class="field-textarea" id="new-notes" name="notes" placeholder="${escapeHtml(t('notesPlaceholder'))}"></textarea></div>
          <div class="full-width form-actions"><button type="submit" class="primary-button" data-create-button>${escapeHtml(t('createUser'))}</button></div>
        </form>
      </section>
      <section class="surface-card">
        <h2>${escapeHtml(t('launcherSettings'))}</h2>
        <p>${escapeHtml(t('launcherSettingsDescription'))}</p>
        <form id="settings-form" class="form-grid" novalidate>
          <div class="full-width"><label class="field-label" for="product-name">${escapeHtml(t('productName'))}</label><input class="field-input" id="product-name" name="productName" value="${escapeHtml(settings.productName || '')}" required /></div>
          <div class="full-width"><label class="field-label" for="launch-url">${escapeHtml(t('launchTarget'))}</label><input class="field-input" id="launch-url" name="launchUrl" type="url" value="${escapeHtml(settings.launchUrl || '')}" placeholder="${escapeHtml(t('launchTargetPlaceholder'))}" /></div>
          <div class="full-width form-actions"><button type="submit" class="secondary-button" data-save-settings>${escapeHtml(t('saveSettings'))}</button></div>
        </form>
        <ul class="audit-list">${audit.length ? audit.slice(0, 4).map(renderAuditItem).join('') : `<li>${escapeHtml(t('noActivity'))}</li>`}</ul>
      </section>
    </div>
    <section class="table-card">
      <div class="table-card__header"><h2>${escapeHtml(t('userAccounts'))}</h2><span class="workspace-topbar__copy">${escapeHtml(String(nonAdmins.length))}</span></div>
      <div class="table-wrap"><table><thead><tr><th>${escapeHtml(t('user'))}</th><th>${escapeHtml(t('role'))}</th><th>${escapeHtml(t('status'))}</th><th>${escapeHtml(t('accessUntil'))}</th><th>${escapeHtml(t('actions'))}</th></tr></thead><tbody>${users.length ? users.map(renderUserRow).join('') : `<tr><td colspan="5"><div class="empty-state">${escapeHtml(t('noUsers'))}</div></td></tr>`}</tbody></table></div>
    </section>`;
  }

  function renderUserRow(user) {
    const admin = user.role === 'admin';
    const online = user.online;
    const actionButtons = admin ? '—' : `<div class="table-actions">
      <button type="button" data-action="extend" data-id="${escapeHtml(user.id)}">${escapeHtml(t('extend'))}</button>
      <button type="button" data-action="toggle" data-id="${escapeHtml(user.id)}">${escapeHtml(user.disabled ? t('enable') : t('disable'))}</button>
      <button type="button" data-action="reset" data-id="${escapeHtml(user.id)}">${escapeHtml(t('resetPassword'))}</button>
      <button type="button" data-action="delete" data-id="${escapeHtml(user.id)}">${escapeHtml(t('delete'))}</button>
    </div>`;
    return `<tr>
      <td><div class="user-cell"><strong>${escapeHtml(user.displayName || user.username)}</strong><span>${escapeHtml(user.username)}${user.notes ? ` · ${escapeHtml(user.notes)}` : ''}</span></div></td>
      <td>${escapeHtml(admin ? t('administrator') : t('roleUser'))}</td>
      <td><div>${statusBadge(user)} <span class="pill ${online ? 'pill--online' : 'pill--offline'}">${escapeHtml(online ? t('online') : t('offline'))}</span></div></td>
      <td>${escapeHtml(user.expiresAt ? formatDate(user.expiresAt) : t('unlimited'))}<br /><small>${escapeHtml(formatRemaining(user))}</small></td>
      <td>${actionButtons}</td>
    </tr>`;
  }

  function renderAuditItem(item) {
    const key = {
      user_created: 'userCreated',
      subscription_extended: 'subscriptionExtended',
      user_disabled: 'userDisabled',
      user_enabled: 'userEnabled',
      password_reset: 'passwordReset',
      user_deleted: 'userDeleted',
      launch_authorized: 'launchAuthorizedAudit',
      login: 'loginAudit',
      logout: 'logoutAudit',
      settings_updated: 'settingsUpdated',
    }[item.action];
    const label = key ? t(key) : item.action;
    return `<li><span><strong>${escapeHtml(label)}</strong> · ${escapeHtml(item.target || item.actor || t('system'))}</span><span>${escapeHtml(formatDate(item.createdAt))}</span></li>`;
  }

  function bindLanguageButtons() {
    $$('[data-language]').forEach((button) => button.addEventListener('click', () => {
      const next = button.dataset.language;
      if (!translations[next]) return;
      state.language = next;
      localStorage.setItem('nexus-language', next);
      applyDocumentLanguage();
      render();
      if (state.user && state.user.role === 'admin' && state.view === 'admin' && !state.admin) loadAdminOverview();
    }));
  }

  function bindLauncherEvents() {
    const button = $('[data-authorize-launch]');
    if (!button) return;
    button.addEventListener('click', async () => {
      button.disabled = true;
      button.textContent = t('authorizing');
      try {
        const result = await api('/api/launcher/authorize', { method: 'POST', body: {} });
        if (result.launchUrl) {
          showToast(t('launchAuthorized'), 'success');
          window.open(result.launchUrl, '_blank', 'noopener,noreferrer');
        } else {
          showToast(t('launchNotConfigured'), 'error');
        }
      } catch (error) {
        if (!handleProtectedError(error)) showToast(error.message || t('serverError'), 'error');
      } finally {
        if (button.isConnected) {
          button.disabled = false;
          button.textContent = t('authorizeLaunch');
        }
      }
    });
  }

  function bindAdminEvents() {
    const createForm = $('#create-user-form');
    if (createForm) createForm.addEventListener('submit', async (event) => {
      event.preventDefault();
      const form = event.currentTarget;
      const data = Object.fromEntries(new FormData(form).entries());
      if (!data.username || !data.password || Number(data.durationDays) < 1) {
        showToast(t('invalidForm'), 'error');
        return;
      }
      const button = $('[data-create-button]');
      button.disabled = true;
      button.textContent = t('creating');
      try {
        await api('/api/admin/users', { method: 'POST', body: { ...data, durationDays: Number(data.durationDays) } });
        showToast(t('userCreated'), 'success');
        await loadAdminOverview();
      } catch (error) {
        if (!handleProtectedError(error)) showToast(error.message || t('serverError'), 'error');
        button.disabled = false;
        button.textContent = t('createUser');
      }
    });

    const settingsForm = $('#settings-form');
    if (settingsForm) settingsForm.addEventListener('submit', async (event) => {
      event.preventDefault();
      const form = event.currentTarget;
      const data = Object.fromEntries(new FormData(form).entries());
      const button = $('[data-save-settings]');
      button.disabled = true;
      button.textContent = t('saving');
      try {
        const result = await api('/api/admin/settings', { method: 'PATCH', body: data });
        state.config.productName = result.settings.productName;
        state.config.launchConfigured = Boolean(result.settings.launchUrl);
        showToast(t('copied'), 'success');
        await loadAdminOverview();
      } catch (error) {
        if (!handleProtectedError(error)) showToast(error.message || t('serverError'), 'error');
        button.disabled = false;
        button.textContent = t('saveSettings');
      }
    });

    const refresh = $('[data-refresh-admin]');
    if (refresh) refresh.addEventListener('click', () => loadAdminOverview());

    $$('.table-actions [data-action]').forEach((button) => button.addEventListener('click', () => handleAdminAction(button.dataset.action, button.dataset.id)));
  }

  async function handleAdminAction(action, id) {
    try {
      if (action === 'extend') {
        const days = Number(window.prompt(t('enterDays'), '30'));
        if (!Number.isFinite(days) || days < 1) return;
        await api(`/api/admin/users/${encodeURIComponent(id)}/extend`, { method: 'POST', body: { days } });
      } else if (action === 'toggle') {
        await api(`/api/admin/users/${encodeURIComponent(id)}/toggle`, { method: 'POST', body: {} });
      } else if (action === 'reset') {
        const password = window.prompt(t('enterNewPassword'));
        if (!password) return;
        await api(`/api/admin/users/${encodeURIComponent(id)}/reset-password`, { method: 'POST', body: { password } });
      } else if (action === 'delete') {
        if (!window.confirm(t('confirmDelete'))) return;
        await api(`/api/admin/users/${encodeURIComponent(id)}`, { method: 'DELETE' });
      }
      showToast(t('actionDone'), 'success');
      await loadAdminOverview();
    } catch (error) {
      if (!handleProtectedError(error)) showToast(error.message || t('serverError'), 'error');
    }
  }

  async function loadAdminOverview() {
    if (!state.user || state.user.role !== 'admin') return;
    try {
      const result = await api('/api/admin/overview');
      state.admin = result;
      render();
    } catch (error) {
      if (!handleProtectedError(error)) showToast(error.message || t('serverError'), 'error');
    }
  }

  async function logout() {
    try {
      if (state.user) await api('/api/auth/logout', { method: 'POST', body: {} });
    } catch {
      // The local session is cleared even if the server is already unavailable.
    }
    stopHeartbeat();
    state.user = null;
    state.admin = null;
    state.view = 'launcher';
    render();
  }

  function startHeartbeat() {
    stopHeartbeat();
    state.heartbeat = window.setInterval(async () => {
      try {
        const result = await api('/api/launcher/heartbeat', { method: 'POST', body: {} });
        state.user = result.user;
        if (state.user.status !== 'active' && state.user.role !== 'admin') {
          stopHeartbeat();
          state.user = null;
          render();
          showToast(t('sessionExpired'), 'error');
        }
      } catch (error) {
        handleProtectedError(error);
      }
    }, 60 * 1000);
  }

  function stopHeartbeat() {
    if (state.heartbeat) window.clearInterval(state.heartbeat);
    state.heartbeat = null;
  }

  function render() {
    applyDocumentLanguage();
    if (!state.user) renderLogin();
    else renderShell();
  }

  async function init() {
    applyDocumentLanguage();
    try {
      const config = await api('/api/config');
      state.config = { ...state.config, ...config };
      const me = await api('/api/auth/me');
      state.user = me.user;
      state.config.launchConfigured = Boolean(me.launchConfigured);
      state.view = state.user.role === 'admin' ? 'admin' : 'launcher';
      startHeartbeat();
    } catch {
      // A missing session is the normal first-load state.
    }
    render();
    if (state.user && state.user.role === 'admin') loadAdminOverview();
  }

  init();
})();
