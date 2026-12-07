# Bàn giao firmware ESP32 Smart Office cho Đức Tài (IoT/ESP32)

> Ngày 05/12/2026. Firmware này **chỉ đã chạy trên Wokwi** (ESP32 mô phỏng), chưa chạy trên bo thật. Hợp đồng MQTT là **đề xuất** của nhóm Mobile/Backend, cần bạn xem và chốt. Không có Workup SDK trong firmware (xem [WORKUP_SDK_READINESS.md](../reports/WORKUP_SDK_READINESS.md)).

## 1. Cấu trúc thư mục `SmartOffice-Wokwi`

| Đường dẫn | Nội dung |
|---|---|
| `src/main.cpp` | Toàn bộ firmware (Arduino): 4 thiết bị, DHT22, OLED, MQTT |
| `include/secrets.example.h` | Mẫu cấu hình Wi-Fi/MQTT. Sao chép thành `include/secrets.h` (đã gitignore, **không** chia sẻ) |
| `platformio.ini` | Board `esp32dev`, framework Arduino, thư viện: 256dpi/MQTT, ArduinoJson 7, Adafruit DHT, SSD1306, GFX |
| `diagram.json`, `wokwi.toml` | Sơ đồ mạch Wokwi và cấu hình mô phỏng (`rfc2217ServerPort = 4000` để mở Serial qua TCP) |
| `tools/*.cjs` | Công cụ kiểm thử Node.js (mục 5) |
| `docs/guides/ESP32_PHYSICAL_GUIDE.md` | Sơ đồ chân, linh kiện, nạp bo thật, chuyển LED sang thiết bị thật, checklist |
| `README.md`, `docs/reports/WOKWI_*.md`, `docs/guides/WOKWI_DEMO_SCRIPT.md`, `artifacts/` | Hướng dẫn chạy Wokwi, báo cáo, kịch bản demo, minh chứng |

Build: `python -m platformio run` (đầu ra `.pio/build/esp32dev/firmware.bin`, Wokwi tự nạp lại khi file đổi). Nạp bo thật: `python -m platformio run -t upload`, Serial 115200.

## 2. Hợp đồng lệnh và xác nhận (đang chạy)

Mỗi thiết bị dùng **một kết nối MQTT riêng** (clientId `esp32-<CODE>`), nên Last Will báo offline được cho từng thiết bị. Tất cả publish/subscribe dùng QoS 1.

| Hướng | Chủ đề | Payload |
|---|---|---|
| Backend → ESP32 | `office/devices/<CODE>/control` | `{"status":"ON","desiredState":"ON","commandId":"<uuid>","issuedAt":"...","temperature":24}` (AC) hoặc `"speed":"LOW\|MEDIUM\|HIGH"` (FAN) |
| ESP32 → Backend | `office/devices/<CODE>/state` | `{"state":"ON","commandId":"<uuid>","online":true,"timestamp":"...","temperature":24}` hoặc `"speed":"HIGH"` |
| ESP32 → Backend | `office/devices/<CODE>/availability` | `online` (retained, nhắc lại mỗi 30 s); Last Will `offline` (retained) |
| ESP32 → Backend | `office/devices/SENSOR-WOKWI-01/telemetry` | `{"temperature":28.5,"humidity":62,"timestamp":"..."}` mỗi 5 s; đọc lỗi thì **không gửi** |

Quy tắc firmware (`onMessage` → `execute` trong `main.cpp`):
- **Kiểm tra trước khi thực hiện:** JSON hợp lệ, payload ≤ 512 byte; `status`/`desiredState` là ON/OFF và không mâu thuẫn; `commandId` ≤ 64 ký tự; `temperature` chỉ cho AC, kiểu số nguyên 16–30; `speed` chỉ cho FAN, thuộc LOW/MEDIUM/HIGH. Sai bất kỳ điều kiện nào thì **bỏ qua, không gửi xác nhận**, để Backend tự ghi `TIMEOUT`.
- **Xác nhận sau khi thực hiện:** ghi GPIO/PWM, chờ 10 ms, **đọc lại mức chân** (`gpio_get_level`, `ledcRead`), rồi gửi `state` theo mức đọc được kèm `commandId`. Backend chỉ ghi `CONFIRMED` khi trạng thái **và** cài đặt (nhiệt độ/tốc độ) khớp lệnh; lệch thì `FAILED`.
- **Lệnh trùng:** firmware nhớ 6 `commandId` gần nhất cho mỗi thiết bị. Khi nhận lại (QoS 1 giao lại), firmware không ghi chân lần nữa, chỉ gửi lại trạng thái thật.
- **Khi (kết nối lại) MQTT:** subscribe `control`, gửi `availability=online` và `state` hiện tại (không kèm `commandId`) để Backend đồng bộ.
- Keepalive **60 s**: broker phát hiện thiết bị im lặng sau tối đa khoảng 90 s. Đã nâng từ 15 s vì khi Wokwi chạy chậm, kết nối bị ngắt nhầm (xem `docs/guides/ESP32_PHYSICAL_GUIDE.md` mục 4).
- Nhiệt độ cài đặt của AC **không phải** nhiệt độ phòng; nhiệt độ phòng do DHT22 đo riêng.

## 3. Phím tắt Serial (115200)

| Phím | Tác dụng |
|---|---|
| `s` | In `[STATUS] <CODE> mqtt=<0/1> on=<0/1>` cho 5 kết nối |
| `d` | Ngắt mọi kết nối MQTT để thử tự kết nối lại |
| `f` | Bật/tắt giả lập **GPIO kẹt** (firmware không ghi chân, báo trạng thái thật → Backend `FAILED`). Chỉ dùng để kiểm thử |

## 4. Đã kiểm thử trên Wokwi (05/12/2026)

4 thiết bị độc lập, AC 16–30 °C, quạt 3 mức (PWM), OLED, đổi giá trị DHT22, GPIO lệch → `FAILED`, Wokwi dừng → `TIMEOUT` + offline + "dữ liệu cũ", tự kết nối lại MQTT. Chi tiết và minh chứng: [WOKWI_TEST_REPORT.md](../reports/WOKWI_TEST_REPORT.md), `artifacts/wokwi-integration/v2/`.

## 5. Công cụ (Node.js, chạy trong `SmartOffice-Wokwi`)

| Lệnh | Mục đích |
|---|---|
| `node tools/control.cjs <CODE> <ON\|OFF> [16-30\|LOW\|MEDIUM\|HIGH] [--as=employee]` | Gửi lệnh **qua Backend API** (có RBAC), chờ kết quả `CONFIRMED/FAILED/TIMEOUT`, in một dòng JSON |
| `node tools/serial-console.cjs [phím] [ms] [file-log]` | Đọc/gửi Serial của Wokwi qua RFC2217 `127.0.0.1:4000` (cần `rfc2217ServerPort` trong `wokwi.toml`, Wokwi đang chạy) |
| `node tools/mqtt-monitor.cjs [file-log]` (biến `TOPIC=office/devices/+/+`) | Theo dõi MQTT bằng tài khoản **chỉ đọc** `monitor` |
| `node tools/register-device.cjs` | Đăng ký các mã thiết bị Wokwi qua API Admin, idempotent (mã đã có thì bỏ qua) |

Các công cụ đọc tài khoản từ file cục bộ `smart-office-env/CREDENTIALS.local.txt` và `smart-office-env/mqtt/MQTT_CREDENTIALS.local.txt`, không in mật khẩu.

## 6. Cần phối hợp với bạn

1. **Chốt hợp đồng MQTT** (chủ đề, payload, QoS, retained, heartbeat, ngưỡng offline) hoặc gửi bản sửa. Hiện Backend đã cài đúng theo bảng ở mục 2.
2. **Sơ đồ chân thật và loại tải** (relay active-low? IR? RS-232?) để sửa `applyOutput()`/`isOn()` và chọn cách phản hồi trạng thái thật (cảm biến dòng, tiếp điểm phụ…).
3. **Mã thiết bị** cho bo thật (ví dụ `LIGHT-STUDIO-01`…) và phòng gán. Mã phải khớp cột `device_code` trong Backend; đăng ký qua API Admin, không sửa DB tay.
4. **Tài khoản MQTT + ACL riêng cho mỗi bo**: tạo bằng `mosquitto_passwd` và thêm khối ACL trong `smart-office-env/mqtt/acl`, sau đó `docker kill -s HUP smart_office_mqtt`. Mật khẩu chỉ trao đổi riêng, không đưa vào chat nhóm công khai hay Git.
5. **Mạng thử nghiệm:** broker đang chỉ mở `127.0.0.1`. Cần quyết định thời điểm mở cổng trong LAN riêng theo `docs/guides/ESP32_PHYSICAL_GUIDE.md` mục 4 (giữ xác thực + ACL, không mở ra Internet).
6. **An toàn:** phần 220 V chỉ do người có chuyên môn đấu nối; trong đồ án ưu tiên LED/tải DC điện áp thấp.
7. Nếu nhóm dùng **Workup SDK** trên bo: cần Lê Nho Tuấn cung cấp tài liệu trước (xem [WORKUP_SDK_READINESS.md](../reports/WORKUP_SDK_READINESS.md)).
