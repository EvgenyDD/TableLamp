#include "pwr.h"
#include "driver/ledc.h"
#include <math.h>

#define SPEED 2.0f
#define GAMMA 1.5f

#define MAX_LVL 1000

#define MAX_TMR 4095
#define MIN_TMR_UP 215
#define MIN_TMR_DOWN 10

static uint32_t pwr_lvl = 0;
static float tmr_val = 0, real_tmr_val = 0, tmr_val_target = 0;

float map(float x, float in_min, float in_max, float out_min, float out_max)
{
	if(x < in_min) x = in_min;
	if(x > in_max) x = in_max;
	return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

void pwr_init(void)
{
	ledc_timer_config_t ledc_timer = {
		.speed_mode = LEDC_LOW_SPEED_MODE,
		.duty_resolution = LEDC_TIMER_12_BIT,
		.timer_num = LEDC_TIMER_0,
		.freq_hz = 15000,
		.clk_cfg = LEDC_AUTO_CLK};
	ESP_ERROR_CHECK(ledc_timer_config(&ledc_timer));

	ledc_channel_config_t ledc_channel = {
		.speed_mode = LEDC_LOW_SPEED_MODE,
		.channel = LEDC_CHANNEL_0,
		.timer_sel = LEDC_TIMER_0,
		.intr_type = LEDC_INTR_DISABLE,
		.gpio_num = 13,
		.duty = 0,
		.hpoint = 0};
	ESP_ERROR_CHECK(ledc_channel_config(&ledc_channel));
}

void pwr_poll(uint32_t diff_ms)
{
	if(diff_ms)
	{
		if(tmr_val != tmr_val_target)
		{
			if(tmr_val > tmr_val_target)
			{
				tmr_val -= SPEED * (float)diff_ms;
				if(tmr_val < tmr_val_target) tmr_val = tmr_val_target;
			}
			else
			{
				tmr_val += SPEED * (float)diff_ms;
				if(tmr_val > tmr_val_target) tmr_val = tmr_val_target;
			}
			real_tmr_val = (uint32_t)(map(powf(tmr_val / 4095.0f, GAMMA), 0, 1.0f, MIN_TMR_DOWN + 1, MAX_TMR));
			ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, real_tmr_val);
			ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
		}
	}
}

void pwr_set_lvl(uint32_t lvl)
{
	pwr_lvl = lvl;
	if(pwr_lvl > MAX_LVL) pwr_lvl = MAX_LVL;
	tmr_val_target = map(pwr_lvl, 0, MAX_LVL, MIN_TMR_DOWN, MAX_TMR);
}

uint32_t pwr_get_lvl(void) { return pwr_lvl; }
uint32_t pwr_get_permille(void) { return map(tmr_val, MIN_TMR_DOWN, MAX_TMR, 0, MAX_LVL); }
float pwr_get_wt(void) { return real_tmr_val * 0.007554576498f + 0.5560249396f; }
