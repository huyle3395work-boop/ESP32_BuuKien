# Hệ thống IoT phân loại bưu kiện theo khối lượng

**Nhóm 19 · Môn Internet of Things · Trường Đại học Công Thương TP.HCM**

Một bưu kiện vừa được đặt lên bàn cân: làm sao đo đủ ổn định, đưa kiện lên băng tải rồi gạt vào đúng máng? Nhóm 19 xây dựng mô hình dùng ESP32, Load Cell và HX711 để cân; ba cảm biến IR để theo dõi vị trí; ba servo và một motor để cấp liệu, phân loại. Kết quả được hiển thị trên OLED và gửi qua MQTT đến Dashboard Node-RED.

[💻 Firmware ESP32](src/main.cpp) · [▶️ Chạy Wokwi](#chạy-mô-phỏng-wokwi) · [🔀 Flow Node-RED](node-red/flows.latest-export.json) · [🔌 Đấu dây mạch thật](docs/mini-hardware/GPIO_AND_WIRING_TABLE.md) · [🧪 Báo cáo kiểm thử](TEST_REPORT.md)

## 📸 Mạch mô phỏng và flow Node-RED

![Sơ đồ mô phỏng Wokwi của hệ thống phân loại bưu kiện](images/wokwi-mini.png)

*Hình 1. Mạch Wokwi trong slide của nhóm: ESP32, Load Cell + HX711, ba cảm biến IR, ba servo, OLED, các nút điều chỉnh và tín hiệu motor.*

![Flow Node-RED nhận dữ liệu MQTT, cập nhật Dashboard và lưu lịch sử bưu kiện](images/node-red-flow.png)

*Hình 2. Flow Node-RED của nhóm. Nhánh trên hiển thị khối lượng, lớp phân loại và trạng thái; nhánh dưới ghi sự kiện hoàn thành, cập nhật bộ đếm, biểu đồ và mô phỏng băng tải.*

## 📚 Hệ thống hoạt động như thế nào?

### 1. Cân bưu kiện trước khi cấp liệu

Load Cell tạo tín hiệu điện rất nhỏ khi bưu kiện tác dụng lực lên mặt cân. HX711 khuếch đại và chuyển tín hiệu thành số để ESP32 tính khối lượng. ESP32 chỉ chấp nhận kiện từ **0,03 kg** và chỉ chốt khối lượng sau **1 giây ổn định**, có ít nhất bốn mẫu mới với biên độ dao động không quá **5 g**. Nếu nhấc kiện ra trước lúc chốt, hệ thống không tính đó là một kiện đã xử lý.

### 2. Phân loại và điều khiển cơ cấu gạt

Ngưỡng LIGHT mặc định là **0,10 kg**; người dùng có thể chỉnh trong khoảng **0,05–0,19 kg**. Bảng dưới là quy tắc trong [firmware hiện tại](src/main.cpp), áp dụng cho hộp mẫu của mô hình MINI.

| Khối lượng đã chốt | Kết quả | Hành động |
| --- | --- | --- |
| Dưới 0,03 kg | Chưa nhận kiện | Tiếp tục đợi trên bàn cân. |
| Từ 0,03 kg đến ngưỡng LIGHT | **LIGHT** | Servo cấp liệu đẩy lên băng; servo trạm 1 gạt vào máng 1. |
| Trên ngưỡng LIGHT đến 0,20 kg | **NORMAL** | Servo trạm 2 gạt vào máng 2. |
| Trên 0,20 kg đến 0,30 kg | **OVERLOAD** | Kiện đi tới cuối băng và vào máng 3; không có servo gạt ở trạm cuối. |
| Trên 0,30 kg | **ERROR** | Dừng motor, không cấp liệu; xử lý kiện rồi dùng nút SET để phục hồi. |

Ba cảm biến IR xác nhận kiện đến trạm 1, trạm 2 hoặc cuối băng. Servo đầu tiên là **feeder** đặt cạnh bàn cân; hai servo còn lại là cần gạt LIGHT và NORMAL. Cảm biến IR ở cuối băng chỉ xác nhận kiện OVERLOAD đi qua, **không đo trực tiếp kiện đã nằm trong máng**.

### 3. Theo dõi qua MQTT và Node-RED

ESP32 tự ra quyết định cân và gạt tại mạch. Qua Wi-Fi, thiết bị publish khối lượng, lớp phân loại, trạng thái và sự kiện `completed` lên broker MQTT; Node-RED nhận các topic này để cập nhật Dashboard. Dashboard gửi lệnh đổi ngưỡng về ESP32 qua `group19/parcel/set_threshold`.

| Topic chính | Vai trò |
| --- | --- |
| `group19/parcel/weight` | Khối lượng hiển thị theo kg. |
| `group19/parcel/class` | `LIGHT`, `NORMAL` hoặc `OVERLOAD`. |
| `group19/parcel/status` | Trạng thái xử lý hoặc lỗi. |
| `group19/parcel/completed` | Sự kiện hoàn thành gồm `parcel_id`, khối lượng, lớp và máng. |
| `group19/parcel/visual` | Trạng thái để mô phỏng chuyển động trên Dashboard. |
| `group19/parcel/set_threshold` | Lệnh thay đổi ngưỡng LIGHT từ Dashboard. |

Node-RED tăng bộ đếm từ sự kiện `completed` hợp lệ, thay vì tăng ngay khi ESP32 phát nhãn phân loại. `parcel_id` giúp nhận biết gói gửi lại để tránh đếm trùng. Flow còn lưu nhật ký và CSV cho bản MINI.

## 🧪 Kết quả và phạm vi kiểm thử

[Báo cáo kiểm thử ngày 24/11/2026](TEST_REPORT.md) ghi nhận Wokwi kết nối MQTT và Node-RED đã xử lý ba kiện mẫu: **0,069 kg → LIGHT**, **0,150 kg → NORMAL**, **0,250 kg → OVERLOAD**. Kiện **0,400 kg** chuyển `ERROR` và không được tính vào bộ đếm. Dashboard ghi nhận một kiện ở mỗi lớp, tổng ba kiện; biểu đồ lịch sử đã được sửa và kiểm tra lại.

Sau thời điểm báo cáo kiểm thử đó, nhóm đã lắp và cho **mạch thực tế chạy được**. Kết quả định lượng trên mạch thật như sai số cân, độ lặp lại và tỉ lệ gạt đúng qua nhiều chu trình chưa được ghi trong `TEST_REPORT.md`; cần đo riêng nếu dùng các con số đó để đánh giá mô hình.

## Chạy mô phỏng Wokwi

1. Cài **Visual Studio Code**, **PlatformIO** và tiện ích **Wokwi**.
2. Mở thư mục repo, biên dịch môi trường mô phỏng:

   ```sh
   pio run -e esp32dev
   ```

3. Mở `diagram.json`, dùng Wokwi trong VS Code để chạy `wokwi.toml`. File này trỏ đến firmware vừa biên dịch trong `.pio/build/esp32dev/`.
4. Mở Serial Monitor ở **115200 baud** để theo dõi cân, trạng thái và kết nối MQTT. Trong Wokwi, firmware dùng `Wokwi-GUEST` và mức kích hoạt IR của cảm biến mô phỏng.

## 🔌 Nạp cho mạch thực tế

Mã PlatformIO nằm ở `src/main.cpp`; `sketch.ino` có cùng nội dung cho Arduino IDE. Môi trường `esp32_real` bật cờ `REAL_HARDWARE` để dùng mức kích hoạt IR **LOW** và hệ số cân khởi đầu cho Load Cell thật.

Trước khi biên dịch, sao chép [`include/wifi_secrets.example.h`](include/wifi_secrets.example.h) thành `include/wifi_secrets.h`, rồi điền tên và mật khẩu **Wi-Fi 2,4 GHz** vào hai giá trị `WIFI_SSID_REAL` và `WIFI_PASSWORD_REAL`. File chứa mật khẩu được Git bỏ qua. Với Arduino IDE, đặt một bản `wifi_secrets.h` cạnh `sketch.ino`.

```sh
pio run -e esp32_real
pio run -e esp32_real -t upload --upload-port COM7
```

Thay `COM7` bằng cổng ESP32 trên máy của m. Nếu không tạo file Wi-Fi hoặc để trống SSID, mạch vẫn phân loại tại chỗ nhưng tắt MQTT; Serial Monitor báo `WiFi SSID empty`. Khi kết nối thành công, Serial báo `WiFi CONNECTED!` rồi `Connecting MQTT... CONNECTED!`. Sau khi nạp, **hiệu chuẩn Load Cell bằng vật có khối lượng biết trước** và đối chiếu chân theo [bảng đấu dây bản MINI](docs/mini-hardware/GPIO_AND_WIRING_TABLE.md). Ba servo và motor lấy nguồn 5 V đủ dòng; GND nguồn ngoài phải nối chung GND ESP32.

## 📊 Import Dashboard Node-RED

1. Cài Node-RED và gói Dashboard 2.0 **`@flowfuse/node-red-dashboard`**.
2. Trong Node-RED Editor, chọn **Import** và nạp [bản export flow mới nhất](node-red/flows.latest-export.json).
3. Kiểm tra broker `broker.emqx.io:1883` và đổi các đường dẫn Windows của hai node File sang thư mục lưu dữ liệu trên máy đang chạy Node-RED.
4. Deploy flow, rồi mở `http://localhost:1880/dashboard/page1` nếu Node-RED dùng cổng mặc định 1880.

Chỉ import **một bản flow đầy đủ** vào workspace mới. `node-red/flows.mini.json` là bản sinh từ script trong repo để phát triển và đối chiếu; `flows.latest-export.json` là bản nhóm xuất sau cùng.

## 🗂️ Tìm tệp theo mục đích

| Muốn xem | Tệp |
| --- | --- |
| Thuật toán cân ổn định, phân loại, servo và MQTT | [src/main.cpp](src/main.cpp) |
| Bản mã cho Arduino IDE | [sketch.ino](sketch.ino) |
| Cấu hình biên dịch Wokwi và mạch thật | [platformio.ini](platformio.ini), [wokwi.toml](wokwi.toml) |
| Mạch mô phỏng | [diagram.json](diagram.json) |
| Sơ đồ lắp mạch và bảng GPIO | [docs/mini-hardware/GPIO_AND_WIRING_TABLE.md](docs/mini-hardware/GPIO_AND_WIRING_TABLE.md) |
| Flow Node-RED để import | [node-red/flows.latest-export.json](node-red/flows.latest-export.json) |
| Ca kiểm thử và giới hạn kết quả | [TEST_REPORT.md](TEST_REPORT.md) |

## 👥 Nhóm thực hiện

| Thành viên | Công việc chính |
| --- | --- |
| Lê Quốc Huy | Mô phỏng Wokwi, firmware ESP32 và tích hợp mạch. |
| Nguyễn Thành Đạt | Kiểm thử, tổng hợp tài liệu và báo cáo. |

Hai thành viên cùng lắp mô hình, kiểm tra Node-RED và chuẩn bị demo.
