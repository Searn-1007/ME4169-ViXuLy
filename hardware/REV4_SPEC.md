# ME4169 Rev 4.0 — đặc tả thiết kế lại (13/11/2026)

Nguồn duy nhất cho sơ đồ chân Rev 4.0. Firmware (`firmware/Code/Code/pins.h`), schematic và PCB phải khớp bảng này.
Lý do: góp ý của anh Quang (Johan) sau khi xem Rev 3.6.

## Thay đổi so với Rev 3.6

| Phần | Rev 3.6 | Rev 4.0 |
|---|---|---|
| MCU | ATmega8A-AU | **Giữ ATmega8A-AU** (đề bài yêu cầu ATmega8), thạch anh 16 MHz. 13–14/11 có thử ATmega328P, 15/11 quay lại ATmega8A (cùng footprint, cùng chân) |
| Driver motor | 2 × PC817 + L9110H | **TB6612FNG** (SSOP-24), kênh A; bỏ PC817, R9–R12 |
| LCD | LCD1602 song song 4 bit + VR1 | **LCD1602 + module I2C PCF8574**, header 1x4 (GND, 5V, SDA, SCL); bỏ VR1 |
| Nút | 4 nút qua thang điện trở vào ADC0 | **Mỗi nút 1 chân PC0–PC3**, kéo lên nội, lấy mẫu trong ngắt tràn Timer0 (~16 ms); tụ 100 nF chống dội |
| Chiết áp | ADC1 (PC1) | **ADC7** (chân 22, chỉ analog) |
| Còi | S8050 + R13/R14 | thêm **D4 1N4148W** song song BZ1 (cathode về +5V) |
| R, C gốm, LED | linh kiện cắm | **dán 1206** |
| Layout | nguồn rải rác, mặt dưới nhiều track | nguồn dồn cột trái, mặt dưới GND liền, đổ đồng 5V/12V/motor |

Giữ nguyên: LM2596T-5 + L1 + D2 + C1/C2/C3, JDC1, SW6, D3 1N5819 (chống ngược), encoder J2 (PD2/PD3, giải mã x4), UART P1, ISP P2, RESET SW1, Q1 S8050, BZ1, J1 motor, VR2 terminal chiết áp ngoài.

## Sơ đồ chân ATmega8A-AU (TQFP-32)

| Chân | Port | Net | Ghi chú |
|---:|---|---|---|
| 30 | PD0/RXD | MCU_RX | P1 |
| 31 | PD1/TXD | MCU_TX | P1 |
| 32 | PD2/INT0 | ENCODER_A | J2 chân 3, kéo lên 10k |
| 1 | PD3/INT1 | ENCODER_B | J2 chân 4, kéo lên 10k |
| 2 | PD4 | DRIVER_STBY | TB6612 STBY, kéo xuống 10k R17 (driver tắt khi MCU reset) — đổi từ PD6 khi layout Rev 4.0 |
| 9 | PD5 | MCU_BUZZER | R13 → Q1 |
| 10 | PD6 | (trống) | NC (trước là DRIVER_STBY) |
| 11 | PD7 | DRIVER_AIN1 | TB6612 AIN1 |
| 12 | PB0 | DRIVER_AIN2 | TB6612 AIN2 |
| 13 | PB1/OC1A | MCU_PWM | TB6612 PWMA — **cố định** (Timer1) |
| 14 | PB2 | (trống) | NC |
| 15 | PB3/MOSI | SPI_MOSI | P2 |
| 16 | PB4/MISO | SPI_MISO | P2 |
| 17 | PB5/SCK | SPI_SCK | P2 |
| 7, 8 | PB6, PB7 | XTAL1, XTAL2 | Y1 16 MHz + 2 × 22 pF |
| 23 | PC0 | BTN_START | SW2 xuống GND, 100 nF |
| 24 | PC1 | BTN_STOP | SW5 |
| 25 | PC2 | BTN_FORWARD | SW3 |
| 26 | PC3 | BTN_REVERSE | SW4 |
| 27 | PC4/SDA | I2C_SDA | J3 chân 3, kéo lên 4,7k |
| 28 | PC5/SCL | I2C_SCL | J3 chân 4, kéo lên 4,7k |
| 29 | PC6/RESET | MCU_RESET | R2 10k, SW1, C4 → UART_DTR, P2 |
| 19 | ADC6 | (trống) | NC |
| 22 | ADC7 | ADC_SPEED | VR2 chân giữa, 100 nF |
| 20 | AREF | AREF | C6 100 nF xuống GND |
| 4, 6, 18 | VCC, VCC, AVCC | +5V | mỗi chân 1 tụ 100 nF sát chân |
| 3, 5, 21 | GND, GND, AGND | GND | |

Nhóm chân được phép hoán đổi khi layout (nếu đổi phải sửa bảng này):
- 4 nút: bất kỳ thứ tự nào trong PC0–PC3.
- DRIVER_AIN1, DRIVER_AIN2, DRIVER_STBY, MCU_BUZZER: bất kỳ trong PD4, PD5, PD6, PD7, PB0, PB2.
- Đã đổi khi layout (14/11/2026): DRIVER_STBY PD6 (chân 10) → PD4 (chân 2), để đường STBY tới TB6612 không phải cắt qua đường VMOTOR/AIN. Firmware `pins.h` đã cập nhật.
- Không đổi: PB1 (PWM), PD2/PD3 (encoder), PD0/PD1, PC4/PC5, PB3–PB5, ADC7.

## TB6612FNG (SSOP-24)

| Chân | Tên | Nối |
|---:|---|---|
| 1, 2 | AO1 | MOTOR_A → J1 |
| 5, 6 | AO2 | MOTOR_B → J1 |
| 3, 4, 9, 10 | PGND1, PGND2 | GND |
| 7, 8, 11, 12 | BO2, BO1 | không nối (kênh B không dùng) |
| 13, 14, 24 | VM2, VM3, VM1 | VMOTOR (qua JP1) + C12 100 nF + C13 100 µF |
| 15, 16, 17 | PWMB, BIN2, BIN1 | GND |
| 18 | GND | GND |
| 19 | STBY | DRIVER_STBY |
| 20 | VCC | +5V + 100 nF |
| 21 | AIN1 | DRIVER_AIN1 |
| 22 | AIN2 | DRIVER_AIN2 |
| 23 | PWMA | MCU_PWM |

JP1: jumper hàn 3 pad chọn VMOTOR = +5V (mặc định, nối sẵn; motor N20 6 V) hoặc VIN_12V (motor 12 V).

Logic: AIN1=1, AIN2=0 quay thuận; AIN1=0, AIN2=1 quay nghịch; AIN1=AIN2=1 hãm; STBY=0 tắt driver. PWM đưa vào PWMA.

## J3 — LCD I2C

1 = GND, 2 = +5V, 3 = SDA, 4 = SCL (đúng thứ tự chân module PCF8574). Địa chỉ 0x27 (PCF8574) hoặc 0x3F (PCF8574A).

## Ký hiệu linh kiện Rev 4.0 (đã vẽ, 14/11/2026)

- Mới: U2 TB6612FNG, JP1 jumper hàn VMOTOR, J3 header LCD I2C, D4 1N4148W (SOD-123), R15/R16 4,7k (SDA/SCL), R17 10k (STBY kéo xuống), C14 100 nF (VCC U2), C15–C18 100 nF chống dội (SW2/SW5/SW3/SW4), TP1 +5V, TP2 VIN_12V, TP3 GND (lỗ), TP4 MCU_PWM, TP5 ENCODER_A, TP6 ENCODER_B, H7/H8 (lỗ LCD thứ 3, 4).
- C9 giữ ký hiệu nhưng nay là tụ lọc chân giữa chiết áp (ADC_SPEED). C5/C10 trên VCC (chân 4/6), C11 trên AVCC, C6 trên AREF.
- Đã bỏ: IC2 L9110H, U4/U5 PC817, R3–R6 (thang điện trở nút, gồm cả R4 10k kéo lên), R9–R12, VR1, LCD1 (song song).
- Nguồn giữ nguyên điện: D2 1N5822 nay lắp đứng (footprint DO-201AD bước 5,08 mm) để vòng chuyển mạch ngắn. L1: ưu tiên cuộn 33 µH ≥ 3 A có bọc từ cùng footprint nếu mua được (cuộn hở vẫn dùng được ở 150 kHz).
