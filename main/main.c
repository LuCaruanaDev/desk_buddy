#include <inttypes.h>
#include <stdbool.h>

#include "esp_err.h"
#include "esp_idf_version.h"
#include "esp_log.h"
#include "esp_system.h"
#include "sdkconfig.h"

#include "iled/iled.h"
#include "screen/screen.h"

static const char *TAG = CONFIG_DESK_BUDDY_DEVICE_NAME ":main";

void app_main(void)
{
  ESP_LOGI(
    TAG,
    "starting on %s, IDF %s, RGB LED on GPIO %d",
    CONFIG_IDF_TARGET,
    esp_get_idf_version(), CONFIG_DESK_BUDDY_RGB_LED_GPIO
  );
  led_strip_handle_t iledh = init_iled();
  
  esp_err_t err = screen_init();
  if (err != ESP_OK){
    ESP_LOGW(TAG, "running without the screen: %s", esp_err_to_name(err));
  }

  while(true){
    iled_switch(iledh, &RED);
      ESP_LOGI(TAG, "mainloop");
  }
}
