/*
 * mcu_compat.h - Cho phep build cung ma nguon tren ATmega88P/88PA.
 * Ma nguon viet theo ten thanh ghi ATmega8A; voi ATmega8A file nay khong doi gi.
 * Hai chip trung chan (TQFP-32). Timer1, ADC, TWI trung ten nen khong can anh xa.
 */
#ifndef MCU_COMPAT_H_
#define MCU_COMPAT_H_

#include <avr/io.h>

#if defined(__AVR_ATmega88P__) || defined(__AVR_ATmega88PA__)

/* USART0. UCSR0C co dia chi rieng nen khong can bit chon URSEL */
#define UBRRH   UBRR0H
#define UBRRL   UBRR0L
#define UCSRA   UCSR0A
#define UCSRB   UCSR0B
#define UCSRC   UCSR0C
#define UDR     UDR0
#define RXEN    RXEN0
#define TXEN    TXEN0
#define RXCIE   RXCIE0
#define UDRIE   UDRIE0
#define UCSZ0   UCSZ00
#define UCSZ1   UCSZ01
#define UCSRC_SELECT  0
#define USART_RXC_vect  USART_RX_vect

/* Ngat ngoai INT0/INT1 */
#define EXT_INT_SENSE_REG  EICRA
#define EXT_INT_MASK_REG   EIMSK

/* Timer0 (tran) */
#define TCCR0       TCCR0B
#define TIMSK_T0    TIMSK0

/* Timer2 CTC: WGM21 nam o TCCR2A, CS2x nam o TCCR2B */
#define TIMER2_CTC_DIV1024() do { \
		TCCR2A = (1 << WGM21); \
		TCCR2B = (1 << CS22) | (1 << CS21) | (1 << CS20); \
	} while (0)
#define OCR2        OCR2A
#define OCIE2       OCIE2A
#define TIMSK_T2    TIMSK2
#define TIMER2_COMP_vect  TIMER2_COMPA_vect

#elif defined(__AVR_ATmega8A__) || defined(__AVR_ATmega8__)

#define UCSRC_SELECT       (1 << URSEL)   /* UCSRC dung chung dia chi UBRRH */
#define EXT_INT_SENSE_REG  MCUCR
#define EXT_INT_MASK_REG   GICR
#define TIMSK_T0           TIMSK
#define TIMSK_T2           TIMSK
#define TIMER2_CTC_DIV1024() \
	(TCCR2 = (1 << WGM21) | (1 << CS22) | (1 << CS21) | (1 << CS20))

#else
#error "Chi ho tro ATmega8A va ATmega88P/88PA"
#endif

#endif /* MCU_COMPAT_H_ */
