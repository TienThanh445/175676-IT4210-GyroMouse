/* ================= TẤT CẢ CHỖ CẦN CHỈNH NẰM Ở FILE NÀY ================= */
#ifndef CONFIG_H
#define CONFIG_H

/* HƯỚNG: nếu con trỏ chạy ngược thì đổi 1 thành -1.
 * Nếu nghiêng ngang mà con trỏ lại chạy dọc thì đổi DOI_TRUC thành 1. */
#define DOI_TRUC      0
#define HUONG_X       -1
#define HUONG_Y       1
#define HUONG_CUON    1

/* ĐỘ NHẠY CON TRỎ */
#define GOC_CHET      4.0f     /* nghiêng dưới mức này (độ) thì con trỏ đứng yên */
#define DO_NHAY       40.0f    /* mỗi độ nghiêng thêm = bấy nhiêu đơn vị/giây    */
#define TOC_DO_MAX    1200.0f  /* tốc độ tối đa của con trỏ (đơn vị/giây)        */

/* CUỘN TRANG: xoay lệch rồi GIỮ thì cuộn đều, xoay về giữa thì dừng */
#define CUON_CHET     8.0f     /* xoay lệch dưới mức này (độ) thì không cuộn     */
#define DO_NHAY_CUON  0.5f     /* mỗi độ xoay thêm = bấy nhiêu nấc cuộn/giây     */
#define CUON_MAX      12.0f    /* số nấc cuộn tối đa mỗi giây                    */

/* TỰ VỀ 0 (chống trôi): góc tự về 0 khi con trỏ đang đứng yên hoặc khi kit nằm yên
 * trên bàn 2 giây. Đổi thành 0 để tắt, ví dụ khi muốn đo xem góc trôi bao nhiêu. */
#define TU_VE_0       1

#endif
