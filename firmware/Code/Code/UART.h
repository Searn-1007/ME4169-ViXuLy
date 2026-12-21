#ifndef UART_H_
#define UART_H_
#include <stdint.h>

void    UART_Init(void);                 /* 9600 8N1, gui/nhan bang ngat */
void    UART_Transmit(char data);
void    UART_SendString(const char *str);
void    UART_SendInt(int16_t v);
/* Tra ve 1 khi da nhan du 1 dong lenh (ket thuc bang \r hoac \n), copy vao buf */
uint8_t UART_GetLine(char *buf, uint8_t size);

#endif /* UART_H_ */
