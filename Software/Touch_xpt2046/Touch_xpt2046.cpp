
#include "Touch_xpt2046.h"
#include "Adafruit_ST7796S_kbv.h"

#include <stdlib.h>
#include <math.h>
#include "gpio.h"
#include "spi.h"
#include "dwt.h"
// #include "lcd.h"

// Цвет кисти
#define WHITE 0xFFFF
#define BLACK 0x0000
#define BLUE 0x001F
#define BRED 0XF81F
#define GRED 0XFFE0
#define GBLUE 0X07FF
#define RED 0xF800
#define MAGENTA 0xF81F
#define GREEN 0x07E0
#define CYAN 0x7FFF
#define YELLOW 0xFFE0
#define BROWN 0XBC40 // (коричневый)
#define BRRED 0XFC07 // (коричнево-красный)
#define GRAY 0X8430  // (серый)

// (цвета интерфейса)
#define DARKBLUE 0X01CF  // (тёмно-синий)
#define LIGHTBLUE 0X7D7C // (светло-синий)
#define GRAYBLUE 0X5458  // (серо-синий)
//(три цвета выше — цвета панели)
#define LIGHTGREEN 0X841F // (светло-зелёный)
#define LIGHTGRAY 0XEF5B  // (светло-серый, панель)
#define LGRAY 0XC618      // (светло-серый, фон окна)
#define LGRAYBLUE 0XA651  // (светло-серо-синий, цвет среднего слоя)
#define LBBLUE 0X2B12     // (светло-коричнево-синий, инверсный цвет выбранного элемента)


#define TP_CS_CLR HAL_GPIO_WritePin(TCS_GPIO_Port, TCS_Pin, GPIO_PIN_RESET)
#define TP_CS_SET HAL_GPIO_WritePin(TCS_GPIO_Port, TCS_Pin, GPIO_PIN_SET)
#define TP_PEN (HAL_GPIO_ReadPin(TPEN_GPIO_Port, TPEN_Pin))
#define DELAY HAL_Delay

#if DISPLAY_DIRECTION == 1
static uint8_t CMD_RDX = 0X90;
static uint8_t CMD_RDY = 0XD0;
#else
static uint8_t CMD_RDX = TP_CMD_RDX;
static uint8_t CMD_RDY = TP_CMD_RDY;
#endif /* DISPLAY_DIRECTION */

#if USE_FreeRTOS
/* _m_tp_dev tp_dev =
    {
        TP_Init,
        TP_Scan,
        TP_Adjust,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
}; */

_m_tp_dev tp_dev =
    {
        TP_Init,
        TP_Scan,
        TP_Adjust,
        0,
        0,
        0,
        0,
        0,
        0.089485459,
        -0.068634182,
        -14,
        255,
        1,
};
#else
/* _m_tp_dev tp_dev =
    {
        TP_Init,
        TP_Scan,
        TP_Adjust,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
}; */
#endif /* USE_FreeRTOS */

Touch_xpt2046::Touch_xpt2046(Adafruit_ST7796S_kbv *d)
{
    x0 = 0;
    y0 = 0;
    x = 0;
    y = 0;
    sta = 0;
    xfac = -0.128392175;
    yfac = -0.0870105624;
    xoff = 512;
    yoff = 337;
    touchtype = 0;
    tft = d;
}

Touch_xpt2046::~Touch_xpt2046()
{
}

uint16_t TP_Read_AD(uint8_t cmd)
{
    uint8_t rxbuf[2];
    uint8_t txbuf[2];
    uint16_t result;
    txbuf[0] = 0;
    txbuf[1] = 0;
    TP_CS_CLR;
    HAL_SPI_Transmit(&hspi2, &cmd, 1, 10);
    DWT_Delay_us(6);
    HAL_SPI_TransmitReceive(&hspi2, txbuf, rxbuf, 2, 10);
    TP_CS_SET;
    result = rxbuf[0] << 8 | rxbuf[1];
    result >>= 3;
    result &= 0xfff;
    return result;
}

/*****************************************************************************
 * @name       :uint16_t TP_Read_XOY(uint8_t xy)
 * @date       :2022-11-20
 * @function   :Read the touch screen coordinates (x or y),
                                Read the READ_TIMES secondary data in succession
                                and sort the data in ascending order,
                                Then remove the lowest and highest number of LOST_VAL
                                and take the average
 * @parameters :xy:Read command(CMD_RDX/CMD_RDY)
 * @retvalue   :Read data
******************************************************************************/
#define READ_TIMES 5 // Number of reads
#define LOST_VAL 1   // Discard value
static uint16_t TP_Read_Data(uint8_t xy)
{
    uint16_t i, j;
    uint16_t buf[READ_TIMES];
    uint16_t sum = 0;
    uint16_t temp;
    for (i = 0; i < READ_TIMES; i++)
        buf[i] = TP_Read_AD(xy);
    for (i = 0; i < READ_TIMES - 1; i++) // sort
    {
        for (j = i + 1; j < READ_TIMES; j++)
        {
            if (buf[i] > buf[j]) // In ascending order
            {
                temp = buf[i];
                buf[i] = buf[j];
                buf[j] = temp;
            }
        }
    }
    sum = 0;
    for (i = LOST_VAL; i < READ_TIMES - LOST_VAL; i++)
        sum += buf[i];
    temp = sum / (READ_TIMES - 2 * LOST_VAL);
    return temp;
}

uint32_t Touch_xpt2046::TP_Read_Vbat(void)
{
    uint32_t res;
    res = TP_Read_Data(TP_CMD_VBAT);
    res = res * 2500 * 4 / 4096;
    return res;
}

uint16_t Touch_xpt2046::TP_Read_AUXIN(void)
{
    uint32_t res;
    res = TP_Read_Data(TP_CMD_AUXIN);
    return res;
}

uint16_t Touch_xpt2046::TP_Read_Temp(void)
{
    uint32_t res;
    res = TP_Read_Data(TP_CMD_TEMP0);
    return res;
}

/*****************************************************************************
 * @name       :uint8_t TP_Read_XY(uint16_t *x,uint16_t *y)
 * @date       :2022-11-20
 * @function   :Read touch screen x and y coordinates,
                                The minimum value can not be less than 100
 * @parameters :x:Read x coordinate of the touch screen
                                y:Read y coordinate of the touch screen
 * @retvalue   :0-fail,1-success
******************************************************************************/
uint8_t TP_Read_XY(uint16_t *x, uint16_t *y)
{
    uint16_t xtemp, ytemp;
    xtemp = TP_Read_Data(CMD_RDX);
    ytemp = TP_Read_Data(CMD_RDY);
    // if(xtemp<100||ytemp<100)return 0;//Reading failed
    *x = xtemp;
    *y = ytemp;
    return 1; // 读数成功
}

/*****************************************************************************
 * @name       :uint8_t TP_Read_XY2(uint16_t *x,uint16_t *y)
 * @date       :2022-11-20
 * @function   :Read the touch screen coordinates twice in a row,
                                and the deviation of these two times can not exceed ERR_RANGE,
                                satisfy the condition, then think the reading is correct,
                                otherwise the reading is wrong.
                                This function can greatly improve the accuracy.
 * @parameters :x:Read x coordinate of the touch screen
                                y:Read y coordinate of the touch screen
 * @retvalue   :0-fail,1-success
******************************************************************************/
#define ERR_RANGE 50 // Margin of error
uint8_t TP_Read_XY2(uint16_t *x, uint16_t *y)
{
    uint16_t x1, y1;
    uint16_t x2, y2;
    uint8_t flag;
    flag = TP_Read_XY(&x1, &y1);
    if (flag == 0)
        return (0);
    flag = TP_Read_XY(&x2, &y2);
    if (flag == 0)
        return (0);
    if (((x2 <= x1 && x1 < x2 + ERR_RANGE) || (x1 <= x2 && x2 < x1 + ERR_RANGE)) // 前后两次采样在+-50内
        && ((y2 <= y1 && y1 < y2 + ERR_RANGE) || (y1 <= y2 && y2 < y1 + ERR_RANGE)))
    {
        *x = (x1 + x2) / 2;
        *y = (y1 + y2) / 2;
        return 1;
    }
    else
        return 0;
}

/*****************************************************************************
 * @name       :uint8_t TP_Scan(uint8_t tp)
 * @date       :2022-11-20
 * @function   :Scanning touch event
 * @parameters :tp:0-screen coordinate
                                     1-Physical coordinates(For special occasions such as calibration)
 * @retvalue   :Current touch screen status,
                                0-no touch
                                1-touch
******************************************************************************/
uint8_t Touch_xpt2046::TP_Scan(uint8_t tp)
{
    if (TP_PEN == 0) // There is a button pressed
    {
        if (tp)
            TP_Read_XY2(&x, &y);      // Read physical coordinates Получить физические координаты
        else if (TP_Read_XY2(&x, &y)) // Read screen coordinates Получить координаты экрана
        {
            x = xfac * x + xoff; // Convert the result to screen coordinates Преобразовать результат в координаты экрана
            y = yfac * y + yoff;
        }
        if ((sta & TP_PRES_DOWN) == 0) // Not pressed before Не нажимался ранее
        {
            sta = TP_PRES_DOWN | TP_CATH_PRES; // Press the button Нажата кнопка
            x0 = x;                            // Record the coordinates when pressed for the first timeЗаписать координаты первого нажатия
            y0 = y;
        }
    }
    else
    {
        if (sta & TP_PRES_DOWN) // It was pressed before Он был нажат раньше
        {
            sta &= ~(1 << 7); // Mark button release Отметить кнопку как отпущенную
        }
        else // It hasn't been pressed before Раньше на нее никто не нажимал
        {
            x0 = 0;
            y0 = 0;
            x = 0xffff;
            y = 0xffff;
        }
    }
    return sta & TP_PRES_DOWN; // Return to the current touch screen state Возвращает текущее состояние сенсорного экрана
}

//////////////////////////////////////////////////////////////////////////
// Save in EEPROM The base address of the address interval inside occupies 13 bytes (RANGE:SAVE_ADDR_BASE~SAVE_ADDR_BASE+12)
#define SAVE_ADDR_BASE 40
/*****************************************************************************
 * @name       :void TP_Save_Adjdata(void)
 * @date       :2022-11-20
 * @function   :Save calibration parameters
 * @parameters :None
 * @retvalue   :None
 ******************************************************************************/
void TP_Save_Adjdata(void)
{
    // uint32_t temp;
    // //保存校正结果!
    // temp=tp_dev.xfac*100000000;//保存x校正因素
    // AT24CXX_WriteLenByte(SAVE_ADDR_BASE,temp,4);
    // temp=tp_dev.yfac*100000000;//保存y校正因素
    // AT24CXX_WriteLenByte(SAVE_ADDR_BASE+4,temp,4);
    // //保存x偏移量
    // AT24CXX_WriteLenByte(SAVE_ADDR_BASE+8,tp_dev.xoff,2);
    // //保存y偏移量
    // AT24CXX_WriteLenByte(SAVE_ADDR_BASE+10,tp_dev.yoff,2);
    // //保存触屏类型
    // AT24CXX_WriteOneByte(SAVE_ADDR_BASE+12,tp_dev.touchtype);
    // temp=0X0A;//标记校准过了
    // AT24CXX_WriteOneByte(SAVE_ADDR_BASE+13,temp);
}

/*****************************************************************************
 * @name       :uint8_t TP_Get_Adjdata(void)
 * @date       :2022-11-20
 * @function   :Gets the calibration values stored in the EEPROM
 * @parameters :None
 * @retvalue   :1-get the calibration values successfully
                                0-get the calibration values unsuccessfully and Need to recalibrate
******************************************************************************/
uint8_t TP_Get_Adjdata(void)
{
    // uint32_ttempfac;
    // tempfac=AT24CXX_ReadOneByte(SAVE_ADDR_BASE+13);//读取标记字,看是否校准过！
    // if(tempfac==0X0A)//触摸屏已经校准过了
    // {
    // 	tempfac=AT24CXX_ReadLenByte(SAVE_ADDR_BASE,4);
    // 	tp_dev.xfac=(float)tempfac/100000000;//得到x校准参数
    // 	tempfac=AT24CXX_ReadLenByte(SAVE_ADDR_BASE+4,4);
    // 	tp_dev.yfac=(float)tempfac/100000000;//得到y校准参数
    //     //得到x偏移量
    // 	tp_dev.xoff=AT24CXX_ReadLenByte(SAVE_ADDR_BASE+8,2);
    //     //得到y偏移量
    // 	tp_dev.yoff=AT24CXX_ReadLenByte(SAVE_ADDR_BASE+10,2);
    // 	tp_dev.touchtype=AT24CXX_ReadOneByte(SAVE_ADDR_BASE+12);//读取触屏类型标记
    // 	if(tp_dev.touchtype)//X,Y方向与屏幕相反
    // 	{
    // 		CMD_RDX=0X90;
    // 		CMD_RDY=0XD0;
    // 	}else				   //X,Y方向与屏幕相同
    // 	{
    // 		CMD_RDX=0XD0;
    // 		CMD_RDY=0X90;
    // 	}
    // 	return 1;
    // }
    return 0;
}

/*****************************************************************************
 * @name       :void TP_Drow_Touch_Point(uint16_t x,uint16_t y,uint16_t color)
 * @date       :2022-11-20
 * @function   :Draw a touch point,Used to calibrate
 * @parameters :x:Read x coordinate of the touch screen
                                y:Read y coordinate of the touch screen
                                color:the color value of the touch point
 * @retvalue   :None
******************************************************************************/
void Touch_xpt2046::TP_Drow_Touch_Point(uint16_t x, uint16_t y, uint16_t color)
{

    tft->drawLine(x - 12, y, x + 13, y, color); // Горизонтальная линия
    tft->drawLine(x, y - 12, x, y + 13, color); // Вертикальная линия
    tft->drawPoint(x + 1, y + 1, color);
    tft->drawPoint(x - 1, y + 1, color);
    tft->drawPoint(x + 1, y - 1, color);
    tft->drawPoint(x - 1, y - 1, color);
    tft->drawCircle(x, y, 6, color); // Нарисуйте центральный круг
}

/*****************************************************************************
 * @name       :void TP_Draw_Big_Point(uint16_t x,uint16_t y,uint16_t color)
 * @date       :2022-11-20
 * @function   :Draw a big point(2*2)
 * @parameters :x:Read x coordinate of the point
                                y:Read y coordinate of the point
                                color:the color value of the point
 * @retvalue   :None
******************************************************************************/
void Touch_xpt2046::TP_Draw_Big_Point(uint16_t x, uint16_t y, uint16_t color)
{
    tft->drawPoint(x, y, color); // центральная точка
    tft->drawPoint(x + 1, y, color);
    tft->drawPoint(x, y + 1, color);
    tft->drawPoint(x + 1, y + 1, color);
}

// 提示字符串
const uint8_t *TP_REMIND_MSG_TBL = (uint8_t *)"Please use the stylus click the cross on the screen.The cross will always move until the screen adjustment is completed.";

/*****************************************************************************
 * @name       :void TP_Adj_Info_Show(uint16_t x0,uint16_t y0,uint16_t x1,uint16_t y1,uint16_t x2,uint16_t y2,uint16_t x3,uint16_t y3,uint16_t fac)
 * @date       :2018-08-09
 * @function   :Display calibration results
 * @parameters :x0:the x coordinates of first calibration point
                                y0:the y coordinates of first calibration point
                                x1:the x coordinates of second calibration point
                                y1:the y coordinates of second calibration point
                                x2:the x coordinates of third calibration point
                                y2:the y coordinates of third calibration point
                                x3:the x coordinates of fourth calibration point
                                y3:the y coordinates of fourth calibration point
                                fac:calibration factor
 * @retvalue   :None
******************************************************************************/
void Touch_xpt2046::TP_Adj_Info_Show(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t x3, uint16_t y3, uint16_t fac)
{
    tft->showString(40, 140, (uint8_t *)"x1:", RED, WHITE, 16, 1);
    tft->showString(40 + 80, 140, (uint8_t *)"y1:", RED, WHITE, 16, 1);
    tft->showString(40, 160, (uint8_t *)"x2:", RED, WHITE, 16, 1);
    tft->showString(40 + 80, 160, (uint8_t *)"y2:", RED, WHITE, 16, 1);
    tft->showString(40, 180, (uint8_t *)"x3:", RED, WHITE, 16, 1);
    tft->showString(40 + 80, 180, (uint8_t *)"y3:", RED, WHITE, 16, 1);
    tft->showString(40, 200, (uint8_t *)"x4:", RED, WHITE, 16, 1);
    tft->showString(40 + 80, 200, (uint8_t *)"y4:", RED, WHITE, 16, 1);
    tft->showString(40, 220, (uint8_t *)"fac is:", RED, WHITE, 16, 1);
    tft->showIntNum(40 + 24, 140, x0, 4, RED, WHITE, 16);      // 显示数值
    tft->showIntNum(40 + 24 + 80, 140, y0, 4, RED, WHITE, 16); // 显示数值
    tft->showIntNum(40 + 24, 160, x1, 4, RED, WHITE, 16);      // 显示数值
    tft->showIntNum(40 + 24 + 80, 160, y1, 4, RED, WHITE, 16); // 显示数值
    tft->showIntNum(40 + 24, 180, x2, 4, RED, WHITE, 16);      // 显示数值
    tft->showIntNum(40 + 24 + 80, 180, y2, 4, RED, WHITE, 16); // 显示数值
    tft->showIntNum(40 + 24, 200, x3, 4, RED, WHITE, 16);      // 显示数值
    tft->showIntNum(40 + 24 + 80, 200, y3, 4, RED, WHITE, 16); // 显示数值
    tft->showIntNum(40 + 56, 220, fac, 3, RED, WHITE, 16);     // 显示数值,该数值必须在95~105范围之内.
}

/*****************************************************************************
 * @name       :void TP_Adjust(void)
 * @date       :2022-11-20
 * @function   :Calibration touch screen and Get 4 calibration parameters
 * @parameters :None
 * @retvalue   :None
 ******************************************************************************/
void Touch_xpt2046::TP_Adjust(void)
{
    uint16_t pos_temp[4][2]; // 坐标缓存值
    uint8_t cnt = 0;
    uint16_t d1, d2;
    uint32_t tem1, tem2;
    double fac;
    uint16_t outtime = 0;
    cnt = 0;
    uint16_t POINT_COLOR = ST7796S_BLUE;
    uint16_t BACK_COLOR = ST7796S_WHITE;

    tft->clearScreen(ST7796S_WHITE);
    POINT_COLOR = ST7796S_RED;
    tft->clearScreen(ST7796S_WHITE);
    POINT_COLOR = ST7796S_BLACK;
    tft->showString(10, 40, (uint8_t *)"Please use the stylus click", POINT_COLOR, BACK_COLOR, 16, 1); // 显示提示信息
    tft->showString(10, 56, (uint8_t *)"the cross on the screen.", POINT_COLOR, BACK_COLOR, 16, 1);    // 显示提示信息
    tft->showString(10, 72, (uint8_t *)"The cross will always move", POINT_COLOR, BACK_COLOR, 16, 1);  // 显示提示信息
    tft->showString(10, 88, (uint8_t *)"until the screen adjustment", POINT_COLOR, BACK_COLOR, 16, 1); // 显示提示信息
    tft->showString(10, 104, (uint8_t *)"is completed.", POINT_COLOR, BACK_COLOR, 16, 1);              // 显示提示信息

    TP_Drow_Touch_Point(20, 20, RED); // Draw point 1
    sta = 0;                          // Устранение триггерного сигнала
    xfac = 0;                         // xfac используется для обозначения того, был ли прибор откалиброван, поэтому перед калибровкой его необходимо очистить!Чтобы не совершать ошибок
    while (1)                         // Если она не будет нажата в течение 10 секунд подряд, программа автоматически отключится
    {
        TP_Scan(1);                       // Сканировать физические координаты
        if ((sta & 0xc0) == TP_CATH_PRES) // Кнопка была нажата один раз (в этот момент кнопка была отпущена.)
        {
            outtime = 0;
            sta &= ~(1 << 6); // The mark button has been processed.

            pos_temp[cnt][0] = x;
            pos_temp[cnt][1] = y;
            cnt++;
            switch (cnt)
            {
            case 1:
                TP_Drow_Touch_Point(20, 20, ST7796S_WHITE);          // Clear point 1
                TP_Drow_Touch_Point(tft->get_width() - 20, 20, RED); // Draw point 2
                break;
            case 2:
                TP_Drow_Touch_Point(tft->get_width() - 20, 20, ST7796S_WHITE); // Clear point 2
                TP_Drow_Touch_Point(20, tft->get_height() - 20, ST7796S_RED);  // Draw point 3
                break;
            case 3:
                TP_Drow_Touch_Point(20, tft->get_height() - 20, ST7796S_WHITE);          // Clear point 3
                TP_Drow_Touch_Point(tft->get_width() - 20, tft->get_height() - 20, RED); // Draw point 4
                break;
            case 4: // All four points have been obtained
                    // Opposite sides are equal
                tem1 = abs(pos_temp[0][0] - pos_temp[1][0]); // x1-x2
                tem2 = abs(pos_temp[0][1] - pos_temp[1][1]); // y1-y2
                tem1 *= tem1;
                tem2 *= tem2;
                d1 = sqrt(tem1 + tem2); // get 1,2 The distance

                tem1 = abs(pos_temp[2][0] - pos_temp[3][0]); // x3-x4
                tem2 = abs(pos_temp[2][1] - pos_temp[3][1]); // y3-y4
                tem1 *= tem1;
                tem2 *= tem2;
                d2 = sqrt(tem1 + tem2); // get 3,4 The distance
                fac = (float)d1 / d2;
                if (fac < 0.95 || fac > 1.05 || d1 == 0 || d2 == 0) // Unqualified
                {
                    cnt = 0;
                    TP_Drow_Touch_Point(tft->get_width() - 20, tft->get_height() - 20, WHITE);                                                                                   // 清除点4
                    TP_Drow_Touch_Point(20, 20, RED);                                                                                                                            // 画点1
                    TP_Adj_Info_Show(pos_temp[0][0], pos_temp[0][1], pos_temp[1][0], pos_temp[1][1], pos_temp[2][0], pos_temp[2][1], pos_temp[3][0], pos_temp[3][1], fac * 100); // 显示数据
                    continue;
                }
                tem1 = abs(pos_temp[0][0] - pos_temp[2][0]); // x1-x3
                tem2 = abs(pos_temp[0][1] - pos_temp[2][1]); // y1-y3
                tem1 *= tem1;
                tem2 *= tem2;
                d1 = sqrt(tem1 + tem2); // Get a distance of 1,3

                tem1 = abs(pos_temp[1][0] - pos_temp[3][0]); // x2-x4
                tem2 = abs(pos_temp[1][1] - pos_temp[3][1]); // y2-y4
                tem1 *= tem1;
                tem2 *= tem2;
                d2 = sqrt(tem1 + tem2); // Get a distance of 2,4
                fac = (float)d1 / d2;
                if (fac < 0.95 || fac > 1.05) // Unqualified
                {
                    cnt = 0;
                    TP_Drow_Touch_Point(tft->get_width() - 20, tft->get_height() - 20, WHITE);                                                                                   // 清除点4
                    TP_Drow_Touch_Point(20, 20, RED);                                                                                                                            // 画点1
                    TP_Adj_Info_Show(pos_temp[0][0], pos_temp[0][1], pos_temp[1][0], pos_temp[1][1], pos_temp[2][0], pos_temp[2][1], pos_temp[3][0], pos_temp[3][1], fac * 100); // 显示数据
                    continue;
                } // Correct

                // Equal diagonals
                tem1 = abs(pos_temp[1][0] - pos_temp[2][0]); // x1-x3
                tem2 = abs(pos_temp[1][1] - pos_temp[2][1]); // y1-y3
                tem1 *= tem1;
                tem2 *= tem2;
                d1 = sqrt(tem1 + tem2); // Get a distance of 1,4

                tem1 = abs(pos_temp[0][0] - pos_temp[3][0]); // x2-x4
                tem2 = abs(pos_temp[0][1] - pos_temp[3][1]); // y2-y4
                tem1 *= tem1;
                tem2 *= tem2;
                d2 = sqrt(tem1 + tem2); // Get a distance of 2,3
                fac = (float)d1 / d2;
                if (fac < 0.95 || fac > 1.05) // Unqualified
                {
                    cnt = 0;
                    TP_Drow_Touch_Point(tft->get_width() - 20, tft->get_height() - 20, WHITE);                                                                                   // 清除点4
                    TP_Drow_Touch_Point(20, 20, RED);                                                                                                                            // 画点1
                    TP_Adj_Info_Show(pos_temp[0][0], pos_temp[0][1], pos_temp[1][0], pos_temp[1][1], pos_temp[2][0], pos_temp[2][1], pos_temp[3][0], pos_temp[3][1], fac * 100); // 显示数据
                    continue;
                } // Correct
                // Calculation result
                xfac = (float)(tft->get_width() - 40) / (pos_temp[1][0] - pos_temp[0][0]); // get xfac
                xoff = (tft->get_width() - xfac * (pos_temp[1][0] + pos_temp[0][0])) / 2;  // get xoff

                yfac = (float)(tft->get_height() - 40) / (pos_temp[2][1] - pos_temp[0][1]); // get yfac
                yoff = (tft->get_height() - yfac * (pos_temp[2][1] + pos_temp[0][1])) / 2;  // get yoff
                if (fabs(xfac) > 2 || fabs(yfac) > 2)                                       // The touch screen is the opposite of the preset
                {
                    cnt = 0;
                    TP_Drow_Touch_Point(tft->get_width() - 20, tft->get_height() - 20, WHITE); // Clear point 4
                    TP_Drow_Touch_Point(20, 20, RED);                                          // Draw point 1
                    tft->showString(40, 26, (uint8_t *)"TP Need readjust!", POINT_COLOR, BACK_COLOR, 16, 1);
                    touchtype = !touchtype; // Modify the touch screen type.
                    if (touchtype)          // The X, Y directions are opposite to the screen
                    {
                        CMD_RDX = 0X90;
                        CMD_RDY = 0XD0;
                    }
                    else // X, Y direction is the same as the screen
                    {
                        CMD_RDX = 0XD0;
                        CMD_RDY = 0X90;
                    }
                    continue;
                }
                POINT_COLOR = BLUE;
                tft->clearScreen(WHITE);                                                                        // Clear screen
                tft->showString(35, 110, (uint8_t *)"Touch Screen Adjust OK!", POINT_COLOR, BACK_COLOR, 16, 1); // Correction completed

#if USE_FreeRTOS
                vTaskDelay(pdMS_TO_TICKS(1000));
#else
                DELAY(1000);
#endif /* USE_FreeRTOS */

                TP_Save_Adjdata();
                tft->clearScreen(WHITE); // Clear screen
                return;                  // Correction completed
            }
        }

#if USE_FreeRTOS
        vTaskDelay(pdMS_TO_TICKS(10));
#else
        DELAY(10);
#endif /* USE_FreeRTOS */

        outtime++;
        if (outtime > 1000)
        {
            TP_Get_Adjdata();
            break;
        }
    }
}

#if USE_FreeRTOS
/*****************************************************************************
 * @name       :uint8_t TP_Init(void)
 * @date       :2022-11-20
 * @function   :Initialization touch screen
 * @parameters :None
 * @retvalue   :0-no calibration
                                1-Has been calibrated
******************************************************************************/
uint8_t TP_Init(void)
{
    tp_state = 1;
    TP_Read_XY(&tp_dev.x, &tp_dev.y); // 第一次读取初始化
    if (TP_Get_Adjdata())
        return 0; // 已经校准
    else          // 未校准?
    {
        TP_Adjust(); // 屏幕校准 Калибровка экрана
        TP_Save_Adjdata();
    }
    TP_Get_Adjdata();
    tp_state = 0;
    return 1;
}
#else

/*****************************************************************************
 * @name       :uint8_t TP_Init(void)
 * @date       :2022-11-20
 * @function   :Initialization touch screen
 * @parameters :None
 * @retvalue   :0-no calibration
                                1-Has been calibrated
******************************************************************************/
uint8_t Touch_xpt2046::TP_Init(void)
{
    TP_Read_XY(&x, &y); // First read initialization Инициализация первого чтения
    if (TP_Get_Adjdata())
        return 0; // Calibrated
    else          // Uncalibrated?
    {
        TP_Adjust(); // Screen calibration
        TP_Save_Adjdata();
    }
    TP_Get_Adjdata();
    return 1;
}

uint16_t Touch_xpt2046::get_x()
{
    return x;
}

uint16_t Touch_xpt2046::get_y()
{
    return y;
}

uint16_t Touch_xpt2046::get_sta()
{
    return sta;
}

#endif /* USE_FreeRTOS */
