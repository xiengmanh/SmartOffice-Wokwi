#!/usr/bin/env node
// In trạng thái kết nối ĐÃ KIỂM CHỨNG của mọi thiết bị qua Backend API (Admin, chỉ đọc).
// Dùng: node tools/presence.cjs
'use strict';
const fs = require('fs');
const path = require('path');
const API = process.env.API || 'http://127.0.0.1:3000';
const cred = Object.fromEntries(fs.readFileSync(path.resolve(__dirname, '../../smart-office-env/CREDENTIALS.local.txt'), 'utf8')
  .split(/\r?\n/).filter(l => l.includes('=') && !l.startsWith('#')).map(l => [l.slice(0, l.indexOf('=')), l.slice(l.indexOf('=') + 1)]));
(async () => {
  const login = await (await fetch(API + '/auth/login', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ email: cred.ADMIN_EMAIL, password: cred.ADMIN_PASSWORD }) })).json();
  const list = await (await fetch(API + '/devices', { headers: { Authorization: `Bearer ${login.access_token}` } })).json();
  for (const d of list) console.log([d.deviceCode.padEnd(20), String(d.connectivity).padEnd(8), `online=${d.online}`.padEnd(12), `reported=${d.reportedState}`.padEnd(13), `lastSeen=${d.lastSeenAt || '-'}`].join(' '));
})().catch(e => { console.error(e.message); process.exit(1); });
