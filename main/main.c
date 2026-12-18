#include "console.h"
#include "display.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "pwr.h"
#include "ui.h"
#include "web/web_common.h"
#include "web/wifi.h"
#include "web/ws.h"
#include <esp_ota_ops.h>

uint32_t restart_timer = 0;

void app_main(void)
{
	console_init();
	web_common_init();
	wifi_init();
	ws_init();

	pwr_init();
	pwr_set_lvl(400);

	ui_init();

	uint32_t prev_systick = esp_log_timestamp();
	for(uint32_t i = 0; i < 100; i++)
	{
		const uint32_t systick_now = esp_log_timestamp();
		uint32_t diff_ms = systick_now - prev_systick;
		prev_systick = systick_now;
		pwr_poll(diff_ms);
		ui_poll_pre(diff_ms);
		vTaskDelay(1);
	}
	display_set_level_mask(0, 0xFFFFFFFF, 0);

	prev_systick = esp_log_timestamp();

	while(1)
	{
		const uint32_t systick_now = esp_log_timestamp();
		uint32_t diff_ms = systick_now - prev_systick;
		prev_systick = systick_now;

		pwr_poll(diff_ms);
		ui_poll(diff_ms);

		if(restart_timer)
		{
			if(restart_timer <= diff_ms) esp_restart();
			restart_timer -= diff_ms;
		}

		wifi_poll(diff_ms);

		vTaskDelay(1);
	}
}
