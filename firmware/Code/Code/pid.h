#ifndef PID_H_
#define PID_H_
#include <stdint.h>

/* PID so nguyen (khong dung float de tiet kiem flash, giu nguyen tu ban ATmega8A).
 * He so luu dang x1000: kp = 500 nghia la Kp = 0.5 */
typedef struct {
	int16_t kp, ki, kd;     /* x1000 */
	int32_t integ;          /* tich phan sum(ki*e), don vi duty x1000 x DT_DIV */
	int16_t prev_meas;
	int16_t out_max;        /* dau ra 0..out_max */
} pid_ctrl_t;

void    PID_Init(pid_ctrl_t *p, int16_t kp, int16_t ki, int16_t kd, int16_t out_max);
/* meas: gia tri do hien tai (tranh giat khau D); out0: dau ra muon giu (0 = xoa tich phan) */
void    PID_Reset(pid_ctrl_t *p, int16_t meas, int16_t out0);
/* Goi moi CTRL_DT_MS ms */
int16_t PID_Update(pid_ctrl_t *p, int16_t setpoint, int16_t meas);

#endif /* PID_H_ */
