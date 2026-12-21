/*
 * pins.h - Bang gan chan Rev 4.0 (ATmega8A-AU, TQFP-32)
 * Nguon duy nhat: KiCad_ME4169/REV4_SPEC.md. Neu layout doi chan thi sua bang
 * trong REV4_SPEC.md va sua file nay, KHONG sua trong cac file .c.
 *
 * Nhom duoc phep hoan doi khi layout:
 *   - 4 nut: thu tu bat ky trong PC0..PC3 (chi doi BTN_xxx_BIT).
 *   - AIN1, AIN2, STBY, coi: bat ky trong PD4, PD5, PD6, PD7, PB0, PB2
 *     (doi ca PORT/DDR/PIN lan BIT cua tin hieu do).
 */
#ifndef PINS_H_
#define PINS_H_

#include <avr/io.h>

/* ---------- Coi bao: muc 1 = keu (R13 -> Q1 S8050 -> BZ1) ---------- */
#define BUZZER_PORT     PORTD
#define BUZZER_DDR      DDRD
#define BUZZER_PIN      PIND
#define BUZZER_BIT      PD5

/* ---------- TB6612FNG kenh A ---------- */
#define AIN1_PORT       PORTD
#define AIN1_DDR        DDRD
#define AIN1_PIN        PIND
#define AIN1_BIT        PD7

#define AIN2_PORT       PORTB
#define AIN2_DDR        DDRB
#define AIN2_PIN        PINB
#define AIN2_BIT        PB0

#define STBY_PORT       PORTD      /* PD4 (chan 2), doi tu PD6 khi layout Rev 4.0; tro keo xuong 10k ngoai */
#define STBY_DDR        DDRD
#define STBY_PIN        PIND
#define STBY_BIT        PD4

/* ---------- 4 nut bam: nut noi xuong GND, keo len noi, tu 100 nF ----------
 * 4 nut nam tren PC0..PC3, doc trong ngat tran Timer0 (main.c). */
#define BTN_PORT        PORTC
#define BTN_DDR         DDRC
#define BTN_PIN         PINC
#define BTN_START_BIT   PC0        /* SW2 */
#define BTN_STOP_BIT    PC1        /* SW5 */
#define BTN_FWD_BIT     PC2        /* SW3 */
#define BTN_REV_BIT     PC3        /* SW4 */
#define BTN_MASK        ((1 << BTN_START_BIT) | (1 << BTN_STOP_BIT) | \
                         (1 << BTN_FWD_BIT)   | (1 << BTN_REV_BIT))

#if (BTN_MASK) != 0x0F
#error "4 nut phai chiem dung PC0..PC3, moi nut 1 chan (PC4/PC5 la I2C)"
#endif

/* ---------- Chiet ap dat toc do ---------- */
#define POT_ADC_CH      7          /* ADC7 (chan 22, chi analog, khong co DDR/PORT) */

/* ---------- Chan CO DINH theo ngoai vi - khong duoc doi khi layout ---------- */
/* PWM -> TB6612 PWMA: bat buoc PB1 vi la dau ra OC1A cua Timer1 */
#define PWM_PORT        PORTB
#define PWM_DDR         DDRB
#define PWM_BIT         PB1
/* Encoder: bat buoc PD2/PD3 vi la INT0/INT1 */
#define ENC_PORT        PORTD
#define ENC_DDR         DDRD
#define ENC_PIN         PIND
#define ENC_A_BIT       PD2
#define ENC_B_BIT       PD3
/* I2C LCD: PC4 = SDA, PC5 = SCL (TWI cung, keo len 4,7k ngoai) - xem twi.c
 * UART   : PD0 = RXD, PD1 = TXD (USART0)                        - xem UART.c
 * ISP    : PB3/PB4/PB5; thach anh: PB6/PB7 */

#endif /* PINS_H_ */
