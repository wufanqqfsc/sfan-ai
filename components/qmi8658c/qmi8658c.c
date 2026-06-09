/*
 * QMI8658C 六轴IMU驱动实现
 */

#include <string.h>
#include <math.h>
#include "qmi8658c.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "QMI8658C";

#define QMI8658C_WHO_AM_I 0x00
#define QMI8658C_REVID 0x01
#define QMI8658C_CTRL1 0x02
#define QMI8658C_CTRL2 0x03
#define QMI8658C_CTRL3 0x04
#define QMI8658C_CTRL4 0x05
#define QMI8658C_CTRL5 0x06
#define QMI8658C_CTRL6 0x07
#define QMI8658C_CTRL7 0x08
#define QMI8658C_CTRL8 0x09
#define QMI8658C_STATUS 0x46
#define QMI8658C_ACC_X_L 0x35
#define QMI8658C_GYR_X_L 0x3B

#define I2C_MASTER_SCL_IO 9
#define I2C_MASTER_SDA_IO 8
#define I2C_MASTER_FREQ_HZ 400000
#define I2C_MASTER_TIMEOUT_MS 1000

static i2c_master_bus_handle_t bus_handle = NULL;
static i2c_master_dev_handle_t dev_handle = NULL;

static esp_err_t i2c_write_reg(uint8_t reg, uint8_t value) {
    uint8_t write_buf[2] = {reg, value};
    return i2c_master_transmit(dev_handle, write_buf, 2, I2C_MASTER_TIMEOUT_MS);
}

static esp_err_t i2c_read_reg(uint8_t reg, uint8_t *value) {
    uint8_t write_buf[1] = {reg};
    return i2c_master_transmit_receive(dev_handle, write_buf, 1, value, 1, I2C_MASTER_TIMEOUT_MS);
}

static esp_err_t i2c_read_buf(uint8_t reg, uint8_t *buf, size_t len) {
    uint8_t write_buf[1] = {reg};
    return i2c_master_transmit_receive(dev_handle, write_buf, 1, buf, len, I2C_MASTER_TIMEOUT_MS);
}

esp_err_t qmi8658c_init(void) {
    esp_err_t ret;

    ESP_LOGI(TAG, "Initializing I2C bus");

    i2c_master_bus_config_t bus_config = {
        .i2c_port = -1,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags = {
            .enable_internal_pullup = true,
        },
    };

    ret = i2c_new_master_bus(&bus_config, &bus_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2C bus create failed: %s", esp_err_to_name(ret));
        return ret;
    }

    i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = QMI8658C_I2C_ADDR,
        .scl_speed_hz = I2C_MASTER_FREQ_HZ,
    };

    ret = i2c_master_bus_add_device(bus_handle, &dev_config, &dev_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2C device add failed: %s", esp_err_to_name(ret));
        return ret;
    }

    vTaskDelay(pdMS_TO_TICKS(10));

    uint8_t whoami = 0;
    ret = i2c_read_reg(QMI8658C_WHO_AM_I, &whoami);
    if (ret != ESP_OK || whoami != 0x05) {
        ESP_LOGE(TAG, "QMI8658C not found! WHOAMI: 0x%02x", whoami);
        return ESP_ERR_NOT_FOUND;
    }

    ESP_LOGI(TAG, "QMI8658C found! WHOAMI: 0x%02x", whoami);

    ret = i2c_write_reg(QMI8658C_CTRL7, 0xC0);
    if (ret != ESP_OK) return ret;
    vTaskDelay(pdMS_TO_TICKS(50));

    ret = i2c_write_reg(QMI8658C_CTRL1, 0x40);
    if (ret != ESP_OK) return ret;

    ret = i2c_write_reg(QMI8658C_CTRL2, 0x15);
    if (ret != ESP_OK) return ret;

    ret = i2c_write_reg(QMI8658C_CTRL3, 0x11);
    if (ret != ESP_OK) return ret;

    ret = i2c_write_reg(QMI8658C_CTRL5, 0x03);
    if (ret != ESP_OK) return ret;

    ESP_LOGI(TAG, "QMI8658C initialized successfully");
    return ESP_OK;
}

esp_err_t qmi8658c_read_data(qmi8658c_data_t *data) {
    if (!data) return ESP_ERR_INVALID_ARG;

    uint8_t buf[12];
    esp_err_t ret = i2c_read_buf(QMI8658C_ACC_X_L, buf, 12);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Read data failed: %s", esp_err_to_name(ret));
        return ret;
    }

    data->acc_x = (int16_t)((buf[1] << 8) | buf[0]);
    data->acc_y = (int16_t)((buf[3] << 8) | buf[2]);
    data->acc_z = (int16_t)((buf[5] << 8) | buf[4]);
    data->gyro_x = (int16_t)((buf[7] << 8) | buf[6]);
    data->gyro_y = (int16_t)((buf[9] << 8) | buf[8]);
    data->gyro_z = (int16_t)((buf[11] << 8) | buf[10]);

    return ESP_OK;
}

esp_err_t qmi8658c_calculate_attitude(qmi8658c_data_t *data) {
    if (!data) return ESP_ERR_INVALID_ARG;

    float ax = data->acc_x / 16384.0f;
    float ay = data->acc_y / 16384.0f;
    float az = data->acc_z / 16384.0f;

    data->roll = atan2(ay, az) * 180.0f / M_PI;
    data->pitch = atan2(-ax, sqrt(ay*ay + az*az)) * 180.0f / M_PI;
    data->yaw = 0.0f;

    return ESP_OK;
}

