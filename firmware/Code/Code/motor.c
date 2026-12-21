/*
 * motor.c - Dieu khien driver TB6612FNG (kenh A) bang PWM Timer1
 * PB1 (OC1A) -> MCU_PWM -> PWMA; chieu quay: AIN1/AIN2; STBY: cho phep driver.
 * Chan AIN1/AIN2/STBY lay tu pins.h (PB1 co dinh vi la OC1A).
 *   AIN1=1, AIN2=0: quay thuan;  AIN1=0, AIN2=1: quay nghich;
 *   AIN1=AIN2=0, PWM=1: tat cau H (tha troi);  STBY=0: tat driver.
 * Fast PWM 8 bit, f = 16MHz/8/256 = 7.8 kHz. Rev 3.6 phai ha xuong 977 Hz vi
 * opto PC817 dong/ngat cham; Rev 4.0 noi thang vao TB6612 (cho phep toi 100 kHz)
 * nen quay lai 7.8 kHz de dong motor phang hon. Khong co phan nao khac cua
 * firmware phu thuoc tan so PWM (nhip 10 ms lay tu Timer2).
 */
#include <avr/io.h>
#include "pins.h"
#include "motor.h"

void Motor_Init(void)
{
	/* Trang thai an toan truoc: STBY = 0 (driver tat), AIN1 = AIN2 = 0, PWM = 0 */
	STBY_PORT &= ~(1 << STBY_BIT);
	AIN1_PORT &= ~(1 << AIN1_BIT);
	AIN2_PORT &= ~(1 << AIN2_BIT);
	PWM_PORT  &= ~(1 << PWM_BIT);
	STBY_DDR  |= (1 << STBY_BIT);
	AIN1_DDR  |= (1 << AIN1_BIT);
	AIN2_DDR  |= (1 << AIN2_BIT);
	PWM_DDR   |= (1 << PWM_BIT);

	TCCR1A = (1 << WGM10);                 /* Fast PWM 8 bit, chua noi chan ra */
	TCCR1B = (1 << WGM12) | (1 << CS11);   /* chia 8 */
	OCR1A = 0;

	STBY_PORT |= (1 << STBY_BIT);          /* khoi tao xong: cho phep driver */
}

void Motor_Set(int16_t duty)
{
	if (duty > 255)  duty = 255;
	if (duty < -255) duty = -255;

	if (duty > 0) {
		AIN2_PORT &= ~(1 << AIN2_BIT);     /* ha chan kia truoc: khong luc nao AIN1 = AIN2 = 1 */
		OCR1A = (uint8_t)duty;
		TCCR1A |= (1 << COM1A1);           /* PWM nhan lai chan PB1 truoc khi bat chieu */
		AIN1_PORT |=  (1 << AIN1_BIT);
	} else if (duty < 0) {
		AIN1_PORT &= ~(1 << AIN1_BIT);
		OCR1A = (uint8_t)(-duty);
		TCCR1A |= (1 << COM1A1);
		AIN2_PORT |=  (1 << AIN2_BIT);
	} else {
		/* Tat cau H dung hang "Stop" trong bang chan ly TB6612: AIN1 = AIN2 = 0, PWM = 1
		 * (ngo ra tro khang cao). Ha AIN truoc, roi ngat PWM khoi chan va giu PB1 = 1
		 * (Fast PWM voi OCR=0 van con xung kim nen khong de Timer1 lai chan). */
		AIN1_PORT &= ~(1 << AIN1_BIT);
		AIN2_PORT &= ~(1 << AIN2_BIT);
		PWM_PORT  |=  (1 << PWM_BIT);
		TCCR1A &= ~(1 << COM1A1);
		OCR1A = 0;
	}
}
