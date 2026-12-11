const express = require('express');
const crypto = require('node:crypto');
const fs = require('node:fs');
const fsp = require('node:fs/promises');
const path = require('node:path');

const app = express();
const PORT = Number(process.env.PORT || 3000);
const HOST = process.env.HOST || '0.0.0.0';
const ROOT = __dirname;
const DATA_DIR = process.env.DATA_DIR || path.join(ROOT, 'data');
const DATA_FILE = path.join(DATA_DIR, 'store.json');
const SESSION_TTL_MS = 30 * 24 * 60 * 60 * 1000;
const ONLINE_WINDOW_MS = 5 * 60 * 1000;
const LAUNCH_TICKET_TTL_MS = 5 * 60 * 1000;
const COOKIE_SECURE = process.env.COOKIE_SECURE === 'true' || process.env.NODE_ENV === 'production';

const defaultStore = () => ({
  version: 1,
  settings: {
    productName: process.env.PRODUCT_NAME || 'NEXUS LAUNCHER',
    launchUrl: process.env.LAUNCH_URL || '',
  },
  users: [],
  sessions: [],
  launchTickets: [],
  audit: [],
});

let store;
let saveChain = Promise.resolve();
const loginAttempts = new Map();

const nowIso = () => new Date().toISOString();
const randomToken = (bytes = 32) => crypto.randomBytes(bytes).toString('base64url');
const hashToken = (value) => crypto.createHash('sha256').update(value).digest('hex');
const makeId = () => crypto.randomUUID();
const clamp = (value, min, max) => Math.min(Math.max(value, min), max);

function hashPassword(password) {
  const salt = crypto.randomBytes(16);
  const derived = crypto.scryptSync(password, salt, 64);
  return `${salt.toString('hex')}:${derived.toString('hex')}`;
}

function verifyPassword(password, stored) {
  if (!stored || typeof stored !== 'string') return false;
  const [saltHex, hashHex] = stored.split(':');
  if (!saltHex || !hashHex) return false;
  try {
    const salt = Buffer.from(saltHex, 'hex');
    const expected = Buffer.from(hashHex, 'hex');
    const actual = crypto.scryptSync(password, salt, expected.length);
    return expected.length === actual.length && crypto.timingSafeEqual(expected, actual);
  } catch {
    return false;
  }
}

function queueSave() {
  const snapshot = JSON.stringify(store, null, 2);
  saveChain = saveChain
    .catch(() => undefined)
    .then(async () => {
      await fsp.mkdir(DATA_DIR, { recursive: true });
      const temporary = `${DATA_FILE}.tmp`;
      await fsp.writeFile(temporary, `${snapshot}\n`, 'utf8');
      await fsp.rename(temporary, DATA_FILE);
    });
  return saveChain;
}

async function loadStore() {
  await fsp.mkdir(DATA_DIR, { recursive: true });
  try {
    const raw = await fsp.readFile(DATA_FILE, 'utf8');
    const parsed = JSON.parse(raw);
    store = {
      ...defaultStore(),
      ...parsed,
      settings: { ...defaultStore().settings, ...(parsed.settings || {}) },
      users: Array.isArray(parsed.users) ? parsed.users : [],
      sessions: Array.isArray(parsed.sessions) ? parsed.sessions : [],
      launchTickets: Array.isArray(parsed.launchTickets) ? parsed.launchTickets : [],
      audit: Array.isArray(parsed.audit) ? parsed.audit : [],
    };
  } catch (error) {
    if (error.code !== 'ENOENT') throw error;
    store = defaultStore();
  }

  if (!store.users.some((user) => user.role === 'admin')) {
    const adminUsername = (process.env.ADMIN_USERNAME || 'admin').trim() || 'admin';
    const adminPassword = process.env.ADMIN_PASSWORD || 'ChangeMe!168';
    store.users.push({
      id: makeId(),
      username: adminUsername,
      usernameKey: adminUsername.toLowerCase(),
      displayName: 'Administrator',
      role: 'admin',
      passwordHash: hashPassword(adminPassword),
      expiresAt: null,
      disabled: false,
      notes: 'Seeded administrator account',
      createdAt: nowIso(),
      lastLoginAt: null,
    });
    await queueSave();
    if (!process.env.ADMIN_PASSWORD) {
      console.warn('No ADMIN_PASSWORD was provided. The first admin password is ChangeMe!168; change it before production use.');
    }
  }
}

function cleanupExpiredRecords() {
  const now = Date.now();
  const beforeSessions = store.sessions.length;
  store.sessions = store.sessions.filter((session) => new Date(session.expiresAt).getTime() > now);
  store.launchTickets = store.launchTickets.filter((ticket) => !ticket.used && new Date(ticket.expiresAt).getTime() > now);
  if (beforeSessions !== store.sessions.length) queueSave();
}

function getUserById(id) {
  return store.users.find((user) => user.id === id) || null;
}

function getUserByUsername(username) {
  const key = String(username || '').trim().toLowerCase();
  return store.users.find((user) => user.usernameKey === key) || null;
}

function subscriptionStatus(user, at = Date.now()) {
  if (user.disabled) return 'disabled';
  if (user.role !== 'admin' && user.expiresAt && new Date(user.expiresAt).getTime() <= at) return 'expired';
  return 'active';
}

function hasAccess(user) {
  return Boolean(user) && subscriptionStatus(user) === 'active';
}

function isOnline(userId, at = Date.now()) {
  const user = getUserById(userId);
  if (!user || !hasAccess(user)) return false;
  return store.sessions.some((session) => session.userId === userId && new Date(session.lastSeenAt).getTime() >= at - ONLINE_WINDOW_MS);
}

function remainingDays(user, at = Date.now()) {
  if (!user.expiresAt || user.role === 'admin') return null;
  return Math.max(0, Math.ceil((new Date(user.expiresAt).getTime() - at) / 86400000));
}

function publicUser(user) {
  return {
    id: user.id,
    username: user.username,
    displayName: user.displayName || user.username,
    role: user.role,
    expiresAt: user.expiresAt,
    disabled: Boolean(user.disabled),
    status: subscriptionStatus(user),
    remainingDays: remainingDays(user),
    online: isOnline(user.id),
    lastLoginAt: user.lastLoginAt,
    createdAt: user.createdAt,
    notes: user.notes || '',
  };
}

function getIp(req) {
  const forwarded = req.headers['x-forwarded-for'];
  if (typeof forwarded === 'string' && forwarded.length) return forwarded.split(',')[0].trim();
  return req.socket.remoteAddress || 'unknown';
}

function parseCookies(header) {
  const result = {};
  if (!header) return result;
  for (const pair of header.split(';')) {
    const index = pair.indexOf('=');
    if (index < 0) continue;
    const key = pair.slice(0, index).trim();
    const value = pair.slice(index + 1).trim();
    result[key] = decodeURIComponent(value);
  }
  return result;
}

function readAuthToken(req) {
  const cookies = parseCookies(req.headers.cookie);
  if (cookies.sid) return cookies.sid;
  const authorization = req.headers.authorization || '';
  if (authorization.startsWith('Bearer ')) return authorization.slice(7).trim();
  return null;
}

function authenticate(req) {
  cleanupExpiredRecords();
  const token = readAuthToken(req);
  if (!token) return null;
  const tokenHash = hashToken(token);
  const session = store.sessions.find((item) => item.tokenHash === tokenHash);
  if (!session) return null;
  const user = getUserById(session.userId);
  if (!user) return null;
  const current = Date.now();
  if (current - new Date(session.lastSeenAt).getTime() > 60 * 1000) {
    session.lastSeenAt = new Date(current).toISOString();
    session.ip = getIp(req);
    queueSave();
  }
  return { token, tokenHash, session, user };
}

function cookieHeader(token, maxAge = SESSION_TTL_MS) {
  const secure = COOKIE_SECURE ? '; Secure' : '';
  return `sid=${encodeURIComponent(token)}; Max-Age=${Math.floor(maxAge / 1000)}; Path=/; HttpOnly; SameSite=Lax${secure}`;
}

function clearCookieHeader() {
  const secure = COOKIE_SECURE ? '; Secure' : '';
  return `sid=; Max-Age=0; Path=/; HttpOnly; SameSite=Lax${secure}`;
}

function localizedMessage(key, language = 'en') {
  const messages = {
    ACCOUNT_REQUIRED: {
      en: 'You do not have an account or your subscription has expired.',
      tr: 'Hesabınız yok veya aboneliğinizin süresi dolmuş.',
      fa: 'اکانت ندارید یا تمدید شما به پایان رسیده است.',
    },
    INVALID_LOGIN: {
      en: 'The username or password is incorrect.',
      tr: 'Kullanıcı adı veya parola yanlış.',
      fa: 'نام کاربری یا رمز عبور اشتباه است.',
    },
    SUBSCRIPTION_EXPIRED: {
      en: 'Your account is disabled or your subscription has expired.',
      tr: 'Hesabınız devre dışı veya aboneliğinizin süresi dolmuş.',
      fa: 'اکانت شما غیرفعال است یا تمدید آن تمام شده است.',
    },
    LOGIN_RATE_LIMITED: {
      en: 'Too many attempts. Please wait a few minutes and try again.',
      tr: 'Çok fazla deneme yapıldı. Birkaç dakika bekleyip tekrar deneyin.',
      fa: 'تعداد تلاش‌ها زیاد است. چند دقیقه صبر کنید و دوباره امتحان کنید.',
    },
    ADMIN_REQUIRED: {
      en: 'Administrator access is required.',
      tr: 'Yönetici erişimi gereklidir.',
      fa: 'دسترسی مدیر لازم است.',
    },
    VALIDATION_ERROR: {
      en: 'Please check the submitted values.',
      tr: 'Gönderilen bilgileri kontrol edin.',
      fa: 'مقادیر واردشده را بررسی کنید.',
    },
  };
  return (messages[key] && (messages[key][language] || messages[key].en)) || key;
}

function languageFrom(req) {
  const value = req.body && req.body.language;
  return ['en', 'tr', 'fa'].includes(value) ? value : 'en';
}

function sendError(res, status, code, language = 'en', details) {
  res.status(status).json({ ok: false, code, message: localizedMessage(code, language), ...(details ? { details } : {}) });
}

function loginRateLimited(ip) {
  const record = loginAttempts.get(ip);
  if (!record) return false;
  if (record.blockedUntil > Date.now()) return true;
  if (record.blockedUntil) loginAttempts.delete(ip);
  return false;
}

function noteLoginFailure(ip) {
  const current = loginAttempts.get(ip) || { count: 0, firstAt: Date.now(), blockedUntil: 0 };
  if (Date.now() - current.firstAt > 10 * 60 * 1000) {
    current.count = 0;
    current.firstAt = Date.now();
  }
  current.count += 1;
  if (current.count >= 5) current.blockedUntil = Date.now() + 5 * 60 * 1000;
  loginAttempts.set(ip, current);
}

function clearLoginFailures(ip) {
  loginAttempts.delete(ip);
}

async function addAudit(action, actor, target, meta = '') {
  store.audit.unshift({
    id: makeId(),
    action,
    actor: actor ? actor.username : 'system',
    target: target ? target.username : '',
    meta,
    createdAt: nowIso(),
  });
  store.audit = store.audit.slice(0, 100);
  await queueSave();
}

async function createSession(user, req, kind = 'web') {
  const token = randomToken();
  const createdAt = Date.now();
  store.sessions.push({
    id: makeId(),
    tokenHash: hashToken(token),
    userId: user.id,
    kind,
    createdAt: new Date(createdAt).toISOString(),
    lastSeenAt: new Date(createdAt).toISOString(),
    expiresAt: new Date(createdAt + SESSION_TTL_MS).toISOString(),
    ip: getIp(req),
    userAgent: String(req.headers['user-agent'] || '').slice(0, 240),
  });
  user.lastLoginAt = nowIso();
  await queueSave();
  return token;
}

function activeAuth(req, res, next) {
  const auth = authenticate(req);
  if (!auth) return sendError(res, 401, 'INVALID_LOGIN', languageFrom(req));
  if (auth.user.role !== 'admin' && !hasAccess(auth.user)) {
    return sendError(res, 403, 'SUBSCRIPTION_EXPIRED', languageFrom(req));
  }
  req.auth = auth;
  return next();
}

function adminOnly(req, res, next) {
  const auth = authenticate(req);
  if (!auth) return sendError(res, 401, 'ADMIN_REQUIRED', languageFrom(req));
  if (auth.user.role !== 'admin' || !hasAccess(auth.user)) return sendError(res, 403, 'ADMIN_REQUIRED', languageFrom(req));
  req.auth = auth;
  return next();
}

function normalizeUsername(value) {
  return String(value || '').trim().replace(/\s+/g, ' ');
}

function validateUsername(value) {
  return /^[a-zA-Z0-9_.-]{3,40}$/.test(value);
}

function parseExpiry(body) {
  if (body.expiresAt) {
    const raw = String(body.expiresAt).trim();
    const date = /^\d{4}-\d{2}-\d{2}$/.test(raw) ? new Date(`${raw}T23:59:59.999Z`) : new Date(raw);
    if (!Number.isNaN(date.getTime())) return date.toISOString();
  }
  const days = Number(body.durationDays);
  if (Number.isFinite(days) && days > 0) {
    return new Date(Date.now() + clamp(Math.floor(days), 1, 3650) * 86400000).toISOString();
  }
  return new Date(Date.now() + 30 * 86400000).toISOString();
}

function cleanupSessionsForUser(userId) {
  store.sessions = store.sessions.filter((session) => session.userId !== userId);
}

function adminOverview() {
  cleanupExpiredRecords();
  const users = store.users.map(publicUser);
  const nonAdmins = users.filter((user) => user.role !== 'admin');
  const active = nonAdmins.filter((user) => user.status === 'active');
  const online = nonAdmins.filter((user) => user.online);
  const expiringSoon = nonAdmins.filter((user) => user.status === 'active' && user.remainingDays !== null && user.remainingDays <= 7);
  return {
    stats: {
      totalUsers: nonAdmins.length,
      activeUsers: active.length,
      onlineUsers: online.length,
      expiringSoon: expiringSoon.length,
    },
    users: users.sort((a, b) => {
      if (a.role !== b.role) return a.role === 'admin' ? -1 : 1;
      return a.username.localeCompare(b.username);
    }),
    audit: store.audit.slice(0, 20),
    settings: store.settings,
  };
}

app.disable('x-powered-by');
app.set('trust proxy', 1);
app.use(express.json({ limit: '32kb' }));
app.use(express.urlencoded({ extended: false, limit: '16kb' }));

app.get('/api/health', (req, res) => res.json({ ok: true, service: 'nexus-launcher', time: nowIso() }));

app.get('/api/config', (req, res) => {
  res.json({
    ok: true,
    productName: store.settings.productName,
    launchConfigured: Boolean(store.settings.launchUrl),
    supportedLanguages: ['en', 'tr', 'fa'],
  });
});

app.get('/api/auth/me', (req, res) => {
  const auth = authenticate(req);
  if (!auth) return res.status(401).json({ ok: false, code: 'NOT_AUTHENTICATED' });
  if (auth.user.role !== 'admin' && !hasAccess(auth.user)) {
    res.setHeader('Set-Cookie', clearCookieHeader());
    return sendError(res, 403, 'ACCOUNT_REQUIRED', languageFrom(req));
  }
  return res.json({ ok: true, user: publicUser(auth.user), launchConfigured: Boolean(store.settings.launchUrl) });
});

async function handleLogin(req, res, kind, includeToken) {
  const language = languageFrom(req);
  const ip = getIp(req);
  if (loginRateLimited(ip)) return sendError(res, 429, 'LOGIN_RATE_LIMITED', language);

  const username = normalizeUsername(req.body.username || req.body.identity);
  const password = String(req.body.password || '');
  const user = getUserByUsername(username);

  if (!user || !verifyPassword(password, user.passwordHash)) {
    noteLoginFailure(ip);
    return sendError(res, 401, 'INVALID_LOGIN', language);
  }
  if (!hasAccess(user)) {
    noteLoginFailure(ip);
    return sendError(res, 403, 'ACCOUNT_REQUIRED', language);
  }

  clearLoginFailures(ip);
  const token = await createSession(user, req, kind);
  res.setHeader('Set-Cookie', cookieHeader(token));
  await addAudit('login', user, user, kind);
  return res.json({
    ok: true,
    user: publicUser(user),
    ...(includeToken ? { sessionToken: token } : {}),
    launchConfigured: Boolean(store.settings.launchUrl),
  });
}

app.post('/api/auth/login', (req, res) => handleLogin(req, res, 'web', false));
app.post('/api/launcher/login', (req, res) => handleLogin(req, res, 'launcher', true));

app.post('/api/auth/logout', activeAuth, async (req, res) => {
  store.sessions = store.sessions.filter((session) => session.tokenHash !== req.auth.tokenHash);
  await queueSave();
  res.setHeader('Set-Cookie', clearCookieHeader());
  await addAudit('logout', req.auth.user, req.auth.user);
  res.json({ ok: true });
});

app.get('/api/launcher/status', activeAuth, (req, res) => {
  res.json({
    ok: true,
    authorized: true,
    user: publicUser(req.auth.user),
    launchConfigured: Boolean(store.settings.launchUrl),
  });
});

app.post('/api/launcher/heartbeat', activeAuth, (req, res) => {
  res.json({ ok: true, user: publicUser(req.auth.user), serverTime: nowIso() });
});

app.post('/api/launcher/authorize', activeAuth, async (req, res) => {
  const ticket = randomToken(24);
  store.launchTickets.push({
    tokenHash: hashToken(ticket),
    userId: req.auth.user.id,
    createdAt: nowIso(),
    expiresAt: new Date(Date.now() + LAUNCH_TICKET_TTL_MS).toISOString(),
    used: false,
  });
  await queueSave();
  await addAudit('launch_authorized', req.auth.user, req.auth.user);
  res.json({
    ok: true,
    authorized: true,
    launchToken: ticket,
    launchUrl: store.settings.launchUrl || null,
    expiresAt: req.auth.user.expiresAt,
  });
});

app.post('/api/launcher/consume', async (req, res) => {
  const token = String(req.body.launchToken || '');
  const ticket = store.launchTickets.find((item) => item.tokenHash === hashToken(token) && !item.used);
  if (!ticket || new Date(ticket.expiresAt).getTime() <= Date.now()) {
    return sendError(res, 401, 'INVALID_LOGIN', languageFrom(req));
  }
  const user = getUserById(ticket.userId);
  if (!user || !hasAccess(user)) return sendError(res, 403, 'SUBSCRIPTION_EXPIRED', languageFrom(req));
  ticket.used = true;
  await queueSave();
  res.json({ ok: true, user: publicUser(user), launchUrl: store.settings.launchUrl || null });
});

app.get('/api/admin/overview', adminOnly, (req, res) => res.json({ ok: true, ...adminOverview() }));

app.post('/api/admin/users', adminOnly, async (req, res) => {
  const username = normalizeUsername(req.body.username);
  const password = String(req.body.password || '');
  const displayName = normalizeUsername(req.body.displayName) || username;
  const notes = String(req.body.notes || '').trim().slice(0, 500);
  if (!validateUsername(username) || password.length < 8 || password.length > 200) {
    return sendError(res, 400, 'VALIDATION_ERROR', languageFrom(req), 'Username must be 3-40 characters and password must be 8-200 characters.');
  }
  if (getUserByUsername(username)) {
    return res.status(409).json({ ok: false, code: 'USERNAME_EXISTS', message: 'That username already exists.' });
  }
  const user = {
    id: makeId(),
    username,
    usernameKey: username.toLowerCase(),
    displayName,
    role: 'user',
    passwordHash: hashPassword(password),
    expiresAt: parseExpiry(req.body),
    disabled: false,
    notes,
    createdAt: nowIso(),
    lastLoginAt: null,
  };
  store.users.push(user);
  await queueSave();
  await addAudit('user_created', req.auth.user, user, `expires ${user.expiresAt}`);
  res.status(201).json({ ok: true, user: publicUser(user) });
});

app.post('/api/admin/users/:id/extend', adminOnly, async (req, res) => {
  const user = getUserById(req.params.id);
  const days = Number(req.body.days);
  if (!user || user.role === 'admin' || !Number.isFinite(days) || days < 1 || days > 3650) {
    return sendError(res, 400, 'VALIDATION_ERROR', languageFrom(req));
  }
  const base = Math.max(Date.now(), user.expiresAt ? new Date(user.expiresAt).getTime() : Date.now());
  user.expiresAt = new Date(base + Math.floor(days) * 86400000).toISOString();
  user.disabled = false;
  await queueSave();
  await addAudit('subscription_extended', req.auth.user, user, `${Math.floor(days)} days`);
  res.json({ ok: true, user: publicUser(user) });
});

app.post('/api/admin/users/:id/toggle', adminOnly, async (req, res) => {
  const user = getUserById(req.params.id);
  if (!user || user.role === 'admin') return sendError(res, 400, 'VALIDATION_ERROR', languageFrom(req));
  user.disabled = !user.disabled;
  if (user.disabled) cleanupSessionsForUser(user.id);
  await queueSave();
  await addAudit(user.disabled ? 'user_disabled' : 'user_enabled', req.auth.user, user);
  res.json({ ok: true, user: publicUser(user) });
});

app.post('/api/admin/users/:id/reset-password', adminOnly, async (req, res) => {
  const user = getUserById(req.params.id);
  const password = String(req.body.password || '');
  if (!user || user.role === 'admin' || password.length < 8 || password.length > 200) {
    return sendError(res, 400, 'VALIDATION_ERROR', languageFrom(req));
  }
  user.passwordHash = hashPassword(password);
  cleanupSessionsForUser(user.id);
  await queueSave();
  await addAudit('password_reset', req.auth.user, user);
  res.json({ ok: true, user: publicUser(user) });
});

app.delete('/api/admin/users/:id', adminOnly, async (req, res) => {
  const user = getUserById(req.params.id);
  if (!user || user.role === 'admin') return sendError(res, 400, 'VALIDATION_ERROR', languageFrom(req));
  store.users = store.users.filter((item) => item.id !== user.id);
  cleanupSessionsForUser(user.id);
  await queueSave();
  await addAudit('user_deleted', req.auth.user, user);
  res.json({ ok: true });
});

app.patch('/api/admin/settings', adminOnly, async (req, res) => {
  if (typeof req.body.productName === 'string' && req.body.productName.trim()) {
    store.settings.productName = req.body.productName.trim().slice(0, 80);
  }
  if (typeof req.body.launchUrl === 'string') {
    const value = req.body.launchUrl.trim();
    if (value && !/^https?:\/\//i.test(value)) {
      return sendError(res, 400, 'VALIDATION_ERROR', languageFrom(req), 'Launch URL must start with http:// or https://.');
    }
    store.settings.launchUrl = value;
  }
  await queueSave();
  await addAudit('settings_updated', req.auth.user, req.auth.user);
  res.json({ ok: true, settings: store.settings });
});

app.use('/api', (req, res) => res.status(404).json({ ok: false, code: 'NOT_FOUND' }));
app.use(express.static(path.join(ROOT, 'public'), { maxAge: process.env.NODE_ENV === 'production' ? '1h' : 0 }));
app.get('*', (req, res) => res.sendFile(path.join(ROOT, 'public', 'index.html')));

(async () => {
  try {
    await loadStore();
    app.listen(PORT, HOST, () => {
      console.log(`Nexus Launcher listening on http://${HOST}:${PORT}`);
      console.log(`Data file: ${DATA_FILE}`);
    });
  } catch (error) {
    console.error('Unable to start launcher:', error);
    process.exitCode = 1;
  }
})();
