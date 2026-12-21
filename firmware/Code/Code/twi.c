/*
 * twi.c - I2C master (TWI cung cua ATmega8A), chi ghi, co gioi han thoi gian cho
 * PC4 = SDA, PC5 = SCL: co dinh theo ngoai vi, tro keo len 4,7k nam tren mach.
 * Dung kieu hoi vong (khong ngat): 1 byte o 100 kHz mat ~90 us.
 */
#include "config.h"
#include <avr/io.h>
#include <util/delay.h>
#include <util/twi.h>
#include "twi.h"

#define TWI_WAIT_LOOPS  250         /* x 4 us = ~1 ms cho moi buoc */

static uint8_t twi_wait(void)       /* cho TWINT; 0 = het thoi gian */
{
	uint8_t n = TWI_WAIT_LOOPS;
	while (!(TWCR & (1 << TWINT))) {
		if (--n == 0) return 0;
		_delay_us(4);
	}
	return 1;
}

static void twi_stop(void)
{
	uint8_t n = TWI_WAIT_LOOPS;
	TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
	while (TWCR & (1 << TWSTO)) {
		if (--n == 0) { TWCR = 0; return; }   /* bus ket: tha SDA/SCL */
		_delay_us(4);
	}
}

void TWI_Init(void)
{
	TWSR = 0;                                           /* chia truoc = 1 */
	TWBR = (uint8_t)(((F_CPU / TWI_FREQ) - 16) / 2);    /* 100 kHz @16 MHz -> 72 */
	TWCR = (1 << TWEN);
}

uint8_t TWI_Write(uint8_t addr, const uint8_t *data, uint8_t len)
{
	TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
	if (!twi_wait()) { TWCR = 0; return 0; }            /* khong phat duoc START: huy */
	if (TW_STATUS != TW_START && TW_STATUS != TW_REP_START) { twi_stop(); return 0; }

	TWDR = (uint8_t)(addr << 1);                        /* SLA+W */
	TWCR = (1 << TWINT) | (1 << TWEN);
	if (!twi_wait()) { TWCR = 0; return 0; }
	if (TW_STATUS != TW_MT_SLA_ACK) { twi_stop(); return 0; }

	while (len--) {
		TWDR = *data++;
		TWCR = (1 << TWINT) | (1 << TWEN);
		if (!twi_wait()) { TWCR = 0; return 0; }
		if (TW_STATUS != TW_MT_DATA_ACK) { twi_stop(); return 0; }
	}
	twi_stop();
	return 1;
}
