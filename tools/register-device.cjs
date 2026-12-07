// Đăng ký các thiết bị Wokwi qua API Admin hợp lệ (POST /devices). Idempotent: mã đã có thì bỏ qua, không ghi đè/xóa thiết bị khác.
// Dùng: node tools/register-device.cjs   (đọc tài khoản Admin từ smart-office-env/CREDENTIALS.local.txt; không in mật khẩu)
const fs = require('fs');
const path = require('path');
const API = process.env.API || 'http://127.0.0.1:3000';
const ROOM = process.env.WOKWI_ROOM || 'Phòng Studio';
const DEVICES = [
  { deviceCode: 'LIGHT-WOKWI-01', name: 'Đèn ESP32 Wokwi', type: 'LIGHT' },
  { deviceCode: 'AC-WOKWI-01', name: 'Điều hòa ESP32 Wokwi', type: 'AC' },
  { deviceCode: 'FAN-WOKWI-01', name: 'Quạt ESP32 Wokwi', type: 'FAN' },
  { deviceCode: 'PROJECTOR-WOKWI-01', name: 'Máy chiếu ESP32 Wokwi', type: 'PROJECTOR' },
  { deviceCode: 'SENSOR-WOKWI-01', name: 'Cảm biến DHT22 Wokwi', type: 'SENSOR' },
];
const cred = Object.fromEntries(fs.readFileSync(path.resolve(__dirname, '../../smart-office-env/CREDENTIALS.local.txt'), 'utf8')
  .split(/\r?\n/).filter(l => l.includes('=') && !l.startsWith('#')).map(l => [l.slice(0, l.indexOf('=')), l.slice(l.indexOf('=') + 1)]));
async function call(method, route, body, token) {
  const r = await fetch(API + route, { method, headers: { 'Content-Type': 'application/json', ...(token ? { Authorization: `Bearer ${token}` } : {}) }, ...(body ? { body: JSON.stringify(body) } : {}) });
  const t = await r.text(); let d; try { d = JSON.parse(t); } catch { d = t; }
  if (!r.ok) throw new Error(`${method} ${route} -> ${r.status} ${JSON.stringify(d).slice(0, 200)}`);
  return d;
}
(async () => {
  const { access_token: token } = await call('POST', '/auth/login', { email: cred.ADMIN_EMAIL, password: cred.ADMIN_PASSWORD });
  const before = await call('GET', '/devices', null, token);
  const room = (await call('GET', '/rooms', null, token)).find(r => r.name === ROOM);
  if (!room) throw new Error(`Không thấy phòng "${ROOM}"`);
  for (const spec of DEVICES) {
    const existing = before.find(d => d.deviceCode === spec.deviceCode);
    if (existing) { console.log(`= ${spec.deviceCode} đã có (id ${existing.id}); không tạo lại.`); continue; }
    const created = await call('POST', '/devices', { ...spec, roomId: room.id }, token);
    console.log(`+ ${created.deviceCode} id=${created.id} "${created.name}" (${created.type}) → "${room.name}"`);
  }
  const after = await call('GET', '/devices', null, token);
  console.log(`Số thiết bị: trước ${before.length}, sau ${after.length}.`);
})().catch(e => { console.error('LỖI', e.message); process.exit(1); });
