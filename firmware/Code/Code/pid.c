/*
 * pid.c - Bo PID roi rac, so nguyen
 *   u = Kp*e + Ki*sum(e*dt) - Kd*d(meas)/dt
 *  - Dao ham tinh tren gia tri do (khong bi giat khi doi setpoint)
 *  - Chong bao hoa tich phan: ngung tich phan khi dau ra da cham gioi han
 *  - Tich phan cong don ki*e (chua chia DT_DIV) -> khong mat phan le khi Ki, e nho
 */
#include "config.h"
#include "pid.h"

#define DT_DIV (1000 / CTRL_DT_MS)   /* 1/dt = 100 */

/* Kep tich phan: rieng khau I khong vuot 0..out_max (don vi duty x1000 x DT_DIV).
 * 255*1000*100 = 2.55e7; cong them ki*e <= 10000*65535 = 6.6e8 -> khong tran int32 */
static int32_t integ_limit(const pid_ctrl_t *p)
{
	return (int32_t)p->out_max * 1000L * DT_DIV;
}

void PID_Init(pid_ctrl_t *p, int16_t kp, int16_t ki, int16_t kd, int16_t out_max)
{
	p->kp = kp; p->ki = ki; p->kd = kd;
	p->out_max = out_max;
	PID_Reset(p, 0, 0);
}

void PID_Reset(pid_ctrl_t *p, int16_t meas, int16_t out0)
{
	if (out0 < 0) out0 = 0;
	if (out0 > p->out_max) out0 = p->out_max;
	p->integ = (int32_t)out0 * 1000L * DT_DIV;   /* nap san de chuyen che do khong giat */
	p->prev_meas = meas;                         /* khau D chu ky dau = 0 */
}

int16_t PID_Update(pid_ctrl_t *p, int16_t setpoint, int16_t meas)
{
	int32_t err  = (int32_t)setpoint - meas;
	int32_t dmea = (int32_t)meas - p->prev_meas;
	p->prev_meas = meas;

	int32_t new_integ = p->integ + (int32_t)p->ki * err;
	int32_t lim = integ_limit(p);
	if (new_integ > lim) new_integ = lim;
	else if (new_integ < 0) new_integ = 0;
	int32_t out = ((int32_t)p->kp * err + new_integ / DT_DIV - (int32_t)p->kd * dmea * DT_DIV) / 1000;
	int32_t max = p->out_max;

	if (out > max) {
		out = max;
		if (err < 0) p->integ = new_integ;   /* chi cho tich phan keo ve */
	} else if (out < 0) {
		out = 0;
		if (err > 0) p->integ = new_integ;
	} else {
		p->integ = new_integ;
	}
	return (int16_t)out;
}
