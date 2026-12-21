#ifndef TWI_H_
#define TWI_H_
#include <stdint.h>

void    TWI_Init(void);     /* TWI cung (PC4 = SDA, PC5 = SCL), TWI_FREQ trong config.h */
/* Ghi len byte toi dia chi 7 bit addr (len = 0: chi do xem co ACK khong).
 * Tra ve 1 neu thanh cong, 0 neu NACK hoac het thoi gian cho (bus ket/khong co thiet bi).
 * Moi buoc cho toi da ~1 ms nen khong bao gio treo vong dieu khien. */
uint8_t TWI_Write(uint8_t addr, const uint8_t *data, uint8_t len);

#endif /* TWI_H_ */
