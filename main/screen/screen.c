#include "screen.h"

#include "consts.h"
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_ssd1306.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "lvgl.h"

#define I2C_CLOCK_HZ      (400 * 1000)
#define PROBE_TIMEOUT_MS  100
#define YELLOW_HEIGHT_PX  16

static const char *TAG = "screen";

static lv_obj_t *s_title;
static lv_obj_t *s_text;

static esp_err_t panel_init(esp_lcd_panel_io_handle_t *io, esp_lcd_panel_handle_t *panel)
{
    const i2c_master_bus_config_t bus_cfg = {
        .i2c_port = -1, // pick any free port
        .sda_io_num = PIN_I2C_SDA,
        .scl_io_num = PIN_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus;
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus_cfg, &bus), TAG, "I2C bus init failed");

    if (i2c_master_probe(bus, SCREEN_I2C_ADDR, PROBE_TIMEOUT_MS) != ESP_OK) {
        ESP_LOGE(TAG, "no display at 0x%02X (SDA=%d, SCL=%d), check the wiring", SCREEN_I2C_ADDR,
                 PIN_I2C_SDA, PIN_I2C_SCL);
        i2c_del_master_bus(bus);
        return ESP_ERR_NOT_FOUND;
    }

    const esp_lcd_panel_io_i2c_config_t io_cfg = {
        .dev_addr = SCREEN_I2C_ADDR,
        .scl_speed_hz = I2C_CLOCK_HZ,
        .control_phase_bytes = 1,
        .dc_bit_offset = 6,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i2c(bus, &io_cfg, io), TAG, "panel IO init failed");

    esp_lcd_panel_ssd1306_config_t ssd1306_cfg = {
        .height = SCREEN_HEIGHT_PX,
    };
    const esp_lcd_panel_dev_config_t panel_cfg = {
        .reset_gpio_num = -1, // 4-pin modules have no reset line
        .bits_per_pixel = 1,
        .vendor_config = &ssd1306_cfg,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_ssd1306(*io, &panel_cfg, panel), TAG,
                        "SSD1306 driver init failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(*panel), TAG, "panel reset failed");
    return esp_lcd_panel_init(*panel);
}

static void ui_create(lv_display_t *disp)
{
    lv_obj_t *scr = lv_display_get_screen_active(disp);

    // esp_lvgl_port maps dark LVGL colors to lit pixels: black text on a white
    // background shows up as lit text on a dark screen.
    lv_obj_set_style_bg_color(scr, lv_color_white(), 0);
    lv_obj_set_style_text_color(scr, lv_color_black(), 0);
    lv_obj_set_style_text_font(scr, &lv_font_montserrat_14, 0);

    s_title = lv_label_create(scr);
    lv_label_set_text(s_title, "Desk Buddy");
    lv_obj_align(s_title, LV_ALIGN_TOP_MID, 0, 0);

    s_text = lv_label_create(scr);
    lv_obj_set_width(s_text, SCREEN_WIDTH_PX);
    lv_obj_set_style_text_align(s_text, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(s_text, "Hello");
    lv_obj_align(s_text, LV_ALIGN_CENTER, 0, YELLOW_HEIGHT_PX / 2);
}

esp_err_t screen_init(void)
{
    esp_lcd_panel_io_handle_t io;
    esp_lcd_panel_handle_t panel;
    ESP_RETURN_ON_ERROR(panel_init(&io, &panel), TAG, "panel init failed");

    const lvgl_port_cfg_t lvgl_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    ESP_RETURN_ON_ERROR(lvgl_port_init(&lvgl_cfg), TAG, "LVGL init failed");

    const lvgl_port_display_cfg_t disp_cfg = {
        .io_handle = io,
        .panel_handle = panel,
        .buffer_size = SCREEN_WIDTH_PX * SCREEN_HEIGHT_PX,
        .hres = SCREEN_WIDTH_PX,
        .vres = SCREEN_HEIGHT_PX,
        .monochrome = true,
        .color_format = LV_COLOR_FORMAT_RGB565, // converted to 1 bit by esp_lvgl_port
        // Puts the yellow band at the top; set both to false to rotate by 180 degrees.
        .rotation = {
            .mirror_x = true,
            .mirror_y = true,
        },
    };
    lv_display_t *disp = lvgl_port_add_disp(&disp_cfg);
    ESP_RETURN_ON_FALSE(disp, ESP_FAIL, TAG, "adding the display to LVGL failed");

    lvgl_port_lock(0);
    ui_create(disp);
    lv_refr_now(disp); // draw before switching on, so stale display RAM is never visible
    lvgl_port_unlock();

    return esp_lcd_panel_disp_on_off(panel, true);
}

static void set_label(lv_obj_t *label, const char *text)
{
    lvgl_port_lock(0);
    lv_label_set_text(label, text);
    lvgl_port_unlock();
}

void screen_set_title(const char *text)
{
    set_label(s_title, text);
}

void screen_set_text(const char *text)
{
    set_label(s_text, text);
}
