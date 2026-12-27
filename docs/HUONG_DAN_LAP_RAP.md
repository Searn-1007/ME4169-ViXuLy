# Lưu ý Rev 4.0 (14/11/2026)

Bản này dùng **ATmega8A-AU + TB6612FNG + LCD I2C**, linh kiện dán 1206. Hướng dẫn Rev 3.x về L9110H, PC817, VR1, thang điện trở nút **không còn áp dụng**. Trước khi mua hoặc hàn, đọc `DAT_MACH_VA_MUA_LINH_KIEN.md`; bảng chân ở `hardware/REV4_SPEC.md`.

# Hướng dẫn: đặt mạch → hàn → nạp code → chỉnh PID (ME4169)

Tác giả: Nguyễn Hà Sơn 20236307 · Nguyễn Phúc Trung 20236341

## 0. Các file quan trọng
| Việc | File |
|---|---|
| Đặt làm mạch | `hardware\ME4169_Gerber.zip` |
| Mua linh kiện | `hardware\BOM_ME4169.csv` (mở bằng Excel) |
| Code nạp vào chip ATmega8A (mạch thật) | `firmware\Code\Code\Hardware_N20\Code_N20.hex` |
| Code nạp vào chip ATmega88P/PA (mạch thật) | `firmware\Code\Code\Hardware_N20_88P\Code_N20_88P.hex` |
| Mô phỏng | `firmware\Control_Simulation.pdsprj` |
| Sơ đồ nguyên lý (PDF) | `hardware\images\ME4169_schematic.pdf` |
| Vẽ đồ thị PID | `tools\plot_pid.py` |

## 1. Đặt mạch
1. Vào jlcpcb.com (hoặc xưởng trong nước) → **Add gerber file** → chọn `ME4169_Gerber.zip`.
2. Để mặc định: 2 lớp, dày 1.6 mm, kích thước tự nhận **100 × 100 mm** (đúng kích thước trong đề). Màu tùy chọn.
3. Đặt 5 tấm (giá như nhau) để có dự phòng hàn hỏng.

## 2. Hàn mạch — thứ tự
> Hàn **chip chân dán trước**, khi mạch còn trống. Tất cả linh kiện nằm mặt trên.

1. **ATmega8A-AU (IC1)** — chấm tròn trên chip = chân 1, trùng tam giác nhỏ trên mạch:
   - Bôi flux lên pad → đặt chip thẳng hàng → hàn chấm 2 góc chéo để giữ.
   - Kéo mũi hàn có thiếc dọc từng cạnh, dùng dây hút thiếc gỡ chỗ dính chân.
   - Soi bằng kính lúp/camera điện thoại; đo thông mạch giữa các chân cạnh nhau (không được kêu).
2. **TB6612FNG (U2)**, chân 0,65 mm (sát hơn MCU): làm giống bước 1, nhiều flux, thiếc ít. Chấm chân 1 trùng dấu trên mạch. Sau khi hàn đo không chạm giữa: VM (chân 13/14/24) – GND, AO1 (1/2) – AO2 (5/6), STBY (19) – VCC (20).
3. Tụ 100 nF quanh MCU (C5, C6, C10, C11), thạch anh Y1 + C7/C8 22 pF, R2, C4.
4. Header ISP (P2) → **nạp fuse thử ngay** (mục 3) để chắc chip sống trước khi hàn tiếp.
5. Linh kiện dán còn lại (1206): R1, R7, R8, R13–R17, C9, C12, C14–C18, LED1 (vạch xanh = K quay xuống GND), D4 1N4148W (vạch K về pad +5 V).
   - R1, R13 = 1 kΩ; R2, R7, R8, R14, R17 = 10 kΩ; R15, R16 = 4,7 kΩ.
6. Linh kiện xuyên lỗ: nút SW1–SW5, header P1/J2/J3, domino SW6/VR2 (bước 5,08) và J1 (bước 5,0), Q1 S8050 (mặt phẳng theo silk, E-B-C), còi BZ1 (chân dài + vào lỗ "+"), C13 100 µF (chân dài vào pad vuông "+").
7. Khối nguồn (góc dưới trái), thấp trước cao sau:
   1. **D3 1N5819**: vạch trắng = K, trùng chữ K trên mạch. Hàn ngược thì mạch không lên nguồn.
   2. **D2 1N5822 lắp đứng**: thân đặt trên lỗ vuông (K), chân A uốn ngược xuống lỗ tròn "A".
   3. LM2596 (U3), cuộn cảm L1, tụ hóa C1/C2/C3 (chân dài = +).
8. **JP1** (cạnh chữ VM 5V/12V): mặc định đã nối pad 1-2 = motor chạy 5 V. Chỉ cắt cầu 1-2 và hàn 2-3 khi dùng motor 12 V (và C13 phải là loại 25 V).
9. **Kiểm tra nguồn trước khi cắm LCD/motor**: cắm adapter 12 V, đo điểm đo TP1 (5V) so với TP3 (GND) → 4,9–5,1 V; TP2 (12V) ≈ adapter trừ 0,3–0,5 V. Cắm ngược adapter thì D3 chặn, LED1 tắt, không hỏng gì.
10. LCD: bắt 4 cột M2.5 nylon ≥ 11 mm vào H5–H8, nối 4 dây từ J3 (GND, 5V, SDA, SCL) sang module PCF8574 **đúng tên chân** (đừng chỉ theo màu dây). Chỉnh biến trở xanh trên module tới khi thấy chữ. Kiểm tra module I2C sau LCD không chạm C3/L1.
11. Bắt 4 cọc đồng M3 ở 4 góc làm chân đế.

## 3. Nạp fuse và code bằng USBasp
Tải **AVRDUDESS** hoặc avrdude. Nối USBasp với P2 theo thứ tự chân 1→6 (pad vuông = chân 1; tên chân in bên trái header):
`MOSI – MISO – SCK – RST – 5V – GND`. Cổng UART P1 in `DTR TX RX G 5V`.

> Các lệnh dưới đây dành cho **ATmega8A**. Nếu chip là **ATmega88P/PA** (signature 1E930F, như mạch đã lắp ngày 27/12/2026), dùng fuse 0xF7/0xDC, `-p m88p` và `Code_N20_88P.hex` theo README.md ở gốc repo, mục 4. **Không ghi 0x3F/0xC9 cho ATmega88P.**

**Fuse (chỉ làm 1 lần, đúng giá trị):**
```
avrdude -c usbasp -p m8 -B 10 -U lfuse:w:0x3F:m -U hfuse:w:0xC9:m
```
`-B 10` = nạp chậm, cần cho chip mới (đang chạy RC nội 1 MHz). 0x3F/0xC9 = thạch anh ngoài 16 MHz (CKSEL=1111, SUT=11, CKOPT=0) và **bật BOD 4,0 V** (BODEN=0, BODLEVEL=0; 0 = programmed). Bật BOD vì motor dùng chung +5 V với MCU: khi motor khởi động hoặc kẹt làm sụt áp, chip reset sạch thay vì chạy sai. Đối chiếu ATmega8A datasheet DS40001974B (Fuse Low/High Byte, V_BOT 3,7–4,5 V). Nếu chip reset liên tục khi motor khởi động, đo sụt áp +5 V; không tắt BOD để che lỗi.

**Nạp code:**
```
avrdude -c usbasp -p m8 -U flash:w:firmware/Code/Code/Hardware_N20/Code_N20.hex:i
```
> HEX build cho ATmega8A; chữ ký ATmega8A trùng ATmega8 nên dùng `-p m8`.

## 4. Nối GA12-N20 encoder đã chọn

Chọn bản 6V–300RPM, tỉ số truyền 50:1, encoder 7 xung/kênh/vòng motor. Mạch cấp motor 5V. Hai dây motor M1/M2 nối J1; encoder VCC/GND/A/B lần lượt nối J2 pad 1/2/3/4. Không suy đoán từ màu dây.

Nạp Hardware_N20/Code_N20.hex (ATmega8A) hoặc Hardware_N20_88P/Code_N20_88P.hex (ATmega88P/PA); cả hai có CPR=1400, RPM_MAX=200. Debug/Code.hex dành cho Proteus (CPR=120). Thử vòng hở, kiểm tra một vòng trục ra và dấu RPM trước khi bật PID. Chi tiết linh kiện và đấu công tắc/biến trở ngoài nằm trong DAT_MACH_VA_MUA_LINH_KIEN.md.

## 5. Chạy thử
1. Bật nguồn: **buzzer kêu bíp ngắn** (= chip đã chạy, Q1 + buzzer hàn đúng), LCD hiện tên viết tắt và MSSV trong 2 giây, rồi `CL >> SP: 0` (`>>` thuận, `<<` nghịch; bản Proteus hiện `FWD`/`REV`).
   Hai bản N20 lật màn hình 180° vì LCD mạch thật lắp ngược; nếu LCD lắp xuôi, đặt `LCD_ROTATE_180` trong `config.h` về 0 rồi build lại.
   Mỗi lần nhấn nút có tiếng bíp; nhấn STOP khi đang dừng → bíp dài và đổi chế độ CL ↔ OL.
   LCD không hiện gì nhưng còi bíp: kiểm tra 4 dây J3 ↔ module (SDA/SCL đảo?), chỉnh biến trở tương phản trên module. Firmware vẫn chạy khi không có LCD.
   Nếu động cơ không quay nhưng LCD báo RUN: đo trên U2 khi chạy — STBY (chân 19) phải ≈ 5 V; PWMA (23, điểm đo TP4 "PWM") có xung; AIN1 (21)/AIN2 (22) một chân 5 V một chân 0 V; VM (24) ≈ 5 V (hoặc 12 V nếu JP1 ở 2-3).
   STBY = 0 V → kiểm tra PD4 (chân 2 MCU) và R17. VM = 0 V → kiểm tra JP1.
2. **Chế độ vòng hở** (bấm STOP khi đang dừng để đổi CL ↔ OL): START → vặn VR2 từ min → max.
   Ghi lại **RPM lớn nhất** ở duty 100 %.
   Lần chạy đầu luôn thử vòng hở trước: chạy FORWARD phải thấy RPM dương. Nếu âm, ngắt nguồn rồi đổi A/B (J2 pad 3/4) hoặc hai dây motor, sau đó mới bật vòng kín.
   Nếu ở vòng kín thấy `ERR ENC` (LCD/UART, còi bíp 1 s, motor tự dừng): ngắt nguồn, đảo hai dây motor (J1) hoặc A/B (J2 pad 3/4), kiểm tra lại dấu RPM ở vòng hở rồi mới START lại.
3. Mở `firmware\Code\Code\config.h`, sửa `RPM_MAX` ở nhánh `HARDWARE_N20` (đang là 200) thành **≈ 80 % RPM lớn nhất** vừa đo
   (JP1 mặc định cấp motor 5 V nên N20 6 V chạy chậm hơn thông số). Build lại và nạp lại: `make flash` cho ATmega8A; `make n20_88p` rồi avrdude cho ATmega88P/PA.
4. Chế độ vòng kín: START, vặn VR2 → RPM phải bám theo SP. Thử đảo chiều, STOP.

## 6. Chỉnh PID và vẽ đồ thị đáp ứng
Cắm CH340: `TX(mạch) → RX(CH340)`, `RX(mạch) → TX(CH340)`, `GND – GND`, DTR → DTR (để tự reset).
Xem cổng COM trong Device Manager, rồi trong thư mục `tools`:
```
python plot_pid.py COM5 --sp 200 --kp 500 --ki 8000 --kd 0 --seconds 8
```
Script tự gửi hệ số + START, ghi 8 s, STOP, vẽ `fig\pid_response.png` và in thời gian lên / vọt lố / sai số.

Cách chỉnh (hệ số nhập dạng ×1000):
1. `KI 0, KD 0`, tăng `KP` (300 → 500 → 1000 …) tới khi đáp ứng nhanh nhưng bắt đầu dao động → lấy ~60 % giá trị đó.
2. Tăng `KI` (1000 → 3000 → 6000 …; bản N20 hiện mặc định 8000, chỉnh khi không tải) tới khi hết sai số xác lập mà vọt lố < 10 %.
3. `KD` thường để 0; chỉ thêm nhỏ (10–50) nếu còn dao động.
4. Ghi hệ số cuối vào `config.h` (`PID_KP`, `PID_KI`, `PID_KD`), build và nạp lại.

## 7. Câu hỏi thường gặp về thiết kế
| Câu hỏi | Trả lời ngắn |
|---|---|
| Vì sao dùng LM2596 mà không dùng 7805? | Hạ áp xung hiệu suất ~80–90 %; 7805 tỏa (12−5)×I, 0,5 A là 3,5 W → rất nóng. |
| Diode D3 1N5819 để làm gì? | Chống cắm ngược adapter: nối tiếp trên đường dương sau công tắc, trước C1/C2. Cắm ngược thì D3 phân cực ngược (chịu 40 V), không có dòng; đổi lại mất ~0,4 V khi chạy. 1 A đủ vì dòng vào 12 V chỉ ~0,3–0,5 A. |
| Diode 1N5822 để làm gì? | Diode xả dòng cuộn cảm khi LM2596 ngắt; Schottky vì phục hồi nhanh, sụt áp thấp (datasheet yêu cầu). |
| Tần số PWM bao nhiêu, tính thế nào? | Timer1 Fast PWM 8 bit, chia 8: 16 MHz/(8×256) ≈ 7,8 kHz, ra PB1/OC1A vào PWMA của TB6612. |
| Sao không dùng PWM cao hơn nữa? | TB6612 cho phép tới 100 kHz, nhưng tần số cao tăng tổn hao đóng cắt; 7,8 kHz đã giảm tiếng rít so với 977 Hz cũ và vẫn giữ độ phân giải 8 bit. |
| Sao bỏ opto PC817? | Hai bên dùng chung nguồn và GND nên opto không cách ly gì, chỉ thêm trễ và méo duty. TB6612 nhận logic 5 V trực tiếp. |
| STBY và R17 để làm gì? | STBY = 0 tắt cả cầu H. R17 10k kéo xuống nên khi MCU đang reset/nạp code (chân thả nổi) motor chắc chắn đứng. |
| Vì sao cần transistor cho còi? | Transistor đóng cắt dòng còi; D4 1N4148W song song còi dập xung khi tắt. Phải kiểm tra dòng còi, chân E/B/C của đúng S8050 mua được và điện áp collector khi bật; không suy ra bão hòa chỉ từ hFE. R14 10 k giữ tắt khi reset. |
| Nút đọc thế nào? | Mỗi nút một chân PC0–PC3, kéo lên nội. ATmega8 chỉ có 2 ngắt ngoài INT0/INT1, đã dành cho encoder, nên ngắt tràn Timer0 (~16 ms) lấy mẫu 4 chân và chốt sườn xuống; vòng 10 ms xác nhận nút vẫn nhấn và chờ nhả 40 ms mới nhận lại; tụ 100 nF lọc dội. |
| Đọc encoder thế nào? Độ phân giải? | Ngắt INT0/INT1 mọi sườn, giải mã x4 có chiều. RPM = count trong 100 ms × 600 / CPR. Proteus CPR=120; N20 danh định CPR=1400, cần đo xác nhận. |
| Sao đọc tốc độ trong ATOMIC_BLOCK? | Biến 16 bit, AVR 8 bit đọc 2 lệnh; ngắt Timer2 có thể sửa giữa chừng → đọc sai. |
| Vòng hở và vòng kín khác gì? | OL: chiết áp → duty, có tải thì tụt tốc độ. CL: chiết áp → tốc độ đặt, PID tự tăng duty bù tải (mô phỏng: tụt 80 RPM vs hồi phục 0,5 s). |
| Chống bão hòa tích phân là gì? | Khi duty đã 0 hoặc 255 thì không cộng tích phân thêm theo chiều làm bão hòa → tránh vọt lố lớn. |
| Sao không dùng float? | AVR không có FPU; PID số nguyên nhanh và nhỏ (bản hiện tại ~6,5 KB flash trên 8 KB của ATmega8). |
| Đảo chiều đột ngột có sao không? | Dòng rất lớn + sốc cơ khí → firmware giảm duty về 0, chờ < 10 RPM rồi mới đổi chiều. |
| Fuse 0x3F/0xC9 nghĩa là gì? | Chọn thạch anh ngoài 16 MHz (CKSEL=1111, CKOPT bật) và bật BOD 4,0 V (BODEN, BODLEVEL = 0) vì motor dùng chung +5 V với MCU; mặc định chip chạy RC 1 MHz. |
| UART dùng ngắt để làm gì? | Gửi qua bộ đệm vòng 64 byte bằng ngắt UDRE → giảm thời gian chờ truyền; khi đệm đầy vẫn có thể chờ. |
| Có dùng SPI/I2C không? | SPI để nạp qua ISP (USBasp). I2C (TWI phần cứng, 100 kHz) điều khiển LCD qua PCF8574; mỗi nhịp 10 ms chỉ gửi tối đa 4 byte nên không làm trễ PID. |

## Cập nhật sau rà soát
Firmware đã sửa xử lý nhịp Timer, giảm thời gian ghi LCD và nhớ chiều quay yêu cầu. UART SP chỉ nhận 0–RPM_MAX (300 ở bản Proteus, 200 ở bản N20); KP/KI nhận 0–10000, KD nhận 0–100, đều dạng nhân 1000. Lệnh sai trả ERR RANGE. COMPIM dùng 9600 baud. Rev 4.0: firmware giữ ATmega8A, chuyển sang TB6612, LCD I2C, nút đọc trong ngắt Timer0; mô hình Proteus đã nối dây theo Rev 4.0.
