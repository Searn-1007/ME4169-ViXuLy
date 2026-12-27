# Đặt PCB và mua linh kiện — Rev 4.0, 14/11/2026

Gửi **hardware/ME4169_Gerber.zip** cho xưởng: PCB hai lớp, FR4 dày **1,6 mm**, đồng 1 oz, phủ solder mask và chữ mặt trên. Kích thước 100 × 100 mm, bo góc 2 mm. Xưởng lấy kích thước từ Edge.Cuts. Đây là bộ đặt PCB trống.

Khi điền form đặt: số lượng **5**, màu **xanh lá**, bề mặt **HASL** (HASL lead-free tùy chọn), kích thước nhập **100 × 100 mm**.

**Rev 4.0 (14/11/2026)** — thiết kế lại theo góp ý của anh Quang. **Không dùng Gerber/BOM Rev 3.x**.
- MCU giữ **ATmega8A-AU** (đề bài yêu cầu ATmega8; dùng chip đang có). Nút đọc trong ngắt Timer0.
- Driver đổi sang **TB6612FNG**, bỏ 2 PC817 + L9110H (hai bên chung GND nên opto không cách ly gì).
- LCD nối qua **module I2C PCF8574** (header J3 4 chân), bỏ biến trở tương phản VR1.
- Mỗi nút một chân, dùng ngắt; bỏ thang điện trở R3–R6.
- Thêm diode D4 song song còi. R, tụ gốm, LED đổi sang **dán 1206**.
- Layout: khối nguồn dồn góc dưới trái, mặt dưới là GND liền (chỉ 3 dây nhảy ngắn dưới MCU), đổ đồng 12 V/5 V/motor.

Chênh lệch giá nhỏ: TB6612FNG chip rời đắt hơn L9110H + 2 PC817 khoảng vài chục nghìn đồng (kiểm tra giá thực tế nơi mua), đổi lại PWM 7,8 kHz êm hơn và có chân STBY tắt driver.

KiCad 10 kiểm tra bản cuối: ERC 0, DRC 0, chưa nối 0, sai khác sơ đồ–PCB 0 (có 3 luật riêng quanh chân TB6612 và JP1, ghi trong `ME4169.kicad_dru`). Kết quả nằm trong `hardware/KiemTra/`. Kiểm tra thiết kế không thay thế thử mạch thật.

## Tận dụng linh kiện đang có

Giữ khối LM2596. Dùng lại adapter 12 V nếu đúng cực (dương ở tâm) và đủ dòng. Linh kiện xuyên lỗ cũ (LM2596, L1, D2, D3, tụ hóa, nút 6×6, domino, header, S8050, còi, thạch anh) dùng lại được. **Không dùng lại** điện trở/tụ gốm chân cắm (Rev 4.0 là 1206), L9110H, PC817. LCD1602 song song cũ dùng lại được nếu hàn thêm module PCF8574 (mua riêng) vào 16 chân của nó.

## Mua theo BOM mới

Mở `hardware/BOM_ME4169.xlsx` hoặc `BOM_ME4169.csv`. Những chỗ dễ mua nhầm:

| Vị trí | Linh kiện và cách lắp |
|---|---|
| IC1 | **ATmega8A-AU** TQFP-32 (đề yêu cầu ATmega8; dùng chip đang có, nên mua thêm 1–2 con dự phòng). |
| U2 | **TB6612FNG** SSOP-24 chân 0,65 mm, chip rời, **không mua module**. Hàn bằng flux + mỏ đầu dao. |
| R, C gốm, LED1 | Dán **1206** (3,2 × 1,6 mm). Tụ 22 pF loại C0G/NP0; tụ 100 nF X7R ≥ 50 V. |
| D4 | 1N4148W vỏ SOD-123, vạch K về pad +5 V. |
| JP1 | Jumper hàn trên PCB, không phải linh kiện: mặc định đã nối 1-2 (VMOTOR = 5 V). |
| J3 + LCD | Header đực 1×4; LCD1602 **đã hàn sẵn module PCF8574** + 4 dây cái–cái. |
| H5–H8 | 4 cột đỡ LCD **M2.5 nylon ≥ 11 mm** + 8 vít; lỗ module LCD 75 × 31 mm. Cột phải đủ cao để module PCF8574 sau LCD không chạm C3 và L1. |
| L1 | 33 µH, Isat ≥ 3 A, Ø ≤ 10 mm, chân uốn về 5,842 mm. **Nên mua loại có bọc từ (shielded)** nếu có cùng cỡ; cuộn drum hở vẫn dùng được vì LM2596 chạy 150 kHz và L1 đã đặt xa tín hiệu nhỏ. |
| D2 | 1N5822 DO-201AD, Rev 4.0 **lắp đứng** (bước 5,08 mm) để vòng chuyển mạch ngắn. |
| D3 | 1N5819 DO-41 chống ngược adapter; không thay bằng 1N4007. |
| SW1–SW5 | Nút 6×6 mm bốn chân, lưới 6,5 × 4,5 mm (kiểu B3F-1000). |
| SW6, VR2 | Domino bước **5,08 mm** (KF128-5.08-2P/3P); J1 domino bước **5,0 mm** (KF301-5.0-2P). |
| U3 | LM2596T-5.0 TO-220-5, chân so le 4 mm. |
| Y1 | Thạch anh 16 MHz HC-49S (thấp). |
| C1, C2, C3 | Tụ hóa **thân Ø10 mm, bước chân 5 mm** (anh Quang có sẵn 100/220/330 µF cỡ này): C1, C2 = 100 µF **≥ 25 V** (đầu vào 12 V); C3 = 220 µF ≥ 16 V, nên loại low ESR 105°C. Kiểm tra điện áp in trên thân tụ trước khi hàn. |
| C13 | 100 µF/16 V Ø6,3 × 11 mm, bước 2,5 mm; nếu chuyển JP1 sang 12 V thì dùng loại 25 V. |
| Q1 | S8050 TO-92, E–B–C ứng với pad 1–2–3. |
| BZ1 | Còi **chủ động** 5 V, 12 × 9,5 mm, chân cách 7,6 mm. |

## Động cơ và HEX dành cho mạch thật

Chọn **GA12-N20 có encoder Hall A/B, bản 6 V–300 RPM, tỉ số truyền 50:1, 7 xung/kênh/vòng trục động cơ**. Mặc định JP1 cấp motor **5 V**, nên tốc độ thực tế thấp hơn thông số tại 6 V. Không chọn N20 không encoder hoặc bản tỉ số truyền khác mà giữ nguyên cấu hình.

Tham chiếu [bộ GA12-N20 Servo của Hshop](https://hshop.vn/bo-dong-co-dc-servo-ga12-n20-kem-ga-bat-va-banh-xe-v2-43mm): dòng không tải 50 mA, dòng kẹt trục 400 mA theo thông số công bố; encoder cấp 3,3–5 V. Đây là công bố của cửa hàng, chưa đo trên linh kiện bạn mua.

Đấu M1/M2 vào J1; J2 có **1=5V, 2=GND, 3=A, 4=B**. Đấu theo chức năng dây, không suy đoán từ màu. Giải mã x4: **CPR=7×50×4=1400 count/vòng trục ra**. Kiểm tra một vòng thực tế sau khi lắp vì N20 có nhiều phiên bản.

- **Mạch thật theo motor trên:** firmware/Code/Code/Hardware_N20/Code_N20.hex, CPR=1400, RPM_MAX=200. PID là giá trị khởi đầu, chỉnh bằng UART khi thử.
- **Proteus hiện có:** firmware/Code/Code/Debug/Code.hex, CPR=120, RPM_MAX=300. Mô hình vẫn có 30 xung/vòng. Không dùng HEX này cho N20 rồi coi RPM hiển thị là đúng.
- Build lại: trong `firmware/Code` chạy `make` (bản Proteus) hoặc `make n20` (bản mạch thật), hoặc mở `Code.atsln` bằng Microchip Studio rồi F7.

## Khi lắp

In hardware/images/ME4169_PCB_1_1.pdf ở **Actual size/100%**, không Fit to page. Đo đường viền danh định 100 mm bằng thước trước khi dùng bản in để đối chiếu chân.

Hàn và đo khối nguồn trước, xác nhận 5 V rồi mới lắp MCU/motor. Nạp fuse và HEX theo hướng dẫn lắp ráp. Chạy vòng hở duty thấp, kiểm tra START/STOP/FORWARD/REVERSE, dấu và số count encoder; sau đó mới bật PID. Nếu FORWARD cho RPM âm, đổi A/B hoặc hai dây motor sau khi ngắt nguồn. Xoắn đôi dây motor, giữ dây encoder ngắn và tách khỏi dây motor.

Không thêm tùy ý tụ RC lớn lên A/B vì có thể mất xung. Có thể hàn tụ gốm 100 nF/50 V trực tiếp giữa hai cực motor chổi than để giảm nhiễu; tụ này nằm ngoài PCB.

Mô hình Proteus đã cập nhật sang Rev 4.0. Mạch Rev 4.0 thật đã hàn và chạy với động cơ N20 ngày 27/12/2026 (chip lắp thực tế là ATmega88P/PA, cùng chân với ATmega8A-AU trong BOM; fuse và HEX khác, xem README.md ở gốc repo). Mạch bạn tự lắp vẫn cần kiểm tra từng bước như trên.

## Tài liệu đối chiếu

- [Omron B3F — kích thước và tiếp điểm nút](https://omronfs.omron.com/en_US/ecb/products/pdf/en-b3f.pdf).
- [TI LM2596 — cuộn cảm và tụ đầu ra](https://www.ti.com/lit/ds/symlink/lm2596.pdf).
- [Vishay 1N5817–1N5819 — diode Schottky 1 A DO-41 (D3)](https://www.vishay.com/docs/88525/1n5817.pdf); [onsemi 1N5817–1N5819](https://www.onsemi.com/download/data-sheet/pdf/1n5817-d.pdf).
- [Surenoo SLC1602A1 — bản vẽ cơ khí LCD1602: 80 × 36 mm, lỗ 4 × Ø3,0 cách 75 × 31 mm](https://www.mikrocontroller.net/attachment/548463/SLC1602A1.pdf).
- [Bourns RLB — cuộn cảm drum, RLB0912-330KL](https://www.bourns.com/docs/Product-Datasheets/RLB.pdf).
- [ECS HC-49USX — thạch anh thấp, chân 4,88 mm](https://ecsxtal.com/store/pdf/hc-49usx.pdf).
- [Kefa KF128-5.08 — domino 5,08 mm (LCSC C474952)](https://www.lcsc.com/product-detail/C474952.html); [Kefa KF301-5.0-2P — domino 5,0 mm (LCSC C474881)](https://www.lcsc.com/product-detail/C474881.html).
- [Microchip ATmega8A DS40001974B — fuse và BOD](https://ww1.microchip.com/downloads/en/DeviceDoc/ATmega8A-Data-Sheet-DS40001974B.pdf).
- [Toshiba TB6612FNG — datasheet](https://toshiba.semicon-storage.com/info/TB6612FNG_datasheet_en_20141001.pdf).
- [NXP PCF8574 — I/O mở rộng I2C](https://www.nxp.com/docs/en/data-sheet/PCF8574_PCF8574A.pdf).
