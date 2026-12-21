#ifndef MOTOR_H_
#define MOTOR_H_
#include <stdint.h>

void Motor_Init(void);
/* duty: -255..255. Duong = quay thuan (AIN1 = 1), am = quay nghich (AIN2 = 1), 0 = tat han.
 * PWM luon ra OC1A/PB1 -> PWMA cua TB6612FNG; chan chieu quay xem pins.h */
void Motor_Set(int16_t duty);

#endif /* MOTOR_H_ */
