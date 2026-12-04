# SƠ ĐỒ ĐẤU DÂY PHẦN CỨNG THẬT & DANH SÁCH MUA HÀNG (BOM) — ESP32_BuuKien

> **CẢNH BÁO KỸ THUẬT QUAN TRỌNG**:
> 1. File `diagram.json` hiện tại là **mạch mô phỏng Wokwi** (đã PASS kiểm thử mô phỏng) — **KHÔNG phải** sơ đồ đấu dây trực tiếp cho phần cứng thật.
> 2. **KHÔNG khẳng định mạch thật sẽ chạy ngay chỉ vì Wokwi đã PASS.** Phần cứng thật chịu ảnh hưởng của dòng khởi động/kẹt trục motor, sụt áp nguồn 5V servo, nhiễu điện từ (EMI) sang HX711, điện áp pull-up I2C, mức logic active-LOW/HIGH của cảm biến IR, độ rung cơ khí bàn cân, lực ma sát băng tải và mô-men thực tế của MG996R — tất cả **bắt buộc phải đo kiểm từng khối trên mạch thật** trước khi chạy liên hoàn.
> 3. **Chưa có thông số dòng khởi động / dòng kẹt trục (inrush / stall current) thực tế của 2 motor DC 12V**, vì vậy **chưa thể chốt chính thức** adapter 12V–5A có đủ tải hay không và **chưa thể chốt trị số cầu chì cuối cùng** trước khi có datasheet hoặc đo thực tế motor.

---

## 1. Phân biệt rõ: Linh kiện MÔ PHỎNG (`diagram.json`) vs. Linh kiện THẬT

| # | Thành phần trong `diagram.json` (Wokwi) | Phần cứng THẬT tương ứng | Khác biệt kỹ thuật bắt buộc phải xử lý |
| :---: | :--- | :--- | :--- |
| 1 | `wokwi-hx711` (`type="5kg"`) | **Load Cell thanh 10 kg** + module **HX711** | Wokwi không hỗ trợ `type="10kg"`, nên `diagram.json` giữ `"5kg"`. Mạch thật dùng **10kg** để chịu tổng tải `(băng chuyền cân + hộp tối đa 5kg)`. **Phải hiệu chuẩn lại `CALIBRATION_FACTOR`** bằng quả cân chuẩn (hệ số `420.0` chỉ đúng trên Wokwi) và cấp HX711 **3.3V** để chân `DT` an toàn với ESP32. |
| 2 | 2 LED `M1_RUN` (`GPIO13`) & `M2_RUN` (`GPIO25`) + 2 trở 220Ω | **2 Motor DC giảm tốc 12V** + **2 Module MOSFET kích mức 3.3V** (VD: `LR7843` opto hoặc `AOD4184/D4184`) | LED trên Wokwi chỉ mô phỏng tín hiệu điều khiển logic, không có tải công suất hay xung ngược. Mạch thật dùng nguồn **12V riêng**, thêm **diode flyback (1N5822/1N5408)**, **tụ dập nhiễu `0.1µF`**, **trở kéo xuống `10kΩ`** và **công tắc ngắt nguồn motor**. **Tuyệt đối không mua module IRF520** (không mở bão hòa ở 3.3V). |
| 3 | *(Không có trên Wokwi)* | **Module mở rộng I2C `PCF8574` (`0x20`)** + **3 LED trạng thái** (Xanh/Đỏ/Vàng) + 3 trở 220Ω–330Ω | Wokwi không có linh kiện `wokwi-pcf8574` sẵn; firmware `src/main.cpp` đã lập trình sẵn driver `PCF8574` tại `0x20`, điều khiển **active-LOW** (`P0=GREEN`, `P1=RED`, `P2=YELLOW`). Lưu ý kiểm tra đúng chip `PCF8574` (`0x20`), không nhầm sang `PCF8574A` (`0x38`). |
| 4 | 6 module `wokwi-photoresistor-sensor` (LDR) + 6 trở kéo xuống 10kΩ | **6 Cảm biến hồng ngoại (IR)** (`IR_IN`, `IR_SCALE`, `IR_BIN1..4`) | Wokwi dùng LDR xuất mức **HIGH** khi tối. Đa số cảm biến IR thật (HW-488 / FC-51 / E18-D80NK) xuất **active-LOW** khi có vật. **Bắt buộc đo điện áp chân `DO`** đảm bảo ≤ `3.3V` trước khi nối ESP32; với `GPIO34/35/36/39` (không có pull nội) phải có trở kéo ngoài `10kΩ` phù hợp. Khi chạy mạch thật cần đổi `IR_ACTIVE_LEVELS[]` trong firmware (sau khi test cảm biến). |
| 5 | 3 `wokwi-servo` nối trực tiếp `esp:5V` | **3 Servo `MG996R` 180°** cấp từ **Buck 12V→5V riêng ≥ 5A** | **TUYỆT ĐỐI KHÔNG cấp 3 servo từ chân 5V/VIN của ESP32** (gây sụt áp reset ESP32, cháy diode/ổn áp trên board). Phải cấp từ mạch Buck 5V riêng có tụ hóa `1000µF/16V`, nối chung GND với ESP32. |
| 6 | `wokwi-lcd1602` (`0x27`) nối thẳng `SDA/SCL` vào `esp:21/22` | **LCD 1602 I2C** cấp **5V** + **Mạch chuyển mức I2C `3.3V ↔ 5V`** (BSS138) | Mạch I2C backpack của LCD 1602 thường gắn sẵn trở kéo lên `4.7kΩ` lên **5V**. Phải dùng VOM đo điện áp `SDA`/`SCL` trên LCD khi cấp 5V; nếu đo ra `~5V` thì **bắt buộc qua mạch chuyển mức 3.3V↔5V** trước khi nối vào `GPIO21/22` ESP32. |
| 7 | `board-esp32-devkit-c-v4` (38 chân) | **ESP32 DevKit V1 (30 chân)** (hoặc 38 chân) | Đã đối chiếu đủ cả **18/18 GPIO** đều có trên **DOIT ESP32 DevKit V1 30 chân chuẩn** (xem Mục 2). Tuy nhiên ngoài thị trường có nhiều bản nhái 30 chân khác sơ đồ in chữ → **phải đối chiếu ảnh sơ đồ chân của shop trước khi mua**. |

---

## 2. Kiểm tra đầy đủ 18 GPIO trên **ESP32 DevKit V1 (30 chân chuẩn DOIT)**

> Khi nhìn mặt trên board **DOIT ESP32 DevKit V1 (30 chân)** với cổng Micro-USB hướng xuống dưới: **15 chân bên trái** (`EN, VP, VN, D34, D35, D32, D33, D25, D26, D27, D14, D12, D13, GND, VIN`) và **15 chân bên phải** (`D23, D22, TX0, RX0, D21, D19, D18, D5, TX2, RX2, D4, D2, D15, GND, 3V3`).

| Chức năng trong `src/main.cpp` | GPIO | Ký hiệu in trên DevKit V1 (30 chân) | Hàng chân | Có trên bản 30 chân? | Ghi chú điện & An toàn phần cứng |
| :--- | :---: | :---: | :---: | :---: | :--- |
| `HX_DT` (HX711 Data) | `19` | `D19` | Phải #6 | **CÓ** | Input 3.3V từ HX711 (cấp HX711 3.3V) |
| `HX_SCK` (HX711 Clock) | `23` | `D23` | Phải #1 | **CÓ** | Output 3.3V sang HX711 |
| `IR_IN` (Đầu vào băng 1) | `27` | `D27` | Trái #10 | **CÓ** | Input 3.3V (không nối tín hiệu 5V trực tiếp) |
| `IR_SCALE` (Vị trí bàn cân) | `39` | **`VN`** | Trái #3 | **CÓ** | **Chỉ Input, KHÔNG có pull-up/down nội** → cần trở kéo ngoài `10kΩ` |
| `IR_BIN1` (Trạm gạt EMPTY) | `34` | `D34` | Trái #4 | **CÓ** | **Chỉ Input, KHÔNG có pull nội** → cần trở kéo ngoài `10kΩ` |
| `IR_BIN2` (Trạm gạt MEDIUM) | `35` | `D35` | Trái #5 | **CÓ** | **Chỉ Input, KHÔNG có pull nội** → cần trở kéo ngoài `10kΩ` |
| `IR_BIN3` (Trạm gạt HEAVY) | `36` | **`VP`** | Trái #2 | **CÓ** | **Chỉ Input, KHÔNG có pull nội** → cần trở kéo ngoài `10kΩ` |
| `IR_BIN4` (Cuối băng OVERLOAD) | `26` | `D26` | Trái #9 | **CÓ** | Input 3.3V |
| `MOTOR1` (Băng chuyền cân) | `13` | `D13` | Trái #13 | **CÓ** | Output 3.3V → MOSFET 1 (`IN`/`PWM`) + **trở kéo xuống `10kΩ` về GND** |
| `MOTOR2` (Băng chuyền phân loại) | `25` | `D25` | Trái #8 | **CÓ** | Output 3.3V → MOSFET 2 (`IN`/`PWM`) + **trở kéo xuống `10kΩ` về GND** |
| `SERVO1` (Gạt EMPTY) | `18` | `D18` | Phải #7 | **CÓ** | Tín hiệu PWM 50Hz → dây cam/vàng Servo 1 |
| `SERVO2` (Gạt MEDIUM) | `16` | **`RX2`** | Phải #10 | **CÓ** | Tín hiệu PWM 50Hz → dây cam/vàng Servo 2 |
| `SERVO3` (Gạt HEAVY) | `17` | **`TX2`** | Phải #9 | **CÓ** | Tín hiệu PWM 50Hz → dây cam/vàng Servo 3 |
| `I2C SDA` (LCD + PCF8574) | `21` | `D21` | Phải #5 | **CÓ** | Nối thẳng `PCF8574:SDA` (3.3V) & chân `LV1` mạch chuyển mức → `HV1` (`LCD:SDA`) |
| `I2C SCL` (LCD + PCF8574) | `22` | `D22` | Phải #2 | **CÓ** | Nối thẳng `PCF8574:SCL` (3.3V) & chân `LV2` mạch chuyển mức → `HV2` (`LCD:SCL`) |
| `BTN_PLUS` (Tăng ngưỡng) | `32` | `D32` | Trái #6 | **CÓ** | `INPUT_PULLUP`, đầu còn lại nối `GND` |
| `BTN_SET` (Cài đặt / Reset lỗi) | `14` | `D14` | Trái #11 | **CÓ** | `INPUT_PULLUP`, đầu còn lại nối `GND` |
| `BTN_MINUS` (Giảm ngưỡng) | `33` | `D33` | Trái #7 | **CÓ** | `INPUT_PULLUP`, đầu còn lại nối `GND` |

- **Các chân strapping nguy hiểm / không dùng**: `GPIO12 (D12)`, `GPIO5 (D5)`, `GPIO15 (D15)`, `GPIO2 (D2)` đều **để trống hoàn toàn** (không đấu vào motor hay cảm biến).
- **Chân còn dư sạch**: `GPIO4 (D4)` còn trống dự phòng.
- **Lưu ý khi mua ESP32**: Kiểm tra đúng dòng **ESP32-WROOM-32** (không mua nhầm ESP32-S2/S3/C3) và kiểm tra ảnh in chữ trên board có đủ **`VP`, `VN`, `RX2`, `TX2`**. Nếu shop bán bản **38 chân (DevKitC V4)** giá tương đương cũng dùng hoàn toàn tương thích.

---

## 3. Phân tích dòng điện & Sơ đồ nối nguồn `12V / 5V / 3.3V` và `GND`

### 3.1. Kiểm tra dòng khởi động / kẹt trục (CHƯA THỂ CHỐT 5A KHI CHƯA CÓ THÔNG SỐ MOTOR)

Tổng dòng phía `12V` khi hệ thống hoạt động được tính theo công thức:
$$I_{12\text{V, đỉnh}} = I_{\text{Motor1, đỉnh}} + I_{\text{Motor2, đỉnh}} + \frac{5\text{V} \times I_{\text{Servo, đỉnh}} + 5\text{V} \times I_{\text{Logic}}}{12\text{V} \times \eta_{\text{buck}}}$$

*(Lấy hiệu suất mạch Buck $\eta_{\text{buck}} \approx 0.85$)*:

| Nhánh tải | Điện áp | Dòng hoạt động ước tính | Dòng đỉnh / kẹt trục ước tính | Tình trạng xác minh |
| :--- | :---: | :---: | :---: | :--- |
| **Motor 1 (Băng cân)** | `12V` | *Chưa rõ model* (VD: GA25-370 ~0.2–0.5A; JGB37-520 ~0.4–1.0A) | *Chưa có thông số thật* (GA25-370 kẹt ~1.5–2.5A; JGB37-520 kẹt ~3–5A+) | **CHƯA XÁC MINH** |
| **Motor 2 (Băng phân loại)** | `12V` | *Chưa rõ model* | *Chưa có thông số thật* | **CHƯA XÁC MINH** |
| **3× Servo MG996R** *(firmware chỉ gạt tối đa 1 servo/lần, nhưng 2 servo còn lại vẫn giữ vị trí)* | `5V` | ~0.3A – 0.8A (khi 1 con gạt nhẹ) | **~1.5A – 2.5A** (1 con kẹt trục/gạt hộp nặng) → quy đổi phía `12V`: **~0.75A – 1.25A** | Tham khảo datasheet MG996R |
| **ESP32 (WiFi TX) + HX711 + PCF8574 + 3 LED + 6 IR + LCD** | `5V / 3.3V` | ~0.25A – 0.45A | ~0.6A đỉnh WiFi → quy đổi phía `12V`: **~0.3A** | Ước tính chuẩn |

> **KẾT LUẬN VỀ NGUỒN & CẦU CHÌ**:
> - Vì **chưa biết dòng chạy có tải và dòng kẹt trục (stall current) thực tế của 2 motor 12V**, **chưa thể khẳng định Adapter DC 12V–5A đủ tải** (ví dụ: nếu bạn mua 2 motor GA25-370 60RPM loại nhẹ ăn kẹt ~1.5A/con thì tổng lúc `TRANSFERRING` chạy cả 2 motor + logic vẫn trong vùng 5A; nhưng nếu mua loại JGB37-520 ăn kẹt 3–4A/con thì 2 motor khởi động cùng lúc sẽ vượt 5A làm sập nguồn!).
> - **Chưa chốt trị số cầu chì cuối cùng**: cần hỏi shop thông số `No-load current` và `Stall current` của đúng mã motor bạn định mua (hoặc đo thực tế bằng đồng hồ ampe DC), sau đó mới chốt:
>   - Nguồn `12V–5A` (nếu tổng dòng đỉnh < `4A`) hay nâng lên `12V–8A / 12V–10A`.
>   - Cầu chì tổng & cầu chì riêng nhánh motor (chọn cầu chì loại **chậm nổ — slow-blow** lớn hơn dòng làm việc bình thường khoảng `1.25–1.5×` và nhỏ hơn dòng định mức nguồn/dây dẫn).

### 3.2. Bảng phân phối nguồn `12V / 5V / 3.3V / GND`

| Đường nguồn | Nguồn cung cấp | Thiết bị được cấp | Bắt buộc phải có |
| :--- | :--- | :--- | :--- |
| **`12V_MAIN`** | Adapter DC 12V loại kín (cỡ dòng chốt sau khi có thông số motor) | Đầu vào Buck 5V Servo, Đầu vào Buck 5V Logic, và nhánh Công tắc Motor | Cầu chì tổng (trị số chốt sau khi đo dòng motor) + Công tắc nguồn tổng |
| **`12V_MOTOR`** | Sau **Công tắc ngắt nguồn Motor** (tách từ `12V_MAIN`) | `V+` của Module MOSFET 1 (`Motor 1`) và Module MOSFET 2 (`Motor 2`) | **Công tắc ngắt riêng Motor** (luôn TẮT khi nạp code/test cảm biến) + Cầu chì nhánh motor + Diode flyback + Tụ `0.1µF` sát cực motor |
| **`5V_SERVO`** | **Buck 12V→5V #1 (dòng ≥ 5A, XL4015/SZBK07 có tản nhiệt)** | `V+` (dây đỏ) của **3× Servo MG996R**, `VCC` của **LCD 1602 I2C**, chân `HV` của **Mạch chuyển mức I2C** | **Chỉnh đúng `5.0V` bằng VOM trước khi cắm tải!** Tụ hóa `1000µF/16V` + tụ gốm `0.1µF` ngay ngõ ra; cầu chì nhánh servo `3A–5A` |
| **`5V_LOGIC`** | **Buck 12V→5V #2 riêng (2A–3A, LM2596/MP1584)** | Chân **`VIN`** của ESP32 DevKit V1 *(và nguồn 5V cho IR nếu loại IR bắt buộc cấp 5V)* | **Chỉnh đúng `5.0V` bằng VOM trước khi cắm ESP32!** Tụ lọc `470µF/16V`. **Không cắm đồng thời `VIN` và USB máy tính** khi chưa có công tắc/jumper ngắt `VIN` |
| **`3.3V_LOGIC`** | Chân **`3V3`** của ESP32 (chỉ tải dòng nhỏ < 200mA tổng) | `VCC` **PCF8574**, anode (qua trở) **3 LED trạng thái**, `VCC` **HX711**, chân `LV` **Mạch chuyển mức I2C**, `VCC` **6× IR** *(nếu loại chạy tốt ở 3.3V)* + trở kéo `10kΩ` | Không bao giờ nối servo hay motor vào `3V3` |
| **`GND` (Star Ground)** | Thanh đấu nối (Domino/bus âm chung) ngay cọc âm Adapter 12V | Nối chung `GND` của Adapter 12V, 2 Buck 5V, 2 MOSFET, 3 Servo, ESP32, PCF8574, HX711, LCD, Level Shifter, 6 IR, 3 nút nhấn | **Đấu hình sao (Star Ground)**: dây âm công suất của 2 motor và 3 servo đi trực tiếp bằng dây to (AWG18–20) về thanh mass nguồn — **không** đi xuyên qua dây mass mỏng của ESP32/HX711 |

---

## 4. Sơ đồ đấu nối chi tiết từng khối phần cứng thật

### 4.1. Sơ đồ đấu `PCF8574 (0x20)` + `3 LED trạng thái (Active-LOW)` + `LCD 1602 I2C (0x27)`

```text
                       [ESP32 DevKit V1 (30 chân)]
                        │ 3V3   │ GND   │ GPIO21 (SDA)  │ GPIO22 (SCL)
                        │       │       │               │
      ┌─────────────────┼───────┼───────┼───────────────┼──────────────────────┐
      │ (Phía 3.3V)     │       │       │               │                      │
      ▼                 ▼       ▼       ▼               ▼                      │
  [3 LED Active-LOW]  [PCF8574 Module - Địa chỉ 0x20]   [Mạch chuyển mức I2C]  │
  3.3V─[220Ω]─(GREEN)─► P0     VCC ◄── 3.3V              LV  ◄── 3.3V          │
  3.3V─[220Ω]─(RED)───► P1     GND ◄── GND               GND ◄── GND           │
  3.3V─[220Ω]─(YELLOW)► P2     SDA ◄── GPIO21            LV1 ◄─► GPIO21 (SDA)  │
                               SCL ◄── GPIO22            LV2 ◄─► GPIO22 (SCL)  │
  (Chú ý chiều LED:            A0=A1=A2 = GND (0x20)     ────────────────────  │
   Anode (+) về phía trở       P3..P7: để trống          HV  ◄── 5V_SERVO/LCD  │
   3.3V, Cathode (-) nối                                 GND ◄── GND           │
   vào P0/P1/P2 của PCF8574)                             HV1 ◄─► LCD1602 SDA   │
                                                         HV2 ◄─► LCD1602 SCL   │
                                                                 │             │
                                                         [LCD 1602 I2C (0x27)] │
                                                         VCC ◄── 5V_SERVO/LCD  │
                                                         GND ◄── GND           │
```

**Kiểm tra bắt buộc trước khi bật nguồn khối I2C**:
1. Kiểm tra mã IC trên module mở rộng: **`PCF8574` / `PCF8574T`** (địa chỉ gốc `0x20` khi `A0=A1=A2=LOW`); nếu mua trúng **`PCF8574A` / `PCF8574AT`** thì địa chỉ gốc là **`0x38`** (không trùng LCD `0x27`, nhưng phải chạy thử I2C Scanner trước).
2. Đo điện áp `SDA` và `SCL` phía LCD khi cấp `5V` (chưa nối ESP32): luôn đi qua mạch chuyển mức `3.3V ↔ 5V` để bảo vệ `GPIO21/22`.
3. Kiểm tra độ sáng **LED Xanh lá** ở `3.3V` với trở `220Ω` (chọn LED 5mm xanh lá phổ thông `Vf ≈ 2.0–2.2V`, tránh loại siêu sáng xanh ngọc `Vf > 3.0V` sẽ mờ ở `3.3V`).

---

### 4.2. Sơ đồ nối `2 Module MOSFET (3.3V)` và `2 Motor DC 12V`

*(Áp dụng cho module MOSFET 1 kênh hỗ trợ kích `3.3V` như **LR7843 có opto** hoặc **AOD4184 / D4184**; dây nguồn công suất dùng cỡ `AWG18–20`)*

```text
[12V_MAIN] ──► [Cầu chì nhánh Motor*] ──► [Công tắc ngắt Motor (TẮT khi nạp code)]
                                                   │
                     ┌─────────────────────────────┴─────────────────────────────┐
                     ▼                                                           ▼
           [Module MOSFET #1 (Motor 1)]                                [Module MOSFET #2 (Motor 2)]
           • DC+ / VIN+ ◄── 12V_MOTOR                                  • DC+ / VIN+ ◄── 12V_MOTOR
           • DC- / GND  ◄── GND (dây to về thanh mass nguồn)           • DC- / GND  ◄── GND (dây to về thanh mass nguồn)
           • PWM / SIG  ◄── ESP32 GPIO13 (D13)                         • PWM / SIG  ◄── ESP32 GPIO25 (D25)
               └── [Trở kéo xuống 10kΩ] ──► GND                           └── [Trở kéo xuống 10kΩ] ──► GND
           • GND tín hiệu ◄── ESP32 GND                                • GND tín hiệu ◄── ESP32 GND
           • OUT+ / OUT- ──► [Motor DC 12V #1 — Băng cân]              • OUT+ / OUT- ──► [Motor DC 12V #2 — Băng phân loại]
                               ├── Diode 1N5822/1N5408 (vạch trắng/Cathode về cực +)
                               └── Tụ gốm 0.1µF (104) hàn sát 2 cực motor
```

- **Lưu ý chiều quay**: Nếu motor quay ngược chiều băng chuyền, chỉ cần đảo 2 dây `+`/`-` tại 2 cực motor (đồng thời giữ đúng chiều diode flyback: **vạch trắng Cathode nối phía `+` của motor**).
- **Tránh mua nhầm**: **KHÔNG dùng module `IRF520`** (`Vgs(th)` quá cao, ESP32 3.3V không mở hết dẫn tới motor yếu và MOSFET nóng bỏng). Phải chọn đúng **`LR7843`** hoặc **`AOD4184 / D4184`** ghi rõ hỗ trợ kích `3.3V`.

---

### 4.3. Sơ đồ nối `HX711` và `Load Cell 10kg`

```text
[Thanh Load Cell 10kg — đặt độc lập dưới khung băng chuyền 1]
   • Dây Đỏ   (Excitation +) ──► HX711: E+
   • Dây Đen  (Excitation -) ──► HX711: E-
   • Dây Trắng (Signal -)    ──► HX711: A-
   • Dây Xanh (Signal +)     ──► HX711: A+
   (Kiểm tra bằng VOM trước khi hàn: R(Đỏ-Đen) ≈ 1kΩ, R(Trắng-Xanh) ≈ 1kΩ;
    mũi tên chỉ chiều lực trên thân thanh Load Cell hướng XUỐNG DƯỚI!)

[Module HX711] ──► [ESP32 DevKit V1]
   • VCC ◄── ESP32 3V3  (cấp 3.3V để mức logic DT ≤ 3.3V an toàn cho ESP32)
   • GND ◄── ESP32 GND  (đi dây riêng sạch, KHÔNG chung dây dòng lớn của motor)
   • DT  ──► ESP32 GPIO19 (D19)
   • SCK ◄── ESP32 GPIO23 (D23)
```

- **Lưu ý cơ khí bắt buộc**:
  1. Gắn **ốc chặn hành trình cơ khí (overload stop)** dưới bàn cân chừa khe hở `1–2mm` để chống gãy/cong Load Cell nếu đặt quá tải.
  2. Khung băng chuyền 1 (cân) **tách rời hoàn toàn** khỏi khung băng chuyền 2; dây điện từ Motor 1 và `IR_SCALE` đi võng mềm để không tạo lực kéo giả.
  3. Nếu đặt quả cân chuẩn mà giá trị HX711 bị âm → đổi 2 dây `A+` và `A-` (hoặc đảo dấu khi hiệu chuẩn `CALIBRATION_FACTOR`).

---

### 4.4. Lưu ý đấu nối `6 Cảm biến IR` (`IR_IN`, `IR_SCALE`, `IR_BIN1..4`)
- Nếu dùng loại **HW-488 / FC-51 (LM393)** chạy ổn định ở `3.3V`:
  - `VCC` → `3.3V_LOGIC`, `GND` → `GND`, `DO` → `GPIO27 / 39 / 34 / 35 / 36 / 26`.
  - Gắn thêm **trở kéo lên `10kΩ` lên `3.3V`** cho ít nhất 4 chân input-only `GPIO34, 35, 36 (VP), 39 (VN)` (đặc biệt bắt buộc nếu module dùng ngõ ra open-collector như `E18-D80NK`).
- Nếu dùng cảm biến bắt buộc cấp **`5V`** (VD: `E18-D80NK` NPN):
  - `VCC` (Nâu) → `5V_LOGIC`, `GND` (Xanh dương) → `GND`, `OUT` (Đen, cực thu hở NPN) → nối về GPIO ESP32 **KÈM trở kéo lên `10kΩ` lên `3.3V`** (đo VOM xác nhận lúc không có vật `OUT ≈ 3.3V`, lúc có vật `OUT ≈ 0V`). **Tuyệt đối không dùng loại `E18-D80NK` PNP 5V nối thẳng vào ESP32!**

---

## 5. Checklist mua hàng cuối cùng (KHÔNG tính trùng linh kiện)

### 5.1. Danh sách BẮT BUỘC phải mua (Mandatory)

| STT | Nhóm | Tên linh kiện | SL | Thông số kỹ thuật cần chọn khi mua |
| :---: | :--- | :--- | :---: | :--- |
| 1 | Điều khiển | **ESP32 DevKit V1 (30 chân)** *(hoặc DevKitC V4 38 chân)* | **1** | Chip **ESP32-WROOM-32**, ảnh board có đủ `VP (36)`, `VN (39)`, `RX2 (16)`, `TX2 (17)`; kèm cáp USB truyền dữ liệu |
| 2 | Mở rộng LED | **Module I2C `PCF8574`** | **1** | Đúng IC **`PCF8574 / PCF8574T`** (địa chỉ `0x20` khi A0=A1=A2=0), hoạt động ở `3.3V` |
| 3 | Trạm cân | **Load Cell thanh `10 kg`** + **Module `HX711`** | **1 bộ** | Thanh cân nhôm 4 dây định mức **10 kg**; module HX711 có thể chạy ổn ở `3.3V` (ưu tiên loại có bọc chống nhiễu hoặc tách mass tốt) |
| 4 | Cảm biến vị trí | **Cảm biến hồng ngoại IR** (`IR_IN`, `IR_SCALE`, `IR_BIN1..4`) | **6** | Loại **HW-488 / FC-51** chạy tốt ở `3.3V` (đầu ra ≤ `3.3V`), HOẶC **E18-D80NK loại NPN** (chống nhiễu ánh sáng tốt hơn, dùng trở kéo `10kΩ` lên `3.3V`) |
| 5 | Truyền động | **Motor DC giảm tốc `12V`** | **2** | Tốc độ chậm ~`40–80 RPM` (VD: `GA25-370 12V 60RPM` hoặc `JGB37-520`). **Hỏi rõ shop dòng không tải & dòng kẹt trục trước khi mua nguồn 12V!** |
| 6 | Driver Motor | **Module MOSFET 1 kênh kích `3.3V`** | **2** | Loại **`LR7843` (có opto cách ly)** hoặc **`AOD4184 / D4184`** dòng ≥ `10A–15A`, kích mức `3.3V`. **Cấm mua `IRF520`** |
| 7 | Cơ cấu gạt | **Servo `MG996R` góc quay `180°`** | **3** | Bánh răng kim loại, **đúng loại `180°`** (không lấy bản `360°` quay liên tục) |
| 8 | Hiển thị | **LCD `1602` gắn sẵn module `I2C`** (`0x27`) | **1** | Có biến trở chỉnh tương phản, địa chỉ mặc định `0x27` |
| 9 | Bảo vệ I2C | **Mạch chuyển mức logic 2 chiều `3.3V ↔ 5V` (4 kênh, BSS138)** | **1** | Dùng cách ly điện áp `SDA/SCL` giữa LCD 1602 (`5V`) và ESP32 (`3.3V`) |
| 10 | Đèn & Nút | **LED 5mm** (1 Xanh lá thường `Vf≈2.1V`, 1 Đỏ, 1 Vàng) | **3** | Tổng 3 con cho 3 trạng thái trên `PCF8574` (`P0/P1/P2`) |
| 11 | Đèn & Nút | **Nút nhấn nhả** (`PLUS`, `SET`, `MINUS`) | **3** | Loại 2 chân hoặc 4 chân (`6×6mm` hoặc nút nhấn gắn vỏ hộp) |
| 12 | Linh kiện thụ động | **Điện trở `220Ω` (1/4W)** | **3** *(nên mua vỉ 10 con dự phòng)* | Hạn dòng cho 3 LED trên `PCF8574` |
| 13 | Linh kiện thụ động | **Điện trở `10kΩ` (1/4W)** | **8** *(nên mua vỉ 10–20 con)* | **2 con** kéo xuống chân kích 2 MOSFET (`GPIO13/25`) + **6 con** kéo cho 6 chân IR (`GPIO27/39/34/35/36/26`) |
| 14 | Nguồn chính | **Adapter DC `12V` loại kín** *(dự kiến `5A`, chốt cỡ dòng sau mục #5)* + **Jack DC cái có vít vặn (`5.5×2.1mm`)** | **1 bộ** | Nếu tổng dòng đỉnh 2 motor + 1.5A > `4.5A`, đổi sang loại `12V–8A` hoặc `12V–10A` |
| 15 | Hạ áp Servo | **Mạch Buck `12V → 5V` dòng ≥ `5A`** (VD: **`XL4015 5A`** có tản nhiệt nhôm) | **1** | Dành riêng cho **3 Servo MG996R** + LCD 1602 |
| 16 | Hạ áp Logic | **Mạch Buck `12V → 5V` riêng `2A–3A`** (VD: **`LM2596`** hoặc **`MP1584`**) | **1** | Dành riêng cấp nguồn sạch cho **ESP32 (`VIN`)** |
| 17 | Bảo vệ & Lọc nguồn | **Cầu chì ống + Đế cầu chì** (tổng + nhánh motor + nhánh servo) | **2–3 bộ** | *Trị số ampe cầu chì tổng & motor chốt sau khi có thông số dòng motor thật*; nhánh servo dùng `3A–5A` |
| 18 | Bảo vệ & Lọc nguồn | **Công tắc gạt / công tắc bập bênh ≥ `10A`** | **2** | **1** công tắc nguồn tổng `12V` + **1** công tắc ngắt riêng nguồn `12V_MOTOR` |
| 19 | Bảo vệ & Lọc nguồn | **Diode xung ngược `1N5822` (3A Schottky) hoặc `1N5408` (3A)** | **2** | Mắc ngược song song sát 2 cực của Motor 1 và Motor 2 |
| 20 | Bảo vệ & Lọc nguồn | **Tụ hóa `1000µF / 16V`** (`1` cho rail `5V_SERVO`) + **Tụ hóa `470µF / 16V`** (`1` cho rail `5V_LOGIC`) + **Tụ gốm `0.1µF (104)`** (`3–4` con) | **1 gói nhỏ** | Chống sụt áp servo/ESP32 và dập nhiễu chổi than ở 2 motor |
| 21 | Đấu nối | **Dây điện lõi đồng `AWG18–20`** (đỏ/đen cho `12V`, `5V`, `GND` công suất) + **Domino / thanh đấu nối mass chung** + **Dây jumper đực-cái/đực-đực** + **Board hàn đục lỗ / đế cắm 30 chân** | **1 bộ** | **Không dùng dây jumper breadboard mỏng cho nguồn motor và servo** |
| 22 | Cơ khí | **Bộ cơ khí 2 băng chuyền độc lập** (khung băng 1 cân ngắn + khung băng 2 phân loại dài tách rời, 4 con lăn + trục, 8 vòng bi `608ZZ`, 2 khớp nối trục motor, 2 dây đai PVC nhẵn, 4 máng, 3 tay gạt ngắn, ốc chặn quá tải bàn cân, 5–10 hộp mẫu thử) | **1 bộ** | Chiều dài băng 1 > chiều dài hộp + `4–6 cm` dư để hộp nằm trọn 100% trên bàn cân |

---

### 5.2. Danh sách TÙY CHỌN / KHUYẾN NGHỊ BỔ SUNG (Optional)

| STT | Linh kiện tùy chọn | SL | Lý do nên có |
| :---: | :--- | :---: | :--- |
| 1 | **Đồng hồ vạn năng (VOM)** (nếu chưa có) | 1 | **Rất cần** để chỉnh đúng `5.0V` trên 2 mạch Buck trước khi cắm ESP32/servo, đo áp `SDA/SCL` của LCD, đo áp `DO` cảm biến IR và đo dòng motor |
| 2 | **Nút dừng khẩn cấp (E-Stop dạng nấm xoay)** | 1 | Thay cho công tắc motor thường để trình bày đồ án chuyên nghiệp và ngắt nhanh hơn khi kẹt hộp |
| 3 | **Quả cân chuẩn `500g` hoặc `1kg`** (hoặc dùng chai nước cân sẵn trên cân tiểu ly) | 1 | Hiệu chuẩn chính xác `CALIBRATION_FACTOR` cho Load Cell 10kg thật |
| 4 | **Diode Schottky `1N5819 / SS34`** (hoặc jumper/công tắc ngắt `VIN`) | 1 | Chặn dòng ngược giữa `5V_LOGIC (VIN)` và cổng USB máy tính khi vừa cấp nguồn vừa cắm nạp code/xem Serial |
| 5 | **Linh kiện dự phòng** (1 cảm biến IR, 1 MOSFET, 1 servo MG996R, vài cầu chì dự phòng) | 1 ít | Phòng hỏng hóc lúc hàn/test cận ngày bảo vệ đồ án |

---

### 5.3. Danh sách KHÔNG CẦN MUA (Chỉ dùng trong mô phỏng Wokwi hoặc phương án đã loại bỏ)

| STT | Món KHÔNG cần mua | Lý do |
| :---: | :--- | :--- |
| 1 | **6× Module quang trở LDR (`wokwi-photoresistor-sensor`)** | Chỉ dùng thay thế tạm trong Wokwi; mạch thật mua **6 cảm biến IR** (Mục 5.1 #4) |
| 2 | **2× LED `M1_RUN`, `M2_RUN` và 2× trở `220Ω` của 2 LED này** | Chỉ để minh họa tín hiệu motor trên Wokwi; các module MOSFET thật (`LR7843`/`D4184`) đã có sẵn LED báo trạng thái kích trên mạch |
| 3 | **Load Cell `5 kg`** | Chỉ có trong `diagram.json` do Wokwi không có `type="10kg"`; mạch thật mua **Load Cell `10 kg`** (Mục 5.1 #3) |
| 4 | **Mạch USB-C PD Trigger + Buck `20V → 12V`** | Không dùng củ sạc Xiaomi 90W làm nguồn chính |
| 5 | **ESP32 DevKit-C V4 (38 chân)** *(nếu đã chọn mua DevKit V1 30 chân)* | Không mua trùng 2 loại board ESP32 |

---

## 6. Rủi ro lớn cần lưu ý trước khi mua & trước khi cấp điện lần đầu

1. **Rủi ro thiếu dòng nguồn 12V–5A**: Không mua nguồn 12V trước khi hỏi rõ dòng khởi động/kẹt trục của đúng 2 motor 12V bạn chọn. Nếu mỗi motor ăn kẹt > `1.8A`, hãy chọn ngay nguồn `12V–8A` hoặc `12V–10A`.
2. **Rủi ro mua nhầm board 30 chân thiếu `VP/VN` hoặc nhầm chip ESP32-S2/S3**: Kiểm tra ảnh chụp thật chân in chữ trên board (`VP`, `VN`, `RX2`, `TX2`) trước khi thanh toán.
3. **Rủi ro mua nhầm MOSFET `IRF520` hoặc Servo `MG996R 360°`**: Cả hai lỗi này rất hay gặp khi mua Shopee — phải đọc kỹ mô tả **`LR7843` / `D4184` kích 3.3V** và **`MG996R 180°`**.
4. **Rủi ro cháy chân GPIO ESP32 (quá áp 5V)**:
   - Không nối thẳng `SDA/SCL` của LCD 1602 (`5V`) vào `GPIO21/22` nếu chưa qua mạch chuyển mức `3.3V ↔ 5V`.
   - Không nối chân `DO` của cảm biến IR hay `DT` của HX711 khi điện áp đầu ra ở mức `5V`.
   - Luôn đo **cả 2 mạch Buck `12V→5V` bằng VOM về đúng `5.0V`** trước khi nối vào ESP32 và servo (mạch Buck mới mua thường chỉnh sẵn áp cao gần bằng điện áp vào!).
5. **Rủi ro cảm biến IR thật khác cực tính với Wokwi**: `src/main.cpp` hiện đang đặt `IR_ACTIVE_LEVELS = {HIGH, ...}` cho Wokwi LDR. Khi lắp cảm biến IR thật (đa số active-LOW), cần kiểm thử mức logic từng cảm biến rồi mới cập nhật `IR_ACTIVE_LEVELS` và `CALIBRATION_FACTOR` cho Load Cell 10kg ở bước nạp phần cứng thật.
6. **Rủi ro cơ khí (Lực gạt MG996R & Nhiễu cân HX711)**: Thử tải thực tế từ hộp nhẹ (`100g → 500g → 1kg`) trước khi thử hộp nặng `2–3kg`; tuyệt đối tách khung băng chuyền cân khỏi băng chuyền phân loại và giữ dây điện đi võng mềm.
