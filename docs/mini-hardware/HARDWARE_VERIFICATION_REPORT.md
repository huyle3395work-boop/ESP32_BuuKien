# BÁO CÁO KIỂM TRA SƠ ĐỒ, CƠ KHÍ, ERC & NHỮNG MỤC CHƯA TEST THẬT (REV 1.1) — ESP32_BuuKien MINI

- **Ngày cập nhật rà soát cuối**: `2026-11-24`
- **Phạm vi**: Rà soát lần cuối phần cơ khí (truyền động Motor TT `1:120` ↔ trục `8mm` + `608ZZ` + ống PVC `Ø27mm`; hành trình `SERVO FEEDER` với góc firmware cố định `60°`), phần nguồn/bảo vệ (`D4184`, `1N5822`, `ATO Blade 5A 32VDC`, nguồn `5V 4A/5A`, 2 công tắc DC), xác minh link thật shop thứ 2 (`thegioiic.com`, `hshop.vn`, `nshopvn.com`), không sửa firmware `src/main.cpp` và không sửa Node-RED.

---

## 1. Phân tách trạng thái kiểm chứng (Trung thực kỹ thuật)

| Hạng mục | Trạng thái | Bằng chứng cụ thể |
| :--- | :---: | :--- |
| **Kiểm tra sơ đồ điện thật (`REAL_WIRING_MINI.svg/.png` & `POWER_WIRING_MINI.png` REV 1.1)** | **PASS kiểm tra sơ đồ** | 8/8 luật ERC PASS (`0` chân hở, `0` chập VCC/GND, `14/14` GPIO khớp `src/main.cpp`, `0` chân strapping, đúng cực `D1`/`D2`, đúng `R1–R3` pull-up `10kΩ` lên `3.3V` và `R4` pull-down `10kΩ` xuống GND). |
| **Kiểm tra cơ khí & động học (`MECHANICAL_TOP/SIDE/ASSEMBLY` REV 1.1)** | **PASS kiểm tra bản vẽ** | Đã sửa 2 lỗi kỹ thuật nghiêm trọng phát hiện ở rà soát cuối: (1) bổ sung khớp nối mềm `6–8mm` + đĩa tâm ống PVC `Ø27mm` + vị trí 4 vòng bi `608ZZ` trên thành khung; (2) rút gọn bàn cân `70×75 mm` + bố trí `FEEDER` `L=65 mm` quét đối xứng `-30°↔+30°` để đạt hành trình `65 mm` (đẩy hộp `5×5×5 cm` đi `59 mm` rời cân 100%). |
| **Biên dịch Firmware PlatformIO (`esp32dev`) & Wokwi / Offline Regression** | **PASS (Build + Wokwi/Offline)** | Firmware `src/main.cpp` giữ nguyên 100%; `platformio run` PASS (`RAM 14.3%`, `Flash 62.9%`); 3 bộ test `verify_sensors.py`, `verify_completed.py`, `verify_visual.py` đều PASS. |
| **Lắp mạch & chạy thử trên bàn thí nghiệm thật** | **CHƯA TEST THẬT** | Toàn bộ hệ thống chưa lắp phần cứng vật lý. Mọi thông số cơ khí/điện thực tế ở Mục 5 bên dưới đều phải đo kiểm khi chạy thật. |

---

## 2. Kết quả rà soát 1: Truyền động Motor TT vàng `1:120` ↔ Trục `8mm` + Vòng bi `608ZZ` + Ống PVC

### 2.1. Kích thước thật đã xác minh từ trang bán linh kiện
- **Trục Motor TT vàng 1:120** *(xác minh từ bản vẽ kỹ thuật trên `nshopvn.com` & thông số `1:120` trên `dientu24hvn.com`)*: trục nhựa 2 mặt vát, **đường kính ngoài `Ø5.4 mm`**, **bề rộng qua 2 mặt vát `3.7 mm`**, **nhô dài `8.0 mm`**, có lỗ vít tâm; tốc độ `83 RPM @ 5V`, mô-men `1.0 kg·cm`.
- **Vòng bi `608ZZ`** *(xác minh `thegioiic.com` `IC15606`)*: **lỗ trong `ID = 8 mm`**, **đường kính ngoài `OD = 22 mm`**, **dày `7 mm`**.
- **Thanh trượt Inox 304 `8mm`** *(xác minh `thegioiic.com` `IC17523`, dài `30 cm`, cắt đôi thành 2 trục `~15 cm`)*: **`Ø8 mm`**, trượt khít lỗ trong của `608ZZ`.
- **Ống PVC chuẩn VN (Bình Minh / Tiền Phong)**: chọn **ống PVC `Ø27 mm`** (`OD = 27.0 mm`, thành `~1.8–2.0 mm`, **`ID ≈ 23.0–23.4 mm`**) thay cho `Ø32 mm` chung chung trước đây:
  - Tốc độ dài dây băng: `v = π × 2.7 cm × 83 / 60 = 11.7 cm/s` (chậm, đều, dễ bắt IR và dừng chính xác).
  - Lực kéo tiếp tuyến lý thuyết tại mặt con lăn (`R = 1.35 cm`): `F_peak = 1.0 kg·cm / 1.35 cm = 0.74 kgf (~7.3 N)`, tăng `+18%` so với con lăn `Ø32 mm`.

### 2.2. Cách lắp đúng để KHÔNG hỏng trục nhựa TT và KHÔNG trượt quay
1. **Lắp 4 vòng bi `608ZZ` CỐ ĐỊNH trên 2 thành khung băng chuyền** (2 bi cho con lăn chủ động, 2 bi cho con lăn bị động ở rãnh căng đai) → toàn bộ lực căng dây đai truyền vào 4 vòng bi `608ZZ`, **không đè cong trục nhựa TT**.
2. **Ống PVC `Ø27 mm` quay ĐỒNG BỘ cùng trục Inox `8 mm`**: cắt 2 đĩa tròn Fomex `5mm` (đường kính `~23 mm`, khoan lỗ tâm `Ø8 mm` khít chặt trục) dán cứng vào 2 đầu ống PVC và cố định chắc với trục `8 mm` bằng keo epoxy/chốt ngang (tuyệt đối không nhét `608ZZ` vào trong lòng ống PVC của con lăn chủ động vì trục quay sẽ không kéo được ống!).
3. **Bổ sung khớp nối trục thật vào BOM**: dùng **`Khớp Nối Trục Mềm Dài 25mm, Lỗ Trục 6-8` (`IC13304`, `20.520₫`, còn 133 cái tại `thegioiic.com`)**:
   - Đầu lỗ `8 mm`: siết chặt vít chí lên đầu trục Inox `8 mm` (giũa phẳng nhẹ 1 vệt nhỏ trên trục Inox để vít chí ăn chắc, không trượt).
   - Đầu lỗ `6 mm` ↔ trục TT `Ø5.4 mm` (vát `3.7 mm`): khe hở xuyên tâm `~0.3 mm/bên` → **lót 1–2 vòng lá đồng/vỏ lon nhôm mỏng dày `~0.25–0.3 mm`** quanh 2 mặt cong trục TT để định tâm đồng trục trong lỗ `6 mm`, sau đó siết vít chí vuông góc thẳng vào **mặt vát phẳng `3.7 mm`** (vừa tay, không siết quá mạnh làm nứt trục nhựa). Khớp mềm giúp triệt lệch tâm nhẹ giữa motor và vòng bi!

---

## 3. Kết quả rà soát 2: Hành trình `SERVO 1 — FEEDER` với hộp `5×5×5 cm` & khe hở `3–4 mm`

### 3.1. Vấn đề phát hiện ở bản vẽ cũ (`90×90 mm`)
- Firmware [`src/main.cpp`](file:///D:/Data/BAI%20TAP/IOT/ESP32_BuuKien/src/main.cpp#L73-L74) cố định `SERVO_REST_ANGLE = 90°`, `SERVO_PUSH_ANGLE = 30°` → **góc quét cố định `Δθ = 60°`** (và giữ nguyên không sửa firmware).
- Nếu mặt bàn cân dài `90 mm` đặt hộp `50×50×50 mm` ở giữa (`x = 20..70 mm`), muốn đẩy hộp rời hẳn bàn cân qua khe `4 mm` cần hành trình `~78–82 mm`, buộc phải kéo dài tay đẩy lên `~95 mm` làm lực đẩy SG90 giảm mạnh (chỉ còn `~1.0 N`, không đủ sức đẩy hộp 200–300g).

### 3.2. Thiết kế hình học đã tối ưu (giữ nguyên `90° → 30°` của firmware!)
- **Mặt bàn cân rút gọn**: **`70 × 75 mm`** (`70 mm` theo phương X đẩy hộp, `75 mm` theo phương Y).
- **Vị trí đặt hộp `50×50×50 mm`**: có vạch/gờ định vị nhẹ để hộp nằm tại `x = [12 .. 62 mm]` (cách mép phải bàn cân đúng **`8 mm`**).
- **Bố trí trục `SERVO FEEDER`**: gắn cố định trên trụ đứng **bên hông sau của bàn cân** (nối vào tấm đế tổng, cách ly 100% khỏi bàn cân), tay đẩy dài **`L = 65 mm`** nằm ở cao độ **`22–25 mm` trên mặt cân** (ngay giữa hộp `50 mm`, **không bao giờ chạm mặt cân ở mọi góc!**), lắp cánh quét **đối xứng `-30°` (lệnh `90°` nghỉ) ↔ `+30°` (lệnh `30°` đẩy)**:
  - **Hành trình ngang**: `Δx = 2 × L × sin(30°) = 65.0 mm`.
  - **Khoảng hở khi đo cân (`90°`)**: đầu đẩy lùi sau mặt lưng hộp **`6 mm`** → **0% tiếp xúc bàn cân hay hộp trong suốt giai đoạn `WEIGHING`**.
  - **Quãng đường hộp bị đẩy**: `65 - 6 = 59 mm` → hộp dịch từ `[12 .. 62 mm]` sang **`[71 .. 121 mm]`**.
  - **Kiểm tra vượt khe `4 mm` (`70 .. 74 mm`)**: mép sau hộp ở `71 mm > 70 mm` (**rời 100% khỏi bàn cân → `scaleIsEmpty() == true`**), đồng thời **`47 / 50 mm` (`94%` chiều dài hộp)** đã nằm trọn lên dây băng chuyền đang chạy (vì `src/main.cpp` bật Motor TT cùng lúc đẩy `FEEDER`!).
  - **Kiểm tra cung trượt ngang**: `Δy = L × (1 - cos 30°) = 8.7 mm` → gắn mặt đẩy phẳng rộng `20 mm` bọc băng keo trơn ở đầu tay đẩy để trượt êm trên lưng hộp không làm xoay lệch hộp.
  - **Kiểm tra lực đẩy SG90 tại `L = 6.5 cm`**: mô-men định mức `1.6 kg·cm` (`~1.0 kg·cm` an toàn) → lực ngang **`~1.51 N`** an toàn (`2.41 N` stall). Với hộp `300g` đáy dán băng keo trơn (`µ ≈ 0.25`) cần `0.74 N` (dư `~2×` trên lý thuyết), nhưng nếu đáy nhám (`µ ≥ 0.50`) cần `≥ 1.47 N` (rất sát ngưỡng kẹt!).

---

## 4. Kết quả rà soát 3: `D4184`, Diode motor, Nguồn `5V`, Cầu chì DC & 2 Công tắc DC

- **MOSFET `D4184 PWM` (`dientu24hvn.com`)**: Đóng cắt low-side đúng sơ đồ (`VIN+` ← `SW_MOTOR`, `VIN-` → `GND_STAR` dây `20AWG`, `VOUT+` → `M+`, `VOUT-` → `M-`, `TRIG/PWM` ← `GPIO13` + `R4 = 10kΩ` kéo xuống GND, `J1 GND` → `GND_STAR`). Không tích hợp diode trên PCB → **bắt buộc gắn `D1 = 1N5822` (`IC11255`, 3A 40V Schottky) ngoài với Cathode (vạch trắng) → `VOUT+ (M+)` và Anode → `VOUT- (M-)`**, kèm tụ gốm `C3 = 100nF (104)` song song 2 cực motor.
- **Cầu chì DC `F1`**: Đã chuyển sang đúng chuẩn DC còn hàng thực tế: **`ATO Blade 5A 32VDC` (`IC5224`) + `Đế nối dây FS-3210 16AWG` (`IC40146`)** tại `thegioiic.com` (không dùng cầu chì kính `250VAC`).
- **Tụ lọc nguồn**: `C1 = 1000µF/25V` (`IC3642`, còn hàng), `C2 = 470µF/16V` (`IC4172`), `C3/C4/C5 = 100nF (104) 50V` (`IC994`), đều còn hàng tại `thegioiic.com`.
- **Nguồn `5V`**: Đã chốt 2 phương án còn hàng thực tế (`Waveshare 5V–4A` vỏ kín `195k` tại `hshop.vn` jack `5.5×2.1mm` — dư 74% dòng đỉnh `2.3A`; hoặc `Nguồn tổ ong 5V–5A 25W` `107.8k` tại `thegioiic.com` kèm cảnh báo bắt buộc che hộp cách điện kín phần `220VAC`). Không hạ nguồn xuống `5V–2A`.
- **2 Công tắc DC (`SW_MAIN`, `SW_MOTOR`)**: **KHÔNG suy diễn định mức DC từ KCD `250VAC`**. Tại 4 shop vừa kiểm tra chỉ có 1 chiếc `AL6-A (5A/30VDC)` còn hàng trên `nshopvn.com` (`22.500₫`); do cần 2 chiếc, khuyến nghị mua cặp công tắc bập bênh/gạt chuyên dụng xe máy/ô tô **có in rõ `12VDC 10A` hoặc `12VDC 20A` trên thân** (`~15k/cái`).

---

## 5. Tóm tắt đầy đủ những gì **CHƯA TEST THẬT** & **CHƯA XÁC MINH**

### 5.1. Những mục **CHƯA TEST THẬT** (chỉ xác nhận được sau khi lắp phần cứng vật lý)
1. **Lực đẩy thực tế của `SG90` nhựa cho `FEEDER` ở tải `200–300g` (`L = 65 mm`)**: Chưa chạy thử trên hộp thật; phải test tăng dần `50g → 100g → 200g → 300g`, nếu yếu ở `250–300g` phải nâng cấp riêng `FEEDER` sang `MG90S` bánh răng kim loại (`70k` tại `dientu24hvn.com`).
2. **Độ bám & đồng tâm của khớp nối mềm `6–8mm` khi lót shim `0.3mm` lên trục nhựa TT `Ø5.4×3.7mm`**: Phải kiểm tra thực tế không bị đảo trục, không trượt khi kéo hộp `300g` và không làm nứt trục nhựa TT.
3. **Quỹ đạo hộp `5×5×5 cm` đi qua khe `3–4 mm` & bậc hạ `1–2 mm`**: Phải thử thực tế hộp không bị chúi mũi, không xoay chéo do cung `Δy = 8.7 mm`, và rời khỏi mặt cân 100% (`scaleIsEmpty() == true`) trong `FEEDER_PUSH_MS = 800 ms`.
4. **Độ mở bão hòa của MOSFET `D4184` ở mức kích `3.3V`**: Phải đo `V_DS` (`VOUT-` so với `VIN-`) khi motor kéo băng có tải `300g`; nếu `V_DS > 0.5V` hoặc chip ấm → đổi sang mạch `MOSFET Cách Ly` (`23k` tại `dientu24hvn.com`) hoặc `LR7843`.
5. **Độ sụt áp `5V_BUS` & `ESP32 VIN` (sau Schottky `D2 1N5822`) khi `FEEDER` + Motor TT + Wi-Fi hoạt động đồng thời**: Phải đo bằng VOM đạt `5V_BUS ≥ 4.80V`, `ESP32 VIN ≥ 4.55V`, 0 lần reset.
6. **Hệ số `CALIBRATION_FACTOR` của Load Cell 5kg thật, độ ổn định `±5g` khi không rung, và độ nhạy cảm biến IR `LM393` (`IR_ACTIVE_LEVELS = {LOW, LOW, LOW}`) với ánh sáng phòng thật**.

### 5.2. Những mục **CHƯA XÁC MINH** link bán online đầy đủ
1. **Chiếc công tắc DC thứ 2** (chỉ xác minh còn 1 chiếc `AL6-A 5A/30VDC` tại `nshopvn.com`; cặp công tắc xe máy/ô tô `12VDC 10A` mua tiệm phụ tùng/TMĐT cần nhìn rõ thông số DC in trên thân).
2. **Vật tư cơ khí tiệm địa phương** (`~125.000₫`: Fomex `5mm`, đoạn ống PVC `Ø27mm`, bạt PVC trơn, keo/băng keo) và **phí vận chuyển chính xác** theo địa chỉ nhận hàng.
