/*
 * config.h - Cau hinh chung cho do an dieu khien toc do dong co DC (ME4169)
 * Chip: ATmega8A-AU (Rev 4.0), thach anh 16 MHz. Gan chan: pins.h
 */
#ifndef CONFIG_H_
#define CONFIG_H_

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

/* HARDWARE_N20: GA12-N20 6V/300RPM, 50:1, 7 pulses/channel/motor turn.
 * Nominal supplier values: verify counts per output-shaft turn on hardware.
 * x4 decoding => 7 * 50 * 4 = 1400 counts/output-shaft revolution.
 * Default profile remains the existing Proteus model (30 pulses, x4).
 */
#ifdef HARDWARE_N20
#define CPR          1400
#define RPM_MAX      200
#else
#define CPR          120

/* Toc do lon nhat ung voi bien tro o max (che do vong kin).
 * Proteus: MOTOR-ENCODER 400 RPM khong tai -> dat 300.
 * Mach that: dung profile HARDWARE_N20 hoac cau hinh theo so do thuc te. */
#define RPM_MAX      300
#endif

/* Chu ky vong dieu khien = chu ky ngat Timer2 (10 ms) */
#define CTRL_DT_MS   10

/* Gioi han thay doi duty moi 10 ms (chong giat khi khoi dong/dao chieu) */
#define DUTY_SLEW    4

/* He so PID mac dinh, dang x1000 (500 = 0.5). Chinh bang lenh UART: KP/KI/KD */
#define PID_KP       500
#ifdef HARDWARE_N20
#define PID_KI       8000    /* do tren mach that 27/12/2026: 20..200 RPM, khong tai */
#else
#define PID_KI       3000
#endif
#define PID_KD       0

/* Bao ve encoder (vong kin): |duty| >= ENC_FAULT_DUTY ma rpm theo chieu dat < ENC_FAULT_RPM
 * lien tuc ENC_FAULT_MS -> dung motor, bao "ERR ENC" (dao A/B, dao day motor,
 * mat encoder hoac ket truc). Thoi gian <= 2550 ms (bien dem 8 bit, 10 ms/nhip). */
#define ENC_FAULT_DUTY  204     /* 80% cua 255 */
#define ENC_FAULT_RPM   5
#define ENC_FAULT_MS    1000

/* LCD1602 qua module I2C PCF8574: do lan luot 2 dia chi luc khoi tao, dung dia chi nao ACK */
#define LCD_ADDR_1      0x27    /* PCF8574  (A2..A0 de ho) */
#define LCD_ADDR_2      0x3F    /* PCF8574A (A2..A0 de ho) */
#define TWI_FREQ        100000UL
/* So byte LCD toi da gui moi nhip 10 ms (moi byte ~0,6 ms I2C) -> LCD chiem <= ~2,4 ms/nhip */
#define LCD_TASK_BYTES  4

/* 1 = LCD lap nguoc 180 do: lcd1602.c dao vi tri o va lat tung ky tu.
 * Mach that lap nguoc -> 1; Proteus -> 0. */
#ifndef LCD_ROTATE_180
#ifdef HARDWARE_N20
#define LCD_ROTATE_180  1
#else
#define LCD_ROTATE_180  0
#endif
#endif

/* Nut bam: sau khi nha phai du thoi gian nay moi nhan lan nhan tiep theo (chong doi) */
#define BTN_REARM_MS    40

#endif /* CONFIG_H_ */
