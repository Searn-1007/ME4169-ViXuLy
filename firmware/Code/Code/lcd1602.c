/*
 * lcd1602.c - LCD1602 (HD44780, 4 bit) qua module I2C PCF8574 / PCF8574A
 * Chan module (chuan): P0 = RS, P1 = RW, P2 = EN, P3 = den nen, P4..P7 = D4..D7.
 * Dia chi: do LCD_ADDR_1 (0x27) roi LCD_ADDR_2 (0x3F) luc khoi tao.
 *
 * Ghi I2C cham hon song song nhieu (1 byte LCD = 6 byte I2C ~ 0,6 ms o 100 kHz;
 * ve lai ca 2 dong mat ~20 ms > 1 nhip dieu khien). Vi vay man hinh duoc ve qua
 * bo dem: want[] = noi dung mong muon, shown[] = noi dung dang hien tren LCD.
 * LCD_Task chi gui cac o khac nhau, toi da LCD_TASK_BYTES byte moi lan goi.
 */
#include "config.h"
#include <util/delay.h>
#include <string.h>
#include "lcd1602.h"
#include "twi.h"

#define PCF_RS      0x01
#define PCF_EN      0x04            /* P1 = RW luon = 0 (chi ghi) */
#define PCF_BL      0x08            /* den nen luon bat */

#define LCD_COLS    16
#define LCD_CELLS   32
#define POS_NONE    0xFF
#define LCD_ERR_MAX 3               /* so lan loi I2C lien tiep -> coi nhu mat LCD */

static uint8_t lcd_addr = 0;        /* 0 = khong co LCD: moi ham thanh rong */
static uint8_t lcd_err  = 0;
static char    want[LCD_CELLS];
static char    shown[LCD_CELLS];
static uint8_t cur_x = 0, cur_y = 0;    /* con tro ghi cua LCD_GotoXY/LCD_Print */
static uint8_t hw_pos = POS_NONE;       /* o ma con tro DDRAM cua LCD dang dung */
static uint8_t scan = 0;                /* o dang xet trong LCD_Task */

static uint8_t lcd_xfer(const uint8_t *b, uint8_t n)
{
	if (!lcd_addr) return 0;
	if (TWI_Write(lcd_addr, b, n)) { lcd_err = 0; return 1; }
	if (++lcd_err >= LCD_ERR_MAX) lcd_addr = 0;
	return 0;
}

/* 1 byte LCD trong 1 lan truyen I2C. Byte dau khong co EN de RS/du lieu on dinh
 * truoc suon len EN; HD44780 chot du lieu o suon xuong EN. */
static uint8_t lcd_byte(uint8_t v, uint8_t rs)
{
	uint8_t hi = (uint8_t)((v & 0xF0) | PCF_BL | rs);
	uint8_t lo = (uint8_t)((uint8_t)(v << 4) | PCF_BL | rs);
	uint8_t b[5];
	b[0] = hi; b[1] = hi | PCF_EN; b[2] = hi;
	b[3] = lo | PCF_EN; b[4] = lo;
	return lcd_xfer(b, 5);
}

void LCD_Send4Bit(uint8_t data)
{
	uint8_t d = (uint8_t)((uint8_t)(data << 4) | PCF_BL);
	uint8_t b[3];
	b[0] = d; b[1] = d | PCF_EN; b[2] = d;
	lcd_xfer(b, 3);
}

void LCD_SendCommand(uint8_t cmd)
{
	lcd_byte(cmd, 0);
	hw_pos = POS_NONE;
	if (cmd == 0x01 || cmd == 0x02) _delay_ms(2);
	if (cmd == 0x01) memset(shown, ' ', LCD_CELLS);
}

void LCD_SendChar(char data)
{
	lcd_byte((uint8_t)data, PCF_RS);
	hw_pos = POS_NONE;
}

void LCD_Init(void)
{
	memset(want,  ' ', LCD_CELLS);
	memset(shown, ' ', LCD_CELLS);
	lcd_err = 0;
	hw_pos  = POS_NONE;

	TWI_Init();
	_delay_ms(50);                          /* cho LCD len nguon */

	if      (TWI_Write(LCD_ADDR_1, 0, 0)) lcd_addr = LCD_ADDR_1;
	else if (TWI_Write(LCD_ADDR_2, 0, 0)) lcd_addr = LCD_ADDR_2;
	else { lcd_addr = 0; return; }          /* khong co LCD */

	LCD_Send4Bit(0x03);
	_delay_ms(5);
	LCD_Send4Bit(0x03);
	_delay_us(150);
	LCD_Send4Bit(0x03);
	LCD_Send4Bit(0x02);   // 4-bit mode

	LCD_SendCommand(0x28);
	LCD_SendCommand(0x0C);
	LCD_SendCommand(0x06);
	LCD_SendCommand(0x01);
}

void LCD_GotoXY(uint8_t x, uint8_t y)
{
	cur_x = x;
	cur_y = (y == 0) ? 0 : 1;
}

void LCD_Print(const char *str)
{
	while (*str && cur_x < LCD_COLS)
	{
		want[cur_y * LCD_COLS + cur_x++] = *str++;
	}
}

uint8_t LCD_Task(void)
{
	uint8_t budget = LCD_TASK_BYTES;
	uint8_t i;

	if (!lcd_addr) return 0;
	for (i = 0; i < LCD_CELLS; i++) {
		uint8_t p = scan;
		if (want[p] != shown[p]) {
			if (hw_pos != p) {              /* con tro LCD khong o day: gui lenh dat dia chi */
				uint8_t a = (p < LCD_COLS) ? p : (uint8_t)(0x40 + p - LCD_COLS);
				if (!budget) return 1;
				hw_pos = POS_NONE;
				if (!lcd_byte(0x80 | a, 0)) return lcd_addr != 0;
				hw_pos = p;
				budget--;
			}
			if (!budget) return 1;
			hw_pos = POS_NONE;
			if (!lcd_byte((uint8_t)want[p], PCF_RS)) return lcd_addr != 0;
			shown[p] = want[p];
			if ((p % LCD_COLS) != LCD_COLS - 1) hw_pos = p + 1;   /* LCD tu tang dia chi */
			budget--;
		}
		if (++scan >= LCD_CELLS) scan = 0;
	}
	return 0;
}

void LCD_Flush(void)
{
	while (LCD_Task()) { }
}
