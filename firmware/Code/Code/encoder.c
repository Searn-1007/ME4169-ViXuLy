/*
 * encoder.c - Doc encoder quang 2 kenh A/B (PD2/INT0, PD3/INT1), giai ma x4
 * Timer2 CTC ngat moi 10 ms: tinh toc do tren cua so truot 100 ms
 * -> do phan giai 60/(CPR*0.1) = 5 RPM/count (code cu: 50 RPM/count)
 */
#include "config.h"
#include <avr/io.h>
#include "mcu_compat.h"
#include <avr/interrupt.h>
#include <util/atomic.h>
#include "pins.h"
#include "encoder.h"

#define WIN 10                      /* 10 x 10 ms = 100 ms */

static volatile int16_t enc_delta = 0;
static volatile uint8_t enc_prev  = 0;
static volatile int16_t speed_rpm = 0;
static volatile uint8_t ticks     = 0;

static int16_t win_buf[WIN];
static uint8_t win_idx = 0;
static int16_t win_sum = 0;

static const int8_t enc_table[16] = {
	 0, -1, +1,  0,
	+1,  0,  0, -1,
	-1,  0,  0, +1,
	 0, +1, -1,  0
};

static inline uint8_t read_ab(void)
{
	uint8_t a = (ENC_PIN & (1 << ENC_A_BIT)) ? 1 : 0;
	uint8_t b = (ENC_PIN & (1 << ENC_B_BIT)) ? 1 : 0;
	return (uint8_t)((a << 1) | b);
}

ISR(INT0_vect)
{
	uint8_t curr = read_ab();
	enc_delta += enc_table[(enc_prev << 2) | curr];
	enc_prev = curr;
}

ISR(INT1_vect, ISR_ALIASOF(INT0_vect));

ISR(TIMER2_COMP_vect)
{
	int16_t d = enc_delta;          /* trong ISR: ngat khac dang bi cam -> an toan */
	enc_delta = 0;

	win_sum -= win_buf[win_idx];
	win_buf[win_idx] = d;
	win_sum += d;
	if (++win_idx >= WIN) win_idx = 0;

	speed_rpm = (int16_t)((int32_t)win_sum * 600L / CPR);
	if (ticks < 255) ticks++;
}

void Encoder_Init(void)
{
	ENC_DDR  &= ~((1 << ENC_A_BIT) | (1 << ENC_B_BIT));
	ENC_PORT |=  (1 << ENC_A_BIT) | (1 << ENC_B_BIT);     /* tro keo len */
	enc_prev = read_ab();

	EXT_INT_SENSE_REG |= (1 << ISC00) | (1 << ISC10);  /* ngat moi suon */
	EXT_INT_MASK_REG  |= (1 << INT0) | (1 << INT1);

	/* Timer2 CTC: 16MHz / 1024 / 156 = 100 Hz */
	TIMER2_CTC_DIV1024(); /* CTC, chia 1024 */
	OCR2  = 155;
	TIMSK_T2 |= (1 << OCIE2);
}

int16_t Encoder_GetRPM(void)
{
	int16_t v;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { v = speed_rpm; }   /* bien 16 bit: phai doc nguyen tu */
	return v;
}

uint8_t Encoder_TakeTick(void)
{
	uint8_t t;
	/* Consume one pending period; do not discard periods delayed by LCD/UART. */
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { t = (ticks != 0); if (t) ticks--; }
	return t;
}

void Encoder_ClearTicks(void)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { ticks = 0; }
}
