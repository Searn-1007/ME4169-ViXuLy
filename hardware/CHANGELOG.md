# Schematic ME4169 — Rev 3.6

Mở `ME4169.kicad_pro` rồi mở Schematic Editor. Bản Rev 3.6 mới nhất: `images/ME4169_schematic.pdf`, `images/ME4169_schematic.svg`, `images/ME4169_schematic_300dpi.png` và `images/sch.png` (xuất 13/11/2026). Hình trong báo cáo Word/PDF, slide và gói ZIP nộp **chưa** đồng bộ với Rev 3.6.

Bản vẽ dùng khổ A3, chia 10 vùng bằng khung nét đứt màu xám. Đầu vào và các cổng encoder/UART/ISP ở bên trái; ATmega8A-AU, thạch anh, reset và tụ lọc ở giữa; PC817, driver động cơ và còi ở bên phải. Nguồn và LCD nằm trên cùng. Các tụ bypass được đặt gần chân nguồn tương ứng trên sơ đồ. Vị trí linh kiện trên PCB được giữ nguyên.

Các dây trong khối thể hiện kết nối trực tiếp. Kết nối giữa các khối dùng global label: hai nhãn cùng tên là cùng một mạng điện. Dấu chấm là điểm nối dây; dấu X tại chân là No-Connect. `+5V` hướng lên và `GND` hướng xuống bằng ký hiệu nguồn KiCad tiêu chuẩn.

## Tên tín hiệu đã cập nhật

| Tên cũ | Nhãn mới |
|---|---|
| BTN / POT | ADC_BUTTONS / ADC_SPEED |
| PWM1 / PWM2 | MCU_PWM_A (PB1/OC1A) / MCU_PWM_B (PB2/OC1B) — đổi lại ở Rev 3.6 |
| IN1 / IN2 | DRIVER_IN_A (→ IA chân 6) / DRIVER_IN_B (→ IB chân 7) — đổi lại ở Rev 3.6 |
| ENC_A / ENC_B | ENCODER_A / ENCODER_B |
| RX / TX / DTR | MCU_RX / MCU_TX / UART_DTR |
| MOSI / MISO / SCK | SPI_MOSI / SPI_MISO / SPI_SCK |
| RESET / BUZ | MCU_RESET / MCU_BUZZER |
| VMOT / SW_OUT | VIN_12V / BUCK_SWITCH |
| MOT_A / MOT_B | MOTOR_A / MOTOR_B |

Tên mạng trên PCB đã được đồng bộ. Việc đổi tên không đổi chân đấu, chiều tín hiệu, firmware hay đường đồng. TX/RX trong tên mới chỉ chiều của MCU: MCU_TX nối RX của bộ USB-UART.

## Kiểm tra ngày 09/10/2026

- Đối chiếu toàn bộ nhóm chân `(reference, pin)` trước/sau: không thay đổi kết nối điện.
- So sánh cấu trúc PCB sau khi bỏ qua tên mạng và trị số hiển thị: toàn bộ hình học giữ nguyên.
- ERC: 0 lỗi và 0 cảnh báo trong các kiểm tra đang bật.
- DRC: 0 vi phạm, 0 đường chưa nối; đối chiếu schematic–PCB: 0 sai khác.
- Kết quả máy kiểm tra nằm trong `KiemTra/erc_fabrication.json` và `KiemTra/drc_fabrication.json`.

Các kiểm tra này xác nhận tính nhất quán của file thiết kế. Đo điện áp, kiểm tra chiều động cơ/encoder và hiệu chỉnh PID trên phần cứng vẫn thực hiện theo hướng dẫn lắp ráp.

## Rev 3.1 — rà soát ngày 12/10/2026

- IC1 đổi symbol thư viện từ `ATmega8L-8A` (bản 8 MHz) sang `ATmega8A-A` (16 MHz). Chân và hình vẽ giống hệt; datasheet trỏ tới ATmega8A DS40001974.
- Dọn dây GND của C5/C10/C11/C6: bỏ 23 đoạn dây vòng hoặc chồng nhau, mỗi tụ có ký hiệu GND riêng. Bỏ luôn đoạn dây chạy song song sát dây RESET. Dời chữ tụ khỏi mũi tên +5V của VCC/AVCC, thu khung Buzzer khỏi khung tên và dời 2 ghi chú bị ký hiệu GND che.
- Thêm trường ẩn `Tolerance` và `Rating` cho 51 linh kiện, đồng bộ sang footprint PCB, đồng thời bổ sung link datasheet cho IC1, U3 và D2. BOM kỹ thuật nằm ở `BOM_ME4169_ky_thuat.csv`; BOM mua hàng `BOM_ME4169.csv` giữ nguyên.
- Net class trong `ME4169.kicad_pro`: POWER_12V (VIN_12V, DC_JACK_POS, BUCK_SWITCH) và MOTOR (MOTOR_*) dùng 0,8 mm/khe hở 0,3 mm; SUPPLY (+5V, GND) dùng 0,5 mm; Default dùng 0,3 mm. Các giá trị này khớp với đường đồng đã đi.
- Không đổi đường đồng, nên Gerber `ME4169_Gerber.zip` vẫn dùng được. Netlist trước và sau giống hệt. ERC 0, DRC 0, đối chiếu sơ đồ–PCB 0.
- Bản cũ lưu ở `../_LUU_TRU (ban cu)/KiCad_truoc_review_2026-10-12/`. Script vá nằm ở `_scripts/review_*.py`.

## Rev 3.2 — vẽ lại toàn bộ dây (12/10/2026)

- Toàn bộ dây, nhãn, ký hiệu nguồn, dấu nối, khung và ghi chú được sinh lại bằng `_scripts/redraw_sch.py`. Linh kiện giữ nguyên UUID, footprint và trường BOM.
- Quy tắc: không có dây nào cắt nhau; dây chỉ đi thẳng hoặc gấp một lần; dấu chấm tự động đặt ở mọi điểm chữ T. Nối xa giữa các khối dùng global label đặt ngay tại chân, có hướng input/output.
- Bố cục: hàng trên gồm Nguồn, LCD, Còi; hàng giữa gồm Nút nhấn, MCU, Opto PWM, Driver động cơ; hàng dưới gồm Encoder/UART/ISP và Lỗ bắt vít. Mỗi tụ bypass có ký hiệu +5V/GND riêng.
- Kiểm tra: phân nhóm chân giống hệt bản cũ (`_scripts/netcmp.py`). ERC 0, DRC 0, đối chiếu sơ đồ–PCB 0.
- Tên net trong PCB đã đồng bộ (`_scripts/sync_pcb_netnames.py`), chỉ đổi tên, đường đồng giữ nguyên. Các net nội bộ hai chân không còn nhãn và do KiCad tự đặt tên, ví dụ `Net-(R9-Pad2)`. Các net nguồn có nhãn cục bộ nên mang tiền tố `/`, ví dụ `/VIN_12V`; net class dùng mẫu `*VIN_12V`.
- Bản Rev 3.1 lưu tại `../_LUU_TRU (ban cu)/KiCad_truoc_review_2026-10-12/ME4169_rev3.1.kicad_sch`.


## Rev 3.3 — tham khảo cách tổ chức schematic Quang (13/10/2026)

- Nối trực tiếp C5/C10/C11 vào đường nguồn MCU trên sơ đồ; giữ nguyên VCC/AVCC cùng mạng +5V.
- Nối trực tiếp R7/R8 vào đường encoder A/B tại J2; giữ nguyên mọi số chân và kết nối.
- Thu chiều cao khung MCU, căn lại tụ nguồn và bổ sung khung hướng dẫn đo tại pad hiện có (không thêm linh kiện test point trên PCB).
- Ghi rõ pinout P1/P2, chiều MCU_TX/MCU_RX và cấu hình 9600 8N1; P2 là header 1x6 nên nối USBasp theo tên tín hiệu.
- Ghi chú LCD yêu cầu kiểm tra điện trở hạn dòng trên module, thay cho khẳng định chưa được kiểm chứng.
- Netlist trước/sau: PIN GROUPING IDENTICAL. ERC: 0 vi phạm. DRC: 0 vi phạm, 0 chưa nối, 0 sai khác schematic–PCB theo các quy tắc project hiện tại.
- PCB giống hệt bản sao lưu theo SHA-256; Gerber, BOM và firmware không đổi. Đây là chỉnh trình bày và hỗ trợ đo kiểm, không chứng minh phần cứng đã chạy.
- Bản sao lưu và kết quả kiểm tra: `../_review/before_quang_reference_2026-10-13/`.


## Rev 3.4 — thay bố cục tổng thể (13/10/2026)

- Thu chiều cao hàng Nguồn/LCD/Còi từ 76,2 xuống 60,96 mm.
- Bố trí ba cột: ngõ vào/đầu nối bên trái, MCU ở giữa, PWM và driver động cơ xếp dọc bên phải.
- Thu khoảng trống ở khối ngõ vào, đưa đầu nối lên cao, căn lại các khung đo kiểm và cơ khí phía dưới.
- Hình học symbol giữ nguyên kích thước; không đổi chân, trị số, footprint, BOM hay firmware.
- Kiểm tra: netlist giống hệt Rev 3.3; ERC 0; DRC 0; chưa nối 0; sai khác schematic–PCB 0 theo quy tắc project hiện tại.
- Ảnh so sánh: `images/so_sanh_Rev33_Rev34.png`; sao lưu: `../_review/before_compact_layout_2026-10-13/`.


## Rà soát GND trên PCB — 13/10/2026

33 đầu đoạn track không chạm pad/via/track ở vị trí đầu đều nằm trong polygon GND đã fill của chính lớp đó; không có đầu hở điện trong nhóm này. Bốn đoạn rời có cả hai đầu như vậy và toàn bộ bề rộng nằm trong plane đã được bỏ. Các nhánh nối pad vào plane được giữ lại: chúng có thể trông như kết thúc giữa khoảng trống khi ẩn copper fill.

Sau khi dọn: fill lại hai lớp, DRC 0, chưa nối 0, sai khác schematic–PCB 0. Gerber, PDF PCB, hình báo cáo và ZIP đã xuất lại. Bản PCB trước thay đổi: `../_review/gnd_review_2026-10-13/before.kicad_pcb`.


## Cập nhật 13/11/2026 — sửa PCB trước khi in

- Schematic không đổi. Netlist, chân đấu và vị trí linh kiện giữ nguyên.
- `ME4169.pretty/LCD1602`: lỗ 1,0 mm, pad 1,7 mm, pad 1 vuông. Đoạn LCD_E cạnh pad 4 dời lên 0,1 mm để giữ khe hở ≥ 0,2 mm.
- `ME4169.pretty/L9110H` và `LM2596T-5_TO220-5`: thêm/phóng to chấm silk chân 1 (Ø0,7 mm); pad giữ nguyên.
- Y1 đổi model 3D sang `Crystal_HC49-4H_Vertical` (HC-49S thấp); footprint đồng giữ nguyên.
- Silk: "Rev 3.4 · 11/2026", nhãn J2 "5V G A B", chữ LED1/PC817 lên 1,0 mm.
- Rule trong `ME4169.kicad_pro`: min_clearance 0,15; min_via_annular_width 0,13; min_hole_to_hole 0,5; min_text_height 1,0; min_text_thickness 0,15.
- ERC 0; DRC 0, chưa nối 0, sai khác schematic–PCB 0 (`KiemTra/*_fabrication.json`). Sao lưu: `../_review/pre_fab_fix_2026-11-13/`.

## Rev 3.5 — chống ngược cực, lỗ đỡ LCD, tên chân P1/P2 (13/11/2026)

**Schematic (thay đổi nguyên lý duy nhất là D3):**
- Thêm **D3 1N5819** (`Device:D_Schottky`, footprint `Diode_THT:D_DO-41_SOD81_P7.62mm_Horizontal`, Rating "40V 1A Schottky, reverse-polarity", datasheet Vishay 1N5817). D3 nối tiếp trên đường dương: SW6 chân 2 → anode; cathode → C1(+), C2(+), U3 VIN.
- Net mới `/VIN_SW` (SW6.2 – D3.A), thuộc net class POWER_12V (thêm mẫu `/VIN_SW` trong `ME4169.kicad_pro`). `/VIN_12V` nay gồm D3.K, C1.1, C2.1, U3.1; `/DC_JACK_POS` giữ JDC1.1 – SW6.1.
- Khối nguồn: C1, C2, U3, D2, L1 dời phải 10,16 mm; C3 (+5V/GND của nó) dời phải 2,54 mm để có chỗ cho D3 và nhãn VIN_SW; R1/LED1 giữ nguyên. Nhãn VIN_12V chuyển sang đoạn giữa C1 và C2. Ghi chú khối nguồn ghi thêm D3.
- Thêm **H5, H6** (`Mechanical:MountingHole`, giá trị M2.5, footprint `MountingHole:MountingHole_2.7mm_M2.5`, không vào BOM như H1–H4). Sáu lỗ trong khung MOUNTING HOLES giãn đều 7,62 mm.
- Title block: Rev 3.5, ngày 2026-11-13.
- Không còn đường nối thẳng SW6.2 → C1(+). ERC (severity all) 0 vi phạm.

**PCB:**
- D3 dọc ngay dưới SW6: anode (125,08) thẳng dưới pad 2 SW6, cathode pad vuông (112,94; 132,70). Track 1,2 mm F.Cu: SW6.2 → D3.A thẳng đứng; D3.K → (118,80; 126,84) chéo 45° → C2(+). Bỏ đoạn chéo cũ SW6.2 → C1(+). Bỏ một via khâu GND tại (111,95; 125,95) vì nằm dưới D3 (như các ô lưới đã có linh kiện).
- H5 (112,455; 94,54), H6 (187,455; 94,54): trùng lỗ góc dưới module LCD1602 (lỗ module = chân 1 + (−5,5; 0) và (+69,5; 0), hàng dưới +31,0 mm; theo bản vẽ Surenoo SLC1602A1 và footprint KiCad WC1602A). Track MCU_RX F.Cu đi lại ở y = 97,947 rồi chéo 45° vào P1 chân 3, cách tâm H6 ≥ 3,26 mm. Không có track/via trong bán kính 3 mm quanh H5/H6; plane GND bao quanh lỗ như H1–H4.
- Silk: tên chân bên trái P2 `MOSI MISO SCK RST 5V GND` và P1 `DTR TX RX GND 5V` (1,0 × 0,17 mm); chữ "ISP"/"UART" dời sang bên phải header, cùng kiểu nhãn J2. "ON/OFF" dời lên ngay dưới SW6. Via khâu GND tại (192,95; 98,95) dời sang (191,45; 98,95) để không nằm dưới chữ "5V". Dòng "Rev 3.5 · 11/2026".
- DRC (schematic parity, severity all, refill zones): 0 vi phạm, 0 chưa nối, 0 sai khác. Sao lưu trước khi sửa: `../_review/pre_fab_fix2_2026-11-13/`.

## Rev 3.6 — tụ bulk cho L9110H, sửa tên net PWM (13/11/2026)

**Schematic:**
- Thêm **C13 100uF/16V** (`Device:C_Polarized`, footprint `Capacitor_THT:CP_Radial_D6.3mm_P2.50mm`, Tolerance 20%, Rating "16V 105C low-ESR electrolytic") trong khối MOTOR OUTPUT, cạnh C12: chân 1 (+) → +5V, chân 2 → GND. Ghi chú khối: "C12 = 100 nF bypass, C13 = 100 uF bulk (motor current)".
- Đổi tên 8 global label (chỉ đổi tên, dây giữ nguyên) để chữ A/B khớp chân IA/IB của L9110H:

| Đường tín hiệu | Tên cũ (Rev 3.5) | Tên mới (Rev 3.6) |
|---|---|---|
| PB1/OC1A (IC1 chân 13) → R10 | MCU_PWM_B | **MCU_PWM_A** |
| U5 chân 3 / R12 → IC2 IA (chân 6) | DRIVER_IN_B | **DRIVER_IN_A** |
| PB2/OC1B (IC1 chân 14) → R9 | MCU_PWM_A | **MCU_PWM_B** |
| U4 chân 3 / R11 → IC2 IB (chân 7) | DRIVER_IN_A | **DRIVER_IN_B** |

- Ghi chú khối đo kiểm: "PWM A/B: U5/U4 pin 3" (trước ghi U4/U5).
- Title block: Rev 3.6, ngày 2026-11-13. Netlist trước/sau: các nhóm chân PWM giữ nguyên (chỉ đổi tên); +5V và GND chỉ thêm C13.1/C13.2. ERC (severity all) 0 vi phạm.

**PCB:**
- C13 Ø6,3 mm bước 2,5 mm, đặt phía trên IC2 (pad 1 vuông (+) tại (182,05; 102,0), pad 2 (−) tại (179,55; 102,0), xoay 180°). Tâm tụ (180,8; 102,0) cách chân 3 (VCC) IC2 9,3 mm. Vùng này nằm ngoài bóng LCD (mép LCD y ≈ 97,2), tụ cao 11 mm không vướng.
- Track +5V 1,2 mm F.Cu: C13(+) → thẳng xuống → chéo 45° → IC2 chân 3 (dài ≈ 11 mm), vòng bên trái via khâu GND (183,95; 107,95). C13(−) nối plane GND hai lớp bằng thermal.
- Đổi tên net trên pad/track theo bảng trên; đồng không đổi. Silk C13 có dấu "+" cạnh pad vuông, chữ "C13" bên phải tụ; dòng "Rev 3.6 · 11/2026".
- DRC (schematic parity, severity all, refill zones): 0 vi phạm, 0 chưa nối, 0 sai khác. So raster Gerber trước/sau: chỉ khác quanh C13 (x 176–189, y 97–111 mm) và chữ số Rev. Sao lưu trước khi sửa: `../_review/pre_fab_fix3_2026-11-13/`.

## Rev 4.0 — thiết kế lại theo góp ý của anh Quang (13–14/11/2026)

Đặc tả và bảng chân MCU: `REV4_SPEC.md` (nguồn duy nhất cho firmware). Bản Rev 3.6 đầy đủ lưu ở `../_review/pre_rev4_2026-11-13/`. Toàn bộ schematic và PCB được sinh bằng script trong `_scripts/rev4/` (ghi tiến độ: `_scripts/rev4/PROGRESS.md`).

**Schematic** (`gen_sch.py`, A3, Rev 4.0, ngày 2026-11-13, 9 khung chức năng):
- MCU **ATmega8A-AU** (symbol thư viện `ATmega8A-A`; đề yêu cầu ATmega8; 15/11 đổi lại từ bản thử ATmega328P, footprint và chân không đổi, AGND chân 21 nối GND, XTAL1/XTAL2 nối bằng nhãn), giữ thạch anh 16 MHz, C5/C10 (VCC), C11 (AVCC), C6 (AREF), R2, SW1, C4 (DTR → RESET).
- Bỏ U4/U5 PC817, R9–R12, IC2 L9110H; driver mới **U2 TB6612FNG** (SSOP-24), chỉ dùng kênh A. Chân symbol thư viện `Driver_Motor:TB6612FNG` khớp bảng chân trong spec và datasheet Toshiba (AO1 1-2, PGND1 3-4, AO2 5-6, BO2 7-8, PGND2 9-10, BO1 11-12, VM2/VM3 13/14, PWMB 15, BIN2 16, BIN1 17, GND 18, STBY 19, VCC 20, AIN1 21, AIN2 22, PWMA 23, VM1 24). Kênh B: PWMB/BIN1/BIN2 nối GND, BO1/BO2 để trống (dấu X). C14 lọc VCC, C12 + C13 trên VMOTOR, R17 10k kéo STBY xuống. **JP1** jumper hàn 3 pad: mặc định nối 1-2 (VMOTOR = +5V), cắt và nối 2-3 khi dùng motor 12 V.
- LCD song song + VR1 thay bằng **J3** (1 GND, 2 +5V, 3 SDA, 4 SCL) và R15/R16 4,7k kéo lên.
- Bỏ thang điện trở nút (R3–R6, gồm R4 kéo lên): mỗi nút một chân PC0–PC3, C15–C18 100 nF chống dội; C9 nay lọc chân giữa chiết áp (ADC7).
- Còi: thêm **D4 1N4148W** (SOD-123) song song BZ1, cathode về +5V.
- R, tụ gốm và LED1 chuyển sang **dán 1206**. D2 1N5822 nay lắp đứng (bước 5,08 mm). Y1 giữ footprint HC-49/U, model 3D HC-49S thấp.
- Thêm TP1 (+5V), TP2 (VIN_12V), TP3 (GND, lỗ), TP4 (MCU_PWM), TP5/TP6 (ENCODER_A/B) và H7/H8 (đủ 4 lỗ M2.5 đỡ LCD 75,0 × 31,0 mm).
- Đổi chân khi layout (trong nhóm cho phép): **DRIVER_STBY PD6 (chân 10) → PD4 (chân 2)**; PD6, PB2, ADC6 để trống. Firmware `pins.h` đã cập nhật theo.
- L1: ghi chú ưu tiên cuộn 33 µH ≥ 3 A có bọc từ cùng footprint (trường Rating + BOM).
- ERC (severity all): **0 vi phạm**, các kiểm tra bị tắt giữ nguyên như Rev 3.6.

**PCB** (100 × 100 mm, 2 lớp, 1,6 mm, góc bo R2; mọi linh kiện mặt trên):
- Nguồn dồn khối **góc dưới trái**: JDC1 ở mép dưới, SW6 (domino công tắc), D3 dọc, C1/C2, U3, D2 đứng, L1, C3; vòng C1–U3–D2 gần nhau, FB lấy tại C3(+). L1 nằm trong khối nguồn, xa thạch anh/MCU, đường chiết áp, encoder và I2C; không có đường tín hiệu đi dưới L1.
- **+5V chạy dọc mép trái** bằng vùng đồng F.Cu (x 0,6–2,9 mm) tới VR2, J3, P2; MCU nhận +5V từ J3.2 qua C11 (AVCC) rồi qua dưới chip tới VCC.
- MCU giữa bảng (tâm (148; 112) tuyệt đối), thạch anh + C7/C8 sát chân 7/8; U2 + C12/C13 + J1 ở mép phải; nút nhấn hàng dưới (xoay 90°, bước 7,7 mm); P1/J2 mép phải, P2/J3 mép trái; 4 lỗ LCD ở trên, J3 gần đầu trái LCD.
- Vùng đồng F.Cu: DC_JACK_POS, VIN_SW, VIN_12V, BUCK_SWITCH (gọn), +5V (dải mép trái), VMOTOR (trên U2, chứa C12/C13), MOTOR_A, MOTOR_B; GND phủ phần còn lại. VMOTOR từ JP1 đi rãnh 1,2 mm dọc mép dưới (y ≈ 158,55) và mép phải lên C13; +5V cho P1/J2/R2 đi rãnh 0,6 mm giữa hai hàng chân nút.
- **Mặt dưới = mặt phẳng GND liền một khối** (kiểm tra bằng pcbnew: 1 island). Chỉ có 3 jumper ngắn dưới MCU: MCU_RESET 9,0 mm, I2C_SDA 11,4 mm, I2C_SCL 13,4 mm — tổng **33,7 mm**, 8 đoạn (I2C ở PC4/PC5 và RESET ở PC6 buộc phải cắt qua nhóm nút; không tránh được với vị trí J3/P2).
- 305 via (299 GND: fan-out tụ SMD + ~270 via khâu lưới ≈5 mm, viền mép và quanh khối nguồn/driver). Tín hiệu 0,3 mm (0,25 mm khi thoát chân TQFP/SSOP), nguồn ≥ 1,0 mm.
- Luật mới trong `ME4169.kicad_dru`: trong courtyard U2, khe hở tối thiểu 0,2 mm (bước chân SSOP 0,65 mm chỉ có khe 0,25 mm, không thể đạt 0,3 mm của net class MOTOR) và đoạn vào chân ≥ 0,25 mm; trong courtyard JP1 rãnh VMOTOR ≥ 0,8 mm. Net class thêm mẫu `VIN_12V` (POWER_12V) và `/VMOTOR` (MOTOR). Không hạ mức nghiêm trọng, không thêm exclusion.
- Silk: tên chân P1/P2/J2/J3/VR2/J1, ON/OFF, DC 9-12V, START/STOP/FWD/REV/RESET, JP1 "5V / 12V", tên TP, "ME4169 - DC MOTOR / ATmega8A-AU", "Rev 4.0 · 11/2026", tên hai tác giả và MSSV như Rev 3.6.
- DRC (schematic parity, severity all, refill zones): **0 vi phạm, 0 chưa nối, 0 sai khác** (`KiemTra/drc_fabrication.json`).

**Xuất lại:** `Gerber/` + `ME4169_Gerber.zip` (cùng tên file như Rev 3.6), `images/` (schematic PDF/SVG/PNG, PCB PDF, ảnh 3D — `3D_lap_hoan_chinh.png` và `3D_bo_LCD_de_xem_MCU.png` nay không có mô hình LCD vì LCD không còn là footprint), `BOM_ME4169.csv`, `BOM_ME4169_ky_thuat.csv`, `BOM_ME4169.xlsx`, `BOM_ME4169_cap_nhat.xlsx` (`_scripts/rev4/bom.py`). Hình trong báo cáo `BaoCao/` chưa cập nhật.

**Cần kiểm tra trên phần cứng:** khoảng lỗ module LCD thật (75,0 × 31,0 mm, lỗ Ø3) và chiều cao cột ≥ 11 mm để module PCF8574 không chạm C3/L1; hàn TB6612FNG (SSOP 0,65 mm) không chạm chân; JP1 đang nối 1-2 (5 V) trước khi cấp nguồn; chiều D2 đứng, D3, D4, LED1 và tụ hóa theo dấu silk; còi BZ1 đúng loại active 5 V chân 7,6 mm; mô hình 3D terminal J1 nhô nhẹ khỏi mép phải (lỗ bắt dây quay ra ngoài, giống Rev 3.6).

## Lắp và chạy mạch thật Rev 4.0 — 27/12/2026

- Mạch Rev 4.0 đã hàn và chạy với động cơ N20, nguồn pin 12 V. Schematic, PCB, Gerber và BOM không đổi.
- Chip lắp thực tế có signature 1E930F (ATmega88P/PA), không phải ATmega8A-AU như thiết kế, silkscreen và BOM. Hai chip cùng chân TQFP-32 nên không phải sửa mạch, nhưng cần HEX và fuse riêng (README.md ở gốc repo, mục 4).
- LCD lắp ngược 180° so với hướng đọc; xử lý bằng firmware (`LCD_ROTATE_180`).
- Kết quả đã thấy và những điểm chưa kiểm chứng (UART, CPR): README.md ở gốc repo, mục Trạng thái.
