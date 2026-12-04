# ESP32 Bưu Kiện

Mô hình cân và phân loại bưu kiện dùng ESP32, Load Cell + HX711, ba cảm biến IR, ba servo, băng tải và OLED.

## Firmware

Mã nguồn PlatformIO nằm ở `src/main.cpp`; `sketch.ino` là bản dành cho Arduino IDE.

```sh
pio run -e esp32dev     # mô phỏng Wokwi
pio run -e esp32_real    # phần cứng thật
```

Khi dùng phần cứng thật, nạp môi trường `esp32_real`, kiểm tra sơ đồ đấu dây và hiệu chuẩn Load Cell. Thông tin Wi-Fi cho phần cứng thật được để trống trong mã nguồn.

## Tài liệu và mô phỏng

- `docs/mini-hardware/GPIO_AND_WIRING_TABLE.md`: bảng chân GPIO và đấu dây.
- `docs/mini-hardware/MINI_ASSEMBLY_STEPS.md`: các bước lắp mô hình.
- `node-red/flows.mini.json`: flow Node-RED.
- `diagram.json` và `wokwi.toml`: mô phỏng Wokwi.
