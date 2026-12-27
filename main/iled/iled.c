#include "iled.h"
#include "sdkconfig.h"
#include "esp_log.h"

static const char* TAG = CONFIG_DESK_BUDDY_DEVICE_NAME ":iled";

/**
 * Initialize the board's integrated LED and returns its handle.
 * 
 * @return A handle (pointer) to the led strip.
 * @exception Panics the device if any errors occour during the initialization.
 */
led_strip_handle_t init_iled(){
  ESP_LOGI(
    TAG,
    "Integrated led init at GPIO address %d",
    CONFIG_DESK_BUDDY_RGB_LED_GPIO
  );
  
  /// led HW config
  const led_strip_config_t config = {
    .strip_gpio_num         = CONFIG_DESK_BUDDY_RGB_LED_GPIO,
    .max_leds               = 1,
    .led_model              = LED_MODEL_WS2812,
    #if CONFIG_DESK_BUDDY_RGB_LED_ORDER_RGB
    .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_RGB,
    #else
    .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
    #endif
  };

  /**
   * Communication protocol config.
   * The RMT is an ESP component that generates precise pulses for timing
   * the signal used in the one-wire protocol in the ESP.
   */
  const led_strip_rmt_config_t rmt_config = {
    .clk_src                = RMT_CLK_SRC_DEFAULT,
    .resolution_hz          = 10 * 1000 * 1000,
  };

  led_strip_handle_t iledh;
  ESP_ERROR_CHECK(led_strip_new_rmt_device(&config, &rmt_config, &iledh));
  ESP_ERROR_CHECK(led_strip_clear(iledh));

  return iledh;
}


/**
 * Change the color of the integrated led to `color`.
 * 
 * @param iledh the integrated led handle
 * @param color the color to switch to, either `color_t*` or `NULL` to switch the led off
 * 
 * @return either `ESP_OK` on success or `ESP_FAIL` on error
 */
esp_err_t iled_switch(
  const led_strip_handle_t iledh,
  const color_t *color
){

  if(led_strip_clear(iledh) != ESP_OK){
    ESP_LOGE(TAG, "Unable to clear iled");
    return ESP_FAIL;
  }

  if(color == NULL) return ESP_OK;
  
  if(
    led_strip_set_pixel(
      iledh,
      0,
      color->r,
      color->g,
      color->b
    ) != ESP_OK
  ) {
    ESP_LOGE(
      TAG,
      "Unable to set iled color to RGB(%d,%d,%d)",
      color->r,
      color->g,
      color->b
    );
    return ESP_FAIL;
  }

  led_strip_refresh(iledh);
  return ESP_OK;
}