#pragma once

#include <inttypes.h>
#include "led_strip.h"

typedef struct {
  uint8_t r, g, b;
} color_t;

static const color_t RED = {
  .r = 255,
  .g = 0,
  .b = 0
};

static const color_t GREEN = {
  .r = 0,
  .g = 255,
  .b = 0
};

static const color_t BLUE = {
  .r = 0,
  .g = 0,
  .b = 255
};

led_strip_handle_t init_iled(void);
esp_err_t iled_switch(const led_strip_handle_t, const color_t*);