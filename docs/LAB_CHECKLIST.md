# Checklist lên lab

## Tuần 1 — thử ba rủi ro lớn nhất trước (đặc tả 11.3)
- [ ] Hỏi thầy 5 câu ở mục 2.2 (quan trọng nhất: dùng Yolo:Bit làm Node B). Không đồng ý → phương án dự phòng mục 9.
- [ ] **Yolo:Bit:** xin phép nạp Arduino, hỏi cách khôi phục firmware OhStem. Nạp `tools/do_chan`, dò chân, điền `pins.h` và `docs/wiring.md`.
- [ ] Relay Node B không nhá khi cấp nguồn / reset (chưa nối bơm).
- [ ] **ESP-NOW cùng lúc Wi-Fi + webserver:** hai log in cùng `kenh N`; bấm bơm trên web Node A → Node B relay kêu; log `Gui lai lan ...` khi che anten / rút nguồn Node B.
- [ ] **OTA qua HTTP** bằng token device con SI-Sensor (coreiot/README.md mục OTA). Không tải được → hỏi thầy ngay.
- [ ] Hiệu chuẩn ẩm đất, đo σ siêu âm (100 mẫu), lưu lượng bơm (5 lần). Ghi `docs/measurements.csv`.
- [ ] Tạo device, profile, relation, dashboard trên CoreIOT. Gateway chạy với `config.yaml` thật.

## Bring-up từng phần
1. `firmware/node_a_yolouno`: chép `secrets.example.h` → `secrets.h`, điền Wi-Fi + token SI-Sensor. `pio run -t upload`, `pio device monitor`:
   thấy `[SENSE] ... DHT20 OK`, `[WIFI] IP ... kenh N`, `[ESPNOW] MAC Node A = ...`, `[WEB] Webserver cong 80`, dòng `{"t":"data",...}` mỗi 10 s.
2. `firmware/node_b_yolobit`: chép `secrets.h`, điền `pins.h`. Upload, thấy `[ESPNOW] MAC Node B`, `kenh N` trùng Node A, LED xanh lá.
3. Đóng monitor, chạy `python tools/node_a_cli.py COM5 readNow`, `water --sec 2`, `fan on`, `bench -n 50`.
4. Gateway: `cd gateway && python main.py -c config.yaml`, mở http://localhost:8080 và /events.

## Kịch bản bắt buộc (đặc tả mục 10)
- [ ] Mất Internet: rút WAN của router, giữ Wi-Fi nội bộ → CoreIOT không điều khiển được → bơm từ web Node A (T07).
- [ ] Ngắt nguồn Node B → sau 15 s Gateway báo SI-Actuator offline.
- [ ] Rút siêu âm → `SENSOR_FAULT`, không treo.
- [ ] Làm ấm DHT20 quá 38 °C → alarm HighTemperature + notification.
- [ ] Hạ nước dưới d_max, gửi lệnh bơm 10 lần → 10/10 từ chối (#9).

## Thu dữ liệu lỗi (tuần 3, ~140 chu kỳ, dành 5 giờ)
- [ ] Web Gateway: chọn **Nhãn thật**, nhập **Buổi** (vd `b1`), bật **Chế độ thu**.
- [ ] Gây lỗi thật (bảng 6.5): OK để nguyên; NO_FLOW rút giắc nguồn bơm / bóp kín ống; MISDIRECTED chuyển ống sang cốc khác /
      rút cảm biến khỏi đất; EXTERNAL đặt vật cố định dưới siêu âm / rút bơm rồi rót tay vào chậu.
- [ ] ≥ 25 chu kỳ mỗi nhãn để train; ≥ 10 chu kỳ mỗi nhãn ở **buổi khác** để test. Chuẩn bị sẵn nhiều cốc đất khô.
- [ ] `python ai/collect.py` → `python ai/train.py --test-sessions b3 --dd-min <3σ> --dm-min <3σ>` → chép ma trận nhầm lẫn vào báo cáo.

## Video (5–10 phút) — ghi mốc thời gian cho bảng tự đánh giá
- [ ] readNow trên dashboard (< 2 s), RPC water/setFan, chu kỳ tưới ra kết quả, alarm + notification.
- [ ] OTA: phiên bản trước → assign → log serial → phiên bản sau.
- [ ] Web Node A khi mất Internet; web Gateway; trang /events xuất CSV.
