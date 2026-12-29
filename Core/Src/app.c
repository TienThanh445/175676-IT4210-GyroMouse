/* CHƯƠNG TRÌNH CHÍNH: cảm biến -> góc nghiêng -> gói tin chuột -> USB */
#include <stdio.h>
#include "main.h"
#include "usbd_hid.h"
#include "gyro.h"
#include "tilt.h"
#include "app.h"

extern USBD_HandleTypeDef hUsbDeviceHS;
extern UART_HandleTypeDef huart1;

#define CHU_KY 10      /* ms: đọc cảm biến và gửi gói chuột 100 lần/giây */

static void den_xanh(int bat) { HAL_GPIO_WritePin(LED_XANH_GPIO_Port, LED_XANH_Pin, bat ? GPIO_PIN_SET : GPIO_PIN_RESET); }
static void den_do  (int bat) { HAL_GPIO_WritePin(LED_DO_GPIO_Port,   LED_DO_Pin,   bat ? GPIO_PIN_SET : GPIO_PIN_RESET); }

void App_Init(void)
{
    float r[3], tong[3], nho[3], lon[3];
    int ok;

    /* 1. Tìm cảm biến. Chưa thấy thì nháy đèn đỏ và thử lại */
    den_xanh(0);
    while (Gyro_Init() != HAL_OK) {
        HAL_GPIO_TogglePin(LED_DO_GPIO_Port, LED_DO_Pin);
        HAL_Delay(200);
    }
    den_do(0);

    /* 2. Đo độ lệch của gyro trong 2 giây. Kit phải nằm yên, nếu bị rung thì đo lại */
    do {
        ok = 1;
        for (int i = 0; i < 3; i++) { tong[i] = 0; nho[i] = 1e9f; lon[i] = -1e9f; }
        for (int n = 0; n < 200; n++) {
            if (Gyro_Read(r) != HAL_OK) { ok = 0; break; }
            for (int i = 0; i < 3; i++) {
                tong[i] += r[i];
                if (r[i] < nho[i]) nho[i] = r[i];
                if (r[i] > lon[i]) lon[i] = r[i];
            }
            HAL_Delay(CHU_KY - 1);
        }
        for (int i = 0; i < 3; i++) if (lon[i] - nho[i] > 4.0f) ok = 0;
    } while (!ok);

    for (int i = 0; i < 3; i++) tong[i] /= 200;

    /* 3. Lấy tư thế hiện tại làm gốc. Đèn xanh sáng = dùng được */
    Tilt_Start(tong);
    den_xanh(1);
}

/* Gửi "roll,pitch,yaw" (độ) về máy tính qua cổng COM (115200), 10 lần/giây */
static void gui_goc(void)
{
    char s[64];
    float goc[3] = {g_roll, g_pitch, g_yaw};
    int n = 0;
    for (int i = 0; i < 3; i++) {
        int v = (int)(goc[i] * 10);          /* in 1 chữ số lẻ mà không cần %f */
        int d = v < 0 ? -v : v;
        n += snprintf(s + n, sizeof s - n, "%s%s%d.%d", i ? "," : "", v < 0 ? "-" : "", d / 10, d % 10);
    }
    n += snprintf(s + n, sizeof s - n, "\r\n");
    HAL_UART_Transmit(&huart1, (uint8_t *)s, n, 10);
}

void App_Loop(void)
{
    static uint32_t truoc;
    static uint16_t giu, dem_gui;
    static uint8_t  click;
    static struct { uint8_t button; int8_t x, y, wheel; } goi;   /* gói tin chuột 4 byte */

    uint32_t nay = HAL_GetTick();
    if (nay - truoc < CHU_KY) return;
    float dt = (nay - truoc) * 0.001f, r[3];
    truoc = nay;
    if (dt > 0.05f) dt = 0.05f;

    /* 1. Cảm biến -> góc -> chuyển động */
    motion_t m = {0, 0, 0};
    if (Gyro_Read(r) == HAL_OK) {
        Tilt_Update(r, dt);
        m = Tilt_ToMouse(dt);
    }

    /* 2. Nút B1: nhấn nhanh = click trái, giữ 1 giây = đặt lại tư thế gốc */
    if (HAL_GPIO_ReadPin(NUT_B1_GPIO_Port, NUT_B1_Pin) == GPIO_PIN_SET) {
        if (giu < 1000) giu++;
        if (giu == 100) { Tilt_Recenter(); den_xanh(0); }   /* đèn tắt = đã đặt lại */
        m.x = m.y = m.wheel = 0;                            /* không trôi khi đang bấm */
    } else {
        if (giu >= 3 && giu < 100) click = 3;
        if (giu >= 100) den_xanh(1);
        giu = 0;
    }

    /* 3. Gửi gói chuột. Nút được giữ trong 3 gói để máy tính chắc chắn nhận được */
    goi.button = click ? 1 : 0;
    if (click) click--;
    goi.x = m.x;  goi.y = m.y;  goi.wheel = m.wheel;
    USBD_HID_SendReport(&hUsbDeviceHS, (uint8_t *)&goi, sizeof goi);

    if (++dem_gui >= 10) { dem_gui = 0; gui_goc(); }
}
