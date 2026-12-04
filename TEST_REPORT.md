# BÁO CÁO KIỂM THỬ — ESP32_BuuKien MINI (≤ 1.000.000 VNĐ)

- **Ngày kiểm thử trực tiếp**: `2026-11-24`
- **Phiên bản**: **MINI TIẾT KIỆM** — 1 băng chuyền (Motor TT 5V + 1 MOSFET 3.3V trên `GPIO13`), 3 Servo SG90 (`FEEDER` `GPIO18`, `LIGHT` `GPIO16`, `NORMAL` `GPIO17`), 3 cảm biến IR (`IR_BIN1` `GPIO34`, `IR_BIN2` `GPIO35`, `IR_BIN3` `GPIO36/VP`), 1 Load Cell 5kg + HX711 (`GPIO19/23`), 1 OLED 0.96" SSD1306 (`0x3C`, `GPIO21/22`), 3 mức phân loại (`LIGHT`, `NORMAL`, `OVERLOAD`).
- **Bảo toàn dữ liệu & cấu hình**:
  - `C:\Users\lequo\.node-red\settings.js` (`27,074 B`, `2026-10-23 22:21:54`) — **KHÔNG chỉnh sửa**, giữ nguyên tài khoản.
  - `C:\Users\lequo\.node-red\parcel-data\parcel-history.csv` (`276 B`, `2026-11-20 20:59:19`) và `parcel-events.jsonl` (`511 B`) — **KHÔNG xóa / KHÔNG ghi đè**.
  - **KHÔNG bấm Reset Counters** trong suốt quá trình kiểm thử.
  - **Backup trước khi sửa lỗi Dashboard**: `backups/mini-chart-fix-20261124/` (kèm backup toàn phần bản cũ trước redesign tại `backups/pre-mini-redesign-20261124/`).

---

## 1. Tổng hợp kết quả kiểm thử (Phân biệt rõ Wokwi Live / Dashboard Live / Offline / Not Tested)

| Hạng mục | Môi trường | Phân loại kết quả | Bằng chứng xác thực |
| :--- | :--- | :---: | :--- |
| **Biên dịch Firmware PlatformIO (`esp32dev`)** | PlatformIO CLI | **PASS (Build)** | Sạch 0 lỗi (`RAM 14.3%`, `Flash 62.9%`), đủ 5 thư viện (`ESP32Servo`, `Adafruit GFX`, `Adafruit SSD1306`, `HX711`, `MQTT`). |
| **Wokwi Live — Biên dịch, Boot, OLED 0.96", 3 Servo, MOTOR OFF** | Wokwi Web (`https://wokwi.com/projects/new/esp32`) | **PASS (Wokwi live)** | Serial: `[BOOT] MINI Sorter safe motor OFF enforced (GPIO13=LOW)`, `OLED SSD1306 READY: 0x3C SDA=21 SCL=22`, `WiFi CONNECTED! IP: 10.10.0.2`, `Connecting MQTT... CONNECTED!`, `HX711 READY: offset=0 cal=420.00`, `PARCEL SORTER MINI READY`, `[READY] Scale empty & all 3 IR sensors clear`. Ảnh chụp OLED hiển thị rõ `MINI SORTER M:0`, `W:0.000kg T:0.10`, `State: IDLE`, `Place box 30-300g`; LED `MOTOR` tắt; 3 servo tại `90°`. |
| **Wokwi Live — Case 1: `LIGHT` (`0.069 kg` → Máng 1)** | Wokwi Web + MQTT live (`broker.emqx.io`) | **PASS (Wokwi live)** | Đi trọn chu trình: `WEIGHING` (400ms settle + 4/4 mẫu ổn định) → `[CLASS] LIGHT -> BIN 1` → `[MOTOR] ON (GPIO13=1)` + `[FEEDER] PUSH angle=30` → `[FEEDER] RETURN angle=90` → `[SORTING]` → `IR_BIN1` kích → `[MOTOR] OFF` → `[SERVO_BIN1] PUSH angle=30` → `[SERVO_BIN1] RETURN angle=90` → `[SORT] COMPLETE bin=1` → `[MQTT] Completed event published` → `IDLE`. Phát đúng **1 lần** `parcel_id=...-1`. |
| **Wokwi Live — Case 2: `NORMAL` (`0.150 kg` → Máng 2)** | Wokwi Web + MQTT live (`broker.emqx.io`) | **PASS (Wokwi live)** | Đi trọn chu trình: `WEIGHING` → `[CLASS] NORMAL -> BIN 2` → `[MOTOR] ON` + `[FEEDER] PUSH/RETURN` → `[SORTING]` → `IR_BIN2` kích → `[MOTOR] OFF` → `[SERVO_BIN2] PUSH angle=30` → `[SERVO_BIN2] RETURN angle=90` → `[SORT] COMPLETE bin=2` → `[MQTT] Completed event published` → `IDLE`. Phát đúng **1 lần** `parcel_id=...-2`. |
| **Wokwi Live — Case 3: `OVERLOAD` (`0.250 kg` → Máng 3, không servo)** | Wokwi Web + MQTT live (`broker.emqx.io`) | **PASS (Wokwi live)** | Đi trọn chu trình: `WEIGHING` → `[CLASS] OVERLOAD -> BIN 3` → `[MOTOR] ON` + `[FEEDER] PUSH/RETURN` → `[SORTING]` → `[IR_BIN3] OVERLOAD parcel arrived at end station (no servo)` (không kích `servoLight`/`servoNormal`) → `[IR_BIN3] Cleared -> brief run before stopping motor` → `[MOTOR] OFF` → `[SORT] COMPLETE bin=3` → `[MQTT] Completed event published` → `IDLE`. Phát đúng **1 lần** `parcel_id=...-3`. |
| **Wokwi Live — Case 4: `ERROR` (`0.400 kg > 0.30 kg`) & phục hồi nút `SET`** | Wokwi Web + MQTT live (`broker.emqx.io`) | **PASS (Wokwi live)** | Dừng khẩn lập tức: `Parcel rejected / ERROR: LOAD ABOVE 0.30kg`, `[SAFETY] Motor STOPPED, all 3 servos at 90 deg; errored box NOT fed onto belt.`, phát `status=ERROR` & `visual.reason="LOAD ABOVE 0.30kg"`, **KHÔNG** phát `completed`. Sau khi bỏ hộp về `0 kg` và nhấn `SET`: `[BUTTON] SET pressed` → `[ERROR] Recovered safely by operator (SET) -> IDLE` → `[READY]`. |
| **Node-RED Live — Khởi chạy & nhận MQTT `completed` 3 mức** | Local Node-RED v5.0.8 (`http://127.0.0.1:1880/dashboard`) | **PASS (Dashboard live)** | Kết nối sạch `group19-nodered@mqtt://broker.emqx.io:1883`, 0 lỗi runtime, 0 lỗi console/HTTP. Ghi đủ 3 bưu kiện duy nhất vào `parcel-history-mini.csv` (`424 B`) & `parcel-events-mini.jsonl` (`640 B`), không đếm trùng, không đếm khi `ERROR`. |
| **Dashboard Live — Giao diện 3 mức, Bộ đếm, Conveyor Simulation** | Trình duyệt (`http://127.0.0.1:1880/dashboard/page1`) | **PASS (Dashboard live)** | Tải sạch HTTP 200 (không bị chặn), hiển thị đúng 3 mức: `LIGHT Count = 1`, `NORMAL Count = 1`, `OVERLOAD Count = 1`, `Total Parcels = 3`, `Counter integrity = Ready (MINI 3-class)...` (không còn bộ đếm 4 lớp cũ). `Conveyor Simulation` hiển thị đúng sơ đồ **1 băng chuyền · 3 máng** (`ESP32 MINI · 1 BELT · 3 BINS`, `BÀN CÂN ĐỘC LẬP / HX711 5kg / FEEDER`, `IR_BIN1..3`, `S1 LIGHT`, `S2 NORMAL`, `MÁNG 3 OVERLOAD NO SERVO`), đồng bộ gói `visual` thật từ ESP32 MINI. |
| **Dashboard Live — `Weight History Chart (0–0.30 kg)`** | Trình duyệt + Node-RED live | **PASS (Dashboard live — sau khi sửa lỗi)** | Lần kiểm thử đầu **FAIL** (biểu đồ trống do `parcel-ledger.js` chỉ vẽ biểu đồ lúc startup/topic `weight`, bỏ sót khi `completed` được flush từ NVS outbox). Đã backup tại `backups/mini-chart-fix-20261124/`, sửa đúng `parcel-ledger.js` và re-test live: biểu đồ vẽ rõ đường xanh và đủ **3 điểm `0.069`, `0.150`, `0.250 kg`**. |
| **Dashboard Live — Điều chỉnh `Set Threshold (0.05–0.19 kg)`** | Trình duyệt → MQTT `group19/parcel/set_threshold` | **PASS (Dashboard live → MQTT)** / **Offline (ESP32 xử lý)** | Dashboard chỉnh bước `0.01 kg` (`0.10 → 0.12 → 0.11 → 0.10`) và phát thật lên broker (`group19/parcel/set_threshold => 0.12`, `0.1`). Sau khi sửa `passthru=false`, ô `Set Threshold` tự đồng bộ giá trị `"0.10"` khi nhận `threshold` từ ESP32 (0 vòng lặp MQTT). Lưu ý: vòng phản hồi `set_threshold → ESP32 → threshold=0.120` chưa quan sát trực tiếp trong cửa sổ 3.5s vì Wokwi chạy chậm (~16%) và đang ở trạng thái nghỉ/tái kết nối; logic nhận/kẹp ngưỡng `0.05..0.19 kg` trên firmware đã **PASS (Offline)**. |
| **Offline Regression — Faults mở rộng, Timeout, Stuck IR, Overshoot, NVS Outbox, Visual Guard** | `tests/verify_sensors.py`, `verify_completed.py`, `verify_visual.py` | **PASS (Offline only)** | Toàn bộ 3 bộ test offline đều PASS sau lần sửa cuối (gồm `FEEDER STUCK SCALE`, `TARGET IR TIMEOUT`, `TARGET IR STUCK`, `OVERSHOOT BIN`, `NEGATIVE LOAD`, `ADC FAULT`, mất PUBACK retry giữ nguyên `parcel_id`, reboot recovery, 31/31 gói `visual` hợp lệ). |
| **Kiểm thử phần cứng thật (ESP32 30 chân, OLED, Motor TT 5V + MOSFET, 3 SG90, 3 IR, HX711 5kg, nguồn 5V)** | Hardware Bench | **NOT TESTED** | Chưa lắp ráp mạch vật lý; cần đo dòng đỉnh / sụt áp 5V khi Motor TT + SG90 chạy đồng thời, kiểm tra mức logic IR thật (`ACTIVE LOW` hay `HIGH`), hiệu chuẩn `CALIBRATION_FACTOR` cho Load Cell 5kg thực tế và kiểm tra lực đẩy/gạt SG90 với hộp mẫu `30–300g`. |

---

## 2. Bằng chứng MQTT Live & File CSV MINI (Thu trực tiếp từ Wokwi → EMQX → Node-RED)

### 2.1. Các sự kiện `group19/parcel/completed` bắt được trên `broker.emqx.io:1883` (mỗi bưu kiện đúng 1 lần)
```json
{"event":"SORTED","parcel_id":"esp32-100100c40a24-c0ba1d3d2998f037bf66a75c39894905-1","weight":0.0690476224,"class":"LIGHT","threshold":0.100000001,"bin":1}
{"event":"SORTED","parcel_id":"esp32-100100c40a24-c0ba1d3d2998f037bf66a75c39894905-2","weight":0.150000006,"class":"NORMAL","threshold":0.100000001,"bin":2}
{"event":"SORTED","parcel_id":"esp32-100100c40a24-c0ba1d3d2998f037bf66a75c39894905-3","weight":0.25000003,"class":"OVERLOAD","threshold":0.100000001,"bin":3}
```
- Trạng thái lỗi quá tải (`0.400 kg`): phát `group19/parcel/status => ERROR` và `group19/parcel/visual` với `"state":"ERROR","motor":false,"feeder_active":false,"gate_active":false,"completed":false,"reason":"LOAD ABOVE 0.30kg"` — **không có gói `completed` nào được phát**.
- Lưu ý thực tế thú vị: do Wokwi Web mô phỏng ESP32 chậm hơn thời gian thực (keepalive MQTT ngắn hơn tốc độ mô phỏng), MQTT bị ngắt tạm giữa chu trình phân loại — cơ chế **NVS Outbox** của firmware đã giữ nguyên bản ghi `completed` và tự flush đúng **1 lần** ngay khi tái kết nối MQTT.

### 2.2. Dữ liệu ghi thật trong `C:\Users\lequo\.node-red\parcel-data\parcel-history-mini.csv`
```csv
timestamp,parcel_id,weight,class,threshold,bin
"2026-11-24T11:38:06.386Z","esp32-100100c40a24-c0ba1d3d2998f037bf66a75c39894905-1","0.0690476224","LIGHT","0.100000001","1"
"2026-11-24T11:41:13.823Z","esp32-100100c40a24-c0ba1d3d2998f037bf66a75c39894905-2","0.150000006","NORMAL","0.100000001","2"
"2026-11-24T11:43:30.094Z","esp32-100100c40a24-c0ba1d3d2998f037bf66a75c39894905-3","0.25000003","OVERLOAD","0.100000001","3"
```
- File CSV 4 lớp cũ `C:\Users\lequo\.node-red\parcel-data\parcel-history.csv` (`276 B`, `2026-11-20 20:59:19`) còn nguyên vẹn 100%.

---

## 3. Lỗi phát hiện trong kiểm thử trực tiếp & Bản vá đã áp dụng

1. **Lỗi phát hiện (Dashboard live)**:
   - `Weight History Chart (0–0.30 kg)` không vẽ 3 điểm `0.069`, `0.150`, `0.250 kg` dù bộ đếm đã là `1 / 1 / 1` (`Total = 3`) và `parcel-history-mini.csv` đã có 3 dòng. Nguyên nhân: `node-red/functions/parcel-ledger.js` chỉ xuất dữ liệu biểu đồ (`out[3]`) khi khởi động (`restore`) hoặc khi nhận trực tiếp `group19/parcel/weight`, nên khi gói `completed` được ghi nhận sau tái kết nối MQTT (NVS outbox) thì biểu đồ không được cập nhật.
   - Ô `Set Threshold LIGHT max (0.05–0.19 kg)` trống (`""`) khi mới tải trang vì chưa nhận giá trị `group19/parcel/threshold` từ ESP32.
2. **Sao lưu trước khi sửa**: `backups/mini-chart-fix-20261124/` (`parcel-ledger.js`, `build-mini-flows.py`, `flows.mini.json`, `flows.live-pre-fix.json`).
3. **Sửa đúng thành phần lỗi (không đổi phần cứng MINI / không đụng `settings.js`)**:
   - `node-red/functions/parcel-ledger.js`: cập nhật `out[3]` (`action: 'replace'` từ `s.events`) mỗi khi commit xong một bưu kiện `SORTED` ở bước `csv_done` (đồng bộ 100% với `parcel-history-mini.csv`, không mất điểm, không trùng điểm).
   - `node-red/build-mini-flows.py` → `node-red/flows.mini.json` → `C:\Users\lequo\.node-red\flows.json`: nối `group19/parcel/threshold` vào `Set Threshold (LIGHT max)` với `passthru: false` (đồng bộ hiển thị `"0.10"`, không tạo vòng lặp MQTT).
   - `tests/verify_completed.py`: bổ sung kiểm tra hồi quy đảm bảo `out[3]` xuất đủ 3 điểm `action: 'replace'`.
4. **Kết quả kiểm thử lại**:
   - **PASS (Dashboard live)**: Sau khi khởi động lại Node-RED (giữ nguyên toàn bộ 3 dòng `parcel-events-mini.jsonl` & counters `1/1/1/3`), `Weight History Chart` hiển thị đầy đủ 3 điểm `0.069`, `0.150`, `0.250 kg`, `Set Threshold` tự điền `"0.10"` khi nhận snapshot từ ESP32, 0 lỗi console/HTTP.
   - **PASS (Offline)**: Chạy lại `verify_sensors.py`, `verify_completed.py`, `verify_visual.py` — tất cả đều PASS.

---

## 4. Kết luận trước khi mua linh kiện

- Phần mềm bản **MINI** (Firmware ESP32, sơ đồ Wokwi MINI, giao thức MQTT, Node-RED Dashboard 3 mức, `Conveyor Simulation` 1 băng 3 máng, lưu CSV MINI tách biệt) đã vượt qua kiểm thử **Wokwi live + Node-RED Dashboard live** mà **không cần thêm linh kiện** (giữ nguyên ngân sách ≤ `1.000.000 VNĐ` theo `MINI_WIRING_AND_BOM.md`).
- Trước khi cấp nguồn mạch thật sau khi mua linh kiện, lưu ý 4 điểm chỉ kiểm tra được trên phần cứng thật:
  1. Kiểm tra nguồn 5V đủ dòng (khuyến nghị `5V 4A–5A` + tụ lọc `470–1000µF` cho nhánh servo/motor) để tránh ESP32 sụt áp/reset khi Motor TT + SG90 khởi động cùng lúc.
  2. Kiểm tra mức tín hiệu thực tế của 3 cảm biến IR (`HW-488`/`FC-51` thường active `LOW` → đổi `IR_ACTIVE_LEVELS` thành `{LOW, LOW, LOW}` nếu cần, và giữ điện trở kéo thích hợp cho `GPIO34/35/36` vốn là chân input-only không có pull-up/pull-down nội).
  3. Hiệu chuẩn lại `CALIBRATION_FACTOR` của Load Cell 5kg + HX711 bằng vật chuẩn thật (`100g` / `200g`).
  4. Kiểm tra góc gạt thực tế (`SERVO_REST_ANGLE` / `SERVO_PUSH_ANGLE`) và cơ khí cần đẩy SG90 sao cho hộp mẫu `30–300g` đi dứt khoát không kẹt.
