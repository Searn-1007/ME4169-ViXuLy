# ME4169 — Mạch điều khiển tốc độ động cơ DC (ATmega8A / ATmega88P)

Mạch 2 lớp 100 × 100 mm điều khiển tốc độ động cơ DC có encoder (thử với GA12-N20), vòng hở hoặc vòng kín PID, hiển thị LCD1602 và giao tiếp UART với máy tính. Đồ án môn Vi xử lý ME4169 — Đại học Bách khoa Hà Nội.

Tác giả: Nguyễn Hà Sơn · Nguyễn Phúc Trung. Bản hiện tại: **Rev 4.0** (thiết kế 15/11/2026, mạch thật chạy với động cơ N20 ngày 27/12/2026).

![PCB 3D](hardware/images/3D_lap_hoan_chinh.png)

![Mạch thật](hardware/images/mach_that.jpg)

*Mạch thật đã lắp, đang chạy vòng kín*

| Khối | Linh kiện |
|---|---|
| Vi điều khiển | Thiết kế: ATmega8A-AU (TQFP-32), thạch anh 16 MHz. Mạch thật đang lắp ATmega88P/PA cùng chân; firmware hỗ trợ cả hai |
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
  Code/Code/Hardware_N20/Code_N20.hex    ← HEX cho mạch thật + động cơ N20, chip ATmega8A
  Code/Code/Hardware_N20_88P/Code_N20_88P.hex  ← HEX cho mạch thật + động cơ N20, chip ATmega88P/PA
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

Có ba cấu hình, khác nhau ở chip, số xung encoder mỗi vòng (CPR), tốc độ đặt tối đa và hệ số KI mặc định (KP = 500, KD = 0 giống nhau):

| Cấu hình | Chip | Lệnh | File ra | CPR | RPM tối đa | KI |
|---|---|---|---|---:|---:|---:|
| Mô phỏng Proteus | ATmega8A | `make` | `Code/Debug/Code.hex` | 120 | 300 | 3000 |
| Mạch thật + N20 (7 PPR, hộp số 50:1) | ATmega8A | `make n20` | `Code/Hardware_N20/Code_N20.hex` | 1400 | 200 | 8000 |
| Mạch thật + N20 | ATmega88P/PA | `make n20_88p` | `Code/Hardware_N20_88P/Code_N20_88P.hex` | 1400 | 200 | 8000 |

Phải chọn đúng bản theo chip: hai chip cùng chân nhưng khác địa chỉ thanh ghi, HEX không dùng lẫn được. Phần khác nhau nằm trong `Code/mcu_compat.h`.

LCD trên mạch thật lắp ngược 180°, nên hai bản N20 tự lật nội dung màn hình (`LCD_ROTATE_180` trong `config.h`). Nếu LCD của bạn lắp xuôi, đặt giá trị này về 0 rồi build lại.

**Linux / WSL (Ubuntu, Debian):**

```bash
sudo apt install gcc-avr avr-libc binutils-avr make avrdude
cd firmware/Code
make && make n20 && make n20_88p
```

**Windows:** cài [Microchip Studio 7](https://www.microchip.com/en-us/tools-resources/develop/microchip-studio), mở `firmware/Code/Code.atsln`, chọn chip ATmega8A, nhấn F7. Hoặc dùng `make` trong WSL như trên.

**macOS:** `brew tap osx-cross/avr && brew install avr-gcc avrdude`, rồi `make` như trên.

Build bật `-Wall -Wextra -Werror`, phải ra 0 cảnh báo. Đã thử với avr-gcc 7.3 (Ubuntu 24.04) và toolchain của Microchip Studio 7; khác trình biên dịch thì HEX có thể khác vài byte, chức năng giống nhau. Nếu không muốn cài gì, dùng luôn ba file HEX dựng sẵn trong repo.

## 3. Chạy mô phỏng (Proteus 8)

Mở `firmware/Control_Simulation.pdsprj` bằng Proteus 8.x rồi nhấn Run. Chip trong mô phỏng đã trỏ sẵn tới `Code/Code/Debug/Code.hex` theo đường dẫn tương đối, nên chỉ cần giữ nguyên cấu trúc thư mục. Build lại bằng `make` thì Proteus tự lấy HEX mới.

Trong mô phỏng: nhấn START, vặn chiết áp để đổi tốc độ đặt; LCD hiện chế độ, chiều quay, RPM và trạng thái, kèm tốc độ đặt `SP` ở vòng kín hoặc duty `D%` ở vòng hở; cửa sổ Virtual Terminal (COMPIM, 9600 baud) nhận dữ liệu UART.

## 4. Nạp lên mạch thật

Cần mạch đã hàn (Rev 4.0), động cơ có encoder ở J1/J2, nguồn 12 V và một programmer cắm vào header ISP P2 (USBasp, hoặc Arduino nạp sẵn sketch ArduinoISP). Xem chữ in trên chip hoặc đọc signature để biết loại chip, vì **fuse và HEX của hai chip khác nhau**:

| Chip | Signature | lfuse | hfuse | efuse | HEX |
|---|---|---|---|---|---|
| ATmega8A | `1E9307` | `0x3F` | `0xC9` | không có | `Code_N20.hex` |
| ATmega88P/PA (mạch thật hiện tại) | `1E930F` | `0xF7` | `0xDC` | `0x01` (mặc định, không cần ghi) | `Code_N20_88P.hex` |

> **Cảnh báo:** không ghi fuse của ATmega8A cho ATmega88P. Trên 88P các bit mang nghĩa khác: hfuse `0xC9` bật watchdog thường trực (WDTON) nên chip bị reset liên tục, và chọn mức BOD không hợp lệ; lfuse `0x3F` chia clock cho 8. Cũng không tự đổi các bit RSTDISBL, DWEN, SPIEN của hfuse: đặt sai là mất đường nạp ISP.

**ATmega8A, dùng USBasp:**

```bash
cd firmware/Code
make fuses        # chỉ làm 1 lần với chip mới: lfuse 0x3F, hfuse 0xC9 (thạch anh 16 MHz, BOD 4,0 V)
make flash        # build + nạp bản N20
```

**ATmega88P/PA, dùng Arduino làm ArduinoISP** (cách đã nạp mạch thật; thay `COM5` bằng cổng của bạn):

```bash
cd firmware/Code
make n20_88p
avrdude -c stk500v1 -P COM5 -b 19200 -p m88p -U lfuse:w:0xF7:m -U hfuse:w:0xDC:m   # chỉ 1 lần
avrdude -c stk500v1 -P COM5 -b 19200 -p m88p -U flash:w:Code/Hardware_N20_88P/Code_N20_88P.hex:i
```

Trên Windows có thể mở repo bằng VS Code và chạy các bước này qua *Terminal → Run Task* (`.vscode/tasks.json`, cần Microchip/Atmel Studio 7 và Proteus 8 cài ở thư mục mặc định).

`make fuses` và `make flash` chỉ dành cho ATmega8A. Dùng programmer khác thì thêm `PROGRAMMER=...` (ví dụ `make flash PROGRAMMER=arduino PORT=COM5`). Nếu chưa ghi fuse, chip chạy RC nội 1 MHz và mọi thời gian sẽ sai.

**Lần chạy đầu:** bật nguồn, LCD hiện tên rồi vào màn hình chính (chiều quay hiện `>>` là thuận, `<<` là nghịch; bản Proteus hiện `FWD`/`REV`). Chuyển sang vòng hở (nhấn STOP khi đang dừng để đổi CL ↔ OL), nhấn START, kiểm tra RPM dương khi quay thuận. Nếu âm, tắt nguồn và đảo dây A/B encoder hoặc hai dây động cơ rồi mới dùng vòng kín. Ở vòng kín, nếu firmware báo `ERR ENC` thì động cơ tự dừng: đó là bảo vệ khi encoder không khớp chiều quay. Xem thêm `docs/HUONG_DAN_LAP_RAP.md` mục 5.

## 5. Điều khiển qua UART

Phần này đã chạy trong mô phỏng, chưa được xác nhận trên mạch thật.

Cắm USB-UART vào P1 (TX mạch → RX adapter, RX mạch → TX adapter, GND chung), mở terminal 9600 8N1. Mạch gửi `sp,rpm,duty` mỗi 100 ms. Lệnh (kết thúc bằng Enter):

| Lệnh | Tác dụng |
|---|---|
| `START` / `STOP` | Chạy / dừng |
| `F` / `R` | Quay thuận / nghịch |
| `M0` / `M1` | Vòng hở / vòng kín PID |
| `SP 150` | Đặt tốc độ 150 RPM qua UART (thay cho chiết áp) |
| `POT` | Lấy tốc độ đặt từ chiết áp trở lại |
| `KP 500`, `KI 8000`, `KD 0` | Hệ số PID nhân 1000 (ví dụ `KP 500` → Kp = 0,5). KI mặc định: 8000 ở bản N20, 3000 ở bản Proteus |
| `?` | In trạng thái |

Vẽ đồ thị đáp ứng:

```bash
pip install -r tools/requirements.txt
python tools/plot_pid.py COM5 --sp 200 --kp 500 --ki 8000 --kd 0 --seconds 8
```

Script gửi hệ số và START, ghi 8 s, STOP, lưu `fig/pid_response.png` và in thời gian lên, độ vọt lố, sai số xác lập. Cách chỉnh PID: `docs/HUONG_DAN_LAP_RAP.md` mục 6.

## Trạng thái

- Thiết kế: ERC 0, DRC 0, không có chỗ chưa nối, schematic và PCB khớp nhau (KiCad 10.0.6).
- Firmware: cả ba cấu hình build 0 cảnh báo; bản Proteus đã chạy trong Proteus và simavr.
- **Mạch thật: đã hàn và chạy ngày 27/12/2026** với động cơ N20, nguồn pin 12 V, chip ATmega88P/PA, bản `Code_N20_88P.hex`. Đã thấy hoạt động:
  - START/STOP, đổi vòng kín/vòng hở (CL/OL), đảo chiều (RPM đổi dấu), LCD.
  - Vòng kín: RPM bám tốc độ đặt ở các mức 102, 112, 156 và 199 RPM.
  - Cản nhẹ trục khi đặt 112 RPM: RPM hiển thị giữ quanh 111–114.
- **Chưa kiểm chứng trên mạch thật:**
  - UART và đồ thị đáp ứng ghi bằng `tools/plot_pid.py`.
  - CPR = 1400 là giá trị danh định (7 × 50 × 4), chưa đối chiếu bằng máy đo tốc độ độc lập. Nếu CPR thật khác, mọi số RPM ở trên lệch theo cùng tỉ lệ.
  - KI = 8000 được chỉnh khi không tải, trong dải 20–200 RPM; chưa đánh giá với tải lớn.
  - Bản ATmega8A (`Code_N20.hex`) build được nhưng chưa chạy trên mạch thật.
