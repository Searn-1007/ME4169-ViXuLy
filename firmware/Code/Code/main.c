/*
 * main.c - Dieu khien toc do dong co DC co encoder (ME4169 - Vi xu ly)
 * Nhom: Nguyen Ha Son - 20236307, Nguyen Phuc Trung - 20236341
 * Chip: ATmega8A-AU @16 MHz (mach Rev 4.0)
 *
 * Phan cung (bang chan day du: pins.h, khop KiCad_ME4169/REV4_SPEC.md):
 *   PB1/OC1A           : PWM -> TB6612FNG PWMA
 *   PD7, PB0, PD4      : TB6612FNG AIN1, AIN2, STBY
 *   PD2/INT0, PD3/INT1 : encoder A, B
 *   PC0..PC3           : 4 nut START, STOP, THUAN, NGHICH (xuong GND, quet trong ngat Timer0 ~16 ms)
 *   ADC7               : bien tro dat toc do / duty
 *   PC4/SDA, PC5/SCL   : LCD1602 qua module I2C PCF8574
 *   PD5                : coi bao (transistor S8050 + buzzer 5V)
 *   PD0/PD1            : UART 9600
 *
 * Che do:
 *   OL (vong ho): bien tro -> duty PWM truc tiep
 *   CL (vong kin): bien tro -> toc do dat 0..RPM_MAX, PID tinh duty
 *   Doi che do: nhan STOP khi dong co dang dung, hoac lenh UART M0/M1
 *   Bao ve encoder (CL): duty lon ma khong quay dung chieu -> dung, bao "ERR ENC"
 *
 * Lenh UART (ket thuc bang Enter):
 *   START  STOP  F  R  M0  M1  SP <rpm>  POT  KP <n>  KI <n>  KD <n>  ?
 *   (KP/KI/KD nhap dang x1000, vd "KP 500" -> Kp = 0.5)
 * Du lieu gui ve moi 100 ms khi dang chay:  sp,rpm,duty   (de ve do thi)
 */
#include "config.h"
#include <avr/io.h>
#include "mcu_compat.h"
#include <avr/interrupt.h>
#include <util/delay.h>
#include <util/atomic.h>
#include <stdlib.h>
#include <string.h>
#include "pins.h"
#include "lcd1602.h"
#include "UART.h"
#include "motor.h"
#include "encoder.h"
#include "pid.h"

typedef enum { ST_STOP, ST_RUN, ST_REVERSING } run_state_t;
typedef enum { MODE_OPEN, MODE_CLOSED } ctrl_mode_t;
typedef enum { KEY_NONE, KEY_START, KEY_STOP, KEY_REV, KEY_FWD } key_id_t;

static run_state_t state = ST_STOP;
static ctrl_mode_t mode  = MODE_CLOSED;
static int8_t      dir   = +1;          /* +1 thuan, -1 nghich */
static int8_t      requested_dir = +1;
static uint8_t     sp_from_uart = 0;
static int16_t     sp_uart  = 0;
static int16_t     sp_ramp  = 0;        /* toc do dat sau bo loc doc */
static int16_t     duty_out = 0;
static pid_ctrl_t  pid;
static uint8_t     beep_ticks = 0;     /* thoi gian keu con lai, don vi 10 ms */
static uint8_t     enc_fault = 0;      /* 1 = da dung do loi encoder, xoa khi START */
static uint8_t     enc_fault_ticks = 0;

/* ---------------- ADC ---------------- */
static void ADC_Init(void)
{
	/* ADC7 la chan chi analog: khong co DDR/PORT/DIDR de cau hinh */
	ADMUX  = (1 << REFS0);                                     /* AVcc */
	ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
}

static uint16_t ADC_Read(uint8_t ch)
{
	ADMUX = (ADMUX & 0xF0) | (ch & 0x0F);
	ADCSRA |= (1 << ADSC);
	while (ADCSRA & (1 << ADSC));
	return ADC;
}

/* ---------------- Coi bao (BUZZER -> R13 -> S8050 -> buzzer) ---------------- */
static void Beep(uint8_t ticks10ms)
{
	beep_ticks = ticks10ms;
	BUZZER_PORT |= (1 << BUZZER_BIT);
}

static void Beep_Tick(void)                /* goi moi 10 ms */
{
	if (beep_ticks && --beep_ticks == 0) BUZZER_PORT &= ~(1 << BUZZER_BIT);
}

/* ---------------- Nut bam ----------------
 * Rev 4.0: moi nut 1 chan (pins.h), nut noi xuong GND, keo len noi + tu 100 nF.
 * ATmega8A khong co ngat pin-change va INT0/INT1 da danh cho encoder, nen
 * ngat tran Timer0 (16 MHz/1024/256 = 61 Hz, ~16 ms) lay mau 4 chan va chot
 * suon xuong vao btn_events; lay mau cach nhau 16 ms cung la chong doi.
 * Vong chinh (moi 10 ms)
 * moi quyet dinh: nhan 1 lan nhan khi co suon xuong da chot VA chan van dang
 * o muc 0; sau do bo qua moi suon cho toi khi nut da nha du BTN_REARM_MS
 * (chong doi luc nhan lan luc nha). Xung nhieu ngan hon 1 nhip bi loai. */
#define BTN_REARM_TICKS  (BTN_REARM_MS / CTRL_DT_MS)

static volatile uint8_t btn_events = 0;        /* bit = 1: nut do vua co suon xuong */
static volatile uint8_t btn_prev   = BTN_MASK;

ISR(TIMER0_OVF_vect)
{
	uint8_t now = BTN_PIN & BTN_MASK;
	btn_events |= btn_prev & (uint8_t)~now;
	btn_prev = now;
}

static void Key_Init(void)
{
	BTN_DDR  &= ~BTN_MASK;
	BTN_PORT |=  BTN_MASK;                 /* keo len noi */
	btn_prev  =  BTN_PIN & BTN_MASK;
	TCCR0  = (1 << CS02) | (1 << CS00);   /* Timer0 chia 1024, tran moi 16,4 ms */
	TIMSK_T0 |= (1 << TOIE0);
}

static key_id_t Key_Poll(void)            /* goi moi 10 ms, tra ve su kien nhan */
{
	/* Thu tu uu tien neu nhieu nut cung nhip: STOP truoc */
	static const uint8_t  mask[4] = { 1 << BTN_STOP_BIT, 1 << BTN_START_BIT,
	                                  1 << BTN_FWD_BIT,  1 << BTN_REV_BIT };
	static const key_id_t id[4]   = { KEY_STOP, KEY_START, KEY_FWD, KEY_REV };
	static uint8_t down[4];                /* 1 = lan nhan nay da duoc xu ly */
	static uint8_t rearm[4];               /* so nhip con phai nha truoc khi nhan lai */
	key_id_t key = KEY_NONE;
	uint8_t ev, pins, i;

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { ev = btn_events; btn_events = 0; }
	pins = BTN_PIN;

	for (i = 0; i < 4; i++) {
		if (!(pins & mask[i])) {           /* dang nhan */
			if (!down[i] && (ev & mask[i])) {
				down[i] = 1;
				if (key == KEY_NONE) key = id[i];
			}
			rearm[i] = BTN_REARM_TICKS;
		} else if (rearm[i]) {
			rearm[i]--;
		} else {
			down[i] = 0;
		}
	}
	return key;
}

/* ---------------- Xu ly lenh ---------------- */
static void Cmd_Start(void)
{
	if (state == ST_STOP) {
		PID_Reset(&pid, Encoder_GetRPM() * dir, 0);
		sp_ramp = 0;
		enc_fault = 0;
		enc_fault_ticks = 0;
		state = ST_RUN;
	}
}

static void Cmd_Stop(void)
{
	state = ST_STOP;
	duty_out = 0;
	Motor_Set(0);                          /* tat PWM ngay lap tuc */
}

static void Cmd_Dir(int8_t d)
{
	requested_dir = d;
	if (state == ST_STOP) dir = d;
	else if (state == ST_RUN && d != dir) state = ST_REVERSING;
}

static void Cmd_Closed(void)               /* M1: chuyen sang vong kin khong giat */
{
	if (mode == MODE_CLOSED) return;
	mode = MODE_CLOSED;
	enc_fault_ticks = 0;
	int16_t meas = Encoder_GetRPM() * dir;
	if (state == ST_RUN) {
		sp_ramp = meas < 0 ? 0 : (meas > RPM_MAX ? RPM_MAX : meas);   /* SP doc tu toc do hien tai */
		PID_Reset(&pid, meas, duty_out * dir);                         /* tich phan = duty hien tai */
	} else {
		PID_Reset(&pid, meas, 0);
	}
}

static void Print_Status(void)
{
	UART_SendString(mode == MODE_OPEN ? "MODE OL" : "MODE CL");
	UART_SendString(dir > 0 ? " FWD" : " REV");
	UART_SendString(state == ST_STOP ? " STOP" : " RUN");
	UART_SendString(" KP="); UART_SendInt(pid.kp);
	UART_SendString(" KI="); UART_SendInt(pid.ki);
	UART_SendString(" KD="); UART_SendInt(pid.kd);
	UART_SendString(" (x1000)\r\n");
}

static void Handle_Line(char *ln)
{
	char *arg = strchr(ln, ' ');
	if (arg) *arg++ = 0;
	int16_t value = 0;
	if (!strcmp(ln, "SP") || !strcmp(ln, "KP") || !strcmp(ln, "KI") || !strcmp(ln, "KD")) {
		char *end;
		long v = arg ? strtol(arg, &end, 10) : -1;
		int16_t limit = !strcmp(ln, "SP") ? RPM_MAX : (!strcmp(ln, "KD") ? 100 : 10000);
		if (!arg || end == arg || *end || v < 0 || v > limit) {
			UART_SendString("ERR RANGE\r\n");
			return;
		}
		value = (int16_t)v;
	}

	if      (!strcmp(ln, "START")) Cmd_Start();
	else if (!strcmp(ln, "STOP"))  Cmd_Stop();
	else if (!strcmp(ln, "F"))     Cmd_Dir(+1);
	else if (!strcmp(ln, "R"))     Cmd_Dir(-1);
	else if (!strcmp(ln, "M0"))    mode = MODE_OPEN;
	else if (!strcmp(ln, "M1"))    Cmd_Closed();
	else if (!strcmp(ln, "POT"))   sp_from_uart = 0;
	else if (!strcmp(ln, "SP") && arg) {
		sp_uart = value;
		sp_from_uart = 1;
	}
	else if (!strcmp(ln, "KP") && arg) pid.kp = value;
	else if (!strcmp(ln, "KI") && arg) pid.ki = value;
	else if (!strcmp(ln, "KD") && arg) pid.kd = value;
	else if (!strcmp(ln, "?")) { Print_Status(); return; }
	else { UART_SendString("ERR\r\n"); return; }
	UART_SendString("OK\r\n");
}

/* ---------------- LCD ---------------- */
static void put_num(char *line, uint8_t pos, int16_t v, uint8_t width)
{
	char s[7];
	itoa(v, s, 10);
	uint8_t n = strlen(s);
	if (n > width) n = width;
	memcpy(line + pos + width - n, s, n);
}

static void LCD_Update(int16_t rpm)
{
	char l0[17], l1[17];
	memset(l0, ' ', 16); l0[16] = 0;
	memset(l1, ' ', 16); l1[16] = 0;

	memcpy(l0, mode == MODE_OPEN ? "OL" : "CL", 2);
#if LCD_ROTATE_180
	memcpy(l0 + 3, dir > 0 ? ">>" : "<<", 2);  /* LCD chi co 8 o ky tu tu ve: dung mui ten cho du cho */
#else
	memcpy(l0 + 3, dir > 0 ? "FWD" : "REV", 3);
#endif
	if (enc_fault) {
		memcpy(l0 + 8, "ERR ENC", 7);
	} else if (mode == MODE_CLOSED) {
		memcpy(l0 + 8, "SP:", 3);
		put_num(l0, 11, sp_ramp, 5);
	} else {
		memcpy(l0 + 8, "D%:", 3);
		put_num(l0, 11, (int16_t)((int32_t)abs(duty_out) * 100 / 255), 5);
	}

	memcpy(l1, "RPM:", 4);
#if LCD_ROTATE_180
	if (!enc_fault)                        /* ERR ENC can them o ky tu tu ve: an so RPM */
#endif
	put_num(l1, 4, rpm, 6);
	memcpy(l1 + 12, state == ST_STOP ? "STOP" : (state == ST_RUN ? " RUN" : " <> "), 4);

	LCD_GotoXY(0, 0); LCD_Print(l0);
	LCD_GotoXY(0, 1); LCD_Print(l1);
}

/* ---------------- Vong dieu khien 10 ms ---------------- */
static int16_t step_toward(int16_t cur, int16_t target, int16_t step)
{
	if (cur < target) return (target - cur > step) ? cur + step : target;
	if (cur > target) return (cur - target > step) ? cur - step : target;
	return cur;
}

/* Goi moi 10 ms trong vong kin: duty lon ma khong quay dung chieu qua ENC_FAULT_MS -> dung */
static void Enc_Check(int16_t rpm)
{
	if (abs(duty_out) >= ENC_FAULT_DUTY && rpm * dir < ENC_FAULT_RPM) {
		if (++enc_fault_ticks >= ENC_FAULT_MS / CTRL_DT_MS) {
			Cmd_Stop();
			enc_fault = 1;
			UART_SendString("ERR ENC\r\n");
			Beep(100);                          /* bip dai 1 s bao loi */
		}
	} else {
		enc_fault_ticks = 0;
	}
}

static void Control_Step(int16_t rpm, uint16_t pot)
{
	switch (state) {
	case ST_STOP:
		duty_out = 0;
		break;

	case ST_REVERSING:
		duty_out = step_toward(duty_out, 0, DUTY_SLEW);
		if (duty_out == 0 && abs(rpm) < 10) {   /* da dung han -> dao chieu */
			dir = requested_dir;
			PID_Reset(&pid, rpm * dir, 0);
			sp_ramp = 0;
			state = ST_RUN;
		}
		break;

	case ST_RUN:
		if (mode == MODE_OPEN) {
			int16_t target = dir * (int16_t)(pot >> 2);
			duty_out = step_toward(duty_out, target, DUTY_SLEW);
		} else {
			int16_t sp = sp_from_uart ? sp_uart : (int16_t)((int32_t)pot * RPM_MAX / 1023);
			sp_ramp = step_toward(sp_ramp, sp, RPM_MAX / 100 + 1);   /* ~1 s tu 0 len max */
			duty_out = dir * PID_Update(&pid, sp_ramp, rpm * dir);
			Enc_Check(rpm);
		}
		break;
	}
	Motor_Set(duty_out);
}

int main(void)
{
	ADC_Init();
	BUZZER_PORT &= ~(1 << BUZZER_BIT);    /* coi bao: tat */
	BUZZER_DDR  |=  (1 << BUZZER_BIT);
	Motor_Init();                          /* dua driver ve trang thai an toan truoc khi cho LCD */
	LCD_Init();
	UART_Init();
	Key_Init();
	Encoder_Init();
	PID_Init(&pid, PID_KP, PID_KI, PID_KD, 255);
	sei();

	/* Man hinh chao: ho ten + MSSV (de bai yeu cau video co ten + MSSV) */
#if LCD_ROTATE_180
	LCD_GotoXY(0, 0); LCD_Print("H SON   20236307");
	LCD_GotoXY(0, 1); LCD_Print("P TRUNG 20236341");
#else
	LCD_GotoXY(0, 0); LCD_Print("H.SON   20236307");
	LCD_GotoXY(0, 1); LCD_Print("P.TRUNG 20236341");
#endif
	LCD_Flush();                           /* ngoai vong dieu khien: gui het 1 lan */
	UART_SendString("ME4169 DC MOTOR SPEED CONTROL\r\n");
	UART_SendString("Nguyen Ha Son 20236307 - Nguyen Phuc Trung 20236341\r\n");
	_delay_ms(2000);
	Print_Status();
	Beep(10);                              /* bip 100 ms khi vao chay */

	char line[24];
	uint16_t pot = ADC_Read(POT_ADC_CH);
	uint8_t  n10 = 0;
	Encoder_ClearTicks();                 /* khong xu ly bu 2 s man hinh chao */

	while (1)
	{
		if (UART_GetLine(line, sizeof(line))) Handle_Line(line);

		if (!Encoder_TakeTick()) continue;     /* phan duoi chay 1 lan moi 10 ms */

		pot = (uint16_t)((int16_t)pot + ((int16_t)ADC_Read(POT_ADC_CH) - (int16_t)pot) / 4);   /* loc bien tro */

		Beep_Tick();
		key_id_t key = Key_Poll();
		if (key != KEY_NONE) Beep(5);          /* bip 50 ms moi lan nhan nut */
		switch (key) {
		case KEY_START: Cmd_Start(); break;
		case KEY_STOP:
			if (state == ST_STOP) {             /* dang dung ma nhan STOP -> doi che do */
				mode = (mode == MODE_OPEN) ? MODE_CLOSED : MODE_OPEN;
				Beep(30);                       /* bip dai 300 ms bao doi che do */
			}
			Cmd_Stop();
			break;
		case KEY_FWD:   Cmd_Dir(+1); break;
		case KEY_REV:   Cmd_Dir(-1); break;
		default: break;
		}

		int16_t rpm = Encoder_GetRPM();
		Control_Step(rpm, pot);

		if (++n10 >= 20) n10 = 0;
		if (n10 % 10 == 0) {                   /* 100 ms */
			if (state != ST_STOP) {
				UART_SendInt(mode == MODE_CLOSED ? sp_ramp : 0); UART_Transmit(',');
				UART_SendInt(rpm);                               UART_Transmit(',');
				UART_SendInt(duty_out);                          UART_SendString("\r\n");
			}
		}
		if (n10 == 5) LCD_Update(rpm);         /* 200 ms: chi ghi vao bo dem */
		LCD_Task();                            /* sau khi da dieu khien xong: gui toi da LCD_TASK_BYTES byte */
	}
}
