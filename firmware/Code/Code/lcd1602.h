#ifndef LCD1602_H_
#define LCD1602_H_

#include <avr/io.h>

/* LCD1602 qua module I2C PCF8574 (Rev 4.0).
 * LCD_GotoXY/LCD_Print chi ghi vao bo dem trong RAM (khong cham I2C);
 * LCD_Task dua dan phan khac biet ra man hinh, moi lan goi toi da
 * LCD_TASK_BYTES byte (~0,6 ms/byte) de khong chiem nhip dieu khien 10 ms.
 * Khong tim thay LCD (0x27/0x3F khong ACK) hoac loi I2C lien tiep -> moi ham thanh rong. */
void LCD_Send4Bit(uint8_t data);        /* gui ngay 1 nibble lenh (chi dung khi khoi tao) */
void LCD_SendCommand(uint8_t cmd);      /* gui ngay, bo qua bo dem */
void LCD_SendChar(char data);           /* gui ngay, bo qua bo dem */
void LCD_Init(void);
void LCD_GotoXY(uint8_t x, uint8_t y);
void LCD_Print(const char *str);
uint8_t LCD_Task(void);                 /* goi moi 10 ms; tra ve 1 neu con ky tu chua gui */
void LCD_Flush(void);                   /* gui het bo dem (chan, chi dung ngoai vong dieu khien) */

#endif /* LCD1602_H_ */
