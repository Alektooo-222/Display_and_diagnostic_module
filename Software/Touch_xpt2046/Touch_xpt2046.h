#ifndef __TOUCH_H__
#define __TOUCH_H__

#include <cstdint>

#include "lcd_config.h"
#include "Adafruit_ST7796S_kbv.h"

#if USE_FreeRTOS
extern uint8_t tp_state;
#endif

#define TP_PRES_DOWN 0x80 // The touch screen is pressed Нажата клавиша на сенсорном экране
#define TP_CATH_PRES 0x40 // A button is pressed Нажата кнопка

// bit2 = 1,enable 2.5V Vref output
#define TP_CMD_RDX (0xD2)
#define TP_CMD_RDY (0x92)
#define TP_CMD_VBAT (0xA6)
#define TP_CMD_TEMP0 (0x86)
#define TP_CMD_TEMP1 (0xF6)
#define TP_CMD_AUXIN (0xE6)

class Touch_xpt2046
{
private:
    uint16_t x0; // Исходные координаты (координаты при первом нажатии)
    uint16_t y0;
    uint16_t x; // Текущие координаты (координаты сенсорного экрана во время данного сканирования)
    uint16_t y;
    uint8_t sta; // Состояние пера
                 // b7: Нажмите 1/отпустите 0;
                 // b6:0, кнопка не нажата; 1, кнопка нажата.
    ////////////////////////Параметры калибровки сенсорного экрана/////////////////////////
    float xfac;
    float yfac;
    short xoff;
    short yoff;
    // Новые параметры необходимо использовать, когда левая и правая части сенсорного экрана полностью меняются местами.
    // Когда touchtype=0, он подходит для TP с координатами X слева и справа и координатами Y сверху и снизу.
    // Когда touchtype=1, он подходит для TP с координатами Y слева и справа и координатами X сверху и снизу.
    uint8_t touchtype;
    Adafruit_ST7796S_kbv * tft;

public:
    Touch_xpt2046(Adafruit_ST7796S_kbv *);
    ~Touch_xpt2046();

    uint16_t TP_Read_AD(uint8_t cmd);
    uint8_t TP_Init(void);
    void TP_Adjust(void);
    uint8_t TP_Scan(uint8_t tp);
    uint32_t TP_Read_Vbat(void);
    uint16_t TP_Read_AUXIN(void);
    uint16_t TP_Read_Temp(void);
    void TP_Draw_Big_Point(uint16_t x, uint16_t y, uint16_t color);
    void TP_Drow_Touch_Point(uint16_t x, uint16_t y, uint16_t color);
    void TP_Adj_Info_Show(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t x3, uint16_t y3, uint16_t fac);
    uint16_t get_x();
    uint16_t get_y();
    uint16_t get_sta();
};

#endif
