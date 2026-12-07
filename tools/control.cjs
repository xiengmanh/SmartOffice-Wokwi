#!/usr/bin/env node
// Gửi lệnh điều khiển qua Backend API (đúng đường Mobile dùng, có RBAC) và chờ kết quả cuối của lệnh.
// Dùng: node tools/control.cjs <DEVICE_CODE> <ON|OFF> [nhiệt độ 16-30 | LOW|MEDIUM|HIGH] [--as=employee]
// Ví dụ: node tools/control.cjs AC-WOKWI-01 ON 22
// Tài khoản đọc từ smart-office-env/CREDENTIALS.local.txt (không in mật khẩu). In một dòng JSON kết quả.
'use strict';
const fs = require('fs');
const path = require('path');
const API = process.env.API || 'http://127.0.0.1:3000';
const args = process.argv.slice(2);
const as = (args.find(a => a.startsWith('--as=')) || '--as=admin').slice(5).toUpperCase();
const [code, status, extra] = args.filter(a => !a.startsWith('--'));
if (!code || !['ON', 'OFF'].includes(String(status).toUpperCase())) { console.error('Dùng: node tools/control.cjs <CODE> <ON|OFF> [temp|speed]'); process.exit(2); }
const cred = Object.fromEntries(fs.readFileSync(path.resolve(__dirname, '../../smart-office-env/CREDENTIALS.local.txt'), 'utf8')
  .split(/\r?\n/).filter(l => l.includes('=') && !l.startsWith('#')).map(l => [l.slice(0, l.indexOf('=')), l.slice(l.indexOf('=') + 1)]));
async function call(method, route, body, token) {
  const r = await fetch(API + route, { method, headers: { 'Content-Type': 'application/json', ...(token ? { Authorization: `Bearer ${token}` } : {}) }, ...(body ? { body: JSON.stringify(body) } : {}) });
  const t = await r.text(); let d; try { d = JSON.parse(t); } catch { d = t; }
  return { ok: r.ok, status: r.status, data: d };
}
(async () => {
  const login = await call('POST', '/auth/login', { email: cred[`${as}_EMAIL`], password: cred[`${as}_PASSWORD`] });
  if (!login.ok) throw new Error('Đăng nhập thất bại: ' + login.status);
  const token = login.data.access_token;
  const dev = (await call('GET', '/devices', null, token)).data.find(d => d.deviceCode === code);
  if (!dev) throw new Error('Không thấy thiết bị ' + code);
  const body = { status: status.toUpperCase() };
  if (extra !== undefined) { if (/^\d+$/.test(extra)) body.temperature = Number(extra); else body.speed = extra.toUpperCase(); }
  const t0 = Date.now();
  const res = await call('PATCH', `/devices/${dev.id}/control`, body, token);
  if (!res.ok) { console.log(JSON.stringify({ code, as, request: body, http: res.status, error: res.data })); return; }
  const id = res.data.command.commandId;
  let cmd = res.data.command;
  while (cmd.status === 'PENDING' && Date.now() - t0 < 20000) {
    await new Promise(r => setTimeout(r, 300));
    cmd = (await call('GET', `/devices/${dev.id}/commands/${id}`, null, token)).data;
  }
  console.log(JSON.stringify({ code, as, request: body, commandId: id, result: cmd.status, reportedState: cmd.reportedState, reportedSettings: cmd.reportedSettings, error: cmd.error, ms: Date.now() - t0 }));
})().catch(e => { console.error(e.message); process.exit(1); });
