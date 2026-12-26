#pragma once

#include "esp_err.h"

/**
 * Initialise the SSD1306 OLED and LVGL, and draw the initial content.
 *
 * Returns ESP_ERR_NOT_FOUND if no display answers on the I2C bus.
 */
esp_err_t screen_init(void);

/** Set the text in the yellow band (top 16 rows). Call after screen_init() succeeds. */
void screen_set_title(const char *text);

/** Set the text in the blue area (bottom 48 rows). Call after screen_init() succeeds. */
void screen_set_text(const char *text);
