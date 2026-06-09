#include "lv_port.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_st77916.h"
#include "esp_log.h"

static const char *TAG = "lv_port";

/* QSPI pin map from official docs */
#define PIN_NUM_CS       21
#define PIN_NUM_PCLK     40
#define PIN_NUM_DATA0    46
#define PIN_NUM_DATA1    45
#define PIN_NUM_DATA2    42
#define PIN_NUM_DATA3    41
#define PIN_NUM_RST      3
#define PIN_NUM_BL       5

#define LCD_PIXEL_CLOCK_HZ (40 * 1000 * 1000)
#define LCD_HOST           SPI2_HOST

static esp_lcd_panel_io_handle_t io_handle = NULL;
static esp_lcd_panel_handle_t panel = NULL;

static lv_disp_drv_t disp_drv;
static lv_disp_draw_buf_t disp_buf;
static lv_color_t buf1[360 * 10];
static lv_color_t buf2[360 * 10];

static void disp_flush(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p)
{
    ESP_LOGD(TAG, "disp_flush: x1=%d, y1=%d, x2=%d, y2=%d", area->x1, area->y1, area->x2, area->y2);
    esp_lcd_panel_draw_bitmap(panel, area->x1, area->y1, area->x2 + 1, area->y2 + 1, color_p);
    lv_disp_flush_ready(drv);
}

// Function to read screen content for screenshot
esp_err_t lv_port_disp_read_framebuffer(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint8_t *buffer)
{
    if (!panel || !buffer) {
        ESP_LOGE(TAG, "panel or buffer is NULL");
        return ESP_ERR_INVALID_ARG;
    }
    
    ESP_LOGI(TAG, "Reading framebuffer: (%d,%d) to (%d,%d)", x1, y1, x2, y2);
    
    // Set column address (0x2A)
    uint8_t cmd_col[5] = {0x2A, (x1 >> 8) & 0xFF, x1 & 0xFF, (x2 >> 8) & 0xFF, x2 & 0xFF};
    ESP_ERROR_CHECK(esp_lcd_panel_io_tx_param(io_handle, cmd_col[0], cmd_col + 1, 4));
    
    // Set page address (0x2B)
    uint8_t cmd_page[5] = {0x2B, (y1 >> 8) & 0xFF, y1 & 0xFF, (y2 >> 8) & 0xFF, y2 & 0xFF};
    ESP_ERROR_CHECK(esp_lcd_panel_io_tx_param(io_handle, cmd_page[0], cmd_page + 1, 4));
    
    // Read GRAM (0x2E)
    uint32_t data_len = (x2 - x1 + 1) * (y2 - y1 + 1) * 2;
    ESP_ERROR_CHECK(esp_lcd_panel_io_rx_param(io_handle, 0x2E, buffer, data_len));
    
    ESP_LOGI(TAG, "Framebuffer read completed: %d bytes", data_len);
    return ESP_OK;
}

void lv_port_disp_init(void)
{
    ESP_LOGI(TAG, "Initializing LCD...");
    
    /* Backlight: simple GPIO high */
    gpio_config_t bl_cfg = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << PIN_NUM_BL,
    };
    gpio_config(&bl_cfg);
    gpio_set_level(PIN_NUM_BL, 1);
    ESP_LOGI(TAG, "Backlight GPIO %d set to HIGH", PIN_NUM_BL);

    /* QSPI bus configuration */
    const spi_bus_config_t buscfg = ST77916_PANEL_BUS_QSPI_CONFIG(
        PIN_NUM_PCLK, PIN_NUM_DATA0, PIN_NUM_DATA1, PIN_NUM_DATA2, PIN_NUM_DATA3,
        360 * 80 * sizeof(uint16_t));
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &buscfg, SPI_DMA_CH_AUTO));
    ESP_LOGI(TAG, "SPI bus initialized");

    /* Panel IO configuration */
    const esp_lcd_panel_io_spi_config_t io_config = ST77916_PANEL_IO_QSPI_CONFIG(
        PIN_NUM_CS, NULL, NULL);
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, &io_handle));
    ESP_LOGI(TAG, "Panel IO created");

    /* Panel configuration */
    st77916_vendor_config_t vendor_config = {
        .flags = { .use_qspi_interface = 1 },
    };
    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = PIN_NUM_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
        .vendor_config = &vendor_config,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st77916(io_handle, &panel_config, &panel));
    ESP_LOGI(TAG, "ST77916 panel created");

    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
    ESP_LOGI(TAG, "Panel reset done");

    ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
    ESP_LOGI(TAG, "Panel initialized");

    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));
    ESP_LOGI(TAG, "Display ON");

    /* LVGL buffer initialization */
    lv_disp_draw_buf_init(&disp_buf, buf1, buf2, 360 * 20);
    ESP_LOGI(TAG, "LVGL draw buffer initialized");

    /* Display driver configuration */
    lv_disp_drv_init(&disp_drv);
    disp_drv.draw_buf = &disp_buf;
    disp_drv.flush_cb = disp_flush;
    disp_drv.hor_res = 360;
    disp_drv.ver_res = 360;
    lv_disp_t *disp = lv_disp_drv_register(&disp_drv);
    lv_disp_set_default(disp);

    /* Debug: verify display and timer */
    ESP_LOGI(TAG, "Display registered: disp=%p", disp);
    if (disp) {
        ESP_LOGI(TAG, "  refr_timer=%p", disp->refr_timer);
        if (disp->refr_timer) {
            ESP_LOGI(TAG, "  timer_cb=%p, user_data=%p",
                     disp->refr_timer->timer_cb, disp->refr_timer->user_data);
        }
    }

    ESP_LOGI(TAG, "LVGL display driver registered");
}

void lv_tick_task(void *arg)
{
    while (1) {
        lv_tick_inc(10);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}