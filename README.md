# CHUỘT MÁY TÍNH CÂN BẰNG

Đồ án môn Hệ nhúng IT4210, đề tài 12. Kit STM32F429I-DISC1 trở thành một con chuột USB, điều khiển bằng cách nghiêng và xoay kit.

## GIỚI THIỆU

**Đề bài:** dùng STM32F429 và cảm biến gyro làm chuột máy tính. Đọc góc nghiêng theo 3 trục, đổi roll và pitch thành tốc độ di chuyển con trỏ theo X, Y, dùng yaw để cuộn trang.

**Hướng tiếp cận:** kit tự khai báo với máy tính là một con chuột USB (lớp HID), nên không cần cài driver. Mỗi 10 ms, kit đọc cảm biến gyro có sẵn trên mạch, tính góc nghiêng rồi gửi một gói tin chuột 4 byte.

**Sản phẩm:**

1. Nghiêng kit sang ngang hoặc ra trước/sau thì con trỏ chạy theo hướng đó. Nghiêng càng nhiều chạy càng nhanh, để phẳng thì dừng.
2. Xoay kit trên mặt phẳng ngang rồi giữ thì trang web cuộn đều, xoay càng nhiều cuộn càng nhanh. Xoay về giữa thì dừng.
3. Nhấn nhanh nút B1 để click trái, giữ 1 giây để đặt lại tư thế gốc.
4. Góc tự về 0 khi con trỏ đang đứng yên hoặc khi đặt kit xuống bàn, để chống trôi.

### Video demo

*(Chưa có, sẽ bổ sung)*

### Ảnh sản phẩm

*(Chưa có, sẽ bổ sung vào thư mục `images`)*

## TÁC GIẢ

- Tên nhóm: ......

| STT | Họ tên | MSSV | Công việc |
|--:|--|--|--|
| 1 | | | |
| 2 | | | |
| 3 | | | |
| 4 | | | |

## MÔI TRƯỜNG HOẠT ĐỘNG

- Kit: STM32F429I-DISC1
- Phần mềm: STM32CubeMX 6.18.1, STM32CubeIDE 2.2.0, thư viện HAL STM32Cube FW_F4 1.28.3

| STT | Tên linh kiện | Ý nghĩa |
|--:|--|--|
| 1 | Kit STM32F429I-DISC1 | Xử lý chính, có sẵn cổng USB USER |
| 2 | Gyro I3G4250D (hàn sẵn trên kit) | Đo tốc độ góc theo 3 trục |
| 3 | Nút B1 (có sẵn) | Click trái, đặt lại tư thế gốc |
| 4 | LED xanh, LED đỏ (có sẵn) | Báo sẵn sàng, báo lỗi cảm biến |
| 5 | Cáp mini-USB | Cấp nguồn, nạp chương trình, cổng COM |
| 6 | Cáp micro-USB | Đường dữ liệu của chuột |

## SƠ ĐỒ SCHEMATIC

Không cần nối thêm dây nào ngoài 2 cáp USB. Các chân dưới đây đã được nối sẵn trên kit.

| STM32F429 | Module ngoại vi |
|--|--|
| PF7, PF8, PF9 (SPI5) | SCK, MISO, MOSI của gyro |
| PC1 | CS của gyro |
| PC2 | CS của màn hình, luôn giữ mức cao vì dùng chung SPI5 |
| PB14, PB15, PB13 | D-, D+, VBUS của cổng USB USER |
| PA0 | Nút B1 |
| PG13, PG14 | LED xanh, LED đỏ |
| PA9, PA10 (USART1) | Cổng COM ảo của ST-LINK |

## TÍCH HỢP HỆ THỐNG

**Phần cứng**

- Gyro: đo tốc độ quay của kit.
- STM32F429: tính góc, tạo gói tin chuột.
- Máy tính: nhận kit như một con chuột thông thường.

**Phần mềm** (đều chạy trên STM32, trong `Core/Src` và `Core/Inc`)

| File | Vai trò |
|--|--|
| `config.h` | Hướng, độ nhạy và công tắc chống trôi |
| `gyro.c` | Đọc gyro qua SPI5 |
| `tilt.c` | Tính góc nghiêng, đổi góc thành chuyển động |
| `app.c` | Ghép tất cả: cảm biến, nút, LED, USB, UART |

```
gyro.c: tốc độ góc ──> tilt.c: góc ──> tilt.c: tốc độ con trỏ ──> app.c: gói 4 byte ──> USB HID
```

**Cách tính góc.** Gyro chỉ cho biết kit đang quay nhanh bao nhiêu, không cho biết đang nghiêng bao nhiêu. Chương trình nhớ một "mũi tên" luôn chỉ thẳng lên trời: kit quay bao nhiêu thì mũi tên (nhìn từ kit) quay ngược lại bấy nhiêu. Mũi tên ngả khỏi trục Z của kit bao nhiêu độ thì kit đang nghiêng bấy nhiêu độ. Cách này cho kết quả đúng cả khi vừa nghiêng vừa xoay ngang; nếu chỉ cộng dồn riêng từng trục thì xoay ngang lúc đang nghiêng sẽ sinh ra góc sai.

**Chống trôi.** Gyro luôn sai một chút, cộng dồn lâu thì góc lệch dần. Có 5 biện pháp:

| Khi nào | Làm gì |
|--|--|
| Lúc khởi động | Đo độ lệch của gyro trong 2 giây rồi trừ đi |
| Con trỏ đang đứng yên (nghiêng dưới 4 độ) | Kéo roll, pitch từ từ về 0, chỉnh dần độ lệch |
| Trang không cuộn (xoay lệch dưới 8 độ) | Kéo yaw từ từ về 0, chỉnh dần độ lệch |
| Kit nằm yên trên bàn 2 giây | Đo lại độ lệch, đưa roll và pitch về 0 |
| Người dùng giữ B1 1 giây | Đặt lại tư thế gốc |

**Cuộn trang.** Ban đầu nhóm cho cuộn theo *tốc độ* xoay, nhưng khi xoay kit về vị trí cũ để xoay tiếp thì trang bị cuộn ngược lại, và dây cáp không cho xoay nhiều. Vì vậy đổi sang cuộn theo *góc* đang giữ, giống cần điều khiển: lệch khỏi giữa thì cuộn, về giữa thì dừng.

Mỗi lúc chỉ làm một việc: đang cuộn thì con trỏ đứng yên, đang di chuyển con trỏ thì không cuộn.

## CẤU TRÚC REPO

| Đường dẫn | Nội dung |
|--|--|
| `Core/Src`, `Core/Inc` | Code của nhóm: `app`, `tilt`, `gyro`, `config`. `main.c` do CubeMX sinh, nhóm chỉ thêm 3 dòng |
| `images` | Ảnh và video sản phẩm |
| `ChuotCanBang.ioc` | Cấu hình chân và ngoại vi, mở bằng STM32CubeMX |
| `USB_DEVICE`, `Middlewares`, `Drivers` | Thư viện USB HID và HAL do CubeMX sinh |

## ĐẶC TẢ HÀM

```C
/** Khởi động cảm biến. Trả về HAL_OK nếu đúng cảm biến và cấu hình xong */
HAL_StatusTypeDef Gyro_Init(void);

/** Đọc cảm biến
 *  @param gyro  kết quả: tốc độ góc X, Y, Z (độ/giây)  */
HAL_StatusTypeDef Gyro_Read(float gyro[3]);

/** Bắt đầu tính góc
 *  @param bias  độ lệch của gyro khi nằm yên  */
void Tilt_Start(const float bias[3]);

/** Cập nhật góc nghiêng
 *  @param gyro  tốc độ góc vừa đọc
 *  @param dt    thời gian từ lần đọc trước (giây)  */
void Tilt_Update(const float gyro[3], float dt);

/** Lấy tư thế hiện tại làm gốc (góc = 0) */
void Tilt_Recenter(void);

/** Đổi góc hiện tại thành số bước di chuyển X, Y và số nấc cuộn */
motion_t Tilt_ToMouse(float dt);

/** Tìm cảm biến, đo độ lệch trong 2 giây. Gọi một lần trước while(1) */
void App_Init(void);

/** Một vòng làm việc 10 ms. Gọi liên tục trong while(1) */
void App_Loop(void);
```

## CÁCH CHẠY

1. Tải repo về, mở STM32CubeIDE, chọn *File > Import > Existing Projects into Workspace* rồi chỉ tới thư mục vừa tải.
2. Cắm cổng mini-USB (USB ST-LINK), bấm *Run* để nạp. Lần đầu nếu hiện hộp thoại cấu hình thì bấm OK.
3. Để kit nằm yên, phẳng trên bàn khoảng 3 giây đến khi **LED xanh sáng**. LED đỏ nháy là không thấy cảm biến.
4. Cắm cổng micro-USB (USB USER) vào máy tính.
5. Ngay trước khi trình diễn, đặt kit phẳng và giữ B1 trong 1 giây để cả ba góc về 0.
6. Muốn xem số liệu, mở cổng COM của ST-LINK ở tốc độ 115200. Mỗi dòng gồm `roll,pitch,yaw` (độ).

Nếu con trỏ chạy ngược hướng, đổi `HUONG_X`, `HUONG_Y`, `HUONG_CUON` trong `Core/Inc/config.h` từ 1 thành -1. Nếu hai trục bị đổi chỗ, đặt `DOI_TRUC` thành 1.

## KẾT QUẢ

*(Chưa đo trên kit thật, sẽ bổ sung)*

| Phép thử | Tắt chống trôi (`TU_VE_0 = 0`) | Bật chống trôi (`TU_VE_0 = 1`) |
|--|--|--|
| Cầm phẳng trên tay 60 giây: roll, pitch lệch bao nhiêu độ | | |
| Dùng liên tục 3 phút rồi để phẳng: lệch bao nhiêu độ | | |
| Con trỏ có tự chạy khi đã để phẳng không | | |
