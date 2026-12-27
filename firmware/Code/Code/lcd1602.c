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
#include <avr/pgmspace.h>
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

#if LCD_ROTATE_180
/* ---------- LCD lap nguoc 180 do ----------
 * HD44780 khong co lenh xoay. O vat ly p hien o logic 31 - p; moi ky tu duoc thay
 * bang ky tu ROM trong giong no khi lat nguoc, hoac mot ky tu tu ve (CGRAM, 8 o).
 * O CGRAM cap phat dong: chi thay ky tu khong con trong want[]. Mot man hinh dung
 * qua 8 ky tu tu ve thi ky tu thua hien khoang trang. */
#define SRC(p)      (LCD_CELLS - 1 - (p))
#define CG_SLOTS    8
#define CODE_WAIT   0xFF

typedef struct { char ch; uint8_t row[7]; } glyph_t;   /* ve theo chieu xuoi */
static const glyph_t glyphs[] PROGMEM = {
	{ '2', { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F } },
	{ '3', { 0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E } },
	{ '4', { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 } },
	{ '7', { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 } },
	{ 'C', { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E } },
	{ 'D', { 0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C } },
	{ 'E', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F } },
	{ 'G', { 0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F } },
	{ 'L', { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F } },
	{ 'R', { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 } },
	{ 'T', { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 } },
	{ 'U', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
};
#define GLYPH_COUNT (sizeof(glyphs) / sizeof(glyphs[0]))

/* Cap "ky tu can hien", "ky tu ROM lat nguoc trong giong no" */
static const char rom_pairs[] PROGMEM = "1I5S6996MWWMPd<>><";

static char    slot_ch[CG_SLOTS];       /* ky tu dang nam trong tung o CGRAM, 0 = trong */
static uint8_t ld_glyph = 0;            /* dang nap CGRAM: chi so glyph + 1, 0 = khong nap */
static uint8_t ld_slot  = 0;
static uint8_t ld_step  = 0;            /* 0 = gui dia chi CGRAM, 1..8 = hang 0..7 */

/* Gui tiep phan con lai cua ky tu dang nap, trong gioi han budget */
static void cg_load(uint8_t *budget)
{
	while (ld_glyph && *budget) {
		uint8_t ok;
		(*budget)--;
		hw_pos = POS_NONE;
		if (ld_step == 0) {
			ok = lcd_byte((uint8_t)(0x40 | (ld_slot << 3)), 0);
		} else {
			uint8_t v = 0, i;
			if (ld_step < 8) {              /* hang 7 de trong; lat ca hang lan cot */
				uint8_t r = pgm_read_byte(&glyphs[ld_glyph - 1].row[7 - ld_step]);
				for (i = 0; i < 5; i++) { v = (uint8_t)((v << 1) | (r & 1)); r >>= 1; }
			}
			ok = lcd_byte(v, PCF_RS);
		}
		if (!ok) { ld_step = 0; return; }   /* loi I2C: nap lai ky tu nay tu dau */
		if (++ld_step > 8) {
			slot_ch[ld_slot] = (char)pgm_read_byte(&glyphs[ld_glyph - 1].ch);
			ld_glyph = 0;
			ld_step  = 0;
		}
	}
}

/* Ma gui ra LCD cho ky tu c; CODE_WAIT = ky tu tu ve chua nap xong */
static uint8_t rot_code(char c, uint8_t *budget)
{
	uint8_t i, g, s, best = CG_SLOTS;

	for (i = 0; i < sizeof(rom_pairs) - 1; i += 2)
		if ((char)pgm_read_byte(&rom_pairs[i]) == c) return pgm_read_byte(&rom_pairs[i + 1]);
	for (g = 0; g < GLYPH_COUNT; g++)
		if ((char)pgm_read_byte(&glyphs[g].ch) == c) break;
	if (g == GLYPH_COUNT) return (uint8_t)c;            /* ky tu doi xung */
	for (s = 0; s < CG_SLOTS; s++)
		if (slot_ch[s] == c) return s;

	/* Chon o: o trong, roi chu cai khong dung, cuoi cung moi toi chu so khong dung */
	for (s = 0; s < CG_SLOTS; s++) {
		if (slot_ch[s] == 0) { best = s; break; }
		if (memchr(want, slot_ch[s], LCD_CELLS)) continue;
		if (best == CG_SLOTS || slot_ch[s] > '9') best = s;
	}
	if (best == CG_SLOTS) return ' ';
	if (slot_ch[best])                                  /* o man hinh con dung ky tu cu: ve lai */
		for (i = 0; i < LCD_CELLS; i++)
			if (shown[i] == slot_ch[best]) shown[i] = 0;
	slot_ch[best] = 0;
	ld_slot  = best;
	ld_step  = 0;
	ld_glyph = g + 1;
	cg_load(budget);
	return ld_glyph ? CODE_WAIT : best;
}
#else
#define SRC(p)      (p)
#endif

void LCD_Init(void)
{
	memset(want,  ' ', LCD_CELLS);
	memset(shown, ' ', LCD_CELLS);
	lcd_err = 0;
	hw_pos  = POS_NONE;
#if LCD_ROTATE_180
	memset(slot_ch, 0, CG_SLOTS);
	ld_glyph = 0;
#endif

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
#if LCD_ROTATE_180
	cg_load(&budget);
	if (ld_glyph) return lcd_addr != 0;
#endif
	for (i = 0; i < LCD_CELLS; i++) {
		uint8_t p = scan;
		char    c = want[SRC(p)];
		if (c != shown[p]) {
			uint8_t code = (uint8_t)c;
#if LCD_ROTATE_180
			code = rot_code(c, &budget);
			if (code == CODE_WAIT) return lcd_addr != 0;
#endif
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
			if (!lcd_byte(code, PCF_RS)) return lcd_addr != 0;
			shown[p] = c;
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
