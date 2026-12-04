# HƯỚNG DẪN LẮP RÁP & KIỂM THỬ TỪNG BƯỚC CHO SINH VIÊN — ESP32_BuuKien MINI

> **Tài liệu đi kèm bắt buộc mở song song khi lắp**:
> - Sơ đồ điện tổng thể: [`REAL_WIRING_MINI.png`](file:///D:/Data/BAI%20TAP/IOT/ESP32_BuuKien/docs/mini-hardware/REAL_WIRING_MINI.png)
> - Sơ đồ nguồn & Star Ground: [`POWER_WIRING_MINI.png`](file:///D:/Data/BAI%20TAP/IOT/ESP32_BuuKien/docs/mini-hardware/POWER_WIRING_MINI.png)
> - Bản vẽ cơ khí: [`MECHANICAL_TOP_VIEW.png`](file:///D:/Data/BAI%20TAP/IOT/ESP32_BuuKien/docs/mini-hardware/MECHANICAL_TOP_VIEW.png), [`MECHANICAL_SIDE_VIEW.png`](file:///D:/Data/BAI%20TAP/IOT/ESP32_BuuKien/docs/mini-hardware/MECHANICAL_SIDE_VIEW.png), [`MINI_ASSEMBLY_VIEW.png`](file:///D:/Data/BAI%20TAP/IOT/ESP32_BuuKien/docs/mini-hardware/MINI_ASSEMBLY_VIEW.png)
> - Bảng nối chân: [`GPIO_AND_WIRING_TABLE.md`](file:///D:/Data/BAI%20TAP/IOT/ESP32_BuuKien/docs/mini-hardware/GPIO_AND_WIRING_TABLE.md)

---

## GIAI ĐOẠN 0: KIỂM HÀNG & CHUẨN BỊ DỤNG CỤ (30 PHÚT)

1. **Dụng cụ cần có**: Đồng hồ vạn năng (VOM), mỏ hàn + thiếc, súng keo nến, dao rọc giấy + thước thép, tua-vít nhỏ, băng keo trong, cân tiểu ly (hoặc mượn quả cân chuẩn `100g` / `200g` để hiệu chuẩn Load Cell).
2. **Kiểm tra nhanh 5 điểm dễ mua nhầm ngay khi nhận hàng**:
   - **ESP32**: Đếm đúng **30 chân** (mỗi bên 15 chân), có nhãn `D34, D35, VP, RX2, TX2, D13, VIN, 3V3`, chip vuông nhỏ `CP2102` gần cổng Micro-USB.
   - **OLED**: Đúng kích thước **`0.96 inch`** (4 chân `GND, VCC, SCL, SDA`), mặt sau có điện trở địa chỉ hàn ở vị trí **`0x78`** (`= 0x3C`).
   - **Motor TT vàng**: Có hộp giảm tốc màu vàng (`1:120`), quay nhẹ trục ra thấy nặng tay đều (không quay trơn tuột như motor không hộp số).
   - **3 Servo SG90**: Nhãn ghi `180°` (dùng tay xoay nhẹ trục hết biên sẽ chạm cữ chặn trong khoảng ~180° — nếu xoay tròn vô tận là nhầm loại 360°!).
   - **Adapter DC `5V–5A`**: Cắm điện, dùng VOM thang DC đo không tải phải nằm trong khoảng **`4.95V – 5.20V`**, cực lõi giữa là **`(+)`**, vỏ ngoài là **`(-)`**.

---

## GIAI ĐOẠN 1: LẮP RÁP PHẦN CƠ KHÍ (THEO 3 BẢN VẼ CƠ KHÍ)

### Bước 1.1: Làm tấm đế tổng & Bàn cân độc lập (QUAN TRỌNG NHẤT)
1. Cắt tấm đế tổng bằng Fomex 5mm (hoặc gỗ ép 8–10mm) kích thước đề xuất `~700 × 320 mm`.
2. Cắt **đế bàn cân riêng** (`~110 × 110 mm`) và dán **4 miếng đệm cao su mỏng** bên dưới để cách ly rung khỏi tấm đế tổng.
3. Gắn **Load Cell 5kg** theo [`MECHANICAL_SIDE_VIEW.png`](file:///D:/Data/BAI%20TAP/IOT/ESP32_BuuKien/docs/mini-hardware/MECHANICAL_SIDE_VIEW.png):
   - Nhìn mũi tên dập trên thân thanh nhôm Load Cell → đặt **mũi tên hướng thẳng XUỐNG dưới**.
   - Bắt 2 ốc M4 cố định **đầu trái** vào đế bàn cân qua **miếng đệm cao `3–4mm`** (giúp phần giữa thanh nhôm lơ lửng để biến dạng tự do khi có tải).
   - Bắt 2 ốc M4 ở **đầu phải (đầu tự do)** qua miếng đệm `3–4mm` lên **mặt bàn cân `70 × 75 mm`** (Fomex/Mica phẳng; vẽ vạch định vị đặt hộp `5×5×5 cm` cách mép phải bàn cân `8 mm` để hành trình `60°` của `FEEDER` đẩy hộp rời cân 100%).
   - **Lắp ốc chặn quá tải**: Vặn 1 con ốc M4 từ dưới đế bàn cân lên nằm ngay dưới đầu tự do của Load Cell, canh **khe hở đúng `1.0 – 1.5 mm`**. Ấn nhẹ tay thử thấy mặt cân nhún xuống `~1mm` là chạm ốc chặn → bảo vệ Load Cell không bao giờ gãy/cong!
   - Để 4 dây mảnh của Load Cell uốn cong chùng hình chữ U, **không kéo căng**.

### Bước 1.2: Lắp khung băng chuyền mini, Khớp nối `6–8mm`, `608ZZ` & Khe cách ly `3–4 mm`
1. Dựng 2 thành băng chuyền dài `420 mm` (Fomex 5mm dán kép cho cứng), khoét 4 lỗ `Ø22 mm` lắp **CỐ ĐỊNH 4 vòng bi `608ZZ` (`8×22×7 mm`) vào 2 thành khung** (khoảng cách tâm 2 trục `~400 mm`; đầu bị động khoét rãnh dài `~6–8 mm` để chỉnh căng đai).
2. Cắt đôi thanh trượt Inox `Ø8 mm × 30 cm` thành **2 trục `~15 cm`**, và cắt 2 đoạn **ống PVC chuẩn VN `Ø27 mm`** (`OD 27 mm, ID ~23 mm`) dài `~96 mm`.
3. Cắt 4 đĩa tròn Fomex `5mm` đường kính `~23 mm`, khoan lỗ tâm `Ø8 mm`, **dán cứng vào 2 đầu mỗi ống PVC `Ø27 mm` và cố định chặt vào trục `Ø8 mm`** để ống PVC quay đồng bộ cùng trục `8 mm` (còn trục `8 mm` quay trơn trong 4 vòng bi `608ZZ` trên thành khung → toàn bộ lực căng đai dồn lên bi `608ZZ`, không làm cong trục nhựa TT!). Bọc 1 lớp băng keo điện/cao su mỏng lên **con lăn chủ động** để chống trượt dây băng.
4. **Nối trục Motor TT 1:120 (`Ø5.4 mm`, vát 2 cạnh `3.7 mm`, dài `8 mm`) với đầu trục Inox `Ø8 mm`** bằng **`Khớp Nối Trục Mềm 6–8mm` (`IC13304`)**:
   - Đầu lỗ `8 mm`: giũa phẳng nhẹ 1 vệt nhỏ trên trục Inox tại vị trí vít chí rồi siết chặt.
   - Đầu lỗ `6 mm`: lót 1–2 lớp lá đồng/vỏ lon nhôm mỏng `~0.25–0.3 mm` quanh 2 mặt cong trục TT để định tâm đồng trục, sau đó siết vít chí vuông góc thẳng vào **mặt vát phẳng `3.7 mm`** (vừa tay, tránh nứt trục nhựa). Bắt chặt thân Motor TT vào thành sau khung băng.
5. Lắp **tấm trượt đỡ dây băng** (Fomex/Mica trơn) nằm phẳng ngay sát mặt dưới nhánh dây băng phía trên (ngăn dây băng bị võng khi hộp 300g chạy qua).
6. Cắt dải bạt PVC trơn rộng `92–95 mm`, dán nối vòng khít làm dây băng tải (mối dán vát chéo phẳng để không vấp hộp), lắp lên 2 con lăn với độ căng **vừa đủ chạy không trượt** (không căng cứng kẻo kẹt hộp số nhựa TT).
7. Đặt cụm băng chuyền lên đế tổng sao cho:
   - **Khe hở ngang** giữa mép phải mặt bàn cân và mép đầu băng chuyền = **`3 – 4 mm`** (cắm thử 1 thẻ nhựa dày 3mm qua khe phải lọt trơn, không chạm!).
   - **Chiều cao**: Mặt trên bàn cân **CAO HƠN mặt trên dây băng `1 – 2 mm`** (giúp hộp trượt qua khe êm, không vướng mép băng).

### Bước 1.3: Gắn 3 Servo SG90, 3 Cảm biến IR & 3 Máng phân loại
1. **Servo 1 — `FEEDER`**: Gắn trên trụ đứng cố định vào **tấm đế tổng ở bên hông sau của bàn cân** (TUYỆT ĐỐI không gắn lên mặt cân!), với thanh đẩy dài **`L = 65 mm`** gắn đệm đẩy phẳng rộng `20 mm` bọc băng keo trơn, quét ở cao độ **`22–25 mm` trên mặt cân** (không bao giờ chạm mặt cân!). *Chưa bắt chặt ốc cánh servo vội — đợi Bước 3.3 cấp lệnh góc `90°` rồi lắp cánh lệch về sau `-30°` (hở lưng hộp `6 mm`) để khi quay sang `30°` (`+30°`) đạt hành trình `65 mm`, đẩy hộp `5×5×5 cm` đi `59 mm` rời khỏi bàn cân `70 mm` hoàn toàn!*
2. **Trạm 1 (`x = 120 mm` từ đầu băng)**: Gắn `IR_BIN1` trên thành sau (mắt thu phát cao `~18 mm` so với mặt băng) + gắn `SERVO 2 — LIGHT` ngay cạnh. Phía đối diện (thành trước) chừa cửa rộng `100 mm` gắn **Máng 1 (LIGHT)** dốc `~15°`.
3. **Trạm 2 (`x = 250 mm`)**: Gắn `IR_BIN2` + `SERVO 3 — NORMAL` ở thành sau; phía đối diện gắn **Máng 2 (NORMAL)** rộng `100 mm`, dốc `~15°`.
4. **Trạm 3 (`x = 385 mm`, cuối băng)**: Gắn `IR_BIN3` ngay trước con lăn cuối; gắn **Máng 3 (OVERLOAD)** dốc xuống ngay sau con lăn cuối (KHÔNG gắn servo thứ 4!).
5. **Chế tạo 6 hộp mẫu chuẩn**: Cắt bìa cứng dán thành hộp kích thước đề xuất **`50 × 50 × 50 mm` (`5×5×5 cm`)** (màu sáng để IR dễ bắt), cho cát/sỏi bọc kín vào trong để cân đúng các mức **`60g` (LIGHT)**, **`150g` (NORMAL)**, **`250g` (OVERLOAD)**, và **`350g` (test ERROR)**; **dán băng keo trong thật phẳng dưới đáy mỗi hộp** để giảm ma sát tối đa cho SG90!

---

## GIAI ĐOẠN 2: ĐẤU MẠCH NGUỒN, BẢO VỆ & KIỂM TRA NGUỒN KHÔNG TẢI

> **CẢNH BÁO**: **CHƯA CẮM ESP32, OLED, HX711, IR hay SERVO** ở giai đoạn này! Nếu dùng Phương án 2 (`Nguồn tổ ong 5V–5A`), **bắt buộc che kín 3 cọc `L / N / PE (220VAC)` trong hộp cách điện** trước khi cắm điện lưới!

1. **Đấu khối nguồn tổng bằng dây `20AWG` / `16AWG`** theo [`POWER_WIRING_MINI.png`](file:///D:/Data/BAI%20TAP/IOT/ESP32_BuuKien/docs/mini-hardware/POWER_WIRING_MINI.png):
   - `Jack DC Domino (+)` → `F1 (Đế FS-3210 + Cầu chì ATO Blade 5A 32VDC)` → `SW_MAIN (Công tắc ghi rõ DC ≥ 5A)` → `Cút nối nhanh PCT #1 (5V_BUS)`.
   - `Jack DC Domino (-)` → `Cút nối nhanh PCT #2 (STAR GROUND — GND_STAR)`.
2. **Đấu Nhánh 1 (Motor TT + D4184)**:
   - `5V_BUS` → `SW_MOTOR (Công tắc ghi rõ DC ≥ 3A)` → `D4184: VIN+`; `D4184: VIN-` → `GND_STAR` (dây `20AWG`).
   - Hàn trực tiếp lên 2 cực Motor TT: **Diode `D1 (1N5822)` với đầu có vạch trắng hướng về cực `+` (`VOUT+`)**, đầu không vạch về cực `-` (`VOUT-`), và **tụ gốm `C3 (104)`** song song 2 cực motor.
   - Nối `D4184: VOUT+` → Motor `+`, `D4184: VOUT-` → Motor `-`.
   - Hàn **`R4 = 10kΩ`** giữa chân `TRIG/PWM` và chân `GND` (header `J1`) của D4184.
3. **Đấu Nhánh 2 (Thanh nguồn 3 Servo)**:
   - Từ `5V_BUS` và `GND_STAR` kéo cặp dây `20AWG` tới vùng hàn nguồn 3 Servo trên board hàn `5×7cm`.
   - Hàn **`C1 = 1000µF/25V`** (**đúng cực `+` vào `5V_SERVO`, chân sọc trắng `-` vào `GND_STAR`!**) và **`C4 = 100nF (104)`** ngay sát thanh nguồn 3 Servo.
4. **Đấu Nhánh 3 (Nguồn vào ESP32 VIN)**:
   - `5V_BUS` → **`J_VIN` (2 chân header + jumper)** → **`D2 (1N5822)` (Anode vào `J_VIN`, Cathode có vạch trắng ra `ESP32 VIN`)** → **`C2 (470µF/16V)` + `C5 (104)`** xuống `GND_STAR`.
5. **Đo kiểm nguồn bằng VOM TRƯỚC KHI CẮM LINH KIỆN**:
   - Đặt `SW_MAIN = OFF`, `SW_MOTOR = OFF`, cắm `J_VIN`.
   - Đo thông mạch giữa `5V_BUS` và `GND_STAR` → **KHÔNG ĐƯỢC kêu bíp / ngắn mạch!**
   - Cắm Adapter `5V–5A`, bật `SW_MAIN = ON`:
     - Đo tại `5V_BUS` & `5V_SERVO`: phải đạt **`4.95 – 5.20V`**.
     - Đo sau Diode `D2` (chân sẽ nối `ESP32 VIN`): phải đạt **`4.70 – 4.95V`** (đảm bảo `≥ 4.5V`).
   - Tắt `SW_MAIN = OFF`, rút Adapter.

---

## GIAI ĐOẠN 3: ĐẤU DÂY TÍN HIỆU, NẠP FIRMWARE & TEST TỪNG KHỐI CÔ LẬP

1. **Đấu nốt dây tín hiệu** theo [`REAL_WIRING_MINI.png`](file:///D:/Data/BAI%20TAP/IOT/ESP32_BuuKien/docs/mini-hardware/REAL_WIRING_MINI.png) và [`GPIO_AND_WIRING_TABLE.md`](file:///D:/Data/BAI%20TAP/IOT/ESP32_BuuKien/docs/mini-hardware/GPIO_AND_WIRING_TABLE.md):
   - `HX711` (`VCC → 3V3`, `GND → GND`, `DT → D19`, `SCK → D23`; 4 dây Load Cell: Đỏ `E+`, Đen `E-`, Trắng `A-`, Xanh lá `A+`).
   - `OLED 0.96"` (`VCC → 3V3`, `GND → GND`, `SDA → D21`, `SCL → D22`).
   - `3× IR LM393` (`VCC → 3V3`, `GND → GND`, `DO → D34 / D35 / VP` + **3 điện trở `R1/R2/R3 = 10kΩ` kéo từ `D34/D35/VP` LÊN `3V3`**).
   - `3× Nút nhấn` (`D32 = PLUS`, `D14 = SET`, `D33 = MINUS`, chân kia về `GND`).
   - `3× Servo SG90` (Cam → `D18 / RX2 / TX2`, Đỏ → `5V_SERVO`, Nâu → `GND_STAR`).
   - `D4184` (`TRIG/PWM → D13`, `J1 GND → GND Logic`).
2. **Sửa 3 hằng số cho phần cứng thật trong `src/main.cpp`** (nhớ sao lưu bản Wokwi trước nếu muốn giữ):
   - Dòng 49: `IR_ACTIVE_LEVELS[IR_COUNT] = {LOW, LOW, LOW};`
   - Dòng 114–115: điền `WIFI_SSID` & `WIFI_PASSWORD` (băng tần **2.4GHz**).
   - Dòng 92: tạm để `CALIBRATION_FACTOR = 420.0f` (sẽ tinh chỉnh ngay ở Bước 3.4).
3. **QUY TẮC NẠP CODE AN TOÀN**:
   - **TẮT `SW_MAIN`**, **TẮT `SW_MOTOR`**, **RÚT JUMPER `J_VIN`** trước khi cắm dây Micro-USB từ ESP32 vào laptop!
   - Chọn cổng COM CP2102, biên dịch và nạp `src/main.cpp` bằng PlatformIO (`Upload`), mở Serial Monitor `115200 baud`.
4. **Test từng khối cô lập (lúc này `SW_MOTOR` vẫn TẮT)**:
   - **Test 1 — OLED & 3 Nút**: OLED sáng rõ `MINI SORTER M:0`, `State: IDLE`. Bấm `SET` → vào `SET THRESHOLD`, bấm `+`/`-` thấy ngưỡng tăng/giảm `0.01kg`, bấm `SET` lần nữa → `THRESHOLD SAVED`.
   - **Test 2 — 3 Cảm biến IR**: Dùng VOM đo chân `DO` của 3 IR khi không có hộp phải là **`~3.3V`** (KHÔNG vượt `3.3V`!). Đặt hộp mẫu `55mm` trước từng IR → đèn LED xanh trên module IR sáng, áp `DO` tụt về **`< 0.3V`**. Chỉnh biến trở trên từng IR sao cho bắt nhạy ở khoảng cách `2–4 cm` nhưng không tự sáng khi băng trống.
   - **Test 3 — Căn góc nghỉ `90°` cho 3 Servo SG90**: Rút USB, cắm `J_VIN`, bật `SW_MAIN = ON` (`SW_MOTOR` vẫn OFF). Lúc khởi động cả 3 SG90 tự quay về `90°`. Giữ nguyên nguồn đang đứng ở `90°`, lúc này mới lắp cánh đẩy lên trục 3 servo sao cho:
     - `FEEDER` ở `90°` nằm lùi hoàn toàn sau mép bàn cân (cách hộp `8–10 mm`, **không chạm cân**).
     - `LIGHT` & `NORMAL` ở `90°` nằm ép sát thành sau băng chuyền, không cản lối hộp đi qua.
   - **Test 4 — Hiệu chuẩn Load Cell 5kg (`CALIBRATION_FACTOR`)**:
     - Khởi động khi bàn cân hoàn toàn trống để máy tự `Tare`.
     - Đặt quả cân chuẩn **`100g` (`0.100 kg`)** lên giữa bàn cân, đọc giá trị `W` trên OLED/Serial.
     - Tính hệ số mới: `CALIBRATION_FACTOR_MỚI = CALIBRATION_FACTOR_CŨ × (W_hiển_thị / 0.100)`. (Nếu `W` bị âm thì đảo dây `A+`/`A-` hoặc đổi dấu hệ số).
     - Nạp lại hệ số mới (nhớ rút `J_VIN` + tắt `SW_MAIN` trước khi cắm USB!), kiểm tra lại với cả `100g` và `200g` đạt sai số `≤ ±2–3g`.
   - **Test 5 — Motor TT & Kiểm tra `MOSFET D4184`**:
     - Bật `SW_MOTOR = ON`, cho chạy thử 1 chu trình với hộp `60g`.
     - Kiểm tra chiều quay băng chuyền (nếu chạy ngược từ phải sang trái → **tắt nguồn, đảo 2 đầu dây motor `M+` và `M-`**, giữ nguyên chiều Diode `D1` có vạch trắng hướng về `VOUT+`!).
     - Dùng VOM đo điện áp `V_DS` giữa `VOUT-` và `VIN-` khi motor đang chạy tải: tốt là `< 0.2V` (nếu `> 0.5V` hoặc D4184 nóng → xem mục 5.2 báo cáo kiểm tra).

---

## GIAI ĐOẠN 4: THỬ NGHIỆM TẢI THỰC TẾ & NGHIỆM THU (50g → 350g)

1. **Đo sụt áp nguồn 5V có tải**: Kẹp que đo VOM vào chân `5V_BUS` và `ESP32 VIN` trong lúc `FEEDER` đẩy hộp và Motor khởi động đồng thời → điện áp `5V_BUS` phải giữ `≥ 4.80V`, `ESP32 VIN ≥ 4.55V`, ESP32 không bị reset.
2. **Chạy thử tuần tự từng mức tải (theo dõi cả OLED + Serial + Node-RED Dashboard)**:
   - **Mức 1 (`60g` — LIGHT)**: Cân ổn định → `FEEDER` đẩy qua khe êm → chạm `IR_BIN1` → Motor dừng `250ms` → `SERVO LIGHT` gạt rơi xuống **Máng 1** → Dashboard tăng `LIGHT Count +1`.
   - **Mức 2 (`150g` — NORMAL)**: Qua `IR_BIN1` (bỏ qua) → chạm `IR_BIN2` → Motor dừng `250ms` → `SERVO NORMAL` gạt rơi xuống **Máng 2** → Dashboard tăng `NORMAL Count +1`.
   - **Mức 3 (`250g` — OVERLOAD)**: Theo dõi kỹ lực đẩy của `SERVO FEEDER` qua khe! Nếu đẩy dứt khoát → qua `IR_BIN1`, `IR_BIN2` → chạm & nhả `IR_BIN3` → chạy thêm `200ms` rơi tự do xuống **Máng 3** → Dashboard tăng `OVERLOAD Count +1`. *(Nếu `SG90 FEEDER` tỏ ra yếu ở `250–300g`, rút ngắn tay đẩy, dán thêm băng keo trơn hoặc nâng cấp riêng `FEEDER` lên `MG90S` 70k!)*
   - **Mức 4 (`350g > 300g` — ERROR)**: Ngay khi đặt lên cân, OLED báo `ERROR STOP (M:0) / LOAD ABOVE 0.30kg`, motor **KHÔNG chạy**, `FEEDER` **KHÔNG đẩy**, Dashboard **KHÔNG tăng bộ đếm**. Nhấc hộp khỏi cân, bấm nút **`SET`** → máy trở về `IDLE` sẵn sàng chu trình mới.
