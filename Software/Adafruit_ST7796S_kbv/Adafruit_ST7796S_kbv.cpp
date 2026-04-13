/*!
 * These displays use SPI to communicate, 4 or 5 pins are required
 * to interface (RST is optional).
 *
 * Adafruit invests time and resources providing this open source code,
 * please support Adafruit and open-source hardware by purchasing
 * products from Adafruit!
 *
 * @section dependencies Dependencies
 *
 * This library depends on <a href="https://github.com/adafruit/Adafruit_GFX">
 * Adafruit_GFX</a> being present on your system. Please make sure you have
 * installed the latest version before using this library.
 *
 * @section author Author
 *
 * Written by Limor "ladyada" Fried for Adafruit Industries.
 *
 * @section license License
 *
 * BSD license, all text here must be included in any redistribution.
 *
 */

#include "Adafruit_ST7796S_kbv.h"
#ifndef ARDUINO_STM32_FEATHER
// #include "pins_arduino.h"
#ifndef RASPI
// #include "wiring_private.h"
#endif
#endif
#include <limits.h>

#include "spi.h"
#include "main.h"
#include "lcdfont.h"

#define LCD_CS_LOW() HAL_GPIO_WritePin(DIS_CS_GPIO_Port, DIS_CS_Pin, GPIO_PIN_RESET)
#define LCD_CS_HIGH() HAL_GPIO_WritePin(DIS_CS_GPIO_Port, DIS_CS_Pin, GPIO_PIN_SET)

#define LCD_DC_LOW() HAL_GPIO_WritePin(DIS_DC_GPIO_Port, DIS_DC_Pin, GPIO_PIN_RESET)
#define LCD_DC_HIGH() HAL_GPIO_WritePin(DIS_DC_GPIO_Port, DIS_DC_Pin, GPIO_PIN_SET)

#if defined(ARDUINO_ARCH_ARC32) || defined(ARDUINO_MAXIM)
#define SPI_DEFAULT_FREQ 16000000
// Teensy 3.0, 3.1/3.2, 3.5, 3.6
#elif defined(__MK20DX128__) || defined(__MK20DX256__) || \
    defined(__MK64FX512__) || defined(__MK66FX1M0__)
#define SPI_DEFAULT_FREQ 40000000
#elif defined(__AVR__) || defined(TEENSYDUINO)
#define SPI_DEFAULT_FREQ 8000000
#elif defined(ESP8266) || defined(ESP32)
#define SPI_DEFAULT_FREQ 40000000
#elif defined(RASPI)
#define SPI_DEFAULT_FREQ 80000000
#elif defined(ARDUINO_ARCH_STM32F1)
#define SPI_DEFAULT_FREQ 36000000
#else
#define SPI_DEFAULT_FREQ 24000000 ///< Default SPI data clock frequency
#endif

#define MADCTL_MY 0x80  ///< Bottom to top
#define MADCTL_MX 0x40  ///< Right to left
#define MADCTL_MV 0x20  ///< Reverse Mode
#define MADCTL_ML 0x10  ///< LCD refresh Bottom to top
#define MADCTL_RGB 0x00 ///< Red-Green-Blue pixel order
#define MADCTL_BGR 0x08 ///< Blue-Green-Red pixel order
#define MADCTL_MH 0x04  ///< LCD refresh right to left

/**************************************************************************/
/*!
    @brief  Instantiate Adafruit ST7796S driver with hardware SPI using the
            default SPI peripheral.*/
Adafruit_ST7796S_kbv::Adafruit_ST7796S_kbv() {}

// clang-format off
static const uint8_t initcmd[] = {
    //  (COMMAND_BYTE), n, data_bytes....
    0x01, 0x80,         // Soft reset, then delay 150 ms
    0xF0, 1, 0xC3,              // ?? Unlock Manufacturer 
    0xF0, 1, 0x96,
#if 0
#elif 0  //LCDWIKI
				0x36, 1, 0x68,
				0x3A, 1, 0x05,
		0		0xB0, 1, 0x80, 
				0xB6, 2, 0x00, 0x02,
				0xB5, 4, 0x02, 0x03, 0x00, 0x04,
				0xB1, 2, 0x80, 0x10, 
				0xB4, 1, 0x00,
				0xB7, 1, 0xC6,
				0xC5, 1, 0x24,
				0xE4, 1, 0x31,
				0xE8, 8, 0x40, 0x8A, 0x00, 0x00, 0x29, 0x19, 0xA5, 0x33,
				0xC2, 1, 0xA7,
				0xE0, 14, 0xF0, 0x09, 0x13, 0x12, 0x12, 0x2B, 0x3C, 0x44, 0x4B, 0x1B, 0x18, 0x17, 0x1D, 0x21,
				0xE1, 14, 0xF0, 0x09, 0x13, 0x0C, 0x0D, 0x27, 0x3B, 0x44, 0x4D, 0x0B, 0x17 ,0x17, 0x1D, 0x21,				
				0x36, 1, 0x48,

#elif 0  //TFT_eSPI
    0x36, 1, 0x48,
    0x3A, 1, 0x05,              //Interlace Pixel Format [XX]
    0xB4, 1, 0x01,              //Inversion Control [01]
    0xB6, 3, 0x80, 0x02, 0x3B,  // Display Function Control [80 02 3B]
    0xE8, 8, 0x40, 0x8A, 0x00, 0x00, 0x29, 0x19, 0xA5, 0x33,   //Adjustment Control 3 [40 8A 00 00 25 0A 38 33]
    0xC1, 1, 0x06,              //Power Control 2 [13]
    0xC2, 1, 0xA7,              //Power Control 3 [A?]
    0xC5, 1, 0x18,              //VCOM=0.9 [1C]
    //0x11, 0x80,                 //delay 150 ms
    (0xE0), 14, 0xF0, 0x09, 0x0B, 0x06, 0x04, 0x15, 0x2F, 0x54, 0x42, 0x3C, 0x17, 0x14, 0x18, 0x1B,     //PVGAMCTRL: Positive Voltage Gamma control
    (0xE1), 14, 0xE0, 0x09, 0x0B, 0x06, 0x04, 0x03, 0x2B, 0x43, 0x42, 0x3B, 0x16, 0x14, 0x17, 0x1B,     //NVGAMCTRL: Negative Voltage Gamma control
#else
//    0xC0, 2, 0x10, 0x10,        //Power Control 1 [80 25]
//    0xC1, 1, 0x41,              //Power Control 2 [13]
    0xC5, 1, 0x1C,              //VCOM  Control 1 [1C]
    0x36, 1, 0x48,              //Memory Access [00]
    0x3A, 1, 0x55,              //565
    0xB0, 1, 0x80,              //Interface     [00]
    //0xB1, 2, 0xB0, 0x11,        //Frame Rate Control [A0 10]
    0xB4, 1, 0x01,              //Inversion Control [01]
    0xB6, 3, 0x80, 0x02, 0x3B,  // Display Function Control [80 02 3B] .kbv SS=1, NL=480
    0xB7, 1, 0xC6,              //Entry Mode      [06]
//    0x3A, 1, 0x66,              //Interlace Pixel Format [XX]
//    0xF7, 4, 0xA9, 0x51, 0x2C, 0x82,    //Adjustment Control 3 [A9 51 2C 82]
#endif
    0xF0, 1, 0x69,              //?? lock manufacturer commands
    0xF0, 1, 0x3C,              //
    0x11, 0x80, // Exit Sleep, then delay 150 ms
    0x29, 0x80, // Main screen turn on, delay 150 ms
  0x00                                   // End of list
};
// clang-format on

void writeCommand(uint8_t cmd)
{
  LCD_CS_LOW();

  /* SPI_DC_LOW(); */
  LCD_DC_LOW();

  /* spiWrite(cmd); */
  HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);

  /* SPI_DC_HIGH(); */
  LCD_DC_HIGH();
}

/*!
 @brief   Adafruit_SPITFT Send Command handles complete sending of commands and
 data
 @param   commandByte       The Command Byte
 @param   dataBytes         A pointer to the Data bytes to send
 @param   numDataBytes      The number of bytes we should send
 */
void sendCommand(uint8_t commandByte, const uint8_t *dataBytes = 0, uint8_t numDataBytes = 0)
{
  LCD_CS_LOW();
  LCD_DC_LOW();
  HAL_SPI_Transmit(&hspi1, &commandByte, 1, 100);
  LCD_DC_HIGH();

  for (int i = 0; i < numDataBytes; i++)
  {
    HAL_SPI_Transmit(&hspi1, dataBytes, 1, 100);
    dataBytes++;
  }
  LCD_CS_HIGH();
}

/**************************************************************************/
/*!
    @brief   Initialize ST7796S chip
    Connects to the ST7796S over SPI and sends initialization procedure commands
    @param    freq  Desired SPI clock frequency
*/
/**************************************************************************/
/* void Adafruit_ST7796S_kbv::begin(uint32_t freq) */
void Adafruit_ST7796S_kbv::begin()
{

  sendCommand(ST7796S_SWRESET);
  HAL_Delay(150);

  uint8_t cmd, x, numArgs;
  const uint8_t *addr = initcmd;

  while ((cmd = *(addr++)) > 0)
  {
    /* x = pgm_read_byte(addr++); */
    x = *(addr++);
    numArgs = x & 0x7F;
    sendCommand(cmd, addr, numArgs);
    addr += numArgs;
    if (x & 0x80)
      HAL_Delay(150);
  }

  _width = ST7796S_TFTWIDTH;
  _height = ST7796S_TFTHEIGHT;
}

/**************************************************************************/
/*!
    @brief   Set origin of (0,0) and orientation of TFT display
    @param   m  The index for rotation, from 0-3 inclusive
*/
/**************************************************************************/
void Adafruit_ST7796S_kbv::setRotation(uint8_t m)
{
  rotation = m % 4; // can't be higher than 3
  switch (rotation)
  {
  case 0:
    m = (MADCTL_MX | MADCTL_BGR);
    _width = ST7796S_TFTWIDTH;
    _height = ST7796S_TFTHEIGHT;
    break;
  case 1:
    m = (MADCTL_MV | MADCTL_BGR);
    _width = ST7796S_TFTHEIGHT;
    _height = ST7796S_TFTWIDTH;
    break;
  case 2:
    m = (MADCTL_MY | MADCTL_ML | MADCTL_BGR);
    _width = ST7796S_TFTWIDTH;
    _height = ST7796S_TFTHEIGHT;
    break;
  case 3:
    m = (MADCTL_MX | MADCTL_MY | MADCTL_MV | MADCTL_ML | MADCTL_BGR);
    _width = ST7796S_TFTHEIGHT;
    _height = ST7796S_TFTWIDTH;
    break;
  }

  sendCommand(ST7796S_MADCTL, &m, 1);
  setScrollMargins(0, 0); //.kbv
  scrollTo(0);
}

/**************************************************************************/
/*!
    @brief   Enable/Disable display color inversion
    @param   invert True to invert, False to have normal color
*/
/**************************************************************************/
void Adafruit_ST7796S_kbv::invertDisplay(bool invert)
{
  sendCommand(invert ? ST7796S_INVON : ST7796S_INVOFF);
}

/**************************************************************************/
/*!
    @brief   Scroll display memory
    @param   y How many pixels to scroll display by
*/
/**************************************************************************/
void Adafruit_ST7796S_kbv::scrollTo(uint16_t y)
{
  uint8_t data[2];
  data[0] = y >> 8;
  data[1] = y & 0xff;
  sendCommand(ST7796S_VSCRSADD, (uint8_t *)data, 2);
}

/**************************************************************************/
/*!
    @brief   Set the height of the Top and Bottom Scroll Margins
    @param   top The height of the Top scroll margin
    @param   bottom The height of the Bottom scroll margin
 */
/**************************************************************************/
void Adafruit_ST7796S_kbv::setScrollMargins(uint16_t top, uint16_t bottom)
{
  // TFA+VSA+BFA must equal 480
  if (top + bottom <= ST7796S_TFTHEIGHT)
  {
    uint16_t middle = ST7796S_TFTHEIGHT - top - bottom;
    uint8_t data[6];
    data[0] = top >> 8;
    data[1] = top & 0xff;
    data[2] = middle >> 8;
    data[3] = middle & 0xff;
    data[4] = bottom >> 8;
    data[5] = bottom & 0xff;
    sendCommand(ST7796S_VSCRDEF, (uint8_t *)data, 6);
  }
}

/**************************************************************************/
/*!
    @brief   Set the "address window" - the rectangle we will write to RAM with
   the next chunk of      SPI data writes. The ST7796S will automatically wrap
   the data as each row is filled
    @param   x1  TFT memory 'x' origin
    @param   y1  TFT memory 'y' origin
    @param   w   Width of rectangle
    @param   h   Height of rectangle
*/
/**************************************************************************/
void Adafruit_ST7796S_kbv::setAddrWindow(uint16_t x1, uint16_t y1, uint16_t w,
                                         uint16_t h)
{
  uint8_t buf_x[4];
  uint8_t buf_y[4];

  uint16_t x2 = (x1 + w - 1), y2 = (y1 + h - 1);

  buf_x[0] = x1 >> 8;
  buf_x[1] = x1 & 0x00FF;

  buf_x[2] = x2 >> 8;
  buf_x[3] = x2 & 0x00FF;

  buf_y[0] = y1 >> 8;
  buf_y[1] = y1 & 0x00FF;

  buf_y[2] = y2 >> 8;
  buf_y[3] = y2 & 0x00FF;

  writeCommand(ST7796S_CASET); // Column address set

  HAL_SPI_Transmit(&hspi1, buf_x, 4, 100);

  writeCommand(ST7796S_PASET); // Row address set

  HAL_SPI_Transmit(&hspi1, buf_y, 4, 100);

  writeCommand(ST7796S_RAMWR); // Write to RAM
}

void Adafruit_ST7796S_kbv::clearScreen(uint16_t Color)
{
  unsigned int i, m;
  const uint8_t size_buf = 160;
  uint8_t buf[size_buf];

  for (i = 0; i < static_cast<unsigned int>(size_buf / 2); i++)
  {
    buf[2 * i] = Color >> 8;
    buf[2 * i + 1] = Color & 0xff;
  }

  setAddrWindow(0, 0, _width, _height);
  LCD_CS_LOW();
  LCD_DC_HIGH();
  for (i = 0; i < _height; i++)
  {
    for (m = 0; m < _width;)
    {
      m += static_cast<unsigned int>(size_buf / 2);
      HAL_SPI_Transmit(&hspi1, buf, size_buf, 100);
    }
  }
  LCD_CS_HIGH();
}

void Adafruit_ST7796S_kbv::showPicture(uint16_t x, uint16_t y, uint16_t length, uint16_t width,
                                       const uint8_t pic[])
{
  uint16_t i, j;
  uint32_t k = 0;
  uint32_t size_of_byte_pic = length * width * 2;
  uint16_t size_of_single_transmit = 0xFFFF;

  setAddrWindow(x, y, length, width);

  LCD_CS_LOW();
  LCD_DC_HIGH();
  while (1)
  {
    if (size_of_byte_pic == 0)
    {
      break;
    }

    if (size_of_byte_pic < size_of_single_transmit)
    {
      spi1_ready = 0;
      HAL_SPI_Transmit_DMA(&hspi1, pic + k, size_of_byte_pic);
      while (!spi1_ready)
      {
      }
      break;
    }

    spi1_ready = 0;
    HAL_SPI_Transmit_DMA(&hspi1, pic + k, size_of_single_transmit);
    while (!spi1_ready)
    {
    }

    size_of_byte_pic -= size_of_single_transmit;
    k += size_of_single_transmit;
  }
  LCD_CS_HIGH();
}

void Adafruit_ST7796S_kbv::writeData_16Bit(uint16_t Data)
{
  uint8_t buf[2];
  LCD_CS_LOW();
  LCD_DC_HIGH();
  buf[0] = Data >> 8;
  buf[1] = Data & 0xff;
  HAL_SPI_Transmit(&hspi1, buf, 2, 100);
  LCD_CS_HIGH();
}

/******************************************************************************
 * Function: Draw a point at a specified position
 *
 * Description:
 *   Draws a single pixel at the given screen coordinates.
 *
 * Parameters:
 *   x     - X coordinate of the point
 *   y     - Y coordinate of the point
 *   color - Color of the point
 *
 * Return:
 *   None
 ******************************************************************************/
void Adafruit_ST7796S_kbv::drawPoint(uint16_t x, uint16_t y, uint16_t color)
{
  setAddrWindow(x, y, x + 1, y + 1);
  writeData_16Bit(color);
}

/******************************************************************************
 * Function: Display a single character
 *
 * Description:
 *   Displays one character on the screen at the specified coordinates
 *   with given foreground and background colors.
 *
 * Parameters:
 *   x     - X coordinate of the character position
 *   y     - Y coordinate of the character position
 *   num   - Character to be displayed
 *   fc    - Foreground (character) color
 *   bc    - Background color
 *   sizey - Font size
 *   mode  - Display mode:
 *            0 - Non-overlay mode
 *            1 - Overlay mode
 *
 * Return:
 *   None
 ******************************************************************************/
void Adafruit_ST7796S_kbv::showChar(uint16_t x, uint16_t y, uint8_t num, uint16_t fc, uint16_t bc,
                                    uint8_t sizey, uint8_t mode)
{
  uint8_t temp, sizex, t, m = 0;
  uint16_t i, TypefaceNum; // The size of bytes occupied by a character
  uint16_t x0 = x;
  sizex = sizey / 2;
  TypefaceNum = (sizex / 8 + ((sizex % 8) ? 1 : 0)) * sizey;
  num = num - ' ';                   // Get the offset value Смещение значения
  setAddrWindow(x, y, sizex, sizey); // Set the cursor position
  for (i = 0; i < TypefaceNum; i++)
  {
    if (sizey == 12)
      temp = ascii_1206[num][i]; // Call 6x12 font
    else if (sizey == 16)
      temp = ascii_1608[num][i]; // Call 8x16 font
    else if (sizey == 24)
      temp = ascii_2412[num][i]; // Call 12x24 font
    else if (sizey == 32)
      temp = ascii_3216[num][i]; // Call 16x32 font
    else
      return;
    for (t = 0; t < 8; t++)
    {
      if (!mode) // Non-overlay mode (не перекрывающийся режим)
      {
        if (temp & (0x01 << t))
          writeData_16Bit(fc);
        else
          writeData_16Bit(bc);
        m++;
        if (m % sizex == 0)
        {
          m = 0;
          break;
        }
      }
      else // Overlay mode (перекрывающийся режим)
      {
        if (temp & (0x01 << t))
          drawPoint(x, y, fc); // Draw a point
        x++;
        if ((x - x0) == sizex)
        {
          x = x0;
          y++;
          break;
        }
      }
    }
  }
}

/******************************************************************************
 * Function: Display a string
 *
 * Description:
 *   Displays a null-terminated string on the screen at the specified
 *   coordinates with the given colors and font size.
 *
 * Parameters:
 *   x     - X coordinate of the string position
 *   y     - Y coordinate of the string position
 *   p     - Pointer to the string to be displayed
 *   fc    - Foreground (text) color
 *   bc    - Background color
 *   sizey - Font size
 *   mode  - Display mode:
 *            0 - Non-overlay mode
 *            1 - Overlay mode
 *
 * Return:
 *   None
 ******************************************************************************/
void Adafruit_ST7796S_kbv::showString(uint16_t x, uint16_t y, const uint8_t *p, uint16_t fc,
                                      uint16_t bc, uint8_t sizey, uint8_t mode)
{
  while (*p != '\0')
  {
    showChar(x, y, *p, fc, bc, sizey, mode);
    x += sizey / 2;
    p++;
  }
}

void Adafruit_ST7796S_kbv::drawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,
                                    uint16_t color)
{
  uint16_t t;
  int xerr = 0, yerr = 0, delta_x, delta_y, distance;
  int incx, incy, uRow, uCol;
  delta_x = x2 - x1; // Вычислить приращение координат
  delta_y = y2 - y1;
  uRow = x1; // Координаты начальной точки линии
  uCol = y1;
  if (delta_x > 0)
    incx = 1; // Установите направление с одним шагом
  else if (delta_x == 0)
    incx = 0; // Вертикальная линия
  else
  {
    incx = -1;
    delta_x = -delta_x;
  }
  if (delta_y > 0)
    incy = 1;
  else if (delta_y == 0)
    incy = 0; // горизонт
  else
  {
    incy = -1;
    delta_y = -delta_y;
  }
  if (delta_x > delta_y)
    distance = delta_x; // Выберите базовую инкрементальную ось
  else
    distance = delta_y;
  for (t = 0; t < distance + 1; t++)
  {
    drawPoint(uRow, uCol, color); // Нарисуйте точку
    xerr += delta_x;
    yerr += delta_y;
    if (xerr > distance)
    {
      xerr -= distance;
      uRow += incx;
    }
    if (yerr > distance)
    {
      yerr -= distance;
      uCol += incy;
    }
  }
}

int16_t Adafruit_ST7796S_kbv::get_width()
{
  return _width;
}

int16_t Adafruit_ST7796S_kbv::get_height()
{
  return _height;
}

/******************************************************************************
 * Function: Display a number
 *
 * Description:
 *   Displays a numeric value calculated as m raised to the power of n.
 *
 * Parameters:
 *   m - Base value
 *   n - Exponent
 *
 * Return:
 *   None
 ******************************************************************************/
uint32_t mypow(uint8_t m, uint8_t n)
{
  uint32_t result = 1;
  while (n--)
    result *= m;
  return result;
}

/******************************************************************************
 * Function: Display an integer value
 *
 * Description:
 *   Displays an integer variable at the specified screen coordinates
 *   using the given number of digits, colors, and font size.
 *
 * Parameters:
 *   x     - X coordinate of the display position
 *   y     - Y coordinate of the display position
 *   num   - Integer value to be displayed
 *   len   - Number of digits to display
 *   fc    - Foreground (text) color
 *   bc    - Background color
 *   sizey - Font size
 *
 * Return:
 *   None
 ******************************************************************************/
void Adafruit_ST7796S_kbv::showIntNum(uint16_t x, uint16_t y, uint16_t num, uint8_t len,
                                      uint16_t fc, uint16_t bc, uint8_t sizey)
{
  uint8_t t, temp;
  uint8_t enshow = 0;
  uint8_t sizex = sizey / 2;
  for (t = 0; t < len; t++)
  {
    temp = (num / mypow(10, len - t - 1)) % 10;
    if (enshow == 0 && t < (len - 1))
    {
      if (temp == 0)
      {
        showChar(x + t * sizex, y, ' ', fc, bc, sizey, 0);
        continue;
      }
      else
        enshow = 1;
    }
    showChar(x + t * sizex, y, temp + 48, fc, bc, sizey, 0);
  }
}

/******************************************************************************
 * Function: Draw a circle
 *
 * Description:
 *   Draws a circle with the specified center coordinates, radius,
 *   and color.
 *
 * Parameters:
 *   x0    - X coordinate of the circle center
 *   y0    - Y coordinate of the circle center
 *   r     - Circle radius
 *   color - Circle color
 *
 * Return:
 *   None
 ******************************************************************************/
void Adafruit_ST7796S_kbv::drawCircle(uint16_t x0, uint16_t y0, uint8_t r, uint16_t color)
{
  int a, b;
  a = 0;
  b = r;
  while (a <= b)
  {
    drawPoint(x0 - b, y0 - a, color); // 3
    drawPoint(x0 + b, y0 - a, color); // 0
    drawPoint(x0 - a, y0 + b, color); // 1
    drawPoint(x0 - a, y0 - b, color); // 2
    drawPoint(x0 + b, y0 + a, color); // 4
    drawPoint(x0 + a, y0 - b, color); // 5
    drawPoint(x0 + a, y0 + b, color); // 6
    drawPoint(x0 - b, y0 + a, color); // 7
    a++;
    if ((a * a + b * b) > (r * r)) // 判断要画的点是否过远
    {
      b--;
    }
  }
}

/******************************************************************************
 * Function: Draw a rectangle
 *
 * Description:
 *   Draws a rectangle using the specified start and end coordinates
 *   with the given color.
 *
 * Parameters:
 *   x1    - X coordinate of the starting point
 *   y1    - Y coordinate of the starting point
 *   x2    - X coordinate of the ending point
 *   y2    - Y coordinate of the ending point
 *   color - Rectangle color
 *
 * Return:
 *   None
 ******************************************************************************/
void Adafruit_ST7796S_kbv::drawRectangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,
                                         uint16_t color)
{
  drawLine(x1, y1, x2, y1, color);
  drawLine(x1, y1, x1, y2, color);
  drawLine(x1, y2, x2, y2, color);
  drawLine(x2, y1, x2, y2, color);
}

/******************************************************************************
 * Function: Fill a rectangle
 *
 * Description:
 *   Fills a rectangle using the specified start and end coordinates
 *   with the given color.
 *
 * Parameters:
 *   x0    - X coordinate of the starting point
 *   y0    - Y coordinate of the starting point
 *   w     - width of filling rectangle
 *   h     - hight of filling rectangle
 *   Color - Rectangle color
 *
 * Return:
 *   None
 ******************************************************************************/
void Adafruit_ST7796S_kbv::fillRectangle(uint16_t x0, uint16_t y0, uint16_t w, uint16_t h,
                                         uint16_t Color)
{
  {
    unsigned int i, m;
    uint32_t size_of_byte_rectangle = w * h * 2;
    const uint16_t size_buf = 1024;
    uint8_t buf[size_buf];

    for (i = 0; i < static_cast<unsigned int>(size_buf / 2); i++)
    {
      buf[2 * i] = Color >> 8;
      buf[2 * i + 1] = Color & 0xff;
    }

    setAddrWindow(x0, y0, w, h);
    LCD_CS_LOW();
    LCD_DC_HIGH();

    while (1)
    {
      if (size_of_byte_rectangle == 0)
      {
        break;
      }

      if (size_of_byte_rectangle < size_buf)
      {
        spi1_ready = 0;
        HAL_SPI_Transmit_DMA(&hspi1, buf, size_of_byte_rectangle);
        while (!spi1_ready)
        {
        }
        break;
      }

      spi1_ready = 0;
      HAL_SPI_Transmit_DMA(&hspi1, buf, size_buf);
      while (!spi1_ready)
      {
      }

      size_of_byte_rectangle -= size_buf;
    }

    LCD_CS_HIGH();
  }
}