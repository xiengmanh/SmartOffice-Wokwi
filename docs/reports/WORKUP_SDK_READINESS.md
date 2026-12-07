# Mức sẵn sàng tích hợp "phần cứng Working" và "thư viện Workup"

> **Cập nhật 06/12/2026:** đã nhận Workup SDK từ Lê Nho Tuấn và tích hợp vào Backend — xem [mục 5](#5-cập-nhật-06122026--đã-nhận-sdk-và-tích-hợp-vào-backend). Mục 1–4 giữ nguyên làm lịch sử.

> Ngày 05/12/2026. Tài liệu chỉ dựa trên bằng chứng có trong các thư mục `SmartOffice-Mobile`, `smart-office-backend`, `smart-office-env`, `SmartOffice-Wokwi` và tài liệu Lab 1 `SmartOffice_Lab1_Manh`. **Không có Workup SDK, tài liệu API, gói thư viện hay mã nguồn Workup nào trong các thư mục này.** Không có API Workup nào được sử dụng hoặc giả định trong code.

## 1. Những gì đã biết (có trích dẫn)

| Thông tin | Nguồn |
|---|---|
| Tên đề tài: "Xây dựng App di động quản lý văn phòng thông minh, phần cứng Working và thư viện Workup" | `SmartOffice_Lab1_Manh/00_START_HERE.md` dòng 3 |
| Phân công: N. Tuấn (Lê Nho Tuấn) phụ trách Workup Library/SDK; Tài (Đức Tài) phụ trách IoT/ESP32 | `SmartOffice_Lab1_Manh/00_START_HERE.md` dòng 4; `01_SCOPE_AND_FEATURES.md` dòng 23 |
| Workup được mô tả sơ bộ là "SDK trung gian giao tiếp API/MQTT", interface **chưa chốt** | `SmartOffice_Lab1_Manh/05_TEAM_DECISIONS.md` dòng 12 |
| Chưa rõ "Working" có phải là Wokwi hay một thuật ngữ/sản phẩm riêng; không được tự suy đoán | `SmartOffice_Lab1_Manh/05_TEAM_DECISIONS.md` dòng 40 |
| Workup SDK: **NOT VERIFIED**, phụ thuộc N. Tuấn | `SmartOffice_Lab1_Manh/06_READINESS_CHECKLIST.md` dòng 53 |
| Backend không chứa Workup (không có chuỗi "workup" trong `smart-office-backend` ngoài `node_modules`) | tìm kiếm ngày 05/12/2026; `SmartOffice-Mobile/docs/archive/BACKEND_INTEGRATION_STATUS.md` dòng 31 |
| Các câu hỏi đã gửi trước đây (vai trò SDK, giao diện, chạy trong React Native hay Node.js, Mobile đi trực tiếp hay qua Backend) **chưa có trả lời** trong repo | `SmartOffice-Mobile/docs/architecture/IOT_DEVICE_CONTROL_REQUIREMENTS.md` mục 3; `../SmartOffice-Mobile/docs/architecture/IOT_MQTT_CONTRACT.md` "Điều cần … xác nhận" mục 4 |
| Phương án dự kiến nếu SDK chạy trong Node.js: thay lớp `MqttService.publish/onMessage` của Backend, **Mobile không đổi** | `SmartOffice-Mobile/docs/implementation/BACKEND_CHANGE_REPORT.md` mục 6 |

## 2. Hệ thống hiện chạy không cần Workup

Mobile (Expo) → Backend NestJS (REST + JWT + RBAC) → Mosquitto (xác thực + ACL) → firmware ESP32 (Wokwi) → xác nhận → Backend → Mobile và mô hình 3D. Hợp đồng MQTT ở `SmartOffice-Mobile/docs/architecture/IOT_MQTT_CONTRACT.md` và `docs/handoff/FIRMWARE_HANDOFF_DUC_TAI.md` mục 2. Mobile **không** kết nối MQTT hay SDK trực tiếp.

Các điểm có thể ghép Workup sau này (chỉ là vị trí trong kiến trúc, không phải API của Workup):
- **Phía Backend:** thay hoặc bọc `MqttService` nếu Workup là thư viện Node.js giao tiếp thiết bị.
- **Phía firmware:** thay lớp `MQTTClient` trong `src/main.cpp` nếu Workup là thư viện chạy trên vi điều khiển. Phải giữ nguyên quy tắc "xác nhận sau khi thực hiện, kèm `commandId`".
- **Phần cứng Working:** nếu là bo mạch riêng, cần sơ đồ chân để ánh xạ lại bảng GPIO trong `docs/guides/ESP32_PHYSICAL_GUIDE.md`.

## 3. Cần xin Lê Nho Tuấn (danh sách cụ thể)

1. **Định nghĩa chính thức** "phần cứng Working" và "thư viện Workup": là sản phẩm có sẵn, thư viện nhóm tự viết, hay tên gọi khác của Wokwi?
2. **Gói SDK + phiên bản**: file/đường dẫn repo, cách cài (npm, PlatformIO lib, Arduino lib, pip…), changelog, giấy phép sử dụng.
3. **Nền tảng hỗ trợ**: MCU/bo mạch nào (ESP32-WROOM? ESP32-S3? bo Working riêng?), framework (Arduino, ESP-IDF, MicroPython) hoặc runtime (Node.js, React Native/Hermes, trình duyệt).
4. **API**: hàm/sự kiện cho GPIO/relay, đọc cảm biến (DHT22…), kết nối mạng, gửi lệnh/nhận trạng thái, availability, mô hình lỗi, timeout, retry; tài liệu tham chiếu hoặc file header/type definitions.
5. **Giao tiếp**: SDK có hỗ trợ **MQTT** không (phiên bản, QoS, Last Will, TLS, xác thực username/password)? Nếu không, giao thức nào (HTTP, WebSocket, cloud riêng) và có cần **bridge** sang hợp đồng `office/devices/<CODE>/...` hiện tại không?
6. **Có tự sinh `commandId`/ack** hay để ứng dụng tự quản lý? Có hỗ trợ báo trạng thái thật sau khi thực hiện không?
7. **Dự án mẫu** chạy được (kèm sơ đồ mạch) và kết quả đã kiểm thử.
8. **Phần cứng Working**: sơ đồ chân, điện áp hoạt động/nguồn cấp, dòng tối đa mỗi chân, module tích hợp sẵn (relay, IR, cảm biến), cổng nạp (USB-UART chip, driver).
9. **Công cụ nạp/cấu hình**: PlatformIO/Arduino IDE/công cụ riêng; cách cấu hình Wi-Fi và thông tin broker không ghi cứng vào mã nguồn.
10. **Hướng tích hợp mong muốn** với hệ thống hiện có: Workup nằm ở Backend, ở firmware, hay thay Broker? Có ràng buộc nào với RBAC/Backend hiện tại không?
11. **Có phụ thuộc dịch vụ cloud/trả phí** không (đồ án đang dùng hoàn toàn cục bộ, không dịch vụ trả phí).

## 4. Kết luận hiện tại

- Tích hợp Workup SDK: **NOT VERIFIED / chưa có thông tin**, không thể bắt đầu khi chưa có mục 3.2–3.5.
- Phần cứng Working: **chưa rõ là gì**. Firmware hiện viết cho ESP32 DevKit V1 và chỉ mới chạy trên Wokwi.
- Khi nhận được SDK, việc đầu tiên là kiểm tra nó có giữ được các bảo đảm hiện tại không: chỉ `CONFIRMED` sau khi thiết bị báo đúng trạng thái/cài đặt kèm `commandId`, không có xác nhận giả khi thiết bị không chạy, và mỗi bo chỉ có quyền với thiết bị của nó.

## 5. Cập nhật 06/12/2026 — Đã nhận SDK và tích hợp vào Backend

**Nguồn:** `smart-office-backend.zip` do Lê Nho Tuấn bàn giao (SHA-256 `f163712632854af18474ae30e2f308a9a6832781c3e7f80daf9e8aa91998ca6b`). Bản trích nguyên vẹn (không gồm `node_modules`, `.git`, `dist`) để đối chiếu: `<ROOT>/handoff/Workup-NhoTuan/smart-office-backend/`. ZIP gồm Backend gốc `de54948` của Kiệt (**không đổi file nào**), thêm `src/workup/` (8 file TypeScript) và `package.json` (script `build`, `exports ./workup`, hạ `typescript` xuống `^6.0.3`). Không có test, README; Backend trong ZIP **không gọi** Workup. Backend hiện tại **không** bị thay bằng Backend trong ZIP; chỉ `src/workup/` được chép vào và chỉnh tối thiểu.

### 5.1 Đánh giá và mức tích hợp từng module

| Module | Chức năng | Trạng thái trong Smart Office |
|---|---|---|
| `core/workup-config` | Cấu hình MQTT (`WORKUP_*`) | **Dùng**: dựng từ `MQTT_URL`/tài khoản/tiền tố của Backend, không thêm biến môi trường mới |
| `core/mqtt-client` | Bọc mqtt.js: connect/publish/subscribe/topic | **Dùng** cho mọi publish/subscribe của SDK, **mượn kết nối duy nhất** của `MqttService` (không có kết nối thứ hai) |
| `iot/iot-connector` | Lệnh thiết bị, telemetry, RFID | **Dùng**: mọi lệnh `PATCH /devices/:id/control` và RFID phát qua `controlDevice`; telemetry DHT22 và quét RFID nhận qua `subscribeTelemetry`/`subscribeRfid` |
| `booking/booking-engine` | Tạo lịch, chống trùng, lịch đang hiệu lực, check-in/out | **Dùng** `create` (`POST /bookings`) và `findActiveForUser` (RFID). `checkIn/checkOut` **không bật**: CSDL chưa có cột, nghiệp vụ chưa được phê duyệt |
| `auth/authorization` | `hasRole`, `hasPermission`, `assertAccess` | **Dùng** `hasRole` trong `RolesGuard` (mọi API có `@Roles`) và quyền điều khiển thiết bị. `permissions` chưa dùng (Backend chỉ có vai trò) |
| `workspace/workspace-manager` | Bố cục phòng/bàn | **Chưa tích hợp**: CSDL không có tầng/tọa độ, API bàn đã gỡ; cần phê duyệt schema |
| `analytics/analytics` | Tổng hợp hoạt động | **Chưa tích hợp**: cần endpoint mới (vd. `GET /analytics/summary` cho Admin); chờ phê duyệt hợp đồng API |

### 5.2 Vấn đề ở bản gốc và cách xử lý (sửa tối thiểu trong `smart-office-backend/src/workup/`)

1. `WorkupMqttClient` luôn tự mở kết nối riêng → thêm tham số `sharedClient` để chạy trên kết nối có sẵn; `close()` chỉ gỡ listener của SDK, không ngắt kết nối dùng chung.
2. `subscribeTelemetry` chỉ nghe `{prefix}/+/telemetry`, không khớp chủ đề thiết bị đang dùng `{prefix}/devices/{code}/telemetry` → nghe cả hai.
3. `deviceCode` trong payload ghi đè mã theo chủ đề → một thiết bị có thể giả danh thiết bị khác, vô hiệu ACL theo chủ đề. Nay trên chủ đề thiết bị, mã **luôn** lấy từ chủ đề.
4. Lỗi trong handler async thành *unhandled rejection* (có thể dừng tiến trình Node) → bọc an toàn.
5. Subscribe QoS 0 → QoS 1 như Backend.
6. `close()` lỗi kiểu với TypeScript 7 (lý do bản ZIP hạ TypeScript) → sửa một dòng; Backend giữ `typescript ^7.0.2`, không đổi dependency nào.

Giữ nguyên, Backend bù ở lớp ngoài: SDK không có timeout PUBACK và không có cờ *retained* → `MqttService` vẫn kiểm tra đã kết nối + chờ PUBACK ≤ 5 s cho mọi publish của SDK; `state`/`availability` (cần cờ retained để theo dõi kết nối) vẫn đi qua dispatcher của `MqttService`. `BookingEngine` báo lỗi bằng `Error` tiếng Anh và kiểm tra trùng kiểu đọc-rồi-ghi → Backend ánh xạ sang mã lỗi hiện có (`BOOKING_CONFLICT`…) và ràng buộc `EXCLUDE` của PostgreSQL vẫn là chốt chặn cuối.

### 5.3 Hợp đồng sau tích hợp

- **API REST: không đổi.** CSDL/migration: không đổi.
- **MQTT:** chủ đề, ACL, ACK (`commandId`), theo dõi kết nối, độ tươi cảm biến không đổi. Payload lệnh có thêm trường `sentAt` (ISO-8601) do SDK thêm; firmware Wokwi bỏ qua khóa lạ (ArduinoJson) và payload ≈ 170 byte < giới hạn 512 byte. Cần Đức Tài/Đoàn Tuấn ghi nhận.
- Không triển khai nghiệp vụ mới (không tự giải phóng phòng, không check-in/out).

### 5.4 Kiểm thử (06/12/2026)

| Bộ | Kết quả |
|---|---|
| Unit SDK `smart-office-backend/test/workup.unit.test.js` | 15/15 |
| Tích hợp `test/workup.integration.test.js` (CSDL tạm, broker có ACL): một kết nối; lệnh qua Workup kèm `sentAt` → CONFIRMED; im lặng → TIMEOUT; telemetry + chặn giả mạo; telemetry nhóm không ghi CSDL; RFID; đặt lịch + `EXCLUDE` + 5 request đồng thời chỉ 1 thắng; `RolesGuard`; mất kết nối broker rồi kết nối lại | 8/8 |
| Toàn bộ Backend `npm test` | **104/104** (81 cũ + 23 Workup) |
| Đầu-cuối trên **bản sao tạm** của CSDL phát triển (đã xóa sau khi kiểm), broker thật với tài khoản/ACL thật: Mobile `live:check` (Employee) | 15/15 |
| `live:devices` (Admin) | 10/11 — ca "chỉ lọc ra đèn" lỗi thời có từ trước (`lights()` trả mọi thiết bị điều khiển được) |
| `tools/control.cjs` (đèn mô phỏng) / `AC-WOKWI-01` khi Wokwi không chạy | CONFIRMED / TIMEOUT (không xác nhận giả) |
| `tools/mqtt-monitor.cjs` (tài khoản `monitor`) | thấy lệnh do Backend phát qua Workup, có `commandId`, `issuedAt`, `sentAt` |
| Telemetry DHT22 bằng tài khoản `esp32-wokwi-01` | hiện ở `GET /environment` (Phòng Studio) |
| Mô hình 3D (proxy `/api`) | HTTP 200, đọc đủ 11 thiết bị |

**Chưa kiểm:** chạy lại Wokwi Simulator (cần giao diện VS Code + license), Android thật, ESP32 vật lý. Mã Mobile, mô hình 3D và firmware **không đổi**.

### 5.5 Còn cần

- Lê Nho Tuấn xác nhận các sửa đổi 5.2 và nơi lưu SDK lâu dài (trong Backend hay gói riêng).
- Chờ phê duyệt trước khi làm: check-in/check-out (thêm cột + nghiệp vụ), endpoint analytics, bố cục workspace. Quy tắc tự giải phóng phòng sau 10 phút **không có trong SDK và không được triển khai**.
- "Phần cứng Working" vẫn chưa rõ là gì; ESP32 vật lý chưa nghiệm thu.
