#include <inttypes.h>
#include <stdbool.h>

#include "esp_err.h"
#include "esp_idf_version.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led_strip.h"
#include "screen/screen.h"
#include "sdkconfig.h"

static const char *TAG = "desk_buddy";

#define LED_LEVEL CONFIG_DESK_BUDDY_RGB_LED_BRIGHTNESS

typedef struct {
    const char *name;
    uint8_t r, g, b;
} color_t;

static const color_t COLORS[] = {
    {"red", LED_LEVEL, 0, 0},
    {"green", 0, LED_LEVEL, 0},
    {"blue", 0, 0, LED_LEVEL},
};

static led_strip_handle_t rgb_led_init(void)
{
    const led_strip_config_t strip_cfg = {
        .strip_gpio_num = CONFIG_DESK_BUDDY_RGB_LED_GPIO,
        .max_leds = 1,
        .led_model = LED_MODEL_WS2812,
#if CONFIG_DESK_BUDDY_RGB_LED_ORDER_RGB
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_RGB,
#else
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
#endif
    };
    const led_strip_rmt_config_t rmt_cfg = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = 10 * 1000 * 1000,
    };

    led_strip_handle_t led;
    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_cfg, &rmt_cfg, &led));
    ESP_ERROR_CHECK(led_strip_clear(led));
    return led;
}


void app_main(void)
{
    ESP_LOGI(TAG, "starting on %s, IDF %s, RGB LED on GPIO %d", CONFIG_IDF_TARGET,
             esp_get_idf_version(), CONFIG_DESK_BUDDY_RGB_LED_GPIO);

    // Keep going without a display, so the heartbeat still works
    esp_err_t err = screen_init();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "running without the screen: %s", esp_err_to_name(err));
    }

    led_strip_handle_t led = rgb_led_init();
    const TickType_t half_period = pdMS_TO_TICKS(CONFIG_DESK_BUDDY_HEARTBEAT_MS / 2);

    for (size_t i = 0;; i = (i + 1) % (sizeof(COLORS) / sizeof(COLORS[0]))) {
        const color_t *c = &COLORS[i];

        ESP_ERROR_CHECK(led_strip_set_pixel(led, 0, c->r, c->g, c->b));
        ESP_ERROR_CHECK(led_strip_refresh(led));
        ESP_LOGI(TAG, "led %s, free heap: %" PRIu32 " bytes", c->name, esp_get_free_heap_size());
        vTaskDelay(half_period);

        ESP_ERROR_CHECK(led_strip_clear(led));
        vTaskDelay(half_period);
    }
}
