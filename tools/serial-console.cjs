#!/usr/bin/env node
// Đọc/ghi Serial của ESP32 trong Wokwi qua RFC2217 (wokwi.toml: rfc2217ServerPort = 4000), chỉ 127.0.0.1.
// Dùng: node tools/serial-console.cjs [phím gửi, vd "s" hoặc "f"] [thời gian nghe ms, mặc định 4000] [file log tuỳ chọn]
// Ví dụ: node tools/serial-console.cjs s 3000
'use strict';
const net = require('node:net');
const fs = require('node:fs');

const [keys = '', durationArg = '4000', logFile] = process.argv.slice(2);
const duration = Number(durationArg) || 4000;
const IAC = 255;

function stripTelnet(buf) {
  // Bỏ các chuỗi điều khiển Telnet/RFC2217 (IAC ...), giữ nguyên dữ liệu Serial.
  const out = [];
  for (let i = 0; i < buf.length; i++) {
    const b = buf[i];
    if (b !== IAC) { out.push(b); continue; }
    const cmd = buf[i + 1];
    if (cmd === IAC) { out.push(IAC); i += 1; continue; }
    if (cmd === 250) { // SB ... IAC SE
      let j = i + 2;
      while (j < buf.length - 1 && !(buf[j] === IAC && buf[j + 1] === 240)) j++;
      i = j + 1; continue;
    }
    i += 2; // DO/DONT/WILL/WONT + option
  }
  return Buffer.from(out).toString('utf8');
}

const sock = net.connect({ host: '127.0.0.1', port: Number(process.env.WOKWI_SERIAL_PORT || 4000) }, () => {
  if (keys) setTimeout(() => sock.write(keys), 300);
  setTimeout(() => sock.end(), duration);
});
let text = '';
sock.on('data', (d) => { const t = stripTelnet(d); text += t; process.stdout.write(t); });
sock.on('error', (e) => { console.error('Không kết nối được Serial Wokwi (Wokwi đang chạy? rfc2217ServerPort?):', e.message); process.exit(1); });
sock.on('close', () => { if (logFile) fs.appendFileSync(logFile, text); });
