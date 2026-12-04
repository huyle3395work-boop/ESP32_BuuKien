# BẢNG GPIO & BẢNG ĐẤU DÂY TỪNG CHÂN — ESP32_BuuKien MINI

- **Đối chiếu trực tiếp với firmware**: [`src/main.cpp`](file:///D:/Data/BAI%20TAP/IOT/ESP32_BuuKien/src/main.cpp) (14 chân GPIO sạch, 0 chân strapping)
- **Board đích**: `ESP32 WROOM32 30P DEVKITC V1 MICRO USB CP2102` (đã xác minh tại `dientu24hvn.com`)
- **Sơ đồ đấu điện tương ứng**: [`REAL_WIRING_MINI.png`](file:///D:/Data/BAI%20TAP/IOT/ESP32_BuuKien/docs/mini-hardware/REAL_WIRING_MINI.png) & [`POWER_WIRING_MINI.png`](file:///D:/Data/BAI%20TAP/IOT/ESP32_BuuKien/docs/mini-hardware/POWER_WIRING_MINI.png)

---

## 1. Bảng ánh xạ 14 GPIO sạch trên ESP32 DevKit V1 (30 chân)

| STT | Macro trong `src/main.cpp` | GPIO | Nhãn in trên board 30P | Chiều tín hiệu | Mức áp | Điểm nối đích | Ghi chú điện tử bắt buộc |
| :-: | :--- | :-: | :-: | :-: | :-: | :--- | :--- |
| 1 | `HX_DT` | `19` | `D19` | Input | `3.3V` | `HX711: DT` | Cấp HX711 **3.3V** để `DT ≤ 3.3V` |
| 2 | `HX_SCK` | `23` | `D23` | Output | `3.3V` | `HX711: SCK` | Clock đọc ADC 24-bit |
| 3 | `OLED_SDA` | `21` | `D21` | I2C Bidir | `3.3V` | `OLED 0.96": SDA` | I2C native 3.3V, địa chỉ `0x3C`, không cần level shifter |
| 4 | `OLED_SCL` | `22` | `D22` | I2C Clock | `3.3V` | `OLED 0.96": SCL` | I2C native 3.3V (`Wire.begin(21, 22)`) |
| 5 | `SERVO_FEEDER_PIN` | `18` | `D18` | PWM 50Hz | `3.3V` | `SG90 #1 (FEEDER): Cam` | `90°` nghỉ tách hẳn bàn cân, `30°` đẩy qua khe |
| 6 | `SERVO_LIGHT_PIN` | `16` | `RX2` | PWM 50Hz | `3.3V` | `SG90 #2 (LIGHT): Cam` | Gạt LIGHT xuống Máng 1 sau khi dừng băng `250ms` |
| 7 | `SERVO_NORMAL_PIN` | `17` | `TX2` | PWM 50Hz | `3.3V` | `SG90 #3 (NORMAL): Cam` | Gạt NORMAL xuống Máng 2 sau khi dừng băng `250ms` |
| 8 | `MOTOR_PIN` | `13` | `D13` | Output (`HIGH`=ON) | `3.3V` | `MOSFET D4184: TRIG/PWM` | **Bắt buộc gắn `R4 = 10kΩ` kéo xuống `GND`** chống tự chạy lúc boot |
| 9 | `IR_BIN1_PIN` | `34` | `D34` | Input-Only | `3.3V` | `IR #1 (LM393): DO` | Không có pull-up nội → **gắn `R1 = 10kΩ` kéo LÊN `3.3V`** |
| 10 | `IR_BIN2_PIN` | `35` | `D35` | Input-Only | `3.3V` | `IR #2 (LM393): DO` | Không có pull-up nội → **gắn `R2 = 10kΩ` kéo LÊN `3.3V`** |
| 11 | `IR_BIN3_PIN` | `36` | `VP` | Input-Only | `3.3V` | `IR #3 (LM393): DO` | Không có pull-up nội → **gắn `R3 = 10kΩ` kéo LÊN `3.3V`** |
| 12 | `BTN_PLUS` | `32` | `D32` | `INPUT_PULLUP` | `3.3V` | `Nút PLUS (+): chân 1` | Chân kia nối `GND`; active-LOW |
| 13 | `BTN_SET` | `14` | `D14` | `INPUT_PULLUP` | `3.3V` | `Nút SET / Reset ERR: chân 1` | Chân kia nối `GND`; active-LOW |
| 14 | `BTN_MINUS` | `33` | `D33` | `INPUT_PULLUP` | `3.3V` | `Nút MINUS (-): chân 1` | Chân kia nối `GND`; active-LOW |

> **Các chân Strapping né hoàn toàn (KHÔNG nối dây)**: `GPIO0` (BOOT), `GPIO2` (`D2`), `GPIO5` (`D5`), `GPIO12` (`D12`), `GPIO15` (`D15`).

---

## 2. Bảng đấu dây chi tiết từng điểm đầu → điểm cuối (Point-to-Point Wire List)

### 2.1. Nhánh nguồn công suất 5V & Bảo vệ (Dùng dây điện đôi **`20AWG`**, KHÔNG dùng dây Dupont!)

| Mã dây | Điểm đầu (From) | Điểm cuối (To) | Màu / Cỡ dây | Chức năng & Cực tính |
| :-: | :--- | :--- | :--- | :--- |
| `P01` | `Nguồn 5V (PA1: Waveshare 5V-4A / PA2: Tổ ong 5V-5A)` | `Jack DC Domino: Cực giữa (+)` *(hoặc thẳng cọc +V ở PA2)* | Cắm trực tiếp / `20AWG` | Cấp nguồn tổng `5V (4A–5A)` |
| `P02` | `Jack DC Domino: (+)` | `F1 (Đế cầu chì FS-3210 + Chì ATO Blade 5A 32VDC): IN` | Đỏ `16AWG/20AWG` | Bảo vệ quá dòng / ngắn mạch chuẩn DC |
| `P03` | `F1: OUT` | `SW_MAIN (Công tắc ghi rõ DC ≥ 5A): IN` | Đỏ `20AWG` | Công tắc nguồn tổng (KHÔNG dùng KCD 250VAC suy diễn!) |
| `P04` | `SW_MAIN: OUT` | `Domino 5V_BUS (Cút nối PCT #1)` | Đỏ `20AWG` | Điểm chia 3 nhánh 5V song song |
| `P05` | `Domino 5V_BUS` | `SW_MOTOR (Công tắc ghi rõ DC ≥ 3A): IN` | Đỏ `20AWG` | Nhánh 1: Công tắc ngắt riêng Motor |
| `P06` | `SW_MOTOR: OUT` | `MOSFET D4184: VIN+` | Đỏ `20AWG` | Nguồn dương vào mạch MOSFET |
| `P07` | `MOSFET D4184: VOUT+` | `Motor TT 1:120: Cực M+` | Đỏ `20AWG` | Dây dương Motor *(cùng cực với Cathode vạch trắng của `D1`)* |
| `P08` | `MOSFET D4184: VOUT-` | `Motor TT 1:120: Cực M-` | Xanh dương `20AWG` | Cực âm đóng cắt Low-side *(cùng cực với Anode của `D1`)* |
| `P09` | `Motor TT: M+` ↔ `Motor TT: M-` | **`D1 (1N5822)` + `C3 (100nF 104)`** | Hàn sát cực motor | **Cathode (vạch trắng) → `M+` (`VOUT+`)**, **Anode → `M-` (`VOUT-`)** |
| `P10` | `Domino 5V_BUS` | `Thanh nguồn 5V_SERVO` + `C1 (1000µF/25V +)` + `C4 (104)` | Đỏ `20AWG` | Nhánh 2: Cấp thẳng 5V cho 3 Servo SG90 (kèm tụ chống sụt áp) |
| `P11` | `Thanh nguồn 5V_SERVO` | `SG90 #1 (V+ Đỏ)`, `SG90 #2 (V+ Đỏ)`, `SG90 #3 (V+ Đỏ)` | Đỏ (dây servo) | Tuyệt đối KHÔNG nối vào chân `5V` của ESP32! |
| `P12` | `Domino 5V_BUS` | `J_VIN (Jumper ngắt USB): IN` | Đỏ `20AWG` | Nhánh 3: Rút `J_VIN` khi cắm Micro-USB nạp code! |
| `P13` | `J_VIN: OUT` | `D2 (1N5822 hoặc 1N5819): Anode (không vạch)` | Đỏ | Diode chống cấp ngược từ nguồn ngoài sang USB |
| `P14` | `D2: Cathode (vạch trắng)` | `ESP32: VIN` + `C2 (470µF/16V +)` + `C5 (104)` | Đỏ | Áp vào `ESP32 VIN ≈ 4.75V` (≥ 4.5V cho LDO AMS1117) |

### 2.2. Hệ thống Mass hình sao — Star Ground (Chống nhiễu HX711 & chống reset)

| Mã dây | Điểm đầu (From) | Điểm cuối (To) | Màu / Cỡ dây | Nhánh mass |
| :-: | :--- | :--- | :--- | :--- |
| `G01` | `Jack DC Domino: Cực vỏ (-)` | `Domino STAR GROUND (Cút nối PCT #2)` | Đen `20AWG` | **Điểm mass gốc duy nhất** |
| `G02` | `MOSFET D4184: VIN-` | `Domino STAR GROUND` | Đen `20AWG` | Mass công suất Motor (đi thẳng, không qua ESP32/HX711!) |
| `G03` | `3× SG90 (GND Nâu)` + `C1 (-)` + `C4` | `Domino STAR GROUND` | Đen `20AWG` | Mass công suất Servo (đi thẳng về Star Ground!) |
| `G04` | `ESP32: GND` (trái & phải) + `C2 (-)` + `C5` | `Domino STAR GROUND` | Đen/Xám | Mass logic chính (đi riêng nhánh) |
| `G05` | `HX711: GND` | `ESP32: GND` → `STAR GROUND` | Đen Dupont ngắn | Mass analog 24-bit sạch, cách ly dòng xung motor/servo |
| `G06` | `OLED 0.96": GND`, `3× IR: GND`, `3× Nút: chân 2`, `R4 (10kΩ PD): chân 2`, `D4184 J1: GND` | `Thanh GND Logic` → `STAR GROUND` | Đen/Xám Dupont | Mass tín hiệu số |

### 2.3. Nguồn 3.3V Logic (Từ chân `3V3` của ESP32 — tổng tải `< 100mA`)

| Mã dây | Điểm đầu (From) | Điểm cuối (To) | Màu dây | Ghi chú |
| :-: | :--- | :--- | :--- | :--- |
| `L01` | `ESP32: 3V3` | `HX711: VCC` | Cam/Đỏ | Cấp 3.3V để chân `DT ≤ 3.3V` |
| `L02` | `ESP32: 3V3` | `OLED 0.96": VCC` | Cam/Đỏ | SSD1306 chạy native 3.3V |
| `L03` | `ESP32: 3V3` | `IR_BIN1: VCC`, `IR_BIN2: VCC`, `IR_BIN3: VCC` | Cam/Đỏ | **CẤM cấp 5V cho IR!** |
| `L04` | `ESP32: 3V3` | `R1 (10kΩ)`, `R2 (10kΩ)`, `R3 (10kΩ)` (đầu 1) | Cam/Đỏ | Đầu 2 của R1/R2/R3 nối vào `D34`, `D35`, `VP` tương ứng |

### 2.4. Bốn dây Load Cell 5kg → Module HX711

| Màu dây trên Load Cell 5kg (`dientu24hvn.com`) | Chân trên Module HX711 | Chức năng |
| :--- | :---: | :--- |
| **Đỏ (Red)** | **`E+`** | Excitation `+` |
| **Đen (Black)** | **`E-`** | Excitation `-` |
| **Trắng (White)** | **`A-`** | Signal `-` (kênh A) |
| **Xanh lá (Green)** | **`A+`** | Signal `+` (kênh A) |

> *Lưu ý*: Nếu sau khi hiệu chuẩn mà đặt vật lên cân số bị **âm** (giảm dần thay vì tăng), chỉ cần **đổi chỗ 2 dây `A+` (Xanh lá) và `A-` (Trắng)** hoặc đặt dấu `-` cho `CALIBRATION_FACTOR`.

---

## 3. Lưu ý chuyển đổi giữa cấu hình Wokwi (`src/main.cpp` hiện tại) và phần cứng thật

`src/main.cpp` hiện đang giữ nguyên cấu hình chạy PASS trên Wokwi (`IR_ACTIVE_LEVELS = {HIGH, HIGH, HIGH}`, `CALIBRATION_FACTOR = 420.0f`, `WIFI_SSID = "Wokwi-GUEST"`). **Trước khi nạp lên ESP32 thật**, sinh viên chỉ cần sửa đúng **3 hằng số** trong `src/main.cpp`:

1. **Dòng 49 (Cực tính 3 cảm biến IR LM393 thật — active-LOW)**:
   ```cpp
   const uint8_t IR_ACTIVE_LEVELS[IR_COUNT] = {LOW, LOW, LOW};
   ```
2. **Dòng 92 (Hệ số hiệu chuẩn Load Cell 5kg thật sau khi cân quả chuẩn 100g / 200g)**:
   ```cpp
   const float CALIBRATION_FACTOR = /* giá trị đo thực tế, thường quanh ~400–450 hoặc ~ -420 */;
   ```
3. **Dòng 114–115 (Wi-Fi 2.4GHz thực tế tại phòng thí nghiệm / nhà)**:
   ```cpp
   const char* WIFI_SSID     = "Ten_WiFi_2.4GHz";
   const char* WIFI_PASSWORD = "Mat_Khau_WiFi";
   ```
   *(Lưu ý: ESP32-WROOM-32 chỉ hỗ trợ Wi-Fi **2.4 GHz**, không bắt được băng tần 5 GHz.)*
