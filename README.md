# ESP32 Bưu Kiện

Mô hình cân và phân loại bưu kiện dùng ESP32, Load Cell + HX711, ba cảm biến IR, ba servo, băng tải và OLED.

## Firmware

Mã nguồn PlatformIO nằm ở `src/main.cpp`; `sketch.ino` là bản dành cho Arduino IDE.

| Môi trường | Mã nguồn và cấu hình | Ghi chú |
| --- | --- | --- |
| Wokwi | `src/main.cpp`, `platformio.ini` (`esp32dev`), `diagram.json`, `wokwi.toml` | Dùng Wi-Fi giả lập `Wokwi-GUEST`, mức kích hoạt IR của mô phỏng. |
| Mạch thực tế | Cùng mã nguồn `src/main.cpp`, `platformio.ini` (`esp32_real`), `diagram.han-mach.json` | Bật `REAL_HARDWARE`: IR active LOW, hệ số hiệu chuẩn HX711 cho cảm biến thật. Đối chiếu thêm `docs/mini-hardware/GPIO_AND_WIRING_TABLE.md`. |
| Arduino IDE | `sketch.ino` | Bản sao của `src/main.cpp`; nếu dùng mạch thật, phải cấu hình `REAL_HARDWARE` khi biên dịch. |

```sh
pio run -e esp32dev     # mô phỏng Wokwi
pio run -e esp32_real    # phần cứng thật
```

Khi dùng phần cứng thật, nạp môi trường `esp32_real`, kiểm tra sơ đồ đấu dây và hiệu chuẩn Load Cell. Thông tin Wi-Fi cho phần cứng thật được để trống trong mã nguồn.

`sketch.ino` và `src/main.cpp` hiện có nội dung giống nhau. Khi chỉnh firmware, cập nhật đồng thời hai file để bản Arduino IDE không lệch bản PlatformIO.

## Tài liệu và mô phỏng

- `docs/mini-hardware/GPIO_AND_WIRING_TABLE.md`: bảng chân GPIO và đấu dây.
- `docs/mini-hardware/MINI_ASSEMBLY_STEPS.md`: các bước lắp mô hình.
- `node-red/flows.latest-export.json`: bản xuất Node-RED mới nhất do nhóm cung cấp ngày 05/12/2026; import bằng Node-RED Editor → Import → Clipboard hoặc chọn file, rồi kiểm tra broker và đường dẫn lưu dữ liệu trước khi Deploy.
- `node-red/flows.mini.json`: bản flow MINI sinh từ script trong repo; giữ lại để phát triển và đối chiếu với bản xuất thực tế.
- `diagram.json` và `wokwi.toml`: mô phỏng Wokwi.

Mạch thực tế đã chạy theo cập nhật của nhóm. Repo lưu source và sơ đồ để tái tạo; Wi-Fi của mạch thật, hiệu chuẩn cân và các đường dẫn lưu của Node-RED cần đặt theo máy triển khai.
