# Báo cáo tích hợp Wokwi ESP32 · MQTT · Backend · Mobile · Mô hình 3D

Ngày: 30/11/2026. Không git add/commit/push, không EAS Build, không mua dịch vụ. Dữ liệu cũ giữ nguyên (backup trước mỗi thay đổi schema/cấu hình).

## 1. Toolchain
| Thành phần | Phiên bản |
|---|---|
| Wokwi for VS Code | 4.1.0, **Community License** (miễn phí, người dùng tự kích hoạt) |
| PlatformIO Core | 6.2.0; platform espressif32 8.0.0; arduino-esp32 (framework 4.30312.261116) |
| Thư viện | 256dpi/MQTT 2.6.0 (publish QoS 1 + Last Will), ArduinoJson 7.4.3, Adafruit DHT 1.4.7, Unified Sensor 1.1.15, SSD1306 2.5.18, GFX 1.13.0, BusIO 1.17.4 |
| Firmware | RAM 15,7%, Flash 75,2% |
| Broker | eclipse-mosquitto 2.1.4 (Docker, 127.0.0.1:1883, bắt buộc đăng nhập + ACL) |
| Mô hình 3D | Three.js 0.187 (devDependency của Mobile), phục vụ bởi `scripts/serve-visualization.cjs` (127.0.0.1:8090) |

Đã khảo sát project MQTT/ESP32 có sẵn (`MQTT-IoT-Lab` chỉ đọc cảm biến DHT22, không có LED/nhận lệnh) — không sửa, không tái sử dụng broker công cộng của nó.

## 2. Luồng đã chạy thật
Smart Office (Web / mô hình 3D) → `PATCH /devices/:id/control` (JWT + RBAC) → Backend ghi lệnh `PENDING` → MQTT `office/devices/<CODE>/control` → **ESP32 trong Wokwi** ghi GPIO, đọc lại mức chân → `…/state` kèm `commandId` (+ cài đặt) → Backend so khớp → `CONFIRMED` / `FAILED` / `TIMEOUT` → Mobile/mô hình hiển thị theo trạng thái đã xác nhận.

## 3. Thay đổi
**Backend (bản clone cục bộ, có backup `smart-office-env/backups/backend-src-before-multidevice-*`)**
- Loại `FAN`, `PROJECTOR` (giữ `AC` sẵn có thay vì tạo `AIR_CONDITIONER`). `PATCH control` nhận `temperature` (AC, số nguyên 16–30, mặc định 26) và `speed` (FAN: LOW/MEDIUM/HIGH); gửi cho loại không hỗ trợ → 400 `SETTING_NOT_SUPPORTED`.
- Lệnh chỉ `CONFIRMED` khi thiết bị báo đúng **trạng thái và mọi cài đặt** của lệnh; sai/không báo cài đặt → `FAILED` có lý do. Idempotency so cả cài đặt.
- Cảm biến: MQTT `…/devices/<CODE>/telemetry`; API `GET /environment`, `GET /environment/rooms/:roomId?hours=`. Lưu: giá trị mới nhất (ghi đè) + lịch sử ≤1 dòng/phút/cảm biến, xóa sau 7 ngày; quá 30 giây không có số mới → `stale`. Không nội suy/giả lập.
- Migration `002_device_settings`, `003_sensor_readings` (chỉ thêm cột/bảng; có `.down.sql`); backup `pg_dump` trước mỗi lần. Số bản ghi trước/sau không đổi.
- Test: 74/74 (thêm 11). Sửa hồi quy do bật xác thực broker: test dùng tài khoản `tester` (ACL `test/#`).

**Broker (`smart-office-env/mqtt`, backup `docker-compose.yml.*.bak`)**: `allow_anonymous false`, tài khoản `backend`, `esp32-wokwi-01`, `simulator`, `tester`, `monitor` + ACL; nạp lại bằng `docker kill -s HUP smart_office_mqtt`. Rollback: bỏ dòng `volumes` của dịch vụ mqtt trong compose và `docker compose up -d mqtt` (khi đó phải bỏ `MQTT_USERNAME/PASSWORD` trong `.env` của Backend).

**Mobile**: thẻ thiết bị theo loại (icon, nhãn), điều hòa (nhiệt độ ±), quạt (3 mức), máy chiếu; Admin tạo/sửa thiết bị có chọn loại; môi trường phòng ở Dashboard Admin/Employee và Chi tiết phòng (biểu đồ cột nhẹ bằng View, không thêm thư viện native). Tôn trọng kết luận `FAILED` của Backend (không tự suy "xác nhận"). Test 129/129.

**Mô hình 3D** (`SmartOffice-Mobile/visualization/`): xem `SmartOffice-Mobile/docs/implementation/OFFICE_VISUALIZATION_REPORT.md`.

## 4. Lỗi phát hiện và đã sửa
1. Test Backend hỏng sau khi broker bắt buộc đăng nhập → tài khoản `tester` + tiền tố `test/…`.
2. Mobile coi "trạng thái khớp" là xác nhận dù Backend báo `FAILED` vì cài đặt → nay theo kết luận Backend.
3. Mô hình 3D giữ tham chiếu thiết bị cũ → hiệu ứng không đổi theo dữ liệu mới.
4. Test Mobile phụ thuộc ngày chạy (lịch mẫu DEMO trùng ngày cố định).
5. Một lỗi do chính tôi gây ra khi vá file (ký tự `$\`` trong `String.replace` chèn nhầm nội dung) — đã sửa chính xác và biên dịch lại.

## 5. Cần phối hợp
- **Đức Tài**: xác nhận chủ đề/payload, GPIO/relay cho phần cứng thật, có dùng DHT22 thật không, tần suất telemetry; thử firmware trên ESP32 thật.
- **Lê Nho Tuấn**: Workup SDK chưa có — chưa tích hợp; cần biết SDK thay MQTT trực tiếp hay chạy trong Backend.
- **Kiệt**: hợp nhất các thay đổi Backend (loại thiết bị, cài đặt, môi trường, migration 002/003) vào repo chính nếu nhóm đồng ý.
- **Đoàn Tuấn**: broker dùng chung (TLS, tài khoản theo thiết bị, ACL), chính sách lưu dữ liệu cảm biến.

## 6. Wokwi Project URL
Không có: dự án chạy cục bộ trong Wokwi for VS Code (không tạo project online, vì project online không truy cập được broker cục bộ nếu không có gateway trả phí).

## 7. Cập nhật 05/12/2026 — nghiệm thu sơ đồ mới
- Đã nạp sơ đồ mới (4 LED màu, DHT22, OLED) và nghiệm thu toàn bộ hạng mục còn NOT VERIFIED: xem [WOKWI_TEST_REPORT.md](WOKWI_TEST_REPORT.md) đợt 2 (16/16 hạng mục Wokwi PASS; phần cứng thật và Workup vẫn chưa có).
- Sửa firmware: keepalive MQTT 15 → 60 s (tránh offline giả khi Wokwi chạy chậm hơn thời gian thực); Serial `\r\n`. Sửa `diagram.json`: dây OLED không còn đè màn hình. Thêm `rfc2217ServerPort = 4000` và công cụ `tools/control.cjs`, `tools/serial-console.cjs`.
- Chuyển sang phần cứng thật: [ESP32_PHYSICAL_GUIDE.md](../guides/ESP32_PHYSICAL_GUIDE.md), [FIRMWARE_HANDOFF_DUC_TAI.md](../handoff/FIRMWARE_HANDOFF_DUC_TAI.md), [WORKUP_SDK_READINESS.md](WORKUP_SDK_READINESS.md).
