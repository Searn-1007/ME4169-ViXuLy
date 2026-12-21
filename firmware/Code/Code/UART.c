/*
 * UART.c - UART 9600 baud, 8N1 (USART cua ATmega8A, PD0 = RXD, PD1 = TXD: co dinh)
 * Gui: bo dem vong 64 byte + ngat UDRE -> khong lam treo vong dieu khien
 * Nhan: ngat RXC, gom thanh tung dong lenh
 */
#include "config.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdlib.h>
#include "UART.h"

#define BAUD      9600UL
#define UBRR_VAL  ((F_CPU / (16UL * BAUD)) - 1)   /* = 103 @16MHz */

#define TX_SIZE   64                              /* luy thua cua 2 */
#define RX_SIZE   24

static volatile char    tx_buf[TX_SIZE];
static volatile uint8_t tx_head = 0, tx_tail = 0;

static volatile char    rx_line[RX_SIZE];
static volatile uint8_t rx_len = 0;
static volatile uint8_t rx_ready = 0;

void UART_Init(void)
{
	UBRRH = (uint8_t)(UBRR_VAL >> 8);
	UBRRL = (uint8_t)UBRR_VAL;
	UCSRA = 0;                                      /* U2X = 0: chia 16 */
	UCSRB = (1 << RXEN) | (1 << TXEN) | (1 << RXCIE);
	UCSRC = (1 << URSEL) | (1 << UCSZ1) | (1 << UCSZ0); /* 8N1; URSEL = 1 de ghi UCSRC (UCSRC dung chung dia chi UBRRH) */
}

void UART_Transmit(char data)
{
	uint8_t next = (tx_head + 1) & (TX_SIZE - 1);
	while (next == tx_tail);            /* dem day: cho ngat gui bot */
	tx_buf[tx_head] = data;
	tx_head = next;
	UCSRB |= (1 << UDRIE);
}

void UART_SendString(const char *str)
{
	while (*str) UART_Transmit(*str++);
}

void UART_SendInt(int16_t v)
{
	char s[7];
	itoa(v, s, 10);
	UART_SendString(s);
}

ISR(USART_UDRE_vect)
{
	if (tx_head == tx_tail) {
		UCSRB &= ~(1 << UDRIE);
	} else {
		UDR = tx_buf[tx_tail];
		tx_tail = (tx_tail + 1) & (TX_SIZE - 1);
	}
}

ISR(USART_RXC_vect)
{
	char c = UDR;
	if (rx_ready) return;               /* dong truoc chua xu ly xong */
	if (c == '\r' || c == '\n') {
		if (rx_len > 0) { rx_line[rx_len] = 0; rx_ready = 1; }
	} else if (rx_len < RX_SIZE - 1) {
		if (c >= 'a' && c <= 'z') c -= 32;   /* doi sang chu hoa */
		rx_line[rx_len++] = c;
	}
}

uint8_t UART_GetLine(char *buf, uint8_t size)
{
	if (!rx_ready) return 0;
	uint8_t i;
	for (i = 0; i < size - 1 && rx_line[i]; i++) buf[i] = rx_line[i];
	buf[i] = 0;
	rx_len = 0;
	rx_ready = 0;
	return 1;
}
