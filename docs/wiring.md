# Đấu nối phần cứng

> Ghi lại cổng và chân GPIO **thực tế** vào file này khi lắp (đặc tả mục 4). Chân chỉ sửa trong `pins.h`, không sửa code.
> ESP32 **không chịu 5 V** ở chân GPIO. Cảm biến analog cấp **3V3**.

## Sơ đồ tổng thể

```
 Node A - YoloUNO (cảm biến, web, OTA)                    Node B - Yolo:Bit + mạch mở rộng
 DHT20 ─I2C   ẩm đất ─A0   ánh sáng ─A1               relay bơm ── bơm chìm (nguồn 5 V riêng)
 siêu âm (TRIG D2, ECHO D3) trên nắp bồn               relay quạt ── quạt mini   LED RGB   IR receiver
          │ USB serial                 <──── ESP-NOW (cùng router, cùng kênh) ────>
          v
  PC: gateway/main.py ── MQTT Gateway API ──> CoreIOT (SI-Gateway, SI-Sensor, SI-Actuator)
```

## Node A — YoloUNO (`firmware/node_a_yolouno/include/pins.h`)

| Linh kiện (kit) | Chân module | Nối vào YoloUNO | Trong `pins.h` | Ghi chú |
|---|---|---|---|---|
| DHT20 | SDA / SCL / VCC / GND | GPIO11 / GPIO12 / 3V3 / GND | `PIN_SDA 11`, `PIN_SCL 12` | I2C 0x38, giống Lab 3 `Wire.begin(11, 12)` |
| Cảm biến ẩm đất (điện trở) | tín hiệu / VCC / GND | A0 = GPIO1 / 3V3 / GND | `PIN_SOIL 1` | ADC1. Dễ ăn mòn: chỉ cắm vào đất khi test |
| Cảm biến ánh sáng | tín hiệu / VCC / GND | cổng A3-A2 = GPIO3 / 3V3 / GND (đã đo trên board thật) | `PIN_LIGHT 3` | ADC1; mV giảm khi sáng, cần hiệu chuẩn |
| Cảm biến siêu âm | TRIG / ECHO / VCC / GND | GPIO6 / GPIO7 / VCC / GND (đã đo trên board thật) | `PIN_TRIG 6`, `PIN_ECHO 7` | Xem lưu ý ECHO bên dưới |
| Cáp USB-C dữ liệu | | PC chạy Gateway | | Gateway đọc/ghi JSON qua cổng COM |

- **ECHO 5 V:** đo chân ECHO bằng đồng hồ khi có vật trước cảm biến. Nếu lên 5 V thì thêm cầu chia
  1 kΩ (nối tiếp) + 2 kΩ (xuống GND) trước GPIO6, hoặc cấp cảm biến 3V3 nếu module chạy được ở 3V3.
- Siêu âm gắn trên nắp bồn, nhìn thẳng xuống mặt nước; **cách mặt nước đầy ít nhất 5 cm**.
- Chỉ dùng chân ADC1 (GPIO1–10): ADC2 không đọc được khi bật Wi-Fi.

## Node B — Yolo:Bit (`firmware/node_b_yolobit/include/pins.h`)

Đặc tả chưa có bảng cổng P → GPIO. **Dò bằng `tools/do_chan`** (hoặc xin bảng chân từ lab/OhStem), rồi điền bảng:

| Linh kiện | Cổng mạch mở rộng (P?) | GPIO dò được | Trong `pins.h` |
|---|---|---|---|
| Relay bơm | P__ | ___ | `PIN_PUMP` |
| Relay quạt (hoặc module quạt Grove) | P__ | ___ | `PIN_FAN` |
| Module LED RGB | P__ | ___ | `PIN_RGB`, `RGB_COUNT` = số LED đếm trên module |
| IR receiver | P__ | ___ | `PIN_IR` |

Firmware để mặc định `-1`: **không điều khiển chân nào** cho tới khi điền (an toàn khi chưa dò).

Cách dò (đặc tả 7.2): cắm một relay **chưa nối tải** vào cổng cần dò, nạp `tools/do_chan`
(`pio run -d tools/do_chan -t upload`), mở Serial, ghi số đang in lúc relay kêu. Không bấm nút A, B khi đang dò.
Nạp Arduino sẽ ghi đè firmware OhStem: xin phép lab và hỏi cách khôi phục trước.

Mã nút remote: nạp Node B, mở Serial, bấm nút, đọc dòng `[IR] cmd=0x..` rồi điền `IR_WATER`, `IR_STOP`, `IR_FAN`.

## Nguồn và an toàn (đặc tả mục 4)

- Bơm lấy **nguồn 5 V riêng**, không lấy từ board. Yolo:Bit cấp riêng qua USB.
- **Diode 1N4007 song song với mỗi động cơ rời** (bơm, quạt 2 dây), vạch trên diode quay về cực dương.
- **Đầu ra của ống cao hơn mực nước cao nhất trong bồn**, nếu không nước tự chảy (siphon) sau khi tắt bơm,
  làm hỏng phép đo và tràn chậu.
- Đặt board cao hơn bồn và che kín khỏi nước. Ngắt nguồn trước khi đổi dây.
- Trên Yolo:Bit **chưa nối bơm cho đến khi đã thử**: relay không nhá lúc cấp nguồn/reset (Chương 4 #12) và đóng
  chắc khi điều khiển từ cổng mạch mở rộng.
- Bơm không để chạy khô. Firmware Node B tự tắt sau tối đa 15 s mỗi lệnh, từ chối bơm khi bồn cạn hoặc quá 30 s
  không có số mực nước.

## Wi-Fi, kênh và MAC

- Hai node vào **cùng router**, firmware gọi `WiFi.setSleep(false)` và thêm peer với `channel = 0` (kênh hiện tại).
  Log khởi động in `kenh N` ở cả hai node: **hai số phải bằng nhau**. Cố định kênh router (1, 6 hoặc 11).
- MAC in ra lúc khởi động. Ghi vào `NODE_B_MAC` (Node A `config.h`) và `NODE_A_MAC` (Node B `config.h`);
  để toàn 0 thì hai node tự học MAC của nhau.

| Board | MAC | Kênh |
|---|---|---|
| Node A YoloUNO | __:__:__:__:__:__ | __ |
| Node B Yolo:Bit | __:__:__:__:__:__ | __ |

## Hiệu chuẩn trước khi đặt ngưỡng (đặc tả 6.4)

Tắt Gateway (cùng cổng COM), rồi:

```
python tools/node_a_cli.py COM5 calibrate dry       # que trong đất khô
python tools/node_a_cli.py COM5 calibrate wet       # đất bão hòa, chờ 1 phút
python tools/node_a_cli.py COM5 sigma -n 100        # mặt nước yên: in sigma siêu âm và 3 sigma
```

1. **Ẩm đất:** 2 điểm khô / bão hòa, lưu NVS.
2. **Siêu âm:** 100 mẫu khi mặt nước yên → σ; `diagnose.dd_min` = 3σ. Làm tương tự cho ẩm đất → `dm_min`.
3. **Bơm:** chạy 5 lần (`node_a_cli.py COM5 water --sec 5`), hứng vào cốc chia vạch → lưu lượng Q.
4. **Chọn bồn:** Δh = Q × T_pump / A phải đủ lớn so với 3σ, nên ≥ 10 mm.
5. **d_max:** khoảng cách lúc nước còn vừa đủ ngập bơm → `D_MAX_MM` (Node A) và `diagnose.d_max_mm` (Gateway).

Ghi mọi số đo vào `docs/measurements.csv` ngay khi đo.
