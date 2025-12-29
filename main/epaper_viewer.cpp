#include <stdio.h>

#include "esp_log.h"
#include "esp_task_wdt.h"

#include "DEV_Config.h"
#include "EPD_7in3e.h"

static const char *tag = "main";

extern "C" void app_main(void) {

  ESP_LOGI(tag, "WDT_INIT: %d", CONFIG_ESP_TASK_WDT_INIT);

  ESP_LOGI(tag, "Init SPI");
  spi_device_handle_t spi = DEV_GPIO_Init();
  ESP_LOGI(tag, "Init display");
  EPD_7IN3E_Init();
  esp_task_wdt_reset();
  ESP_LOGI(tag, "Clear display");
EPD_7IN3E_Clear(EPD_7IN3E_WHITE);
  ESP_LOGI(tag, "Done");
}
