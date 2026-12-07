# Kịch bản demo (5–7 phút)

**Chuẩn bị (trước giờ trình diễn):**
1. Mở Docker Desktop → `D:\Study\LTDD2\Code\SmartOffice\smart-office-env\start-system.ps1 -Metro -Visualization` (Backend, Metro, mô hình 3D http://127.0.0.1:8090).
2. Mở **cửa sổ VS Code riêng** cho thư mục `SmartOffice-Wokwi` (`code -n D:\Study\LTDD2\Code\SmartOffice\SmartOffice-Wokwi`).
3. F1 → *Wokwi: Start Simulator*. Chờ Serial: 5 dòng `da ket noi`, OLED hiện "MQTT 5/5". Để tab Wokwi **luôn hiển thị** (bị che/thu nhỏ thì mô phỏng có thể tạm dừng). Đóng bớt ứng dụng nặng: Wokwi chạy chậm khi máy thiếu RAM.
4. (Tuỳ chọn) Kiểm tra nhanh không cần giao diện: `node tools/control.cjs LIGHT-WOKWI-01 ON` → phải in `"result":"CONFIRMED"`; `node tools/serial-console.cjs s` in trạng thái 5 kết nối.
5. Chrome: tab Smart Office Web (`http://localhost:8081`) và tab mô hình 3D. Đặt VS Code (Wokwi) cạnh Chrome.

**Trình diễn:**
1. *Kiến trúc (30 giây)*: Web/điện thoại → Backend (JWT + phân quyền) → MQTT → ESP32 Wokwi → xác nhận → Backend → giao diện.
2. *Đèn*: mô hình 3D → chọn **Phòng Studio** → Đèn ESP32 Wokwi **Bật**. Chỉ ra: "Đang chờ thiết bị xác nhận" → LED vàng sáng trong Wokwi → Serial `GPIO23 -> BAT` → giao diện "Thiết bị đã xác nhận" → đèn trần 3D sáng.
3. *Điều hòa*: Bật, bấm − hai lần. OLED: `DIEU HOA BAT 24C`; mô hình hiện "cài 24°C" và luồng gió. Nhấn mạnh: đây là **nhiệt độ cài đặt**, khác nhiệt độ phòng (DHT22).
4. *Quạt*: chọn Thấp → Trung bình → Cao. LED xanh lá sáng dần (PWM); cánh quạt 3D quay nhanh dần.
5. *Máy chiếu*: Bật → LED đỏ; màn chiếu 3D sáng, có chùm sáng.
6. *Cảm biến*: trong Wokwi bấm vào DHT22, kéo nhiệt độ 28 → 33°C, độ ẩm 62 → 75%. Trong ≤15 giây: OLED, Dashboard, Chi tiết phòng, mô hình 3D cập nhật. Điều hòa bật **không** làm số đo giảm (Wokwi không mô phỏng nhiệt phòng) — nói rõ.
7. *An toàn/phân quyền*: đăng nhập Employee không có lịch → bấm Bật → "Lệnh bị từ chối" (Backend 403).
8. *Không xác nhận giả*: Stop Wokwi → bấm Bật → sau 15 giây "Chưa xác định kết quả / thiết bị không phản hồi"; mô hình 3D giữ nguyên hiệu ứng. Sau 30 giây cảm biến chuyển "Dữ liệu cũ"; thiết bị chuyển "Offline" trong ≤ 90 giây (hết keepalive).
8b. *(Tuỳ chọn) GPIO lệch*: `node tools/serial-console.cjs f` (giả lập chân kẹt) → bấm Bật đèn → lệnh **FAILED** "Thiết bị báo trạng thái khác với lệnh." → gõ lại `f` để tắt giả lập.
9. Kết thúc: Start lại Wokwi → thiết bị tự kết nối lại, báo trạng thái thật.

**Câu trả lời sẵn cho giảng viên:** đây là ESP32 **mô phỏng**; chưa thử trên phần cứng thật; Workup SDK chạy trong Backend (lệnh/telemetry đi qua SDK), firmware không dùng SDK; broker chỉ chạy cục bộ có xác thực + ACL.
