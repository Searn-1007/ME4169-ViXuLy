#ifndef ENCODER_H_
#define ENCODER_H_
#include <stdint.h>

void    Encoder_Init(void);     /* INT0/INT1 + Timer2 10 ms */
int16_t Encoder_GetRPM(void);   /* toc do co dau (+ thuan, - nghich), doc an toan */
uint8_t Encoder_TakeTick(void); /* lay mot nhip cho xu ly, giu lai cac nhip con lai */
void Encoder_ClearTicks(void); /* bo cac nhip trong man hinh chao */

#endif /* ENCODER_H_ */
