# ME4169 — Mạch điều khiển tốc độ động cơ DC (ATmega8A)

Mạch 2 lớp 100 × 100 mm điều khiển tốc độ động cơ DC có encoder (thử với GA12-N20), vòng hở hoặc vòng kín PID, hiển thị LCD1602 và giao tiếp UART với máy tính. Đồ án môn Vi xử lý ME4169 — Đại học Bách khoa Hà Nội.

Tác giả: Nguyễn Hà Sơn · Nguyễn Phúc Trung. Bản hiện tại: **Rev 4.0** (15/11/2026).

![PCB 3D](hardware/images/3D_lap_hoan_chinh.png)

![Mạch thật](hardware/images/mach_that.jpg)

*Mạch thật đã lắp, đang chạy vòng kín*

| Khối | Linh kiện |
|---|---|
| Vi điều khiển | ATmega8A-AU (TQFP-32), thạch anh 16 MHz |
| Nguồn | Vào 12 V (jack DC 5,5/2,1), D3 1N5819 chống ngược cực, LM2596-5 hạ áp xuống 5 V |
| Driver động cơ | TB6612FNG kênh A, PWM 7,8 kHz; động cơ cấp 5 V hoặc 12 V (jumper JP1) |
| Phản hồi | Encoder 2 kênh A/B vào INT0/INT1, giải mã x4 |
| Giao diện | LCD1602 qua module I2C PCF8574, 4 nút START / STOP / THUẬN / NGHỊCH, chiết áp đặt tốc độ, còi |
| Kết nối | UART 9600 8N1 (header P1, cắm USB-UART CH340), ISP để nạp code (header P2, USBasp) |

## Cấu trúc thư mục

```
hardware/          Thiết kế KiCad 10 (schematic, PCB, thư viện riêng, Gerber, BOM)
  ME4169.kicad_pro   ← mở file này
  ME4169_Gerber.zip  ← gửi xưởng đặt mạch
  BOM_ME4169.xlsx    ← danh sách linh kiện mua hàng
  REV4_SPEC.md       ← bảng chân MCU, đặc tả Rev 4.0
  images/            ← schematic PDF, PCB PDF, ảnh 3D, ảnh mạch thật
  KiemTra/           ← kết quả ERC/DRC
  CHANGELOG.md       ← lịch sử sửa đổi Rev 3.x → 4.0
firmware/
  Code/Makefile      ← build bằng avr-gcc (Linux / Windows / macOS)
  Code/Code.atsln    ← hoặc mở bằng Microchip Studio 7
  Code/Code/*.c, *.h ← mã nguồn (chân MCU nằm hết trong pins.h, thông số trong config.h)
  Code/Code/Debug/Code.hex               ← HEX dựng sẵn cho mô phỏng Proteus
  Code/Code/Hardware_N20/Code_N20.hex    ← HEX dựng sẵn cho mạch thật + động cơ N20
  Control_Simulation.pdsprj              ← mô phỏng Proteus 8 (đã nối theo Rev 4.0)
tools/plot_pid.py  Ghi dữ liệu UART và vẽ đồ thị đáp ứng tốc độ
docs/              Hướng dẫn đặt mạch, mua linh kiện, hàn, đấu nối, chỉnh PID
```

## 1. Xem và sửa phần cứng

Cài [KiCad 10](https://www.kicad.org/download/) (bản 10.x; KiCad 9 trở xuống không mở được). Mở `hardware/ME4169.kicad_pro`. Thư viện ký hiệu và footprint riêng nằm trong repo và được nạp tự động qua `${KIPRJMOD}`; mô hình 3D dùng thư viện chuẩn của KiCad 10 (cài kèm mặc định).

Kiểm tra lại bằng dòng lệnh (kết quả mong đợi: 0 lỗi):

```bash
kicad-cli sch erc --severity-error hardware/ME4169.kicad_sch
kicad-cli pcb drc --schematic-parity --severity-error hardware/ME4169.kicad_pcb
```

Đặt mạch: gửi `hardware/ME4169_Gerber.zip` cho JLCPCB hoặc xưởng trong nước (2 lớp, dày 1,6 mm, 100 × 100 mm). Chi tiết mua linh kiện và thứ tự hàn: `docs/DAT_MACH_VA_MUA_LINH_KIEN.md`, `docs/HUONG_DAN_LAP_RAP.md`.

## 2. Build firmware

Có hai cấu hình, khác nhau ở số xung encoder mỗi vòng (CPR) và tốc độ đặt tối đa:

| Cấu hình | Lệnh | File ra | CPR | RPM tối đa |
|---|---|---|---:|---:|
| Mô phỏng Proteus | `make` | `Code/Debug/Code.hex` | 120 | 300 |
| Mạch thật + N20 (7 PPR, hộp số 50:1) | `make n20` | `Code/Hardware_N20/Code_N20.hex` | 1400 | 200 |

**Linux / WSL (Ubuntu, Debian):**

```bash
sudo apt install gcc-avr avr-libc binutils-avr make avrdude
cd firmware/Code
make && make n20
```

**Windows:** cài [Microchip Studio 7](https://www.microchip.com/en-us/tools-resources/develop/microchip-studio), mở `firmware/Code/Code.atsln`, chọn chip ATmega8A, nhấn F7. Hoặc dùng `make` trong WSL như trên.

**macOS:** `brew tap osx-cross/avr && brew install avr-gcc avrdude`, rồi `make` như trên.

Build bật `-Wall -Wextra -Werror`, phải ra 0 cảnh báo. Đã thử với avr-gcc 7.3 (Ubuntu 24.04) và toolchain của Microchip Studio 7; khác trình biên dịch thì HEX có thể khác vài byte, chức năng giống nhau. Nếu không muốn cài gì, dùng luôn hai file HEX dựng sẵn trong repo.

## 3. Chạy mô phỏng (Proteus 8)

Mở `firmware/Control_Simulation.pdsprj` bằng Proteus 8.x rồi nhấn Run. Chip trong mô phỏng đã trỏ sẵn tới `Code/Code/Debug/Code.hex` theo đường dẫn tương đối, nên chỉ cần giữ nguyên cấu trúc thư mục. Build lại bằng `make` thì Proteus tự lấy HEX mới.

Trong mô phỏng: nhấn START, vặn chiết áp để đổi tốc độ đặt; LCD hiện SP/RPM/duty; cửa sổ Virtual Terminal (COMPIM, 9600 baud) nhận dữ liệu UART.

## 4. Nạp lên mạch thật

Cần mạch đã hàn (Rev 4.0), động cơ có encoder ở J1/J2, nguồn 12 V và USBasp cắm vào header ISP P2.

```bash
cd firmware/Code
make fuses        # chỉ làm 1 lần với chip mới: lfuse 0x3F, hfuse 0xC9 (thạch anh 16 MHz, BOD 4,0 V)
make flash        # build + nạp bản N20
```

Dùng programmer khác thì thêm `PROGRAMMER=...` (ví dụ `make flash PROGRAMMER=arduino PORT=COM5`). Nếu chưa ghi fuse, chip chạy RC 1 MHz nội và mọi thời gian sẽ sai.

**Lần chạy đầu:** bật nguồn, LCD hiện tên rồi vào màn hình chính. Chuyển sang vòng hở (nhấn STOP khi đang dừng để đổi CL ↔ OL), nhấn START, kiểm tra RPM dương khi quay thuận. Nếu âm, tắt nguồn và đảo dây A/B encoder hoặc hai dây động cơ rồi mới dùng vòng kín. Ở vòng kín, nếu firmware báo `ERR ENC` thì động cơ tự dừng: đó là bảo vệ khi encoder không khớp chiều quay. Xem thêm `docs/HUONG_DAN_LAP_RAP.md` mục 5.

## 5. Điều khiển qua UART

Cắm USB-UART vào P1 (TX mạch → RX adapter, RX mạch → TX adapter, GND chung), mở terminal 9600 8N1. Mạch gửi `sp,rpm,duty` mỗi 100 ms. Lệnh (kết thúc bằng Enter):

| Lệnh | Tác dụng |
|---|---|
| `START` / `STOP` | Chạy / dừng |
| `F` / `R` | Quay thuận / nghịch |
| `M0` / `M1` | Vòng hở / vòng kín PID |
| `SP 150` | Đặt tốc độ 150 RPM qua UART (thay cho chiết áp) |
| `POT` | Lấy tốc độ đặt từ chiết áp trở lại |
| `KP 500`, `KI 3000`, `KD 0` | Hệ số PID nhân 1000 (ví dụ `KP 500` → Kp = 0,5) |
| `?` | In trạng thái |

Vẽ đồ thị đáp ứng:

```bash
pip install -r tools/requirements.txt
python tools/plot_pid.py COM5 --sp 200 --kp 500 --ki 3000 --kd 0 --seconds 8
```

Script gửi hệ số và START, ghi 8 s, STOP, lưu `fig/pid_response.png` và in thời gian lên, độ vọt lố, sai số xác lập. Cách chỉnh PID: `docs/HUONG_DAN_LAP_RAP.md` mục 6.

## Trạng thái

- Thiết kế: ERC 0, DRC 0, không có chỗ chưa nối, schematic và PCB khớp nhau (KiCad 10.0.6).
- Firmware: build sạch, đã chạy trong Proteus và simavr.
- **Chưa thử trên mạch thật.** CPR = 1400 của N20 tính từ thông số danh định, hệ số PID mặc định chỉ là điểm bắt đầu: cần đo lại trên động cơ thật.
