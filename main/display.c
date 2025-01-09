#include "display.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "hal/gpio_ll.h"

// charlieplexed 7-seg 6-pin LED driver

#define P0 32
#define P1 14
#define P2 27
#define P3 26
#define P4 25
#define P5 33

#define PHASE_NUM 9

#define SET_INPUT(x) gpio_ll_output_disable(&GPIO, x);
#define SET_OUTPUT(x) gpio_ll_output_enable(&GPIO, x);

#define SET_0(x) gpio_ll_set_level(&GPIO, x, 0)
#define SET_1(x) gpio_ll_set_level(&GPIO, x, 1)

static const uint8_t led_gamma[DIG_PWM_QUANT + 1] = { // gamma=2.8
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	1, 1, 1, 1, 1, 2, 2, 3, 3, 4,
	4, 5, 5, 6, 7, 8, 8, 9, 10, 12,
	13, 14, 15, 17, 18, 19, 21, 23, 25, 26,
	28, 30, 32, 35, 37, 39, 42, 44, 47, 50, 50};

static uint8_t lvl[SEG_CNT] = {0};

static void cb_disp_tmr(void *arg)
{
	static volatile uint32_t pwm_cnt = DIG_PWM_QUANT, phase = 0;
	if(--pwm_cnt == 0)
	{
		if(++phase >= PHASE_NUM) phase = 0;
		switch(phase)
		{
		default:
		case 0:
			SET_INPUT(P1);
			SET_INPUT(P2);
			SET_INPUT(P3);
			SET_INPUT(P4);
			SET_INPUT(P5);
			SET_0(P1);
			SET_0(P2);
			SET_0(P3);
			SET_0(P4);
			//
			SET_OUTPUT(P0);
			SET_1(P0);
			break;
		case 1:
			SET_INPUT(P1);
			SET_INPUT(P2);
			SET_INPUT(P3);
			SET_INPUT(P4);
			SET_1(P1);
			SET_1(P2);
			SET_1(P3);
			SET_1(P4);
			//
			SET_0(P0);
			break;
		case 2:
			SET_INPUT(P0);
			//
			SET_INPUT(P2);
			SET_INPUT(P3);
			SET_INPUT(P4);
			SET_0(P2);
			SET_0(P3);
			SET_0(P4);
			//
			SET_OUTPUT(P1);
			SET_1(P1);
			break;
		case 3:
			SET_INPUT(P2);
			SET_INPUT(P3);
			SET_INPUT(P4);
			SET_1(P2);
			SET_1(P4);
			//
			SET_0(P1);
			break;
		case 4:
			SET_INPUT(P1);
			//
			SET_INPUT(P3);
			SET_INPUT(P4);
			SET_0(P3);
			SET_0(P4);
			//
			SET_OUTPUT(P2);
			SET_1(P2);
			break;
		case 5:
			SET_INPUT(P3);
			SET_INPUT(P4);
			SET_1(P3);
			SET_1(P4);
			//
			SET_0(P2);
			break;
		case 6:
			SET_INPUT(P2);
			//
			SET_INPUT(P4);
			SET_0(P4);
			//
			SET_OUTPUT(P3);
			SET_1(P3);
			break;
		case 7:
			SET_INPUT(P4);
			SET_INPUT(P5);
			SET_1(P4);
			SET_1(P5);
			//
			SET_0(P3);
			break;
		case 8:
			SET_INPUT(P3);
			//
			SET_INPUT(P5);
			SET_1(P5);
			//
			SET_OUTPUT(P4);
			SET_0(P4);
			break;
		}
		pwm_cnt = DIG_PWM_QUANT;
	}
	switch(phase)
	{
	default:
	case 0:
		if(lvl[SEG_B2] > pwm_cnt) SET_OUTPUT(P1);
		if(lvl[SEG_D2] > pwm_cnt) SET_OUTPUT(P2);
		if(lvl[SEG_F2] > pwm_cnt) SET_OUTPUT(P3);
		if(lvl[SEG_G2] > pwm_cnt) SET_OUTPUT(P4);
		break;
	case 1:
		if(lvl[SEG_A2] > pwm_cnt) SET_OUTPUT(P1);
		if(lvl[SEG_C2] > pwm_cnt) SET_OUTPUT(P2);
		if(lvl[SEG_E2] > pwm_cnt) SET_OUTPUT(P3);
		if(lvl[SEG_ZIP_WHT] > pwm_cnt) SET_OUTPUT(P4);
		break;
	case 2:
		if(lvl[SEG_B1] > pwm_cnt) SET_OUTPUT(P2);
		if(lvl[SEG_D1] > pwm_cnt) SET_OUTPUT(P3);
		if(lvl[SEG_E1] > pwm_cnt) SET_OUTPUT(P4);
		break;
	case 3:
		if(lvl[SEG_A1] > pwm_cnt) SET_OUTPUT(P2);
		if(lvl[SEG_ZIP_RED] > pwm_cnt) SET_OUTPUT(P4);
		break;
	case 4:
		if(lvl[SEG_C1] > pwm_cnt) SET_OUTPUT(P3);
		if(lvl[SEG_F1] > pwm_cnt) SET_OUTPUT(P4);
		break;
	case 5:
		if(lvl[SEG_1] > pwm_cnt) SET_OUTPUT(P3);
		if(lvl[SEG_PERC] > pwm_cnt) SET_OUTPUT(P4);
		break;
	case 6:
		if(lvl[SEG_G1] > pwm_cnt) SET_OUTPUT(P4);
		break;
	case 7:
		if(lvl[SEG_DROP_RED] > pwm_cnt) SET_OUTPUT(P4);
		if(lvl[SEG_DROP_GRN] > pwm_cnt) SET_OUTPUT(P5);
		break;
	case 8:
		if(lvl[SEG_DROP_WHT] > pwm_cnt) SET_OUTPUT(P5);
		break;
	}
}

void display_set_level(SEG_t seg, uint8_t value) { lvl[seg] = (led_gamma[value] / 3) << 1; }

void display_set_level_mask(uint32_t mask_on, uint32_t mask_off, uint8_t value)
{
	for(uint32_t i = 0; i < SEG_CNT; i++)
	{
		if(mask_off & (1 << i)) lvl[i] = 0;
		if(mask_on & (1 << i)) lvl[i] = (led_gamma[value] / 3) << 1;
	}
}

void display_init(void)
{
	uint8_t pins[] = {P0, P1, P2, P3, P4, P5};
	for(uint32_t i = 0; i < sizeof(pins); i++)
	{
		ESP_ERROR_CHECK(gpio_reset_pin(pins[i]));
		ESP_ERROR_CHECK(gpio_set_pull_mode(pins[i], GPIO_FLOATING));
		SET_INPUT(pins[i]);
	}
	const esp_timer_create_args_t periodic_timer_args = {.callback = &cb_disp_tmr};
	esp_timer_handle_t periodic_timer;
	ESP_ERROR_CHECK(esp_timer_create(&periodic_timer_args, &periodic_timer));
	ESP_ERROR_CHECK(esp_timer_start_periodic(periodic_timer, 60)); // us
}
