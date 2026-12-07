# Báo cáo kiểm thử Wokwi ESP32

Môi trường: ESP32 **mô phỏng** trong Wokwi for VS Code (Community License) ↔ Mosquitto cục bộ (xác thực + ACL) ↔ Backend cục bộ ↔ PostgreSQL ↔ Smart Office (Expo Web) / mô hình 3D (Chrome). Không dùng mô phỏng MQTT cũ cho thiết bị Wokwi (bị ACL cấm và tự loại trừ). Chưa thử trên ESP32 vật lý → mọi kết quả dưới đây là **Wokwi**, không phải phần cứng thật.

## Đợt 2 — 05/12/2026 (sơ đồ mới: 4 LED màu, DHT22, OLED)

Cách thực hiện: mở project trong VS Code, chạy "Wokwi: Start Simulator"; lệnh gửi qua Backend API bằng tài khoản Admin (cùng đường Mobile dùng, có RBAC) bằng `tools/control.cjs`; Serial đọc/ghi qua RFC2217 (`wokwi.toml: rfc2217ServerPort = 4000`, chỉ 127.0.0.1) bằng `tools/serial-console.cjs`; MQTT ghi bằng tài khoản chỉ đọc `monitor`. Minh chứng trong `artifacts/wokwi-integration/v2/`.

| # | Hạng mục | Kết quả | Bằng chứng |
|---|---|---|---|
| 1 | Nạp sơ đồ mới; 5 kết nối MQTT `esp32-<CODE>` (user `esp32-wokwi-01`) | **PASS** | broker log; `01-all-off.png` |
| 2 | LED vàng GPIO23 (đèn) bật/tắt | **PASS** | `02-light-on.png`, `09-light-off-others-on.png` |
| 3 | LED xanh dương GPIO26 (điều hòa) bật/tắt + nhiệt độ cài đặt 22 → 18 → về 26 | **PASS** | `03-ac-on-22.png`, `04-ac-18.png`, `10-ac-off.png` |
| 4 | LED xanh lá GPIO27 PWM (quạt) Thấp/Trung bình/Cao — độ sáng khác nhau | **PASS** | `05-fan-low.png`, `06-fan-medium.png`, `07-fan-high.png` |
| 5 | LED đỏ GPIO25 (máy chiếu) bật/tắt | **PASS** | `08-projector-on-all-on.png`, `12-projector-off-all-off.png` |
| 6 | Bốn thiết bị độc lập (tắt đèn khi 3 thiết bị khác vẫn bật) | **PASS** | `09-light-off-others-on.png` |
| 7 | Chuỗi 11 lệnh: tất cả `CONFIRMED`, ~0,35 s/lệnh, `reportedSettings` khớp | **PASS** | `control-sequence.jsonl` |
| 8 | OLED (I2C GPIO21/22) hiển thị trạng thái 4 thiết bị, nhiệt độ cài đặt, mức quạt, nhiệt độ/độ ẩm phòng, số kết nối MQTT | **PASS** | các ảnh trên (vd. `09`: "DEN TAT · DIEU HOA BAT 18C · QUAT BAT CAO · MAY CHIEU BAT") |
| 9 | DHT22 (GPIO4) gửi telemetry 5 s/lần; đổi trong Wokwi 28.5°C/62% → **33.0°C/43%** | **PASS** | `20-dht22-sliders-33C-43pct.png`, `mqtt-monitor.log` |
| 10 | Đối chiếu DHT22: MQTT → PostgreSQL (`devices.last_telemetry` cập nhật ngay; `sensor_readings` 1 dòng/phút: 28.50/62.00 → 33.00/43.00) → API `GET /environment` → Mobile (Admin Dashboard: "Phòng Studio: 33 độ C, độ ẩm 43%") → mô hình 3D (33.0 °C / 43 %) | **PASS** | `30-3d-studio-dht22-33C-ac-18C.jpg` |
| 11 | Bật điều hòa 18°C không làm đổi số đo DHT22 (vẫn 33°C); app tách "nhiệt độ đo" và "nhiệt độ cài đặt" | **PASS** | `30-3d-...jpg` |
| 12 | Dữ liệu cũ: dừng Wokwi → sau >30 s API trả `stale: true`, mô hình 3D hiện "Dữ liệu cũ 16:40"; không tự sinh số | **PASS** | `31-3d-wokwi-stopped-stale-offline.jpg` |
| 13 | Wokwi dừng → lệnh `TIMEOUT` sau ~15 s, không có xác nhận giả | **PASS** | `PROJECTOR-WOKWI-01` cmd `96cad754…` = TIMEOUT |
| 14 | Wokwi dừng → thiết bị chuyển Offline (broker hết keepalive, ≤ 90 s), nút điều khiển bị khóa | **PASS** | broker log `exceeded timeout`; `31-…jpg` |
| 15 | GPIO lệch trạng thái (phím `f` giả lập chân kẹt) → ESP32 báo OFF với đúng commandId → Backend `FAILED` "Thiết bị báo trạng thái khác với lệnh."; tắt `f` → lại `CONFIRMED` | **PASS** | `serial-gpio-mismatch.log` |
| 16 | Kết nối lại MQTT (phím `d` ngắt cả 5 kết nối) → tự kết nối lại, báo trạng thái thật | **PASS** | `serial-mqtt-reconnect.log` |
| 17 | Hồi quy: Backend 74/74, Mobile unit 129/129, lint + typecheck sạch, firmware build OK (RAM 15.7%, Flash 75.2%) | **PASS** | chạy lại ngày 05/12 |
| 18 | ESP32 vật lý, Workup SDK | **NOT VERIFIED / chưa có** | xem `docs/guides/ESP32_PHYSICAL_GUIDE.md`, `docs/reports/WORKUP_SDK_READINESS.md` |

### Lỗi phát hiện và đã sửa trong đợt này
1. **Thiết bị chập chờn offline khi Wokwi chạy chậm**: broker ngắt `exceeded timeout` khi tốc độ mô phỏng tụt ~33% (keepalive 15 s → hạn 22,5 s thời gian thật). Sửa: keepalive 60 s (`src/main.cpp`). Đánh đổi: khi Wokwi bị dừng mà gateway không đóng socket, offline được phát hiện trong ≤ 90 s (trước đây ~22 s). Ngắt socket đột ngột vẫn báo offline ngay nhờ Last Will.
2. **Log Serial lệch bậc thang trong terminal Wokwi** (`printf` chỉ có `\n`): đổi thành `\r\n`.
3. **Dây OLED đè lên màn hình**: đổi đường dây trong `diagram.json` để đi vòng bên trái.
4. Thêm `rfc2217ServerPort = 4000` (chỉ localhost) và công cụ `tools/serial-console.cjs`, `tools/control.cjs` để kiểm thử lặp lại được.

Ghi chú: DHT22 giữ giá trị thanh trượt khi bấm Start lại trong cùng phiên VS Code; khi mở lại project, giá trị trở về mặc định trong `diagram.json` (28.5°C / 62%).

## Đợt 1 — 30/11/2026

| # | Hạng mục | Kết quả | Bằng chứng |
|---|---|---|---|
| 1 | License, Wi-Fi Wokwi-GUEST, MQTT tới broker cục bộ qua `host.wokwi.internal` | **PASS** | broker log |
| 2 | Đèn (một LED, bản đầu): Bật/Tắt từ Web, ack đúng `commandId`, DB `CONFIRMED` | **PASS** | `artifacts/wokwi-integration/wokwi-led-on.png`, `wokwi-led-off.png`, `mqtt-monitor.log`, `postgres-result.txt` |
| 3 | Wokwi chưa chạy → lệnh `TIMEOUT`, app "Chưa xác định kết quả" | **PASS** | |
| 4 | Bốn thiết bị từ mô hình 3D và từ app (Admin) | **PASS** | `SmartOffice-Mobile/artifacts/visualization/`, `artifacts/multidevice/` |
| 5 | Employee không có lịch hiệu lực ở Phòng Studio → Backend 403 | **PASS** | `multidevice-app.spec.js` |
| 6 | Payload không hợp lệ gửi vào chủ đề lệnh → ESP32 bỏ qua, không ack | **PASS** | |
| 7 | ESP32 publish trạng thái thiết bị khác → ACL chặn | **PASS** | |
| 8 | Mô phỏng MQTT cũ không trả lời thay thiết bị Wokwi | **PASS** | |
