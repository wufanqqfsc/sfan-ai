/*
 * QMI8658C 六轴IMU驱动头文件
 * 接口: I2C
 * 地址: 0x6B
 */

#ifndef _QMI8658C_H_
#define _QMI8658C_H_

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define QMI8658C_I2C_ADDR 0x6B

typedef struct {
    int16_t acc_x;
    int16_t acc_y;
    int16_t acc_z;
    int16_t gyro_x;
    int16_t gyro_y;
    int16_t gyro_z;
    float roll;
    float pitch;
    float yaw;
} qmi8658c_data_t;

esp_err_t qmi8658c_init(void);
esp_err_t qmi8658c_read_data(qmi8658c_data_t *data);
esp_err_t qmi8658c_calculate_attitude(qmi8658c_data_t *data);

#ifdef __cplusplus
}
#endif

#endif

