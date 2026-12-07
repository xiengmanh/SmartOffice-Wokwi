# SmartOffice-Wokwi — ESP32 (mô phỏng Wokwi) cho Phòng Studio

Một ESP32 điều khiển **4 thiết bị** của Smart Office và đo môi trường phòng:

| Thiết bị (deviceCode) | Loại | Phần cứng mô phỏng | GPIO |
|---|---|---|---|
| Đèn ESP32 Wokwi (`LIGHT-WOKWI-01`) | LIGHT | LED vàng + 220Ω | 23 |
| Điều hòa ESP32 Wokwi (`AC-WOKWI-01`) | AC (bật/tắt + nhiệt độ cài đặt 16–30°C) | LED xanh dương + 220Ω; nhiệt độ hiện trên OLED | 26 |
| Quạt ESP32 Wokwi (`FAN-WOKWI-01`) | FAN (bật/tắt + 3 mức) | LED xanh lá + 220Ω, **PWM** (độ sáng = mức) | 27 |
| Máy chiếu ESP32 Wokwi (`PROJECTOR-WOKWI-01`) | PROJECTOR | LED đỏ + 220Ω | 25 |
| Cảm biến DHT22 Wokwi (`SENSOR-WOKWI-01`) | SENSOR | DHT22 (nhiệt độ, độ ẩm), gửi mỗi 5 giây | 4 |
| Màn OLED SSD1306 128×64 (0x3C) | — | I2C, hiển thị trạng thái 4 thiết bị + số đo phòng | SDA 21, SCL 22 |

Chân đã chọn tránh chân strapping (0, 2, 5, 12, 15) và không trùng I2C. Tất cả thiết bị được gán vào **Phòng Studio** qua API Admin (`tools/register-device.cjs`).

> **Giới hạn trung thực:** LED/GPIO đổi trong Wokwi **không** chứng minh thiết bị vật lý ngoài đời hoạt động. Nhiệt độ cài đặt của điều hòa chỉ là giá trị firmware lưu; DHT22 đo nhiệt độ phòng riêng và Wokwi **không** mô phỏng việc phòng mát đi khi bật điều hòa. Chưa kiểm thử trên ESP32 thật; firmware không dùng Workup SDK (SDK chạy trong Backend từ 06/12/2026).

## Cấu trúc
```
SmartOffice-Wokwi/
├── src/main.cpp              firmware (Arduino)
├── include/secrets.example.h mẫu cấu hình (Wi-Fi, MQTT host, tài khoản thiết bị)
├── include/secrets.h         SINH TỰ ĐỘNG, chứa mật khẩu MQTT — KHÔNG chia sẻ (.gitignore)
├── diagram.json              sơ đồ mạch Wokwi
├── wokwi.toml                cấu hình Wokwi for VS Code
├── platformio.ini            toolchain + thư viện
├── tools/register-device.cjs đăng ký thiết bị qua API Admin (idempotent)
├── tools/mqtt-monitor.cjs    theo dõi MQTT bằng tài khoản chỉ đọc
├── artifacts/wokwi-integration/  minh chứng (ảnh, log)
└── docs/                     tài liệu (guides/, reports/, handoff/): xem mục Tài liệu
```

## Chạy
1. Hệ thống: `D:\Study\LTDD2\Code\SmartOffice\smart-office-env\start-system.ps1 -Metro` (Docker Desktop phải mở).
2. Biên dịch: `python -m platformio run` (lần đầu tải toolchain ~15 phút).
3. VS Code mở thư mục này → F1 → **Wokwi: Start Simulator** (cần license Community miễn phí: F1 → *Wokwi: Request a new License*). Đổi `diagram.json` thì phải **Stop rồi Start** để Wokwi nạp sơ đồ mới.
4. Serial Monitor: `[MQTT] <CODE> da ket noi` ×5, `[DHT22] -> ...telemetry` mỗi 5 giây. Phím: `s` trạng thái, `d` ngắt MQTT (thử kết nối lại), `f` giả lập GPIO kẹt (CHỈ kiểm thử).
5. Điều khiển từ Smart Office (Web/điện thoại/mô hình 3D), đăng nhập Admin hoặc Employee có lịch hiệu lực ở Phòng Studio.

## Kết nối Broker
- ESP32 tới Mosquitto trên máy này qua **gateway đóng gói trong Wokwi for VS Code**: hostname `host.wokwi.internal:1883`. Mosquitto chỉ mở `127.0.0.1` — không ra LAN/Internet.
- Bắt buộc đăng nhập. Bo mạch dùng tài khoản riêng `esp32-wokwi-01`; ACL chỉ cho **nhận lệnh** và **báo trạng thái** của đúng 4 thiết bị + gửi telemetry của cảm biến (`smart-office-env/mqtt/acl`). Mô phỏng MQTT cũ (`simulate-esp32.cjs`) bị ACL **cấm** mọi chủ đề `*-WOKWI-01` và tự loại trừ trong code.
- Mỗi thiết bị một kết nối MQTT riêng (clientId `esp32-<CODE>`) để **Last Will** báo `offline` đúng từng thiết bị.

## Hợp đồng MQTT (theo Backend cục bộ, xem `SmartOffice-Mobile/docs/architecture/IOT_MQTT_CONTRACT.md`)
| Hướng | Chủ đề | Payload |
|---|---|---|
| Backend → ESP32 | `office/devices/<CODE>/control` | `{"status":"ON","desiredState":"ON","commandId":"…","issuedAt":"…","temperature":24}` (AC) / `"speed":"HIGH"` (FAN) |
| ESP32 → Backend | `office/devices/<CODE>/state` | `{"state":"ON","commandId":"…","online":true,"timestamp":"…","temperature":24}` — gửi **sau** khi đã ghi GPIO; `state` là mức **đọc lại** từ chân |
| ESP32 → Backend | `office/devices/<CODE>/availability` | `online` (retained, mỗi 30 giây) / Last Will `offline` |
| ESP32 → Backend | `office/devices/SENSOR-WOKWI-01/telemetry` | `{"temperature":28.5,"humidity":62,"timestamp":"…"}` mỗi 5 giây; đọc lỗi → **không gửi** |

QoS 1. Lệnh trùng `commandId` (QoS 1 giao lại) không đổi GPIO lần nữa, chỉ xác nhận lại. Lệnh sai định dạng/ngoài khoảng/chủ đề lạ bị bỏ qua và ghi log, **không** xác nhận.

## Chuyển sang ESP32 thật
1. `include/secrets.h`: `WIFI_SSID/PASSWORD` thật (2,4 GHz), `WIFI_CHANNEL` → bỏ tham số kênh trong `WiFi.begin` nếu mạng khác kênh 6; `MQTT_HOST` = IP LAN của máy chạy broker.
2. Broker phải mở listener LAN **kèm xác thực + TLS nếu có thể** (hiện chỉ 127.0.0.1 — cần Đoàn Tuấn/Kiệt quyết định); không dùng broker công cộng không xác thực.
3. Nối LED/relay đúng chân ở bảng trên (relay cho tải thật cần mạch cách ly; KHÔNG nối thiết bị 220V trực tiếp vào GPIO). Quạt thật cần driver PWM/MOSFET.
4. `pio run -t upload`, mở `pio device monitor` (115200).
5. Minh chứng cần cho "điều khiển thật PASS": video thiết bị + log broker + dòng `device_commands` `CONFIRMED`.

## Công cụ kiểm thử (05/12/2026)
- `tools/control.cjs <CODE> <ON|OFF> [nhiệt độ|LOW|MEDIUM|HIGH] [--as=employee]` — gửi lệnh qua Backend API (có RBAC) và in kết quả cuối (`CONFIRMED`/`FAILED`/`TIMEOUT`).
- `tools/serial-console.cjs [phím] [ms] [file]` — đọc/ghi Serial qua RFC2217 (`wokwi.toml: rfc2217ServerPort = 4000`, chỉ 127.0.0.1). Phím: `s` trạng thái, `d` ngắt MQTT để thử kết nối lại, `f` giả lập GPIO kẹt.
- `tools/mqtt-monitor.cjs [file]` — theo dõi MQTT bằng tài khoản chỉ đọc (`TOPIC=office/devices/+/+`).
- Keepalive MQTT 60 s (offline phát hiện ≤ 90 s nếu socket không đóng; Last Will báo ngay khi socket đóng).

## Tài liệu

Cấp gốc chỉ giữ `README.md`. Báo cáo mới phải lưu trong `docs/` tương ứng.

| Thư mục | Tài liệu |
|---|---|
| `docs/guides/` | [ESP32_PHYSICAL_GUIDE.md](docs/guides/ESP32_PHYSICAL_GUIDE.md) (phần cứng thật) · [WOKWI_DEMO_SCRIPT.md](docs/guides/WOKWI_DEMO_SCRIPT.md) (kịch bản demo) |
| `docs/reports/` | [WOKWI_INTEGRATION_REPORT.md](docs/reports/WOKWI_INTEGRATION_REPORT.md) · [WOKWI_TEST_REPORT.md](docs/reports/WOKWI_TEST_REPORT.md) · [WORKUP_SDK_READINESS.md](docs/reports/WORKUP_SDK_READINESS.md) |
| `docs/handoff/` | [FIRMWARE_HANDOFF_DUC_TAI.md](docs/handoff/FIRMWARE_HANDOFF_DUC_TAI.md) (bàn giao firmware) |

Hợp đồng MQTT nằm ở Mobile: [IOT_MQTT_CONTRACT.md](../SmartOffice-Mobile/docs/architecture/IOT_MQTT_CONTRACT.md).
