#ifndef TILT_H
#define TILT_H
#include <stdint.h>

typedef struct { int8_t x, y, wheel; } motion_t;

/* góc so với tư thế gốc (độ) */
extern float g_roll, g_pitch, g_yaw;

void     Tilt_Start(const float bias[3]);
void     Tilt_Update(const float gyro[3], float dt);
void     Tilt_Recenter(void);
motion_t Tilt_ToMouse(float dt);
#endif
