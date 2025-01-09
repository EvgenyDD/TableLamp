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
	ESP_LOGI("", "Running on core: %d\n", xPortGetCoreID());
	ESP_LOGI("HEAP", "Free heap: %d", xPortGetFreeHeapSize());

	esp_chip_info_t chip_info;
	esp_chip_info(&chip_info);
	printf("This is %s chip with %d CPU core(s), WiFi%s%s, ", CONFIG_IDF_TARGET, chip_info.cores, (chip_info.features & CHIP_FEATURE_BT) ? "/BT" : "",
		   (chip_info.features & CHIP_FEATURE_BLE) ? "/BLE" : "");
	printf("silicon revision %d, ", chip_info.revision);
	uint32_t size_flash_chip;
	esp_flash_get_size(NULL, &size_flash_chip);
	printf("%ldMB %s flash\n", size_flash_chip / (1024 * 1024), (chip_info.features & CHIP_FEATURE_EMB_FLASH) ? "embedded" : "external");
	printf("Minimum free heap size: %ld bytes\n", esp_get_minimum_free_heap_size());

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
	esp_ota_mark_app_valid_cancel_rollback();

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

		vTaskDelay(1);
	}
}
