# DANH SÁCH LINH KIỆN ĐÃ XÁC MINH ĐA SHOP & DỰ TOÁN NGÂN SÁCH (REV 1.1) — ESP32_BuuKien MINI

- **Ngày kiểm tra trực tiếp các website**: `2026-11-24`
- **Các shop đã truy cập xác minh trực tiếp trang sản phẩm**:
  1. **Shop chính**: Điện Tử 24H — `https://dientu24hvn.com/`
  2. **Shop thứ 2 (bảo vệ DC, thụ động, truyền động cơ khí & nguồn tổ ong)**: Thế Giới IC — `https://www.thegioiic.com/`
  3. **Shop nguồn Adapter vỏ kín**: HShop — `https://hshop.vn/` *(đã kiểm tra thêm `https://nshopvn.com/` cho kích thước trục Motor TT & công tắc DC)*
- **Ngân sách tối đa**: **`1.000.000 VNĐ`**
- **Nguyên tắc trung thực**:
  - **KHÔNG** suy diễn định mức DC từ thông số AC của công tắc `KCD1/KCD4` (`250VAC`).
  - **KHÔNG** tự ý bỏ linh kiện bảo vệ (cầu chì DC, diode `1N5822`, tụ `1000µF`/`470µF`/`104`, công tắc DC) và **KHÔNG** hạ nguồn xuống `5V–2A`.
  - Đã bổ sung đầy đủ **khớp nối trục mềm `6–8mm`**, **4× vòng bi `608ZZ`**, **thanh trượt Inox `8mm`** và **ốc `M3/M4`** bằng link thật + giá thật + còn hàng tại `thegioiic.com`.

---

## 1. Đơn hàng 1 — Điện Tử 24H (`https://dientu24hvn.com/`) — **ĐÃ XÁC MINH CÒN HÀNG**

*(Đã tối ưu bỏ món trùng lặp điện trở 10kΩ để mua gói 1% xác minh còn hàng tại `thegioiic.com`, dùng board hàn `5×7cm` và bỏ breadboard 400 lỗ / linh kiện dự phòng thừa để giữ tổng toàn dự án dưới `1.000.000₫`.)*

| STT | Tên chính xác trên `dientu24hvn.com` | Biến thể cần chọn | SL | Đơn giá | Thành tiền | Link trang sản phẩm thực tế |
| :-: | :--- | :--- | :-: | --: | --: | :--- |
| 1 | `ESP32 WROOM32 30P DEVKITC V1 MICRO USB CP2102 WIFI (2.4G) + BLUETOOTH` | **`ESP32 30P`** *(SKU `ESP30`)* | 1 | 125.000₫ | 125.000₫ | https://dientu24hvn.com/san-pham/esp32-wroom32-30p-devkitc-v1-micro-usb-cp2102-wifi-2-4g-bluetooth/ |
| 2 | `Cảm Biến Loadcell 5kg – 10kg – 20kg` | **`5KG`** *(SKU `77J1_24H`)* | 1 | 46.000₫ | 46.000₫ | https://dientu24hvn.com/san-pham/cam-bien-loadcell-5kg-10kg-20kg/ |
| 3 | `Mạch Chuyển Đổi ADC 24bit Loadcell HX711` | Mặc định | 1 | 15.000₫ | 15.000₫ | https://dientu24hvn.com/san-pham/mach-chuyen-doi-adc-24bit-loadcell-hx711/ |
| 4 | `Màn Hình LCD Oled 0.96 – 1.3 Inch Giao Tiếp I2C` | **`0.96 inch`** *(SKU `9W56_24H`, SSD1306 `0x3C`)* | 1 | 52.000₫ | 52.000₫ | https://dientu24hvn.com/san-pham/man-hinh-lcd-oled-0-96-1-3-inch-giao-tiep-i2c/ |
| 5 | `Động cơ servo SG90 180 độ bánh răng nhựa` | Mặc định (`180°`) | 3 | 32.000₫ | 96.000₫ | https://dientu24hvn.com/san-pham/dong-co-servo-sg90-180-do-banh-rang-nhua/ |
| 6 | `Cảm Biến Vật Cản Hồng Ngoại` | Mặc định (`LM393`, 3.3–5V, active-LOW) | 3 | 10.000₫ | 30.000₫ | https://dientu24hvn.com/san-pham/cam-bien-vat-can-hong-ngoai/ |
| 7 | `Động cơ giảm tốc vàng kèm bánh xe` | **`Động Cơ`** *(1:120, 83 RPM @ 5V)* | 1 | 14.000₫ | 14.000₫ | https://dientu24hvn.com/san-pham/dong-co-giam-toc-vang-kem-banh-xe/ |
| 8 | `Mạch công suất mosfet D4184 PWM` | Mặc định (`3.3–20V`, low-side) | 1 | 10.000₫ | 10.000₫ | https://dientu24hvn.com/san-pham/mach-cong-suat-mosfet-d4184-pwm/ |
| 9 | `Jack DC cái 5.5*2.1mm đầu vào cổng Domino` *(bỏ nếu chọn PA2 nguồn tổ ong)* | Mặc định (`5.5×2.1mm`) | 1 | 3.500₫ | 3.500₫ | https://dientu24hvn.com/san-pham/jack-dc-cai-5-52-1mm-dau-vao-cong-domino/ |
| 10 | `5 nút nhấn nhả 6x6x4.3mm gắn Mạch` | Gói 5 cái *(dùng 3, dư 2)* | 1 | 3.000₫ | 3.000₫ | https://dientu24hvn.com/san-pham/5-nut-nhan-nha-6x6x4-3mm-gan-mach/ |
| 11 | `Dây cắm testboard Đực đực 20cm (10 sợi)` | `20cm` | 2 | 4.500₫ | 9.000₫ | https://dientu24hvn.com/san-pham/day-cam-testboard-duc-duc-20cm-bo/ |
| 12 | `Dây cắm testboard Đực cái 20cm (10 sợi)` | `20cm` | 3 | 4.500₫ | 13.500₫ | https://dientu24hvn.com/san-pham/day-cam-testboard-duc-cai-20cm-bo/ |
| 13 | `Dây điện đôi nhỏ lõi đồng mạ kẽm chống oxy hóa 0.5mm (20 AWG) 1 mét` | `1 mét` (đỏ-đen) | 2 | 5.000₫ | 10.000₫ | https://dientu24hvn.com/san-pham/day-dien-doi-nho-loi-dong-ma-kem-chong-oxy-hoa-0-5mm-20-awg-1-met/ |
| 14 | `Cút nối nhanh dây điện 32A 250VAC PCT (3 vào, 3 ra)` | `3 vào, 3 ra` | 2 | 6.000₫ | 12.000₫ | https://dientu24hvn.com/san-pham/cut-noi-nhanh-day-dien-32a-250vac-pct-3-vao-3-ra/ |
| 15 | `Test board hàn, Bản mạch hàn 2 mặt 5x7cm` | `5×7cm` FR4 | 1 | 7.000₫ | 7.000₫ | https://dientu24hvn.com/san-pham/test-board-han-ban-mach-2-mat-5x7cm-soi-thuy-tinh/ |
| | **TỔNG ĐƠN 1 (`dientu24hvn.com` — ĐÃ XÁC MINH)** | | | | **446.000₫** | *(442.500₫ nếu bỏ Jack DC Domino theo PA2)* |

---

## 2. Đơn hàng 2 — Thế Giới IC (`https://www.thegioiic.com/`) — **ĐÃ XÁC MINH CÒN HÀNG**

*(Gồm toàn bộ phần bảo vệ DC chuẩn, diode, tụ lọc, điện trở `10kΩ`, header/jumper `J_VIN` và bộ truyền động cơ khí `khớp nối 6–8mm` + `608ZZ` + `trục 8mm` + `ốc M3/M4`!)*

| STT | Tên chính xác trên `thegioiic.com` | Mã SKU / Ghi chú | SL | Đơn giá | Thành tiền | Link trang sản phẩm thực tế |
| :-: | :--- | :--- | :-: | --: | --: | :--- |
| 16 | `Cầu Chì Xe Máy, Ô Tô Màu Cam ATO Blade 5A 32V` | `IC5224` (**chuẩn `32VDC`**, còn 1.583) | 3 *(dùng 1, dư 2)* | 1.140₫ | 3.420₫ | https://www.thegioiic.com/cau-chi-xe-may-o-to-mau-cam-ato-blade-5a-32v |
| 17 | `FS-3210 Đế Cầu Chì Medium Blade Nối Dây` | `IC40146` (dây `16AWG`, 30cm, còn 166) | 1 | 12.540₫ | 12.540₫ | https://www.thegioiic.com/fs-3210-de-cau-chi-medium-blade-noi-day |
| 18 | `1N5822 Diode Schottky 40V 3A DO-201AD` | `IC11255` (`D1` flyback + `D2` USB + 1 dư, còn 2.890) | 3 | 1.254₫ | 3.762₫ | https://www.thegioiic.com/1n5822-diode-schottky-40v-3a-do-201ad |
| 19 | `Tụ Hóa 1000uF 25V 10x17mm Xuyên Lỗ` | `IC3642` (`C1` lọc servo, còn 2.646) | 2 | 1.710₫ | 3.420₫ | https://www.thegioiic.com/tu-hoa-1000uf-25v-10x17mm-xuyen-lo |
| 20 | `Tụ Hóa 470uF 16V 8x12.5mm Xuyên Lỗ` | `IC4172` (Min: 5, `C2` lọc VIN, còn 978) | 5 | 912₫ | 4.560₫ | https://www.thegioiic.com/tu-hoa-470uf-16v-8x12-5mm-xuyen-lo |
| 21 | `Tụ Gốm Tròn 100nF (0.1uF) 50V` | `IC994` (Min: 20, code `104`, còn 27.385) | 20 | 144₫ | 2.880₫ | https://www.thegioiic.com/tu-gom-tron-100nf-0-1uf-50v |
| 22 | `Điện Trở 10 KOhm 1/4W 1% 5 Vòng Màu` | `IC11493` (Min: 50, dùng 4, còn 29.650) | 50 | 64₫ | 3.200₫ | https://www.thegioiic.com/dien-tro-10-kohm-1-4w-1-5-vong-mau |
| 23 | `Hàng Rào Đực Đơn 2.54mm 40 Chân 1 Hàng Cao 11.2mm` | `IC872` (Min: 5, cắt 2 chân làm `J_VIN`, còn 10.627) | 5 | 798₫ | 3.990₫ | https://www.thegioiic.com/hang-rao-duc-don-2-54mm-40-chan-1-hang-cao-11-2mm-xuyen-lo-mau-den |
| 24 | `Jumper 2.54mm Ngắn Mạch 6.5mm Màu Đen` | `IC1306` (Min: 20, dùng 1 cho `J_VIN`, còn 169.031) | 20 | 228₫ | 4.560₫ | https://www.thegioiic.com/jumper-2-54mm-ngan-mach-6-5mm-mau-den |
| 25 | **`Khớp Nối Trục Mềm Dài 25mm, Lỗ Trục 6-8`** | `IC13304` (nối TT `Ø5.4×3.7mm` + shim `0.3mm` ↔ trục `8mm`, còn 133) | 1 | 20.520₫ | 20.520₫ | https://www.thegioiic.com/khop-noi-truc-mem-dai-25mm-lo-truc-6-8 |
| 26 | **`608ZZ Bạc Đạn Vòng Bi Trong 8mm Ngoài 22mm Dày 7mm`** | `IC15606` (lắp 4 bi trên 2 thành khung, còn 1.182) | 4 | 3.420₫ | 13.680₫ | https://www.thegioiic.com/608zz-bac-dan-vong-bi-trong-8mm-ngoai-22mm-day-7mm |
| 27 | **`Thanh Trượt 8mm Dài 30cm Inox 304`** | `IC17523` (cắt đôi thành 2 trục `~15cm`, còn 33) | 1 | 28.946₫ | 28.946₫ | https://www.thegioiic.com/thanh-truot-8mm-dai-30cm-inox-304 |
| 28 | `Ốc Lục Giác M3 x 10mm DIN912 304` | `IC10153` (Min: 10, gắn servo/board, còn 14.482) | 10 | 673₫ | 6.730₫ | https://www.thegioiic.com/oc-luc-giac-m3-x-10mm-din912-304 |
| 29 | `Ốc Lục Giác M4 x 10mm DIN912 304` | `IC10175` (gắn Load Cell + ốc chặn quá tải, còn 8.628) | 6 | 1.003₫ | 6.018₫ | https://www.thegioiic.com/oc-luc-giac-m4-x-10mm-din912-304 |
| | **TỔNG ĐƠN 2 (`thegioiic.com` — chưa gồm nguồn — ĐÃ XÁC MINH)** | | | | **118.226₫** | |

*(Ghi chú: Nếu chọn **Khớp nối cứng `6–8mm`** `IC20164` tại https://www.thegioiic.com/khop-noi-truc-cung-dai-25mm-lo-truc-6-8 giá `11.400₫` thì tiết kiệm `9.120₫`, nhưng **khớp nối mềm `IC13304`** bù lệch tâm tốt hơn nhiều để bảo vệ trục nhựa TT!)*

---

## 3. Lựa chọn Nguồn `5V (4A–5A)` đã xác minh CÒN HÀNG (Chọn 1 trong 2 phương án)

> *Kết quả kiểm tra tồn kho thực tế ngày 2026-11-24*: `Adapter vỏ kín 5V–5A` `IC33917` trên `thegioiic.com` (`205.200₫`) hiện đang **HẾT HÀNG**, `dientu24hvn.com` và `nshopvn.com` không có hàng. Hai phương án **ĐANG CÒN HÀNG** đã xác minh:

| Phương án | Sản phẩm & Shop | Giá xác minh | Link thực tế | Đánh giá an toàn & kỹ thuật |
| :--- | :--- | --: | :--- | :--- |
| **PA1 — KHUYÊN DÙNG (Vỏ kín an toàn 100%)** | **`Waveshare 5V 4A DC Power Supply with 5.5×2.1mm DC Jack`** (`hshop.vn`, `HS2104V`, **Còn hàng**) | **195.000₫** | https://hshop.vn/nguon-adapter-waveshare-power-supply-5v-4a-dc-jack-for-jetson-nano | Vỏ nhựa kín không hở 220VAC, có OCP/OVP/SCP, đầu **`5.5×2.1mm`** khớp 100% Jack Domino Điện Tử 24H. Dòng **`4.0A`** dư `+74%` so với đỉnh `~2.3A` (dư `+25%` cả khi kẹt `~3.2A`). |
| **PA2 — TIẾT KIỆM & ĐÚNG `5V–5A` 25W** | **`Nguồn Xung Tổ Ong 5V 5A 25W`** (`thegioiic.com`, `IC3983`, **Còn 13 cái**) + dây nguồn AC & hộp nhựa che cọc 220VAC (`~25.000₫`) | **107.800₫** *(+25k dây AC/hộp che)* | https://www.thegioiic.com/nguon-xung-to-ong-5v-5a-25w | Gộp chung Đơn 2 (tiết kiệm cả tiền nguồn lẫn 1 lượt ship!). **CẢNH BÁO**: Bắt buộc che kín 3 cọc `L / N / PE (220VAC)` bằng hộp cách điện trước khi cấp nguồn để chống giật! |

---

## 4. Các món còn lại mua ngoài (Công tắc DC & Vật tư cơ khí tiệm địa phương)

| STT | Hạng mục | SL | Giá | Xác minh | Ghi chú thực tế |
| :-: | :--- | :-: | --: | :---: | :--- |
| 30 | **2× Công tắc ON/OFF ghi rõ định mức DC (`≥ 5A DC` / `12VDC 10A–20A`)** cho `SW_MAIN` & `SW_MOTOR` | 2 | **~30.000₫** | **1 cái ĐÃ XÁC MINH** *(cái thứ 2 CHƯA XÁC MINH)* | Qua 4 shop điện tử chỉ có 1 chiếc `AL6-A (5A/30VDC)` còn hàng trên `nshopvn.com` (`22.500₫`: https://nshopvn.com/product/nut-nhan-tu-giu-co-den-al6-a-12v/?variant=118050). Khuyên mua 1 cặp công tắc xe máy/ô tô **in rõ chữ `12VDC 10A` hoặc `12VDC 20A` trên thân** tại tiệm phụ tùng xe (`~15k/cái`). **CẤM suy diễn định mức DC từ KCD `250VAC`!** |
| 31 | **Vật tư cơ khí tự chế** (mua tiệm điện nước / văn phòng phẩm): 2 tấm Fomex `5mm` A3 (`~55k`) + 1 đoạn `30cm` **ống PVC chuẩn VN `Ø27mm`** (`~10k`, OD `27mm`, ID `~23mm`) + 1 dải bạt PVC trơn rộng `92–95mm` (`~30k`) + keo nến/502/băng keo điện & trong/đệm cao su/6 hộp bìa cứng `5×5×5cm` (`~30k`) | 1 bộ | **~125.000₫** | **CHƯA XÁC MINH** *(cửa hàng địa phương)* | Vòng bi `608ZZ`, trục `8mm`, khớp nối `6–8mm` và ốc `M3/M4` đã chuyển sang Đơn 2 (đã xác minh link & giá thật). |

---

## 5. Tổng hợp ngân sách cuối cùng (Cả 2 phương án đều `≤ 1.000.000₫`)

| Hạng mục | **Phương án 1 (Vỏ kín `Waveshare 5V–4A` — An toàn nhất)** | **Phương án 2 (`Tổ ong 5V–5A` — Tiết kiệm nhất)** | Trạng thái giá |
| :--- | --: | --: | :---: |
| Đơn 1 — `dientu24hvn.com` | 446.000₫ | 442.500₫ *(bỏ Jack DC)* | **ĐÃ XÁC MINH** |
| Đơn 2 — `thegioiic.com` (bảo vệ + thụ động + cơ khí `6–8mm/608ZZ/trục 8mm/ốc`) | 118.226₫ | 118.226₫ | **ĐÃ XÁC MINH** |
| Nguồn 5V (`hshop.vn` PA1 / `thegioiic.com` PA2 + dây AC/hộp che) | 195.000₫ | 132.800₫ *(107.8k + 25k)* | **ĐÃ XÁC MINH** *(trừ dây AC 25k)* |
| 2× Công tắc ghi rõ định mức DC (`≥ 5A DC`) | ~30.000₫ | ~30.000₫ | **CHƯA XÁC MINH đủ 2 cái** |
| Vật tư cơ khí tiệm địa phương (Fomex, PVC `Ø27mm`, bạt PVC, keo/băng keo) | ~125.000₫ | ~125.000₫ | **CHƯA XÁC MINH** |
| Phí vận chuyển ước tính (3 đơn PA1 / 2 đơn PA2) | ~75.000₫ | ~50.000₫ | **CHƯA XÁC MINH** |
| **TỔNG CỘNG DỰ KIẾN (chưa thêm dự phòng hỏng)** | **~989.226₫ (`≤ 1.000.000₫`)** | **~898.526₫ (`≤ 1.000.000₫`)** | **76%–77% giá trị đã xác minh trực tiếp** |
| *Dự phòng tùy chọn (chỉ mua ở PA2 nếu muốn)*: 1× SG90 (`32k`) + 1× IR (`10k`) + Breadboard 400 (`14k`) | *(Bỏ để giữ dưới 1 triệu)* | +56.000₫ → **~954.526₫** | **ĐÃ XÁC MINH** tại ĐT24H |

> **Lưu ý trung thực về ngân sách**: Trong Phương án 1 (`~989.226₫`), phần **đã xác minh trực tiếp** là **`759.226₫`** (Đơn 1 + Đơn 2 + Waveshare 5V-4A); phần còn lại **`~230.000₫`** (2 công tắc DC + vật tư Fomex/PVC/bạt + ship) cần kiểm tra giá thực tế khi mua để chắc chắn không vượt mốc `1.000.000₫`. Nếu lo sát trần `1.000.000₫`, có thể dùng `Khớp nối cứng 6–8mm` (`11.400₫` thay `20.520₫`, giảm `9.120₫`) hoặc chọn **Phương án 2** (dư hẳn `~101.000₫`, nhưng bắt buộc bọc hộp cách điện kín phần 220VAC!).
