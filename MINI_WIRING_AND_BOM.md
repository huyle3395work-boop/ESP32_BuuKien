# SƠ ĐỒ ĐẤU ĐIỆN THỰC TẾ & DANH SÁCH MUA HÀNG MINI (≤ 1.000.000 VNĐ) — ESP32_BuuKien MINI

> **Phiên bản**: **MINI TIẾT KIỆM** — 1 băng chuyền mini (Motor TT 5V + 1 MOSFET 3.3V), 3 Servo SG90 (`FEEDER`, `LIGHT`, `NORMAL`), 3 Cảm biến IR (`IR_BIN1..3`), 1 Load Cell 5kg + HX711 (bàn cân độc lập), 1 OLED 0.96" I2C (3.3V), 1 ESP32 DevKit V1 (30 chân), nguồn 5V DC duy nhất.
>
> **Cảnh báo trung thực**: Kết quả build/test offline **KHÔNG** chứng minh mạch thật sẽ chạy ngay mà không cần hiệu chuẩn. Phải đo điện áp 5V khi có tải, kiểm tra cực tính & điện áp đầu ra của 3 IR, hiệu chuẩn lại `CALIBRATION_FACTOR` cho Load Cell 5kg thật và thử lực đẩy thực tế của SG90 với hộp mẫu ≤ 300g trước khi trình diễn.

---

## 1. Bảng kết nối GPIO thực tế trên **ESP32 DevKit V1 (30 chân)**

*(Tổng cộng chỉ dùng **14 chân sạch** — hoàn toàn né `GPIO5`, `GPIO15`, `GPIO12`, `GPIO2`; không cần PCF8574, không cần mạch chuyển mức I2C 3.3V↔5V vì OLED 0.96" chạy trực tiếp 3.3V!)*

| Chức năng (`src/main.cpp`) | GPIO | Ký hiệu DevKit V1 (30 chân) | Đấu nối phần cứng thật |
| :--- | :---: | :---: | :--- |
| `HX_DT` | `19` | `D19` | `HX711: DT` (cấp HX711 **3.3V** để `DT ≤ 3.3V`) |
| `HX_SCK` | `23` | `D23` | `HX711: SCK` |
| `OLED_SDA` | `21` | `D21` | `OLED 0.96" SSD1306 (0x3C): SDA` (chạy thẳng **3.3V**, không cần level shifter) |
| `OLED_SCL` | `22` | `D22` | `OLED 0.96" SSD1306 (0x3C): SCL` |
| `SERVO_FEEDER` | `18` | `D18` | Dây tín hiệu (cam/vàng) **SG90 #1** — đẩy hộp từ bàn cân sang băng chuyền (`90°` nghỉ tách hẳn bàn cân, `30°` đẩy) |
| `SERVO_LIGHT` | `16` | `RX2` | Dây tín hiệu **SG90 #2** — gạt `LIGHT` vào Máng 1 |
| `SERVO_NORMAL` | `17` | `TX2` | Dây tín hiệu **SG90 #3** — gạt `NORMAL` vào Máng 2 |
| `MOTOR_PIN` | `13` | `D13` | Chân `IN/PWM` **Module MOSFET 3.3V** (LR7843 / D4184) + **trở kéo xuống `10kΩ` về GND** |
| `IR_BIN1` | `34` | `D34` | `DO` Cảm biến IR #1 (trạm gạt `LIGHT`) + **trở kéo `10kΩ`** *(chân input-only không có pull nội)* |
| `IR_BIN2` | `35` | `D35` | `DO` Cảm biến IR #2 (trạm gạt `NORMAL`) + **trở kéo `10kΩ`** |
| `IR_BIN3` | `36` | `VP` | `DO` Cảm biến IR #3 (cuối băng `OVERLOAD`, không servo) + **trở kéo `10kΩ`** |
| `BTN_PLUS` | `32` | `D32` | Nút nhấn `+` (`INPUT_PULLUP`, chân kia nối `GND`) |
| `BTN_SET` | `14` | `D14` | Nút nhấn `SET` / Khôi phục `ERROR` (`INPUT_PULLUP`, chân kia nối `GND`) |
| `BTN_MINUS` | `33` | `D33` | Nút nhấn `-` (`INPUT_PULLUP`, chân kia nối `GND`) |

> **Lưu ý cực tính IR khi sang phần cứng thật**: Trong Wokwi, LDR xuất `HIGH` khi tối (`IR_ACTIVE_LEVELS = {HIGH, HIGH, HIGH}`). Với cảm biến IR thật (HW-488 / FC-51 chạy 3.3V, thường **active-LOW**), hãy đo điện áp `DO ≤ 3.3V` rồi đổi `IR_ACTIVE_LEVELS` sang `{LOW, LOW, LOW}` và dùng trở kéo lên `10kΩ` lên `3.3V`.

---

## 2. Sơ đồ cấp nguồn `5V` duy nhất & Chống sụt áp / chống motor tự chạy

```text
[Nguồn DC 5V công suất ≥ 3A–4A]
 (Chọn Adapter DC 5V–4A hoặc 5V–5A loại kín; KHÔNG lấy dòng motor/servo từ chân 5V ESP32!
  *Lưu ý nếu tận dụng củ sạc Xiaomi MDY-14-EC*: chỉ được xét mức mặc định 5V–3A (15W) đã xác minh,
   KHÔNG giả định có 90W; phải đo thực tế điện áp 5V bằng VOM khi Motor TT + 1 SG90 chạy đồng thời
   để chắc chắn áp không sụt dưới 4.7V làm reset ESP32!)
   │
   ├──► [Cầu chì 3A–4A] ──► [Công tắc nguồn tổng]
   │
   ├──► NHÁNH 1 (5V CÔNG SUẤT MOTOR TT)
   │      └──► [Công tắc ngắt riêng Motor (TẮT khi nạp code/tare)]
   │             └──► [Module MOSFET 3.3V (LR7843 / D4184)]
   │                    • SIG ◄── ESP32 GPIO13 + trở kéo xuống 10kΩ về GND
   │                    • OUT ──► [Motor giảm tốc TT 3–6V (chạy 5V)]
   │                                ├── Diode flyback 1N5822 / 1N5408 (vạch trắng về cực +)
   │                                └── Tụ gốm 0.1µF (104) hàn sát 2 cực motor
   │
   ├──► NHÁNH 2 (5V CÔNG SUẤT 3 SERVO SG90)
   │      └──► Tụ hóa 1000µF/16V + tụ gốm 0.1µF sát thanh nguồn servo
   │             └──► V+ (dây đỏ) của 3× Servo SG90 (FEEDER, LIGHT, NORMAL)
   │
   └──► NHÁNH 3 (5V LOGIC CHO ESP32)
          └──► Diode Schottky 1N5819 (hoặc công tắc/jumper ngắt VIN khi cắm USB) + Tụ 470µF/16V
                 └──► Chân VIN (5V) của ESP32 DevKit V1
                        └──► Chân 3V3 của ESP32 (chỉ cấp tải nhỏ < 150mA):
                               ├──► OLED 0.96" SSD1306 (3.3V)
                               ├──► HX711 + Load Cell 5kg (3.3V)
                               └──► 3× Cảm biến IR (3.3V) + 3 trở kéo 10kΩ

[STAR GROUND — MASS CHUNG]:
   Nối chung GND của Nguồn 5V, MOSFET, 3 Servo SG90, ESP32, OLED, HX711, 3 IR, 3 nút nhấn
   về một thanh domino mass chung (dây âm motor & servo đi thẳng về nguồn, không chạy qua đường GND của HX711).
```

---

## 3. Lưu ý cơ khí bắt buộc cho mô hình MINI (≤ 300g)

1. **Bàn cân độc lập 100%**: Load Cell 5kg gắn đế riêng, mặt cân mica/fomex phẳng đặt tách khe `3–5mm` trước đầu băng chuyền. **Không** gắn chung khung rung của băng chuyền.
2. **Servo `FEEDER` không chạm bàn cân khi cân**: Ở góc nghỉ `90°`, tay đẩy `FEEDER` phải lùi hoàn toàn ra phía sau mép bàn cân (cách hộp ít nhất `5–10mm`) để không gây sai số lên HX711 trong trạng thái `WEIGHING`.
3. **Hộp mẫu & lực đẩy SG90**:
   - **Không mặc định SG90 đẩy được mọi loại hộp tới 300g!** SG90 có mô-men thực tế nhỏ (`~1.2–1.6 kg·cm` ở 5V).
   - Dùng hộp mẫu **nhỏ gọn (VD `5×5×5 cm` hoặc `6×6×6 cm`)**, đáy bọc băng keo/nhựa trơn, mặt băng tải PVC/giấy nhẵn ít ma sát ngang, tay gạt ngắn (`5–7 cm`), và thử tải thực tế từng bước `50g → 100g → 200g → 300g`.
   - Ngưỡng phân loại `LIGHT (30–100g)`, `NORMAL (100–200g)`, `OVERLOAD (200–300g)` là **ngưỡng mô hình**; `OVERLOAD` đi thẳng cuối băng (không cần SG90 gạt).
4. **Phân biệt xác nhận cảm biến**: `IR_BIN1` và `IR_BIN2` đặt tại **trạm gạt**, `IR_BIN3` đặt tại **cuối băng** — firmware chỉ gửi `completed` sau khi cảm biến cuối chu trình xác nhận hộp đi qua/nhả sạch, và log minh bạch rằng không có cảm biến bên trong lòng máng.

---

## 4. Danh sách mua hàng cuối cùng — MỤC TIÊU ≤ 1.000.000 VNĐ

*(Không tính trùng linh kiện; giá mục tiêu tham khảo theo mặt bằng shop linh kiện điện tử VN như NShop/HShop/Shopee)*

### 4.1. Phần Điện tử & Nguồn

| STT | Linh kiện | SL | Thông số chọn mua | Giá mục tiêu (VNĐ) |
| :---: | :--- | :---: | :--- | :---: |
| 1 | **ESP32 DevKit V1 (30 chân)** + cáp USB data | 1 | Chip `ESP32-WROOM-32`, kiểm tra có đủ `D34/D35/VP/RX2/TX2/D13` | 105.000 |
| 2 | **Load Cell 5kg + Module HX711** | 1 bộ | Thanh nhôm 5kg 4 dây + mạch HX711 chạy được 3.3V | 65.000 |
| 3 | **OLED 0.96 inch I2C (`SSD1306`, `0x3C`)** | 1 | 4 chân (`GND/VCC/SCL/SDA`), chạy trực tiếp 3.3V | 55.000 |
| 4 | **Servo `SG90` 180°** (`FEEDER`, `LIGHT`, `NORMAL`) | 3 | Đúng loại `180°` (không mua `360°`); ưu tiên bản bánh răng nhựa tốt hoặc MG90S nếu dư ngân sách | 75.000 *(25k×3)* |
| 5 | **Cảm biến vật cản hồng ngoại IR** (`IR_BIN1..3`) | 3 | Loại `HW-488` hoặc `FC-51` chạy tốt ở 3.3V | 45.000 *(15k×3)* |
| 6 | **Motor giảm tốc TT `3–6V` (trục đôi/đơn 1:48 hoặc 1:120)** | 1 | Loại vàng phổ thông chạy êm ở 5V (ưu tiên tỷ số truyền `1:120` để chạy chậm, dễ gạt) | 25.000 |
| 7 | **Module MOSFET 1 kênh kích `3.3V`** | 1 | **`LR7843` (opto)** hoặc **`AOD4184 / D4184`** (cấm mua `IRF520`) | 25.000 |
| 8 | **Nguồn Adapter DC `5V – 4A` (hoặc `5V – 5A`)** + Jack DC cái vặn vít | 1 bộ | Nguồn 5V kín đủ dòng đỉnh cho Motor TT + 3 SG90 + ESP32 *(đo thực tế có tải ≥ 4.75V)* | 110.000 |
| 9 | **Nút nhấn nhả** (`PLUS`, `SET`, `MINUS`) | 3 | Loại `6×6mm` hoặc nút tròn nhỏ | 6.000 |
| 10 | **Bảo vệ & thụ động**: 2 công tắc (tổng + ngắt motor), 1 đế + cầu chì `3A–4A`, 1 diode `1N5822/1N5408`, 1 diode `1N5819`, tụ `1000µF/16V`, tụ `470µF/16V`, 2 tụ `0.1µF`, vỉ trở `10kΩ` (4 con dùng) | 1 gói | Bảo vệ chống nhiễu motor, chống sụt áp servo, chống tự chạy lúc boot | 40.000 |
| 11 | **Đấu nối**: Dây điện nguồn `AWG20` (1–2m), domino chia nguồn/mass, dây jumper đực-cái/đực-đực, board test hàn | 1 bộ | Không dùng dây jumper mỏng cho nhánh 5V motor & servo | 55.000 |
| | **Tạm tính Điện tử + Nguồn** | | | **~606.000 VNĐ** |

### 4.2. Phần Cơ khí tự chế (1 băng chuyền mini + 1 bàn cân độc lập + 3 máng)

| STT | Vật liệu cơ khí tự chế | SL | Gợi ý tiết kiệm | Giá mục tiêu (VNĐ) |
| :---: | :--- | :---: | :--- | :---: |
| 12 | **Tấm Fomex 5mm (hoặc Mica 3mm / gỗ ép mỏng)** làm khung băng chuyền, bàn cân độc lập và 3 máng | 1–2 tấm A3 | Fomex 5mm rất nhẹ, dễ cắt bằng dao rọc giấy, giá rẻ | 70.000 |
| 13 | **Con lăn tự chế** (ống PVC Ø27–34mm + trục thép/que gỗ/đũa inox + 4 vòng bi `608ZZ` hoặc bạc đỡ) | 1 bộ (2 trục) | Khớp trục motor TT trực tiếp bằng đầu nối nhựa/keo nến gia cố | 60.000 |
| 14 | **Dây đai băng tải mini** (bạt PVC mỏng / tấm lót chuột cắt dải / băng vải phủ nhựa trơn rộng ~8–10cm, dài ~55–65cm) | 1 dải | Bề mặt trên nhẵn để SG90 dễ gạt hộp ≤ 300g | 40.000 |
| 15 | **Keo dán (502/keo nến), ốc vít M3/M4, ốc chặn quá tải bàn cân, 6 hộp mẫu nhỏ (bìa carton + sỏi/cát cân đúng 60g, 150g, 250g)** | 1 bộ | Dùng thêm băng keo trong dán đáy hộp để giảm ma sát | 50.000 |
| | **Tạm tính Cơ khí tự chế** | | | **~220.000 VNĐ** |

### 4.3. Tổng ngân sách dự kiến

| Hạng mục | Chi phí mục tiêu (VNĐ) |
| :--- | :---: |
| Điện tử + Nguồn 5V + Bảo vệ + Dây nối | **~606.000 VNĐ** |
| Cơ khí tự chế (1 băng chuyền + bàn cân độc lập + 3 máng) | **~220.000 VNĐ** |
| Dự phòng phát sinh (ship / linh kiện dự phòng 1 SG90 + 1 IR) | **~100.000 VNĐ** |
| **TỔNG CỘNG DỰ KIẾN** | **~926.000 VNĐ (≤ 1.000.000 VNĐ ✅)** |

> **Các món KHÔNG cần mua ở bản MINI**: Motor thứ 2, MOSFET thứ 2, nguồn 12V, 2 mạch Buck 12V→5V, PCF8574, 3 LED trạng thái, LCD 1602, mạch chuyển mức I2C, 3 Servo MG996R, 3 cảm biến IR dư, Load Cell 10kg.

---

## 5. Hướng dẫn Rollback về phiên bản cũ (2 băng chuyền — 4 mức)

Toàn bộ phiên bản trước khi chuyển sang MINI (gồm firmware, `diagram.json`, `platformio.ini`, Node-RED flow cũ và bản lưu trữ CSV 4 mức) đã được sao lưu đầy đủ tại `backups/pre-mini-redesign-20261124/`:
- **Khôi phục project về bản 2 băng chuyền / 4 mức**:
  ```powershell
  powershell -ExecutionPolicy Bypass -File backups\pre-mini-redesign-20261124\rollback.ps1
  ```
- **Lưu trữ CSV cũ**: File `C:\Users\lequo\.node-red\parcel-data\parcel-history.csv` (4 mức cũ) vẫn được giữ nguyên vẹn không xóa; bản MINI ghi riêng sang `C:\Users\lequo\.node-red\parcel-data\parcel-history-mini.csv`.
