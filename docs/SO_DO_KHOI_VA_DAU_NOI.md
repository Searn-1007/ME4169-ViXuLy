# Các khối và cách đấu nối — Rev 4.0 (14/11/2026)

Đây là bộ điều khiển tốc độ và chiều quay của một động cơ DC có encoder. ATmega8A-AU đọc yêu cầu người dùng, đo tốc độ rồi điều chỉnh PWM bằng PID khi ở chế độ vòng kín. Bảng chân đầy đủ: `hardware/REV4_SPEC.md`.

```mermaid
flowchart LR
  BTN[START / STOP / FORWARD / REVERSE] -->|PC0–PC3, ngắt Timer0| MCU[ATmega8A-AU + PID]
  POT[Chiết áp tốc độ WH148] -->|ADC7| MCU
  MCU -->|PWM 7,8 kHz + AIN1/AIN2/STBY| DRIVER[TB6612FNG]
  DRIVER --> MOTOR[Động cơ DC]
  MOTOR --> ENC[Encoder A/B]
  ENC -->|INT0/INT1| MCU
  MCU -->|I2C 100 kHz| LCD[LCD1602 + PCF8574]
  MCU --> BZ[S8050 + còi + diode 1N4148W]
```

Khối nguồn: adapter 12 V → JDC1 → công tắc ngoài nối SW6 → D3 1N5819 (chống ngược) → LM2596 + L1/D2/C3 → +5 V. Đường +5 V cấp MCU, LCD, logic TB6612, encoder và còi. Nguồn motor VMOTOR chọn bằng jumper hàn JP1: mặc định nối +5 V (motor N20 6 V); cắt và nối sang 12 V nếu dùng motor 12 V. GND dùng chung, mặt dưới PCB là một mặt GND liền.

| Khối | Chức năng / kết nối |
|---|---|
| Nguồn | Adapter 12 V có sẵn, hạ xuống 5 V trên PCB bằng LM2596. Khối nguồn dồn góc dưới trái, xa MCU và tín hiệu nhỏ. |
| MCU | ATmega8A-AU (theo đề), thạch anh 16 MHz; xử lý nút, đo encoder, PID, LCD. |
| Nút | 4 nút START/STOP/FORWARD/REVERSE, mỗi nút một chân PC0–PC3, kéo lên nội, lấy mẫu trong ngắt Timer0 (~16 ms), tụ 100 nF chống dội. RESET là nút riêng. |
| Chiết áp | WH148 B10K ngoài nối domino VR2 → ADC7. VR2: pad 1 = GND, 2 = chân giữa, 3 = 5 V. |
| Công suất | PB1/OC1A → PWMA; PD7 → AIN1; PB0 → AIN2; PD4 → STBY (R17 10k kéo xuống: driver tắt khi MCU reset). TB6612 → J1 → hai dây motor. C12 100 nF + C13 100 µF lọc VMOTOR sát driver. |
| Phản hồi | Encoder nối J2: 1 = 5 V, 2 = GND, 3 = A/PD2, 4 = B/PD3, kéo lên 10k. |
| Hiển thị | LCD1602 có module I2C PCF8574, 4 dây nối J3: GND, 5V, SDA, SCL. Địa chỉ 0x27 hoặc 0x3F, firmware tự dò. Độ tương phản chỉnh bằng biến trở trên module. |
| Báo thao tác | PD5 → R13 → S8050 → còi chủ động 5 V; D4 1N4148W song song còi dập xung. |
| Nạp / giao tiếp | P2 nối USBasp để nạp; P1 nối CH340 (UART 9600 baud), DTR qua C4 tự reset. |

Linh kiện ngoài PCB: adapter, công tắc KCD1, chiết áp WH148, động cơ có encoder, LCD1602 + PCF8574; USBasp khi nạp và CH340 khi giao tiếp máy tính.

Đầu ra: motor chạy/dừng, chỉnh tốc độ và chiều quay; LCD hiển thị tốc độ đặt/đo/trạng thái; còi báo thao tác; UART xuất dữ liệu cho máy tính.

Ảnh 3D trong `hardware/images/` (3d_top, 3d_iso, 3d_bot) lấy từ hình học PCB. LCD không còn là footprint nên không xuất hiện trong ảnh; đây là hình minh họa. Ảnh mạch đã lắp: `hardware/images/mach_that.jpg`.
