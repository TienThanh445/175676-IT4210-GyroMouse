#ifndef GYRO_H
#define GYRO_H
#include "stm32f4xx_hal.h"
HAL_StatusTypeDef Gyro_Init(void);
HAL_StatusTypeDef Gyro_Read(float gyro[3]);     /* tốc độ góc X, Y, Z (độ/giây) */
#endif
