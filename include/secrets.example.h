// MẪU cấu hình bí mật. Sao chép thành include/secrets.h và điền giá trị THẬT của môi trường cục bộ.
// secrets.h KHÔNG được chia sẻ/đưa lên Git (xem .gitignore). Không dùng broker công cộng không xác thực.
#pragma once

// Wokwi: mạng mô phỏng mở, không mật khẩu, kênh 6. ESP32 thật: điền Wi-Fi của bạn.
#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASSWORD ""
#define WIFI_CHANNEL 6

// Wokwi for VS Code: host.wokwi.internal = máy tính đang chạy VS Code. ESP32 thật: IP LAN của broker.
#define MQTT_HOST "host.wokwi.internal"
#define MQTT_PORT 1883
// Tài khoản MQTT riêng của bo mạch (ACL chỉ cho phép chủ đề của 4 thiết bị + cảm biến được gán).
#define MQTT_USERNAME "esp32-wokwi-01"
#define MQTT_PASSWORD "<dien-mat-khau-thiet-bi>"
