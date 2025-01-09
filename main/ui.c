#include "ui.h"
#include "display.h"
#include "driver/gpio.h"
#include "driver/touch_pad.h"
#include "pwr.h"
#include <math.h>

#define BR_HI DIG_PWM_QUANT
#define BR_LO 25
#define TRANS_MS 200
#define SPEED 0.005f

#define TP_CNT 3
#define TP_THRS 1000

extern bool is_updating;

uint16_t tp_last_sns[TP_CNT] = {0};
debounce_t btn, btn_tp[TP_CNT];

enum
{
	SCRN_PERC = 0,
	SCRN_PWR,
	SCRN_CNT
};
static const uint32_t time_screen[SCRN_CNT] = {
	4000, // SCRN_PERC
	2000, // SCRN_PWR
};
static uint32_t scrn_timer = 0, curr_screen = SCRN_PERC, curr_br = BR_HI;
static float max_br = BR_HI, max_br_target = BR_HI;
static uint32_t nopress_tmr = 0;

static const uint8_t tp_ch[TP_CNT] = {TOUCH_PAD_NUM3, TOUCH_PAD_NUM2, TOUCH_PAD_NUM0};

static const uint32_t ptrn[] = {D_DIG_0, D_DIG_1, D_DIG_2, D_DIG_3, D_DIG_4, D_DIG_5, D_DIG_6, D_DIG_7, D_DIG_8, D_DIG_9};

void ui_init(void)
{
	ESP_ERROR_CHECK(touch_pad_init());
	touch_pad_set_voltage(TOUCH_HVOLT_2V7, TOUCH_LVOLT_0V5, TOUCH_HVOLT_ATTEN_1V);
	touch_pad_config(TOUCH_PAD_NUM3, 0);
	touch_pad_config(TOUCH_PAD_NUM2, 0);
	touch_pad_config(TOUCH_PAD_NUM0, 0);

	ESP_ERROR_CHECK(gpio_reset_pin(35)); // phy button
	ESP_ERROR_CHECK(gpio_set_direction(35, GPIO_MODE_INPUT));

	display_init();
	display_set_level_mask(0xFFFFFFFF, 0, BR_HI);

	debounce_init(&btn, 1000);
	for(int i = 0; i < TP_CNT; i++)
		debounce_init(&btn_tp[i], 1000);
}

void disp_ch1(int num, uint8_t br) { display_set_level_mask(num < 0 ? 0 : (ptrn[num] << 7), D_DIG << 7, br); }
void disp_ch2(int num, uint8_t br) { display_set_level_mask(num < 0 ? 0 : ptrn[num], D_DIG, br); }

void ui_poll_pre(uint32_t diff_ms)
{
	for(int i = 0; i < TP_CNT; i++)
		debounce_update(&btn_tp[i], tp_last_sns[i] < TP_THRS, diff_ms);
	debounce_update(&btn, !gpio_get_level(35), diff_ms);
}

void ui_poll(uint32_t diff_ms)
{
	for(int i = 0; i < TP_CNT; i++)
		debounce_update(&btn_tp[i], tp_last_sns[i] < TP_THRS, diff_ms);
	debounce_update(&btn, !gpio_get_level(35), diff_ms);

	if(btn.state || btn_tp[0].state || btn_tp[1].state || btn_tp[2].state)
	{
		scrn_timer = 0;
		curr_screen = SCRN_PERC;
		nopress_tmr = 0;
	}

	{ // button control
		uint32_t l = pwr_get_lvl();
		if(btn_tp[2].state == BTN_PRESS_SHOT)
		{
			if(l < 100)
				l += 10;
			else
				l += 100;
			if(l > 1000) l = 1000;
		}
		else if(btn_tp[1].state == BTN_PRESS_SHOT)
		{
			if(l <= 100)
			{
				if(l >= 10) l -= 10;
			}
			else if(l >= 100)
				l -= 100;
		}
		if(btn_tp[0].state == BTN_PRESS_SHOT)
		{
			if(l > 666)
				l = 100;
			else if(l > 333)
				l = 1000;
			else
				l = 500;
		}
		if(btn.state == BTN_PRESS_SHOT)
		{
			l += 100;
			if(l > 1000) l = 0;
		}
		if(l != pwr_get_lvl()) pwr_set_lvl(l);
	}

	scrn_timer += diff_ms;
	if(scrn_timer >= time_screen[curr_screen])
	{
		if(++curr_screen >= SCRN_CNT) curr_screen = 0;
		scrn_timer = 0;
	}

	if(scrn_timer < TRANS_MS)
		curr_br = (uint32_t)max_br * scrn_timer / TRANS_MS;
	else if(time_screen[curr_screen] - scrn_timer < TRANS_MS)
		curr_br = (uint32_t)max_br * (time_screen[curr_screen] - scrn_timer) / TRANS_MS;
	else
		curr_br = max_br;

	if(diff_ms)
	{
		for(int i = 0; i < TP_CNT; i++)
			touch_pad_read(tp_ch[i], &tp_last_sns[i]);

		if(nopress_tmr == 0)
			max_br_target = max_br = BR_HI;
		else if(nopress_tmr > 5000)
			max_br_target = BR_LO;

		nopress_tmr += diff_ms;
		if(max_br != max_br_target)
		{
			if(max_br > max_br_target)
			{
				max_br -= SPEED * (float)diff_ms;
				if(max_br < max_br_target) max_br = max_br_target;
			}
			else
			{
				max_br += SPEED * (float)diff_ms;
				if(max_br > max_br_target) max_br = max_br_target;
			}
		}

		if(is_updating)
		{
			display_set_level_mask((D_DIG_BR_L << 7) | D_DIG_BR_R, 0xFFFFFFFF, BR_LO);
		}
		else
		{
			if(curr_screen == SCRN_PERC)
			{
				display_set_level(SEG_ZIP_RED, 0);
				display_set_level(SEG_PERC, curr_br);
				display_set_level(SEG_1, pwr_get_permille() >= 1000 ? curr_br : 0);
				disp_ch1(pwr_get_permille() < 100 ? -1 : ((pwr_get_permille() / 100) % 10), curr_br);
				disp_ch2((pwr_get_permille() / 10) % 10, curr_br);
			}
			else if(curr_screen == SCRN_PWR)
			{
				display_set_level(SEG_PERC, 0);
				display_set_level(SEG_ZIP_RED, curr_br);
				display_set_level(SEG_1, 0);
				uint32_t wt = (uint32_t)roundf(pwr_get_wt());
				disp_ch1(wt < 10 ? -1 : ((wt / 10) % 10), curr_br);
				disp_ch2(wt % 10, curr_br);
			}
		}
	}
}
