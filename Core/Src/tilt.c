/* TÍNH GÓC NGHIÊNG, rồi ĐỔI GÓC THÀNH CHUYỂN ĐỘNG CHUỘT. */
#include <math.h>
#include "config.h"
#include "tilt.h"

#define DO_SANG_RAD 0.01745329f

float g_roll, g_pitch, g_yaw;

/* Tưởng tượng một MŨI TÊN luôn chỉ thẳng lên trời, nhìn từ chỗ kit:
 *   kit nằm phẳng  -> mũi tên trùng trục Z của kit: (0, 0, 1)
 *   kit nghiêng    -> mũi tên ngả sang X hoặc Y, ngả bao nhiêu là nghiêng bấy nhiêu
 *   kit xoay ngang -> mũi tên không ngả thêm, nên con trỏ không chạy theo            */
static float len[3];

static float bias[3];             /* gyro nằm yên vẫn báo lệch chút ít: phải trừ đi */
static float tb[3];               /* tốc độ góc trung bình trong khoảng 0,1 giây    */
static int   dem_yen;             /* đã nằm yên bao nhiêu lần đo liên tiếp          */
static float du_x, du_y, du_cuon; /* phần lẻ chưa gửi cho máy tính                  */

/* coi tư thế hiện tại là nằm phẳng */
static void ve_phang(void)
{
    len[0] = len[1] = 0;
    len[2] = 1;
    g_roll = g_pitch = 0;
}

void Tilt_Recenter(void)
{
    ve_phang();
    g_yaw = 0;
    du_x = du_y = du_cuon = 0;
}

void Tilt_Start(const float b[3])
{
    for (int i = 0; i < 3; i++) { bias[i] = b[i]; tb[i] = 0; }
    dem_yen = 0;
    Tilt_Recenter();
}

/* ba số đều nhỏ hơn mức cho trước? */
static int deu_nho(const float *v, float muc)
{
    return fabsf(v[0]) < muc && fabsf(v[1]) < muc && fabsf(v[2]) < muc;
}

void Tilt_Update(const float gyro[3], float dt)
{
    float w[3], rung[3], x, y, z, dai;
    for (int i = 0; i < 3; i++) {
        w[i]    = gyro[i] - bias[i];
        tb[i]  += 0.1f * (w[i] - tb[i]);
        rung[i] = w[i] - tb[i];                        /* phần rung quanh trung bình */
    }

    /* 1. Mũi tên quay ngược với kit: mũi tên mới = mũi tên cũ + (mũi tên x góc vừa quay) */
    x = len[0] + (len[1]*w[2] - len[2]*w[1]) * dt * DO_SANG_RAD;
    y = len[1] + (len[2]*w[0] - len[0]*w[2]) * dt * DO_SANG_RAD;
    z = len[2] + (len[0]*w[1] - len[1]*w[0]) * dt * DO_SANG_RAD;
    dai = sqrtf(x*x + y*y + z*z);                      /* giữ độ dài mũi tên bằng 1 */
    len[0] = x / dai;  len[1] = y / dai;  len[2] = z / dai;

    /* 2. Mũi tên ngả bao nhiêu -> roll, pitch. Yaw thì cộng dồn tốc độ x thời gian */
    g_roll  = atan2f( len[1], len[2]) / DO_SANG_RAD;
    g_pitch = atan2f(-len[0], sqrtf(len[1]*len[1] + len[2]*len[2])) / DO_SANG_RAD;
    g_yaw  += w[2] * dt;

    /* 3. CHỐNG TRÔI. Gyro luôn sai một chút, cộng dồn mãi thì góc lệch dần:
     * a) Con trỏ đang đứng yên (góc trong vùng chết): kéo mũi tên từ từ về thẳng đứng.
     *    Phải kéo mãi về một phía nghĩa là độ lệch đã đổi, nên chỉnh luôn độ lệch */
    if (TU_VE_0 && fabsf(g_roll) < GOC_CHET && fabsf(g_pitch) < GOC_CHET) {
        len[0] *= 0.995f;
        len[1] *= 0.995f;
        bias[0] += 0.0001f * g_roll;
        bias[1] += 0.0001f * g_pitch;
    }
    if (TU_VE_0 && fabsf(g_yaw) < CUON_CHET) {                  /* yaw cũng vậy */
        g_yaw *= 0.995f;
        bias[2] += 0.0001f * g_yaw;
    }

    /* b) Hầu như không rung suốt 2 giây (tay người không giữ được vậy) = đang nằm trên
     *    bàn: số gyro báo lúc này chính là độ lệch, đo lại nó và cho góc về 0 */
    dem_yen = deu_nho(rung, 1.0f) && deu_nho(tb, 5.0f) ? dem_yen + 1 : 0;
    if (dem_yen >= 200) {
        dem_yen = 200;
        for (int i = 0; i < 3; i++) bias[i] += 0.02f * tb[i];
        if (TU_VE_0) ve_phang();
    }
}

/* bỏ vùng chết, nhân độ nhạy, giới hạn tốc độ tối đa */
static float toc_do(float v, float chet, float nhay, float max)
{
    float a = (fabsf(v) - chet) * nhay;
    if (a <= 0) return 0;
    if (a > max) a = max;
    return v > 0 ? a : -a;
}

/* Gói tin chỉ nhận số nguyên: giữ phần lẻ cho lần sau để chạy chậm vẫn mượt */
static int8_t lay_nguyen(float *du, float them)
{
    if (them == 0) { *du = 0; return 0; }
    *du += them;
    int n = (int)*du;
    if (n >  127) n =  127;
    if (n < -127) n = -127;
    *du -= n;
    return (int8_t)n;
}

motion_t Tilt_ToMouse(float dt)
{
    static int dang_cuon;
    motion_t m;
    float ngang = DOI_TRUC ? g_pitch : g_roll;
    float doc   = DOI_TRUC ? g_roll  : g_pitch;

    /* Mỗi lúc chỉ làm một việc, việc nào bắt đầu trước thì được làm tiếp: đang cuộn thì
     * con trỏ đứng yên, đang di chuyển con trỏ thì tay có xoay lệch cũng không cuộn */
    if (fabsf(g_yaw) < CUON_CHET)
        dang_cuon = 0;
    else if (fabsf(ngang) < GOC_CHET && fabsf(doc) < GOC_CHET)
        dang_cuon = 1;
    if (dang_cuon) ngang = doc = 0;

    m.x     = lay_nguyen(&du_x,    HUONG_X    * toc_do(ngang,      GOC_CHET,  DO_NHAY,      TOC_DO_MAX) * dt);
    m.y     = lay_nguyen(&du_y,    HUONG_Y    * toc_do(doc,        GOC_CHET,  DO_NHAY,      TOC_DO_MAX) * dt);
    m.wheel = lay_nguyen(&du_cuon, HUONG_CUON * (dang_cuon ? toc_do(g_yaw, CUON_CHET, DO_NHAY_CUON, CUON_MAX) : 0) * dt);
    return m;
}
