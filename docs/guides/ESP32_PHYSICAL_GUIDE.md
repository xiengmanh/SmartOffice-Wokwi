# Hướng dẫn chuyển firmware Smart Office từ Wokwi sang ESP32 vật lý

> **Trạng thái (05/12/2026):** chưa thử trên ESP32 vật lý. Mọi kết quả PASS hiện có đều từ **Wokwi** ([WOKWI_TEST_REPORT.md](../reports/WOKWI_TEST_REPORT.md)). Tài liệu này là kế hoạch chuẩn bị, không phải bằng chứng phần cứng chạy được.
> Hợp đồng MQTT: [IOT_MQTT_CONTRACT.md](../../../SmartOffice-Mobile/docs/architecture/IOT_MQTT_CONTRACT.md). Nhóm phần cứng (Đức Tài) chưa chốt hợp đồng này.

## 1. Sơ đồ chân GPIO (đúng với `src/main.cpp` và `diagram.json`)

| Thiết bị (mã) | GPIO | Kiểu xuất | Linh kiện trên bo thử | Ghi chú |
|---|---|---|---|---|
| Đèn `LIGHT-WOKWI-01` | **23** | Số (HIGH = bật) | LED vàng + điện trở 220 Ω → GND | Đọc lại mức chân bằng `gpio_get_level` |
| Điều hòa `AC-WOKWI-01` | **26** | Số | LED xanh dương + 220 Ω | Nhiệt độ cài đặt 16–30 °C chỉ lưu trong firmware/OLED |
| Quạt `FAN-WOKWI-01` | **27** | **PWM** 5 kHz, 8 bit (duty 70/150/255 = Thấp/TB/Cao) | LED xanh lá + 220 Ω | Mức tốc độ suy ra từ duty PWM đang xuất |
| Máy chiếu `PROJECTOR-WOKWI-01` | **25** | Số | LED đỏ + 220 Ω | |
| Cảm biến `SENSOR-WOKWI-01` (DHT22) | **4** (DATA) | Vào | DHT22: VCC 3V3, GND | Cảm biến **trần** (4 chân) cần điện trở kéo lên **10 kΩ** giữa DATA và 3V3; **module** DHT22 (3 chân, có mạch in) thường đã có sẵn điện trở này |
| OLED SSD1306 0.96" I2C | **SDA 21 / SCL 22** | I2C, địa chỉ **0x3C** | VCC 3V3, GND | Nếu không thấy màn hình, firmware bỏ qua OLED (`[OLED] khong tim thay`). Một số module dùng 0x3D, khi đó phải sửa `oled.begin(..., 0x3C)` |

Các chân trên đều an toàn khi khởi động ESP32 DevKit V1. Tránh dùng GPIO 0, 2, 12, 15 (chân strapping) và GPIO 6–11 (flash) nếu phải đổi chân.

## 2. Danh sách linh kiện (bản thử nghiệm bằng LED)

| Linh kiện | SL | Ghi chú |
|---|---|---|
| ESP32 DevKit V1 (ESP32-WROOM-32, 30 hoặc 38 chân) | 1 | Chip USB-UART CP2102 hoặc CH340 |
| LED 5 mm: vàng, xanh dương, xanh lá, đỏ | 4 | |
| Điện trở 220 Ω | 4 | Hạn dòng LED ở 3,3 V |
| Module DHT22 (AM2302) | 1 | Hoặc DHT22 trần kèm điện trở 10 kΩ |
| OLED SSD1306 0.96" 128×64 I2C | 1 | Loại 4 chân (GND, VCC, SCL, SDA) |
| Breadboard + dây jumper đực–đực/đực–cái | 1 bộ | |
| Cáp USB **có truyền dữ liệu** (micro-USB hoặc USB-C tùy bo) | 1 | Cáp chỉ sạc sẽ không nạp được |
| *(Tùy chọn, cho tải thật)* module relay 5 V có opto, SSR, transistor/MOSFET logic-level, LED hồng ngoại + module thu IR | theo nhu cầu | Xem mục 5 |

## 3. Nạp firmware (PlatformIO)

1. Cài driver USB-UART theo chip trên bo: **CP210x** (Silicon Labs) hoặc **CH340** (WCH). Kiểm tra cổng COM trong Device Manager.
2. Tạo `include/secrets.h` từ `include/secrets.example.h` (mục 4). File này nằm trong `.gitignore`, không đưa lên Git.
3. Biên dịch và nạp:
   ```powershell
   cd D:\Study\LTDD2\Code\SmartOffice\SmartOffice-Wokwi
   python -m platformio run                 # chỉ biên dịch
   python -m platformio run -t upload       # nạp (thêm --upload-port COMx nếu có nhiều cổng)
   python -m platformio device monitor -b 115200
   ```
4. Nếu nạp báo `Failed to connect`: giữ nút **BOOT** khi thấy `Connecting....`, nhả khi bắt đầu ghi.
5. Phím tắt trong Serial Monitor: `s` in trạng thái, `d` ngắt MQTT để thử tự kết nối lại, `f` giả lập GPIO kẹt (chỉ để kiểm thử).

## 4. Cấu hình Wi-Fi và MQTT cho phần cứng thật

`include/secrets.h` (chỉ ở máy cục bộ):

| Khóa | Wokwi | ESP32 thật |
|---|---|---|
| `WIFI_SSID` / `WIFI_PASSWORD` | `Wokwi-GUEST` / rỗng | Wi-Fi 2,4 GHz của phòng lab (ESP32 không hỗ trợ 5 GHz) |
| `WIFI_CHANNEL` | 6 | Kênh thật của router, hoặc 0 để tự dò (đổi tham số trong `WiFi.begin` nếu cần) |
| `MQTT_HOST` | `host.wokwi.internal` | **IP LAN của máy chạy Mosquitto**, ví dụ `192.168.x.y` (xem `ipconfig`) |
| `MQTT_PORT` | 1883 | 1883 (8883 khi bật TLS) |
| `MQTT_USERNAME` / `MQTT_PASSWORD` | tài khoản bo mạch | Nên tạo **tài khoản riêng cho từng bo**, kèm ACL riêng (mục 6) |

**Broker hiện chỉ lắng nghe trên 127.0.0.1**, nên ESP32 thật chưa kết nối được (`smart-office-env/docker-compose.yml`: `ports: ["127.0.0.1:1883:1883"]`). Nhóm cần **chủ động** thực hiện bước sau khi chuẩn bị thử phần cứng, và chỉ trong mạng LAN riêng:

1. Đổi ánh xạ cổng thành IP LAN cụ thể của máy chủ, **không dùng `0.0.0.0`**: `ports: ["<IP-LAN>:1883:1883"]`. Sao lưu `docker-compose.yml` trước, rồi `docker compose up -d mosquitto`.
2. Giữ nguyên `allow_anonymous false`, `password_file` và `acl_file`. Không tắt xác thực để "cho nhanh".
3. Windows Firewall: chỉ mở TCP 1883 cho cấu hình mạng **Private**, giới hạn dải IP của LAN lab. Không mở cho Public.
4. **Không** port-forward 1883 trên router, không dùng broker công cộng.
5. Về sau nên bật **TLS (8883)** với chứng chỉ riêng, dùng `WiFiClientSecure` trên ESP32.
6. Thử xong thì đưa cổng về `127.0.0.1` nếu không còn cần.

Thời gian phát hiện mất kết nối: firmware đặt **keepalive 60 s**, broker phát hiện thiết bị im lặng sau tối đa khoảng **90 s** (1,5 × keepalive) rồi phát Last Will `offline`. Khi socket bị đóng hẳn (ví dụ mất nguồn đột ngột làm router hủy kết nối, hoặc TCP reset), Last Will được gửi ngay. Riêng gateway Wokwi lúc dừng mô phỏng vẫn giữ socket, nên phải chờ hết thời gian keepalive (đã quan sát được ngày 05/12). Backend đánh dấu lệnh `TIMEOUT` sau khoảng 15 s nếu không có xác nhận.

## 5. Từ LED đại diện sang thiết bị thật

| Thiết bị | Hiện tại (LED) | Hướng làm với thiết bị thật | Thay đổi firmware cần làm |
|---|---|---|---|
| Đèn | GPIO → LED | Module **relay có opto cách ly** hoặc **SSR** điều khiển đèn; mạch 220 V do người có chuyên môn đấu | Nhiều module relay **kích mức thấp** (active-low): đảo logic `HIGH/LOW` trong `applyOutput`/`isOn`. Cấp nguồn relay riêng 5 V, chung GND |
| Điều hòa | LED xanh dương, nhiệt độ chỉ lưu trong firmware | Điều khiển qua **phát hồng ngoại (IR)** giả lập remote: LED IR + transistor, thư viện giao thức IR (ví dụ IRremoteESP8266, cần chọn đúng hãng điều hòa) | Gửi khung IR gồm bật/tắt + nhiệt độ thay cho `digitalWrite`. IR là một chiều, không đọc được trạng thái thật (xem cột phản hồi) |
| Quạt | PWM lên LED | **Không** dùng PWM cho quạt động cơ AC 220 V. Đổi số bằng relay theo cấp (mỗi cấp một relay, có khóa liên động) hoặc bằng IR nếu quạt có remote. PWM chỉ dùng cho quạt **DC** qua MOSFET | Thay `ledcWrite` bằng chọn relay/IR. `fanSpeedFromDuty` phải đọc theo relay đang bật |
| Máy chiếu | LED đỏ | **IR** (remote) hoặc **RS-232** (cổng điều khiển của máy chiếu, cần module MAX3232) | Gửi mã IR/lệnh RS-232. Với RS-232 có thể hỏi trạng thái nguồn để xác nhận thật |
| Phản hồi trạng thái | Đọc lại mức chân GPIO (`gpio_get_level`, `ledcRead`) | Mức chân chỉ chứng minh **ESP32 đã xuất lệnh**, không chứng minh thiết bị chạy. Cần cảm biến phản hồi: cảm biến dòng (ACS712 hoặc biến dòng SCT-013 + mạch đo), tiếp điểm phụ của relay, cảm biến ánh sáng cho đèn, truy vấn RS-232 cho máy chiếu | Sửa `isOn()` để đọc tín hiệu phản hồi. Chỉ gửi `state` khớp lệnh khi phản hồi khớp; nếu không thì báo trạng thái thật để Backend ghi `FAILED` |

**An toàn điện:** nhóm **không** tự đấu nối điện dân dụng 220 V. Mọi phần nối tải 220 V (relay, SSR, đèn, quạt) phải do người có chuyên môn thực hiện, có cầu chì/aptomat, vỏ cách điện và tách biệt phần điện áp thấp. Trong phạm vi đồ án, nên giữ LED hoặc tải DC điện áp thấp (≤ 12 V).

## 6. Mỗi bo mạch một tài khoản MQTT

ACL hiện tại (`smart-office-env/mqtt/acl`, tài khoản `esp32-wokwi-01`) chỉ cho bo mạch **đọc** `office/devices/<CODE>/control` và **ghi** `.../state`, `.../availability` của đúng 4 thiết bị, cộng `SENSOR-WOKWI-01/telemetry` và `.../availability`. Với bo thật nên:
- tạo tài khoản mới (ví dụ `esp32-studio-01`) bằng `mosquitto_passwd` trong container, kèm khối ACL tương tự cho các mã thiết bị của bo đó;
- đăng ký mã thiết bị mới qua API Admin (`tools/register-device.cjs` là mẫu, chỉ tạo khi chưa có);
- nạp lại broker: `docker kill -s HUP smart_office_mqtt`.

Mật khẩu chỉ nằm trong file cục bộ (`smart-office-env/mqtt/MQTT_CREDENTIALS.local.txt`, `include/secrets.h`), không đưa vào tài liệu, ảnh chụp hay Git.

## 7. Checklist lần cấp nguồn đầu tiên

- [ ] Rút USB, kiểm tra lại dây: LED đúng chiều (chân dài = Anode về phía điện trở/GPIO), không chập 3V3–GND, OLED và DHT22 cấp **3V3** (không phải 5 V nếu module không hỗ trợ).
- [ ] Cắm USB, Serial 115200 thấy banner `=== Smart Office ESP32 ...`.
- [ ] `[OLED]` không báo lỗi, màn hình hiện `PHONG STUDIO MQTT x/5`.
- [ ] `[WIFI] ... OK <IP>`. Nếu không kết nối được, kiểm tra Wi-Fi 2,4 GHz, SSID/mật khẩu, kênh.
- [ ] Đủ 5 dòng `[MQTT] <CODE> da ket noi`. Nếu `ket noi that bai`, kiểm tra IP broker, cổng LAN, firewall, tài khoản/ACL.
- [ ] `[DHT22] -> .../telemetry` mỗi 5 s với số hợp lý (không phải `doc loi`); hà hơi vào cảm biến thì độ ẩm tăng.
- [ ] Bật/tắt từng thiết bị từ app hoặc `node tools/control.cjs <CODE> ON|OFF [temp|speed]`: LED đúng màu, OLED đúng, lệnh `CONFIRMED`.
- [ ] Điều hòa 16 và 30 °C → `CONFIRMED`; quạt LOW/MEDIUM/HIGH → độ sáng LED xanh lá thay đổi.
- [ ] Phím `f` rồi bật đèn → Backend `FAILED`; phím `f` lần nữa để tắt chế độ kẹt.
- [ ] Rút điện ESP32 → app báo offline trong ≤ 90 s; lệnh mới → `TIMEOUT`, không có xác nhận giả.
- [ ] Ghi lại ảnh/video và log để làm minh chứng **phần cứng thật**, tách riêng khỏi minh chứng Wokwi.
