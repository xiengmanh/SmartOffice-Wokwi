// Thay cho include/secrets.h của bản PlatformIO. KHÔNG chứa thông tin xác thực thật (dự án Wokwi công khai ai cũng xem được).
// Wokwi Public Gateway chỉ ra được Internet, không tới được MQTT broker trong mạng LAN, nên MQTT_HOST dưới đây là chỗ giữ chỗ:
// kết nối MQTT sẽ thất bại và OLED hiện MQTT 0/5. Mạch, DHT22 và OLED vẫn chạy.
#pragma once
#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASSWORD ""
#define WIFI_CHANNEL 6
#define MQTT_HOST "mqtt.example.invalid"
#define MQTT_PORT 1883
#define MQTT_USERNAME "esp32-wokwi-01"
#define MQTT_PASSWORD ""
