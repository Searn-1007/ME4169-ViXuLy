# Kiểm tra trước khi nạp firmware

Mở `Code.atsln` trong Microchip Studio, hoặc chạy `make` (bản Proteus) / `make n20` (bản mạch thật) trong thư mục này. Hai bản HEX nằm trong `Code/Debug` và `Code/Hardware_N20`; xem README.md ở gốc repo để chọn đúng bản.

Build bật -Wall -Wextra -Werror. Thiết bị là ATmega8A (`-mmcu=atmega8a`).

Không đổi F_CPU mà không đồng bộ tần số clock, fuse và baud UART. Đo CPR thực tế trước khi thay cấu hình motor. PID mặc định là điểm bắt đầu thử nghiệm, chưa phải hệ số tối ưu đã đo trên N20 thực tế.

Bảo vệ encoder (vòng kín): duty ≥ `ENC_FAULT_DUTY` (204 = 80 %) mà RPM theo chiều đặt < `ENC_FAULT_RPM` (5) liên tục `ENC_FAULT_MS` (1000 ms) → dừng motor, UART `ERR ENC`, bíp 1 s, LCD hiện `ERR ENC` cho tới khi nhấn START. Nguyên nhân thường gặp: đảo A/B hoặc dây motor, mất encoder, kẹt trục. Tích phân PID cộng dồn Ki·e không cắt phần lẻ và kẹp trong 0..255 duty; `PID_Reset` nhận RPM hiện tại để khâu D không giật; lệnh `M1` khi đang chạy vòng hở chuyển sang vòng kín không giật (SP lấy từ RPM hiện tại, tích phân nạp bằng duty hiện tại).

Build hiện tại (ATmega8A, mạch Rev 4.0): Proteus 6540 / 8192 byte flash, 518 / 1024 byte RAM; N20 6536 / 518; 0 cảnh báo.

Phần cứng Rev 4.0 mà firmware này giả định (bảng chân đầy đủ: `hardware/REV4_SPEC.md`; trong code mọi chân nằm ở `Code/pins.h`, nếu layout đổi chân trong nhóm cho phép thì chỉ sửa file đó):

- MCU ATmega8A-AU (đề bài yêu cầu ATmega8), thạch anh 16 MHz. Fuse: lfuse 0x3F, hfuse 0xC9 (thạch anh ngoài, CKOPT, BOD 4,0 V).
- Driver TB6612FNG: PWM một chân PB1/OC1A (Timer1 Fast PWM 8 bit, 7,8 kHz), chiều quay bằng AIN1 (PD7) / AIN2 (PB0), STBY (PD4, có R17 10k kéo xuống trên mạch) được kéo lên 1 sau khi khởi tạo. Duty 0 → ngắt PWM, AIN1 = AIN2 = 0.
- LCD1602 qua module I2C PCF8574 trên PC4/PC5 (TWI 100 kHz). Firmware dò 0x27 rồi 0x3F; không có LCD thì vẫn chạy bình thường, chỉ không hiển thị. Màn hình được vẽ qua bộ đệm: mỗi nhịp 10 ms chỉ gửi tối đa `LCD_TASK_BYTES` (4) byte của các ô đã thay đổi (khoảng 2,4 ms, theo tính toán) nên không làm trễ vòng PID; vẽ lại toàn bộ màn hình mất tối đa khoảng 90 ms.
- 4 nút START / STOP / THUẬN / NGHỊCH trên PC0..PC3, nối xuống GND, kéo lên nội. ATmega8A không có ngắt pin-change và INT0/INT1 dành cho encoder, nên ngắt tràn Timer0 (16 MHz/1024/256 ≈ 61 Hz, ~16 ms) lấy mẫu 4 chân và chốt sườn xuống (lấy mẫu thưa cũng là chống dội); vòng chính nhận một lần nhấn khi chân vẫn ở mức 0 ở nhịp 10 ms kế tiếp và chỉ nhận lại sau khi nút đã nhả `BTN_REARM_MS` (40 ms). Chức năng từng nút giữ nguyên như Rev 3.6.
- Chiết áp ở ADC7, còi ở PD5, encoder PD2/PD3 và UART 9600 8N1 giữ nguyên.

File mô phỏng `firmware/Control_Simulation.pdsprj` đã được cập nhật nối dây theo Rev 4.0 (TB6612FNG, LCD I2C PCF8574, 4 nút PC0–PC3, chiết áp ADC7) và đã chạy thử mô phỏng ngày 09/12/2026. Firmware Rev 4.0 chưa chạy trên mạch thật.

Công cụ `tools/plot_pid.py` nhận CSV sp,rpm,duty ở 9600 8N1. Chỉ tính chỉ tiêu khi target không đổi và khác 0; thời gian suy ra từ chu kỳ gửi 100 ms. Nếu có mất mẫu UART, không dùng thời gian suy ra làm phép đo chính xác. Khi công cụ gửi START, nó gửi STOP khi kết thúc bình thường hoặc khi thoát qua finally; mất kết nối cáp không bảo đảm dừng motor.
