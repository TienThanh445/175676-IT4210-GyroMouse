/* CẢM BIẾN CÓ SẴN TRÊN KIT: I3G4250D (kit cũ: L3GD20), nối qua SPI5.
 * Chỉ đo được TỐC ĐỘ GÓC, không đo được góc trực tiếp. */
#include "main.h"
#include "gyro.h"

extern SPI_HandleTypeDef hspi5;

/* CS xuống thấp = "tôi đang nói chuyện với cảm biến này" */
#define CS(v) HAL_GPIO_WritePin(GYRO_CS_GPIO_Port, GYRO_CS_Pin, (v) ? GPIO_PIN_SET : GPIO_PIN_RESET)

static HAL_StatusTypeDef ghi(uint8_t thanh_ghi, uint8_t gia_tri)
{
    uint8_t b[2] = {thanh_ghi, gia_tri};
    CS(0);
    HAL_StatusTypeDef st = HAL_SPI_Transmit(&hspi5, b, 2, 10);
    CS(1);
    return st;
}

HAL_StatusTypeDef Gyro_Init(void)
{
    /* 0x0F = thanh ghi mã nhận dạng; 0x80 = bit báo "đọc" */
    uint8_t tx[2] = {0x0F | 0x80, 0}, rx[2] = {0};
    CS(1);
    HAL_Delay(20);
    CS(0);
    HAL_StatusTypeDef st = HAL_SPI_TransmitReceive(&hspi5, tx, rx, 2, 10);
    CS(1);
    if (st != HAL_OK || (rx[1] != 0xD3 && rx[1] != 0xD4)) return HAL_ERROR;

    if (ghi(0x20, 0x6F) != HAL_OK) return HAL_ERROR;   /* 200 mẫu/giây, bật X Y Z */
    if (ghi(0x23, 0x10) != HAL_OK) return HAL_ERROR;   /* thang đo ±500 độ/giây   */
    HAL_Delay(300);                                    /* chờ cảm biến ổn định    */
    return HAL_OK;
}

HAL_StatusTypeDef Gyro_Read(float gyro[3])
{
    /* đọc liền 6 byte từ 0x28; 0x40 = tự tăng địa chỉ */
    uint8_t tx[7] = {0x28 | 0x80 | 0x40}, rx[7];
    CS(0);
    HAL_StatusTypeDef st = HAL_SPI_TransmitReceive(&hspi5, tx, rx, 7, 10);
    CS(1);
    if (st != HAL_OK) return st;

    /* byte thấp trước, byte cao sau; ở thang ±500 thì 1 đơn vị = 0,0175 độ/giây */
    for (int i = 0; i < 3; i++)
        gyro[i] = (int16_t)(rx[1 + 2*i] | (rx[2 + 2*i] << 8)) * 0.0175f;
    return HAL_OK;
}
