# Kiểm tra trước khi nạp firmware

Mở `Code.atsln` trong Microchip Studio, hoặc chạy trong thư mục này: `make` (bản Proteus), `make n20` (mạch thật, ATmega8A) hoặc `make n20_88p` (mạch thật, ATmega88P/PA). Ba bản HEX nằm trong `Code/Debug`, `Code/Hardware_N20` và `Code/Hardware_N20_88P`; xem README.md ở gốc repo để chọn đúng bản.

Build bật -Wall -Wextra -Werror. Mã nguồn viết theo tên thanh ghi ATmega8A (`-mmcu=atmega8a`); `Code/mcu_compat.h` ánh xạ sang ATmega88P/PA (`-mmcu=atmega88p`).

Không đổi F_CPU mà không đồng bộ tần số clock, fuse và baud UART. Đo CPR thực tế trước khi thay cấu hình motor. PID mặc định: KP = 500, KD = 0; KI = 3000 (Proteus) hoặc 8000 (N20, chỉnh trên mạch thật ngày 27/12/2026, 20..200 RPM, không tải).

Bảo vệ encoder (vòng kín): duty ≥ `ENC_FAULT_DUTY` (204 = 80 %) mà RPM theo chiều đặt < `ENC_FAULT_RPM` (5) liên tục `ENC_FAULT_MS` (1000 ms) → dừng motor, UART `ERR ENC`, bíp 1 s, LCD hiện `ERR ENC` cho tới khi nhấn START. Nguyên nhân thường gặp: đảo A/B hoặc dây motor, mất encoder, kẹt trục. Tích phân PID cộng dồn Ki·e không cắt phần lẻ và kẹp trong 0..255 duty; `PID_Reset` nhận RPM hiện tại để khâu D không giật; lệnh `M1` khi đang chạy vòng hở chuyển sang vòng kín không giật (SP lấy từ RPM hiện tại, tích phân nạp bằng duty hiện tại).

Kích thước HEX trong repo (Atmel Studio 7, 0 cảnh báo), flash / RAM tĩnh tính bằng byte: Proteus 6540 / 518; N20 ATmega8A 7410 / 535; N20 ATmega88P 7630 / 535. Cả hai chip có 8192 byte flash và 1024 byte RAM.

LCD: hai bản N20 bật `LCD_ROTATE_180` vì LCD trên mạch thật lắp ngược; `lcd1602.c` đảo vị trí ô và lật từng ký tự (dùng 8 ô ký tự tự vẽ của LCD), chiều quay hiện `>>` / `<<` thay cho `FWD` / `REV`, và RPM được ẩn khi báo `ERR ENC`.

Phần cứng Rev 4.0 mà firmware này giả định (bảng chân đầy đủ: `hardware/REV4_SPEC.md`; trong code mọi chân nằm ở `Code/pins.h`, nếu layout đổi chân trong nhóm cho phép thì chỉ sửa file đó):

- MCU ATmega8A-AU (đề bài yêu cầu ATmega8), thạch anh 16 MHz. Fuse: lfuse 0x3F, hfuse 0xC9 (thạch anh ngoài, CKOPT, BOD 4,0 V). Mạch thật hiện lắp ATmega88P/PA (signature 1E930F), fuse 0xF7 / 0xDC / 0x01 (thạch anh ngoài, BOD 4,3 V). Không dùng 0x3F/0xC9 cho 88P: xem cảnh báo ở README.md gốc, mục 4.
- Driver TB6612FNG: PWM một chân PB1/OC1A (Timer1 Fast PWM 8 bit, 7,8 kHz), chiều quay bằng AIN1 (PD7) / AIN2 (PB0), STBY (PD4, có R17 10k kéo xuống trên mạch) được kéo lên 1 sau khi khởi tạo. Duty 0 → ngắt PWM, AIN1 = AIN2 = 0.
- LCD1602 qua module I2C PCF8574 trên PC4/PC5 (TWI 100 kHz). Firmware dò 0x27 rồi 0x3F; không có LCD thì vẫn chạy bình thường, chỉ không hiển thị. Màn hình được vẽ qua bộ đệm: mỗi nhịp 10 ms chỉ gửi tối đa `LCD_TASK_BYTES` (4) byte của các ô đã thay đổi (khoảng 2,4 ms, theo tính toán) nên không làm trễ vòng PID; vẽ lại toàn bộ màn hình mất tối đa khoảng 90 ms.
- 4 nút START / STOP / THUẬN / NGHỊCH trên PC0..PC3, nối xuống GND, kéo lên nội. ATmega8A không có ngắt pin-change và INT0/INT1 dành cho encoder, nên ngắt tràn Timer0 (16 MHz/1024/256 ≈ 61 Hz, ~16 ms) lấy mẫu 4 chân và chốt sườn xuống (lấy mẫu thưa cũng là chống dội); vòng chính nhận một lần nhấn khi chân vẫn ở mức 0 ở nhịp 10 ms kế tiếp và chỉ nhận lại sau khi nút đã nhả `BTN_REARM_MS` (40 ms). Chức năng từng nút giữ nguyên như Rev 3.6.
- Chiết áp ở ADC7, còi ở PD5, encoder PD2/PD3 và UART 9600 8N1 giữ nguyên.

File mô phỏng `firmware/Control_Simulation.pdsprj` đã được cập nhật nối dây theo Rev 4.0 (TB6612FNG, LCD I2C PCF8574, 4 nút PC0–PC3, chiết áp ADC7) và đã chạy thử mô phỏng ngày 09/12/2026. Bản N20 ATmega88P đã chạy trên mạch thật ngày 27/12/2026; những gì đã và chưa kiểm chứng: README.md ở gốc repo, mục Trạng thái.

Công cụ `tools/plot_pid.py` nhận CSV sp,rpm,duty ở 9600 8N1. Chỉ tính chỉ tiêu khi target không đổi và khác 0; thời gian suy ra từ chu kỳ gửi 100 ms. Nếu có mất mẫu UART, không dùng thời gian suy ra làm phép đo chính xác. Khi công cụ gửi START, nó gửi STOP khi kết thúc bình thường hoặc khi thoát qua finally; mất kết nối cáp không bảo đảm dừng motor.
