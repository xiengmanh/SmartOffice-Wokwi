// Theo dõi MQTT của thiết bị Wokwi bằng tài khoản CHỈ ĐỌC "monitor" (ACL: read office/#). Không publish gì.
// Dùng: node tools/mqtt-monitor.cjs [file-log]    — in và ghi từng tin: thời điểm, chủ đề, payload (không chứa credential).
const fs = require('fs');
const path = require('path');
const mqtt = require(path.resolve(__dirname, '../../smart-office-backend/node_modules/mqtt'));
const creds = Object.fromEntries(fs.readFileSync(path.resolve(__dirname, '../../smart-office-env/mqtt/MQTT_CREDENTIALS.local.txt'), 'utf8')
  .split(/\r?\n/).filter(l => l && !l.startsWith('#')).map(l => [l.slice(0, l.indexOf('=')), l.slice(l.indexOf('=') + 1)]));
const out = process.argv[2];
const filter = process.env.TOPIC || 'office/devices/LIGHT-WOKWI-01/#';
const client = mqtt.connect(process.env.MQTT_URL || 'mqtt://127.0.0.1:1883', { username: 'monitor', password: creds.monitor, reconnectPeriod: 2000 });
const log = line => { console.log(line); if (out) fs.appendFileSync(out, line + '\n'); };
client.on('connect', () => { log(`${new Date().toISOString()} [monitor] subscribed ${filter}`); client.subscribe(filter, { qos: 1 }); });
client.on('error', e => log(`${new Date().toISOString()} [monitor] error ${e.message}`));
client.on('message', (topic, payload, packet) => log(`${new Date().toISOString()} ${topic}${packet.retain ? ' (retained)' : ''} ${payload.toString()}`));
