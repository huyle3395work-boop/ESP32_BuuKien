# THIẾT KẾ NGUỒN, AN TOÀN GPIO, CƠ KHÍ TRẠM CÂN & BOM — ESP32_BuuKien (2 BĂNG CHUYỀN TỰ ĐỘNG)

> **Trạng thái tài liệu**: **ĐÃ CHỐT PHƯƠNG ÁN PHẦN CỨNG** — Adapter DC 12V kín (dự kiến 5A, cần kiểm chứng dòng motor thực tế), Buck 5V riêng cho servo + Buck 5V riêng cho logic/ESP32, không dùng Xiaomi 90W làm nguồn chính; bổ sung **PCF8574 (`0x20`)** cho 3 LED active-LOW (`P0/P1/P2`); gán chân chốt **`MOTOR1 = GPIO13`, `MOTOR2 = GPIO25`, `IR_SCALE = GPIO39`, `IR_BIN4 = GPIO26`** (không dùng `GPIO5/15/12`); **Load Cell 10kg + HX711** có cơ cấu chống quá tải. Node-RED (`flows.json`, `settings.js`) giữ nguyên không chỉnh sửa.

---

## 1. Cấu hình phần cứng mục tiêu đã chốt

| Thành phần | Số lượng | Ghi chú |
| :--- | :---: | :--- |
| Bộ điều khiển trung tâm | 1 | **ESP32 DevKit V1 (30 chân)** |
| Motor băng chuyền 1 (băng chuyền cân) | 1 | Motor DC giảm tốc **12V**, chạy 1 chiều |
| Motor băng chuyền 2 (băng chuyền phân loại) | 1 | Motor DC giảm tốc **12V**, chạy 1 chiều |
| Mạch điều khiển motor | 2 | **Module MOSFET** tương thích logic **3.3V** (VD: LR7843 có opto hoặc D4184) |
| Servo gạt máng 1–3 (`EMPTY`, `MEDIUM`, `HEAVY`) | 3 | **MG996R 180°** (loại góc quay 180°, không dùng bản 360°) |
| Cảm biến hồng ngoại (IR) | 6 | `IR_IN`, `IR_SCALE`, `IR_BIN1`, `IR_BIN2`, `IR_BIN3`, `IR_BIN4` |
| Trạm cân | 1 | Load Cell + module **HX711** |
| Hiển thị, nút bấm, đèn báo | 1 bộ | **LCD 1602 I2C** (`0x27`), 3 LED (Xanh/Vàng/Đỏ), 3 nút nhấn (`SET`/`PLUS`/`MINUS`) |
| Hệ thống máng phân loại | 4 | Máng 1 (`EMPTY`), Máng 2 (`MEDIUM`), Máng 3 (`HEAVY`), Máng 4 (`OVERLOAD`, không dùng servo) |

---

## 2. Đánh giá củ sạc Xiaomi MDY-14-EC 90W (+ dây zin) làm nguồn chính

### 2.1. Thông số kỹ thuật & giao thức đã kiểm tra (không giả định)
- **Model**: Xiaomi GaN 90W **`MDY-14-EC`**, ngõ ra vật lý là **cổng USB-A 5 chân đặc biệt** (chân thứ 5 truyền tín hiệu `CC` qua **dây zin USB-A sang USB-C 6A**).
- **Thông số ghi nhãn / đo kiểm**:
  - Ngõ ra mặc định (chưa đàm phán): **5.0V ⎓ 3.0A (15W)**.
  - **Chế độ 90W tối đa** (`5.0–20.0V ⎓ 6.1A–4.5A`): chạy bằng **giao thức độc quyền Xiaomi HyperCharge**. Các mạch kích nguồn (PD Trigger) phổ thông **không** đàm phán được giao thức độc quyền này nên **không thể mặc định lấy ra 90W**.
  - **Chế độ USB Power Delivery (PD 3.0) phổ thông**: theo các bài đo kiểm thực tế (ChargerLAB / POWER-Z), củ sạc hỗ trợ USB-PD phổ thông tối đa khoảng **65W** với các mức PDO cố định chuẩn (**5V/3A, 9V/3A, 15V/3A, 20V/3.25A**), kèm QC 3.0.
  - **Cảnh báo mức 12V**: Chuẩn PD 3.0 trên nhiều củ sạc Xiaomi 67W/90W/120W **không có mức 12V PDO cố định** (chỉ có 5V, 9V, 15V, 20V). Nếu dùng QC 3.0 để gọi 12V thì dòng giới hạn thấp hơn nhiều. **Tuyệt đối không mặc định củ sạc xuất được 12V hay 90W** nếu chưa đo xác nhận trực tiếp bằng đồng hồ USB meter trên đúng củ sạc và sợi dây bạn đang cầm.

### 2.2. Đánh giá tải & các rủi ro kỹ thuật lớn khi dùng củ sạc điện thoại cho Motor + Servo
> **Lưu ý quan trọng**: Hiện **chưa có thông số dòng chạy thực tế và dòng khởi động / kẹt trục (inrush / stall current)** của 2 motor 12V bạn sẽ mua. Vì vậy **chưa thể khẳng định củ sạc Xiaomi 90W đủ tải** khi chưa đo kiểm thực tế.

Các rủi ro cần lưu ý khi dùng Xiaomi `MDY-14-EC` cho tải cơ điện:
1. **Mạch bảo vệ OCP/SCP rất nhạy**: Củ sạc GaN điện thoại được thiết kế cho pin/điện thoại nên cắt nguồn (ngắt/hiccup) rất nhanh khi gặp xung dòng khởi động của 2 motor DC + dòng đỉnh của 3 servo MG996R (mỗi MG996R ăn dòng đỉnh **1.5A–2.5A** khi khởi động hoặc gặp lực cản nặng). Khi củ sạc ngắt bảo vệ, toàn hệ thống sập nguồn → **ESP32 reset**, mất tiến trình cân/MQTT và phải đàm phán PD lại.
2. **Kén dây & kén chiều cắm trên mạch PD Trigger**: Dây zin Xiaomi USB-A→C chỉ đưa 1 đường `CC` duy nhất (khác dây C-to-C 2 chiều chuẩn). Một số mạch PD Trigger giá rẻ khi cắm ngược đầu USB-C sẽ **không đàm phán được PD** và tụt về **5V/3A (15W)** hoặc không lên áp 15V/20V.
3. **Phải thêm 1 tầng hạ áp Buck 20V→12V**: Do không có sẵn 12V PDO ổn định công suất cao, phải kích lên **15V hoặc 20V (tối đa 65W PD)** rồi dùng thêm mạch **Buck 20V→12V dòng cao** cho 2 motor → tăng chi phí, tăng linh kiện, tăng điểm lỗi.
4. **Rủi ro quá áp nếu mạch Trigger lỗi/cài nhầm**: Nếu mạch PD Trigger xuất **20V** và kết nối nhầm hoặc Buck hỏng chập, điện áp 20V có thể làm hỏng thiết bị 12V/5V phía sau.
5. **Chiếm dụng củ sạc điện thoại 90W đắt tiền** trong suốt quá trình lắp mạch, thử tải và bảo vệ đồ án.

### 2.3. Kết luận & Khuyến nghị nguồn chính
> **KHUYẾN NGHỊ RÕ RÀNG: Nên dùng Adapter 12V–5A (hoặc Nguồn tổ ong 12V–5A / 12V–10A) riêng làm nguồn chính**, thay vì dùng củ sạc Xiaomi MDY-14-EC 90W.

**Lý do**:
- **Đơn giản hơn hẳn**: Có thẳng đường **12V** ổn định ngay khi bật công tắc — bỏ hoàn toàn mạch USB-C PD Trigger và bỏ hoàn toàn mạch Buck 20V→12V.
- **Ổn định với tải cảm (Motor + Servo)**: Nguồn 12V công nghiệp / adapter 12V–5A (hoặc tổ ong 12V–10A nếu 2 motor tải nặng) chịu xung dòng khởi động tốt hơn, không bị rớt đàm phán giao thức PD về 5V.
- **Chi phí tương đương hoặc rẻ hơn**: Khi cộng đủ PD Trigger + Buck 20V→12V + Buck 5V servo + Buck ESP32 cho phương án Xiaomi, tổng tiền mua mạch phụ trợ **ngang bằng hoặc cao hơn** cả bộ Adapter 12V–5A mới (xem bảng so sánh ở Mục 4).
- **An toàn cho đồ dùng cá nhân**: Không có nguy cơ làm hỏng củ sạc Xiaomi 90W zin khi thử nghiệm mạch công suất/ngắn mạch ngoài ý muốn.

---

## 3. Hai phương án sơ đồ cấp nguồn chi tiết

### Phương án A — KHUYÊN DÙNG: Adapter 12V–5A (hoặc Nguồn tổ ong 12V–5A / 10A)

```text
[Adapter 12V - 5A (hoặc Nguồn tổ ong 12V - 10A nếu motor ăn dòng lớn)]
   │
   ├──► [Cầu chì tổng 5A (hoặc 10A theo nguồn)] ──► [Công tắc nguồn tổng]
   │
   ├──► NHÁNH 1 (12V CÔNG SUẤT MOTOR)
   │      └──► [Công tắc ngắt riêng Motor / E-Stop] (TẮT khi nạp code/test logic)
   │             ├──► Module MOSFET 1 ──► Motor 1 (12V) + Diode 1N5822/1N5408 + Tụ gốm 0.1µF sát cực motor
   │             └──► Module MOSFET 2 ──► Motor 2 (12V) + Diode 1N5822/1N5408 + Tụ gốm 0.1µF sát cực motor
   │
   ├──► NHÁNH 2 (5V CÔNG SUẤT SERVO & LCD)
   │      └──► [Buck 12V → 5V dòng ≥ 5A (XL4015 / SZBK07 / MP1584 loại lớn không đủ, dùng loại ≥5A)]
   │             ├──► Tụ hóa 1000µF/16V + tụ gốm 0.1µF ngay đầu ra 5V (bù dòng đỉnh khi servo giật)
   │             ├──► Cầu chì 3A–5A nhánh Servo ──► 3× Servo MG996R (KHÔNG lấy từ chân 5V ESP32)
   │             └──► LCD 1602 I2C (5V) ──► [Mạch chuyển mức I2C 3.3V ↔ 5V] ──► ESP32 (SDA=21, SCL=22)
   │
   └──► NHÁNH 3 (NGUỒN LOGIC SẠCH CHO ESP32, HX711, 6× IR)
          └──► [Buck 12V → 5V riêng loại nhỏ (LM2596/MP1584 2A–3A) + tụ lọc 470µF/16V]
                 └──► Chân VIN (5V) của ESP32 DevKit V1 (KHÔNG cắm đồng thời VIN và USB nếu không có diode chặn)
                        └──► Chân 3V3 của ESP32 (chỉ cấp tải nhỏ):
                               ├──► HX711 (cấp 3.3V để tín hiệu DT ở mức 3.3V an toàn cho ESP32)
                               └──► 6× Cảm biến IR (nếu dùng HW-488 chạy tốt ở 3.3V; nếu cảm biến bắt buộc
                                    chạy 5V thì cấp từ Buck logic 5V và dùng cầu chia áp / chuyển mức về 3.3V)

[MASS CHUNG — STAR GROUND]:
   Nối chung GND của Nguồn 12V, 2 mạch Buck 5V, 2 Module MOSFET, 3 Servo, ESP32, HX711, LCD và 6 IR
   về một thanh/điểm mass chung (tách dây dòng lớn của motor/servo đi trực tiếp về cọc âm nguồn, không
   chạy dòng motor xuyên qua đường GND của HX711/ESP32 để tránh nhiễu cân).
```

> **Lưu ý khi nạp code qua USB máy tính**: Khi cắm cáp USB vào ESP32 để nạp code hoặc xem Serial, **hãy ngắt nhánh cấp 5V vào chân `VIN` của ESP32** (bằng công tắc hoặc rút jumper), hoặc đặt diode Schottky chặn dòng ngược, đồng thời **tắt công tắc 12V nhánh Motor** để tránh xung đột nguồn và tránh motor chạy bất ngờ.

---

### Phương án B — THAM KHẢO / DỰ PHÒNG: Dùng củ sạc Xiaomi MDY-14-EC 90W + Dây zin
*(Chỉ nên triển khai nếu bạn đã dùng đồng hồ đo xác nhận củ sạc xuất ổn định 20V/3.25A hoặc 15V/3A với mạch PD Trigger + dây zin, và đã đo tổng dòng đỉnh thực tế của 2 motor + 3 servo nằm dưới ngưỡng ~60W / 3A ở 20V).*

```text
[Củ sạc Xiaomi MDY-14-EC 90W] ──(Dây zin Xiaomi USB-A → USB-C 6A)──►
[Mạch USB-C PD Trigger (CH224K hoặc ZY12PDN cài cố định 20V hoặc 15V — phải thử chiều cắm & đo đồng hồ trước)]
   │  (Đầu ra đo kiểm: 20V max 3.25A = 65W, hoặc 15V max 3A = 45W — KHÔNG dùng mức 12V nếu củ sạc không có PDO 12V)
   │
   ├──► [Cầu chì tổng 3A–4A (ở phía 20V)] + [Tụ hóa 1000µF–2200µF / 35V] (giảm sốc OCP cho củ sạc)
   │
   ├──► [Buck 20V → 12V, ≥ 5A (XL4015 / SZBK07 có tản nhiệt)] ──► Công tắc Motor ──► 2× MOSFET + 2× Motor 12V
   │      (Bắt buộc chỉnh biến trở đo đúng 12.0V bằng VOM trước khi nối motor!)
   │
   ├──► [Buck 20V → 5V, ≥ 5A (XL4015 có tản nhiệt)] + Tụ 1000µF/16V ──► 3× Servo MG996R + LCD 1602 I2C
   │
   └──► [Buck 20V → 5V nhỏ riêng (LM2596 / MP1584 chịu áp vào ≥ 24V)] ──► VIN ESP32 ──► 3.3V cho HX711 & 6× IR
```

**Điều kiện bắt buộc nếu thử Phương án B**:
- **Không dùng mạch Buck đầu vào tối đa 16V–18V** (phải chọn loại chịu `Vin ≥ 28V–36V` như XL4015, LM2596, SZBK07).
- **Luôn dùng VOM đo điện áp ngõ ra của PD Trigger và từng mạch Buck** trước khi nối vào ESP32, servo hay motor.
- Bắt buộc thử bài test **tải đồng thời** (chạy Motor 1 + Motor 2 + kích 1 servo có tải hộp thật) để kiểm tra củ sạc Xiaomi có bị cắt OCP/reset không.

---

## 4. So sánh chi phí linh kiện nguồn & BOM cần mua

### 4.1. So sánh chi phí phần NGUỒN: Xiaomi 90W vs Adapter 12V–5A / Nguồn tổ ong 12V

| Hạng mục phần nguồn | Phương án A: Adapter 12V–5A (hoặc Tổ ong 12V–10A) | Phương án B: Tận dụng Xiaomi MDY-14-EC 90W |
| :--- | :--- | :--- |
| Nguồn AC→DC chính | Adapter 12V–5A (~90–140k) *(hoặc Tổ ong 12V–10A ~120–170k)* + jack DC/dây nguồn (~15k) | 0đ (đã có củ sạc + dây zin, nhưng bị chiếm dụng) |
| Mạch USB-C PD Trigger (CH224K / ZY12PDN) | **Không cần (0đ)** | 1 mạch (~40–90k) |
| Mạch Buck 20V → 12V (≥5A, XL4015 / SZBK07) | **Không cần (0đ)** | 1 mạch (~50–100k) |
| Mạch Buck 12V/20V → 5V (≥5A) cho 3 Servo + LCD | 1 mạch XL4015 5A (~45–75k) | 1 mạch XL4015 5A (~45–75k) |
| Mạch Buck 12V/20V → 5V riêng cho ESP32 | 1 mạch LM2596/MP1584 (~20–35k) | 1 mạch LM2596 chịu ≥24V (~20–35k) |
| Bảo vệ & lọc nguồn (cầu chì + đế, 2 công tắc, 2 diode 1N5822/1N5408, tụ 1000µF, tụ 0.1µF) | ~35–60k | ~45–70k *(cần tụ áp cao 35V)* |
| **Tổng chi phí phần nguồn (ước tính)** | **~205k – 325k VNĐ** *(~235k–355k nếu lấy tổ ong 10A)* | **~200k – 370k VNĐ** |
| **Độ tin cậy & dễ debug** | **Cao** (12V trực tiếp, ít tầng chuyển đổi, chịu dòng đỉnh tốt) | **Trung bình – Thấp** (rủi ro thiếu PDO 12V, kén chiều dây, cắt OCP khi kẹt tải) |

👉 **Nhận xét**: Phương án dùng **Adapter 12V–5A (hoặc Nguồn tổ ong 12V–10A)** có chi phí **ngang bằng thậm chí rẻ hơn** phương án chế từ củ sạc Xiaomi 90W, nhưng ít mạch hơn 2 tầng và loại bỏ hoàn toàn rủi ro giao thức PD/OCP.

### 4.2. BOM tổng thể hệ thống (cho phương án 2 băng chuyền tự động — 6 IR — 3 Servo — 4 Máng)

| Nhóm | Linh kiện | SL | Ghi chú kỹ thuật quan trọng | Giá tham khảo (VNĐ) |
| :--- | :--- | :---: | :--- | :---: |
| **Điều khiển** | ESP32 DevKit V1 (30 chân) | 1 | Đảm bảo cáp USB hỗ trợ truyền dữ liệu | 90k – 130k |
| **Mở rộng GPIO** *(khuyến nghị)* | Module I2C **PCF8574** | 1 | Dùng chung SDA=21/SCL=22 với LCD nếu muốn né hoàn toàn strapping pins `GPIO5/15` (xem Mục 5) | 15k – 25k |
| **Cân** | Load Cell thanh **10kg** *(hoặc 5kg nếu hạ tải hộp)* + Module **HX711** | 1 bộ | **Xem cảnh báo tải cơ khí Mục 6** trước khi chốt 5kg hay 10kg | 60k – 100k |
| **Cảm biến IR** | Cảm biến vật cản hồng ngoại **HW-488** (hoặc IR thu-phát 3.3V) | 6 | `IR_IN`, `IR_SCALE`, `IR_BIN1..4`; cần hoạt động ổn định ở mức tín hiệu 3.3V | 90k – 150k |
| **Truyền động** | Motor DC giảm tốc **12V** (VD: GA25-370 60RPM hoặc JGB37-520 tùy tải) | 2 | Mua cùng tốc độ hoặc băng 1 chậm hơn để dễ dừng đúng tâm cân; **hỏi shop dòng không tải & dòng kẹt** | 200k – 300k |
| **Driver Motor** | Module **MOSFET 1 kênh có opto cách ly** (VD: **LR7843** hoặc **AOD4184/D4184** hỗ trợ 3.3V) | 2 | Chọn loại kích mức 3.3V rõ ràng, dòng chịu ≥10A–15A | 40k – 80k |
| **Cơ cấu gạt** | Servo **MG996R 180°** bánh răng kim loại | 3 | Kiểm tra đúng loại **180°** (không lấy 360°), dùng tay đòn ngắn/vừa | 225k – 300k |
| **Hiển thị & UI** | LCD 1602 I2C + **Mạch chuyển mức I2C 3.3V↔5V** | 1 bộ | Bảo vệ chân GPIO21/22 của ESP32 | 45k – 85k |
| **Hiển thị & UI** | LED (Xanh, Vàng, Đỏ) + trở 220Ω + 3 nút nhấn + trở kéo 10kΩ | 1 bộ | Thêm **trở 10kΩ** để kéo xuống (pull-down) cho chân kích MOSFET & kéo cho IR | 20k – 35k |
| **Nguồn (PA A)** | Nguồn 12V–5A (hoặc Tổ ong 12V–10A) + Buck XL4015 5V/5A + Buck 5V nhỏ cho ESP32 + Cầu chì + 2 công tắc + Diode 1N5822/1N5408 + Tụ 1000µF/16V + Tụ 0.1µF | 1 bộ | Xem sơ đồ Mục 3 (Phương án A) | 205k – 355k |
| **Đấu nối** | Domina/terminal bắt vít, dây điện tiết diện đủ lớn (AWG18–20 cho 12V/5V công suất), dây jumper, board đồng/đế cắm ESP32 | 1 bộ | **Không dùng dây jumper breadboard mỏng cho nguồn 12V motor và 5V servo** | 50k – 100k |
| **Cơ khí** | 2 khung băng tải tách rời hoàn toàn (băng 1 cân ngắn + băng 2 phân loại dài), con lăn, vòng bi 608ZZ, khớp nối trục, dây đai, 4 máng, ốc chặn quá tải bàn cân, hộp mẫu | 1 bộ | Băng 1 và băng 2 **không nối chung dây đai, không chạm khung** | 400k – 900k |

---

## 5. Kiểm tra an toàn chân GPIO trên ESP32 DevKit V1 (30 chân) & Chống motor tự chạy lúc boot

### 5.1. Rà soát 17 chân hiện tại & các chân còn lại trên ESP32 DevKit V1 (30 chân)
- **17 chân đang dùng** (`src/main.cpp` & `diagram.json`):
  - `HX711`: `GPIO19 (DT)`, `GPIO23 (SCK)`
  - `IR` hiện tại (4x): `GPIO27 (IR_IN)`, `GPIO34 (IR_BIN1)`, `GPIO35 (IR_BIN2)`, `GPIO36/VP (IR_BIN3)`
  - `Servo` (3x): `GPIO18`, `GPIO16 (RX2)`, `GPIO17 (TX2)`
  - `LED` (3x): `GPIO25 (GREEN)`, `GPIO26 (RED)`, `GPIO4 (YELLOW)`
  - `LCD I2C`: `GPIO21 (SDA)`, `GPIO22 (SCL)`
  - `Nút nhấn` (3x): `GPIO32 (PLUS)`, `GPIO14 (SET)`, `GPIO33 (MINUS)`
- **Các chân còn trống có mặt trên ESP32 DevKit V1 (30 chân)**:
  - `GPIO39 (VN)`: **Chỉ Input**, không có pull-up/down nội, **không phải strapping pin** → **Rất an toàn cho `IR_SCALE`** (cần trở kéo ngoài 10kΩ phù hợp mức logic IR).
  - `GPIO13`: Input/Output/PWM, **không phải strapping pin**, không phát xung PWM khi boot → **An toàn cho `MOTOR1`** (vẫn cần trở kéo xuống `10kΩ` về GND ở chân điều khiển MOSFET).
  - **`GPIO15` (Strapping pin — `MTDO`)**: Có **pull-up nội (~45kΩ)** và **ESP32 phát xung PWM/mức HIGH ngắn trong quá trình boot/reset**.
  - **`GPIO5` (Strapping pin — SDIO timing)**: Có **pull-up nội (~45kΩ)** và **phát xung ngắn lúc boot**; kéo LOW cứng khi boot có thể ảnh hưởng cấu hình khởi động SDIO.
  - `GPIO2` (Strapping pin + LED onboard): Phải ở mức LOW/thả nổi khi nạp code; không nên dùng điều khiển motor.
  - `GPIO12` (Strapping pin — `MTDI`): **CẤM DÙNG** vì nếu bị kéo HIGH khi boot sẽ chuyển điện áp Flash sang 1.8V làm ESP32 **không boot được**.

### 5.2. CẢNH BÁO AN TOÀN: `MOTOR2 = GPIO15` KHÔNG AN TOÀN nếu đấu trực tiếp vào MOSFET
> **Kết luận kiểm tra**: Cấu hình dự kiến `MOTOR2 = GPIO15` **KHÔNG đảm bảo chống motor tự chạy lúc reset/boot**.
> - Do `GPIO15` có pull-up nội mặc định ở mức HIGH và bootloader ROM chủ động xuất xung PWM trong vài chục mili-giây lúc bật nguồn/reset/nạp code, **MOSFET kích mức HIGH (D4184/LR7843) nối trực tiếp vào `GPIO15` sẽ bị kích mở đột ngột làm Motor 2 giật/quay mỗi lần ESP32 khởi động lại**.
> - Gắn trở kéo xuống `10kΩ` đơn thuần cũng **không chặn được** xung đẩy-kéo (push-pull) chủ động từ `GPIO15`, đồng thời còn tạo cầu phân áp ~1.5V với pull-up nội lúc reset.

### 5.3. Đề xuất 2 phương án xử lý an toàn (chờ bạn duyệt khi chuyển sang giai đoạn code/đấu dây)

#### Giải pháp 1 — Remap nhẹ 1 chân LED (Không tốn thêm IC, an toàn tuyệt đối cho Motor)
Đổi chỗ 1 chân **LED** (không gây nguy hiểm nếu nháy vài chục ms lúc boot) với **`MOTOR2`**:
- **`MOTOR1`** → **`GPIO13`** (không phải strapping pin, không xung boot) + trở kéo xuống `10kΩ` về GND.
- **`MOTOR2`** → **`GPIO25`** *(hoặc `GPIO26` / `GPIO4`)* (không phải strapping pin, không phát xung PWM khi boot) + trở kéo xuống `10kΩ` về GND.
- **LED tương ứng** (`LED_GREEN` hoặc `LED_YELLOW`) → chuyển sang **`GPIO15`** (LED chỉ chớp cực nhẹ lúc reset, không ảnh hưởng an toàn cơ khí; dùng trở hạn dòng và không kéo `GPIO15` xuống quá mạnh nếu muốn giữ log ROM).
- **`IR_SCALE`** → **`GPIO39 (VN)`** (input-only, trở kéo ngoài 10kΩ).
- **`IR_BIN4`** → **`GPIO5`** (nếu dùng module IR **active-LOW** có pull-up lên 3.3V thì trạng thái bình thường không có hộp là `HIGH` — **trùng khớp mức strapping mặc định của `GPIO5`**; chỉ cần đảm bảo không để hộp che `IR_BIN4` ngay lúc cấp nguồn/nạp code).

#### Giải pháp 2 — Mở rộng GPIO bằng 1 module I2C `PCF8574` (~15–25k VNĐ, sạch nhất về lâu dài)
- Gắn **`PCF8574`** (địa chỉ khác `0x27` của LCD, ví dụ `0x20`) dùng chung 2 dây `SDA=GPIO21`, `SCL=GPIO22` (đã qua mạch chuyển mức nếu cần, hoặc chạy `PCF8574` ở 3.3V trực tiếp cùng phía ESP32).
- Chuyển **3 LED** (và/hoặc **3 nút nhấn**) sang `PCF8574` → giải phóng **3 đến 6 chân GPIO sạch hoàn toàn** trên ESP32 (`GPIO25`, `GPIO26`, `GPIO4`, `GPIO32`, `GPIO33`).
- Lúc đó: `MOTOR1 = GPIO13`, `MOTOR2 = GPIO25` (hoặc `GPIO4`), `IR_SCALE = GPIO39`, `IR_BIN4 = GPIO26` → **không cần đụng vào bất kỳ strapping pin nào (`GPIO5`, `GPIO15`, `GPIO2`, `GPIO12`)**.

### 5.4. Biện pháp phần cứng bổ sung chống motor tự chạy lúc boot (áp dụng cho cả 2 giải pháp)
1. **Trở kéo xuống `10kΩ` (pull-down)** nối từ chân tín hiệu điều khiển của từng module MOSFET về `GND` để khi ESP32 đang reset (chân ở trạng thái trở kháng cao), MOSFET luôn khóa chắc chắn.
2. **Công tắc cơ khí / nút E-Stop ngắt riêng đường 12V cấp cho 2 motor**: luôn tắt khi nạp code, hiệu chuẩn tare HX711 hoặc kiểm tra cảm biến.
3. **Diode dập xung ngược (1N5822 / 1N5408)** mắc ngược song song sát 2 cực mỗi motor + **tụ gốm `0.1µF`** hàn sát vỏ/cực motor để ngăn nhiễu điện từ (EMI) làm treo ESP32 hoặc nhảy số HX711.

---

## 6. Kiểm tra cơ khí Trạm Cân, Tải trọng Load Cell 5kg & Lực gạt Servo MG996R

### 6.1. Cảnh báo tải trọng Load Cell 5kg
Trong thiết kế **băng chuyền cân độc lập (Motor 1 đặt trên bàn cân)**:
$$\text{Tổng tải lên Load Cell} = m_{\text{khung + con lăn + dây đai + Motor 1}} + m_{\text{bưu kiện}}$$
- Ước tính cụm băng chuyền cân mini (motor GA25-370 ~90–120g + khung mica/nhôm + 2 con lăn + vòng bi + ốc vít + dây đai) nặng khoảng **0.7 kg – 1.5 kg**.
- Nếu bưu kiện thuộc nhóm `OVERLOAD` nặng tới **3.0 – 5.0 kg**, tổng tải lên cảm biến sẽ đạt **3.7 kg – 6.5 kg** → **VƯỢT NGƯỠNG Load Cell 5kg**, gây bão hòa ADC (`0x7fffff`), sai số phi tuyến hoặc cong gãy thanh cảm biến vĩnh viễn!

**Đề xuất bắt buộc về Load Cell**:
1. **Phương án tốt nhất cho dải cân tới 5.0 kg**: Nâng cảm biến lên **Load Cell thanh 10 kg** (giá gần như tương đương loại 5kg, dùng chung hoàn toàn mạch **HX711** hiện có, chỉ cần hiệu chuẩn lại `CALIBRATION_FACTOR` khi lắp máy thật). Độ phân giải thực tế của HX711 24-bit trên thanh 10kg vẫn thừa đủ cho sai số ổn định `±0.03 kg` (30g).
2. **Nếu vẫn giữ Load Cell 5kg** (đã mua sẵn):
   - Tối ưu cụm băng chuyền cân siêu nhẹ (< 0.8 kg) **VÀ** hạ giới hạn bưu kiện thử nghiệm thực tế xuống dưới **3.0 – 3.5 kg** (tổng tải luôn < 85% định mức 5kg).
   - Bắt buộc lắp **ốc chặn hành trình cơ khí (overload stop)** bên dưới bàn cân (chừa khe hở ~1–2mm) để khi đặt nhầm vật quá nặng, bàn cân tỳ vào ốc chặn chứ không bẻ cong Load Cell.

### 6.2. Cách ly cơ khí & chống rung trạm cân
- **Tách khung hoàn toàn**: Khung băng chuyền 1 (cân) chỉ được gắn lên đầu tự do của Load Cell; **không** chạm khung băng chuyền 2 (phân loại), **không** dùng chung dây đai. Khe hở chuyển tiếp giữa 2 băng chuyền khoảng **5–10 mm** (nhỏ hơn nhiều so với chiều dài đáy hộp để hộp chuyển tiếp êm).
- **Dây điện từ Motor 1 và `IR_SCALE` đi ra khỏi bàn cân** phải dùng dây mềm, đi võng tự do (không căng kéo) để không tạo lực đàn hồi giả lên Load Cell.
- **Kích thước đoạn băng chuyền 1** phải **dài hơn chiều dài tối đa của hộp** + dư mỗi đầu tối thiểu 2–3 cm để khi `IR_SCALE` kích, hộp nằm **trọn 100% trên bàn cân** (không vắt chân sang bàn cấp liệu hay sang băng chuyền 2).
- **Dừng & hết rung trước khi lấy mẫu**: Trong state machine sau này, `POSITIONING` sẽ dừng Motor 1 và chờ hết rung (`SCALE_SETTLE_MS`) rồi mới chuyển sang `WEIGHING` lấy mẫu HX711 mới.

### 6.3. Cảnh báo lực đẩy Servo MG996R với hộp tới 3.0 kg
- Mô-men định mức của MG996R ở 5V–6V khoảng **9–11 kg·cm** (thực tế các bản phổ thông trên thị trường thường chỉ đạt ~60–75% thông số danh định ở 5V).
- Với tay gạt dài **10–15 cm**, lực đẩy tại đầu cần gạt chỉ vào khoảng **0.5 – 0.9 kgf**. Nếu hộp nặng 2–3 kg đặt trên mặt băng tải cao su có hệ số ma sát `μ ≈ 0.4–0.6`, lực cần để đẩy trượt hộp là **0.8 – 1.8 kgf** → **MG996R có thể bị kẹt trục (stall), ăn dòng 2.5A gây sụt áp hoặc cháy servo**.
- **Hướng xử lý**:
  - Giữ nguyên dải ngưỡng hiện tại (`0.10–0.25 kg`, `>0.25..threshold`, `>threshold..3.0 kg`, `>3.0..5.0 kg`) cho tương thích hệ thống, nhưng tách toàn bộ thành hằng số dễ cấu hình lại sau khi thử tải thật.
  - Khi làm mô hình vật lý: dùng băng tải bề mặt trơn ít ma sát ngang (PVC nhẵn), tay gạt ngắn gọn có thanh dẫn hướng và thử tải từ hộp nhẹ (100g → 500g → 1kg) để tìm ngưỡng tải an toàn thực tế cho MG996R.

---

## 7. Checklist kiểm chứng trước khi chốt mua & triển khai phần mềm

1. [ ] **Chốt phương án nguồn**: Chọn **Adapter 12V–5A / Tổ ong 12V–10A** (khuyên dùng) hay muốn tự đo thử **Xiaomi MDY-14-EC + PD Trigger** trước?
2. [ ] **Chốt phương án tránh strapping pin `GPIO15`/`GPIO5`**: Chọn **Giải pháp 1 (Remap 1 chân LED sang `GPIO15`, nhường `GPIO25/26/4` sạch cho `MOTOR2`)** hay **Giải pháp 2 (Thêm `PCF8574` I2C)**?
3. [ ] **Chốt Load Cell**: Nâng lên **10 kg** (khuyên dùng nếu giữ dải tới 5kg + băng cân đặt trên cân) hay giữ **5 kg** và giảm tải hộp thực tế?
4. [ ] **Đo thông số motor thật** (khi mua về): ghi nhận dòng không tải, dòng có tải hộp và dòng kẹt trục của 2 motor 12V để xác nhận lại cỡ cầu chì và dòng nguồn.

*(Sau khi bạn xác nhận các mục chốt phần cứng trên và cho phép bắt đầu giai đoạn phần mềm, bước tiếp theo sẽ là tạo backup toàn bộ project rồi mới nâng cấp firmware, `diagram.json` và chạy kiểm thử hồi quy.)*
