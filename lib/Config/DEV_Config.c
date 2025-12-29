/*****************************************************************************
* | File      	:   DEV_Config.c
* | Author      :   Waveshare team
* | Function    :   Hardware underlying interface
* | Info        :
*----------------
* |	This version:   V3.0
* | Date        :   2019-07-31
* | Info        :
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documnetation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of theex Software, and to permit persons to  whom the Software is
# furished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS OR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# THE SOFTWARE.
#
******************************************************************************/
#include "DEV_Config.h"

#include "esp_err.h"
#include "esp_log.h"

#include "driver/gpio.h"
#include "esp_system.h"
#include "hal/gpio_types.h"
#include <stdio.h>
#include <sys/unistd.h>

#if USE_LGPIO_LIB
int GPIO_Handle;
int SPI_Handle;
#endif

// #define PIN_NUM_MISO 25
#define PIN_NUM_MOSI 23 // DIN
#define PIN_NUM_CLK 18  // SCLK
#define PIN_NUM_CS 5
#define PIN_NUM_DC 2
#define PIN_NUM_RST 0
#define PIN_NUM_BUSY 4

// #define SPI_HOST SPI2_HOST

/**
 * GPIO
 **/
// EPD_RST_PIN = 1;
// EPD_DC_PIN = 2;
// EPD_CS_PIN = 3;
// EPD_BUSY_PIN = 0;
// // EPD_PWR_PIN;
// EPD_MOSI_PIN = 5;
// EPD_SCLK_PIN = 4;
int EPD_RST_PIN;
int EPD_DC_PIN;
int EPD_CS_PIN;
int EPD_BUSY_PIN;
int EPD_PWR_PIN;
int EPD_MOSI_PIN;
int EPD_SCLK_PIN;

static const char *tag = "spi";
spi_device_handle_t spi;
/**
 * GPIO read and write
 **/
void DEV_Digital_Write(UWORD Pin, UBYTE Value) {
  gpio_set_level(Pin, Value);
  // printf("DEV_Digital_Write(%d, %d): %d\n", Pin, Value, res);
}

UBYTE DEV_Digital_Read(UWORD Pin) {
  UBYTE Read_value = 0;
  Read_value = gpio_get_level(Pin);
  //  printf("DEV_Digital_Read(%d): %d\n", Pin, Read_value);
  return Read_value;
}

/**
 * SPI
 **/
esp_err_t DEV_SPI_WriteCommand(uint8_t Value) {
  ESP_LOGI(tag, "DEV_SPI_WriteByte(0x%02x)", Value);
  spi_transaction_t t;
  memset(&t, 0, sizeof(t));                    // Zero out the transaction
  t.length = 8;                                // Command is 8 bits
  t.tx_buffer = &Value;                        // The data is the cmd itself
  t.user = (void *)0;                          // D/C needs to be set to 0
  return spi_device_polling_transmit(spi, &t); // Transmit!
}

void DEV_SPI_Write_Parameter(uint8_t *pData, uint32_t Len) {
  //  printf("DEV_SPI_Write_nByte(len: %lu)\n", Len);
  DEV_SPI_SendnData(pData, Len);
  // esp_err_t ret;
  // spi_transaction_t t;
  // if (Len == 0) {
  //   return; // no need to send anything
  // }
  // memset(&t, 0, sizeof(t)); // Zero out the transaction
  // t.length = Len * 8;       // Len is in bytes, transaction length is in
  // bits. t.tx_buffer = pData;      // Data t.user = (void *)1;       // D/C
  // needs to be set to 1 ret = spi_device_polling_transmit(spi, &t); //
  // Transmit! assert(ret == ESP_OK);                      // Should have had no
  // issues.
  // // DEV_SPI_SendnData(pData, Len);
}

/**
 * GPIO Mode
 **/
void DEV_GPIO_Mode(UWORD Pin, UWORD Mode) {
  gpio_set_direction(Pin, Mode == 0 ? GPIO_MODE_INPUT : GPIO_MODE_OUTPUT);
  //  printf("DEV_GPIO_Mode(%d, %d): %d\n", Pin, Mode, res);
}

/**
 * delay x ms
 **/
void DEV_Delay_ms(UDOUBLE xms) {
  vTaskDelay(xms / portTICK_PERIOD_MS);
}

// This function is called (in irq context!) just before a transmission starts.
// It will set the D/C line to the value indicated in the user field.
void lcd_spi_pre_transfer_callback(spi_transaction_t *t) {
  int dc = (int)t->user;
  gpio_set_level(PIN_NUM_DC, dc);
}

spi_device_handle_t DEV_GPIO_Init(void) {
  EPD_RST_PIN = PIN_NUM_RST;
  EPD_DC_PIN = PIN_NUM_DC;
  EPD_CS_PIN = PIN_NUM_CS;
  EPD_BUSY_PIN = PIN_NUM_BUSY;
  // EPD_PWR_PIN;
  EPD_MOSI_PIN = PIN_NUM_MOSI;
  EPD_SCLK_PIN = PIN_NUM_CLK;
  // Initialize non-SPI GPIOs
  gpio_config_t io_conf = {};
  io_conf.pin_bit_mask =
      ((1ULL << PIN_NUM_CS) | (1ULL << PIN_NUM_DC) | (1ULL << PIN_NUM_RST));
  io_conf.mode = GPIO_MODE_OUTPUT;
  io_conf.pull_up_en = GPIO_PULLUP_ENABLE;
  uint8_t res = gpio_config(&io_conf);
  printf("DEV_GPIO_Init(): %d\n", res);

  gpio_pullup_en(EPD_BUSY_PIN);
  DEV_GPIO_Mode(EPD_BUSY_PIN, 0);
  DEV_GPIO_Mode(EPD_RST_PIN, 1);
  DEV_GPIO_Mode(EPD_DC_PIN, 1);
  DEV_GPIO_Mode(EPD_CS_PIN, 1);
  // DEV_GPIO_Mode(EPD_PWR_PIN, 1);
  // DEV_GPIO_Mode(EPD_MOSI_PIN, 0);
  // DEV_GPIO_Mode(EPD_SCLK_PIN, 1);

  DEV_Digital_Write(EPD_CS_PIN, 1);
  //  DEV_Digital_Write(EPD_PWR_PIN, 1);
  esp_err_t ret;
  spi_bus_config_t buscfg = {
      .mosi_io_num = PIN_NUM_MOSI,
      .sclk_io_num = PIN_NUM_CLK,
      .quadwp_io_num = -1,
      .quadhd_io_num = -1,
  };
  spi_device_interface_config_t devcfg = {
#ifdef CONFIG_LCD_OVERCLOCK
      .clock_speed_hz = 26 * 1000 * 1000, // Clock out at 26 MHz
#else
      .clock_speed_hz = 10 * 1000 * 1000, // Clock out at 2 MHz
#endif
      .mode = 0,                  // SPI mode 0
      .spics_io_num = PIN_NUM_CS, // CS pin
      .queue_size = 7, // We want to be able to queue 7 transactions at a time
      .pre_cb = lcd_spi_pre_transfer_callback,
  };
  // Initialize the SPI bus
  ret = spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO);
  ESP_ERROR_CHECK(ret);
  // Attach the LCD to the SPI bus
  ret = spi_bus_add_device(SPI2_HOST, &devcfg, &spi);
  ESP_ERROR_CHECK(ret);
  return spi;
}

esp_err_t DEV_SPI_SendnData(UBYTE *data, uint32_t len) {
  spi_transaction_t t;
  if (len == 0) {
    return 1; // no need to send anything
  }
  memset(&t, 0, sizeof(t)); // Zero out the transaction
  t.length = len * 8;       // Len is in bytes, transaction length is in bits.
  t.tx_buffer = data;       // Data
  t.user = (void *)1;       // D/C needs to be set to 1
  return spi_device_polling_transmit(spi, &t); // Transmit!
}

void DEV_SPI_SendData(UBYTE Reg) {
  ESP_LOGE(tag, "DEV_SPI_SendData not implemented");
  // UBYTE i, j = Reg;
  // DEV_GPIO_Mode(EPD_MOSI_PIN, 1);
  // DEV_Digital_Write(EPD_CS_PIN, 0);
  // for (i = 0; i < 8; i++) {
  //   DEV_Digital_Write(EPD_SCLK_PIN, 0);
  //   if (j & 0x80) {
  //     DEV_Digital_Write(EPD_MOSI_PIN, 1);
  //   } else {
  //     DEV_Digital_Write(EPD_MOSI_PIN, 0);
  //   }
  //
  //   DEV_Digital_Write(EPD_SCLK_PIN, 1);
  //   j = j << 1;
  // }
  // DEV_Digital_Write(EPD_SCLK_PIN, 0);
  // DEV_Digital_Write(EPD_CS_PIN, 1);
}

UBYTE DEV_SPI_ReadData() {
  ESP_LOGE(tag, "DEV_SPI_ReadData not implemented");
  // UBYTE i, j = 0xff;
  // DEV_GPIO_Mode(EPD_MOSI_PIN, 0);
  // DEV_Digital_Write(EPD_CS_PIN, 0);
  // for (i = 0; i < 8; i++) {
  //   DEV_Digital_Write(EPD_SCLK_PIN, 0);
  //   j = j << 1;
  //   if (DEV_Digital_Read(EPD_MOSI_PIN)) {
  //     j = j | 0x01;
  //   } else {
  //     j = j & 0xfe;
  //   }
  //   DEV_Digital_Write(EPD_SCLK_PIN, 1);
  // }
  // DEV_Digital_Write(EPD_SCLK_PIN, 0);
  // DEV_Digital_Write(EPD_CS_PIN, 1);
  // return j;
  return 0;
}

/******************************************************************************
function:	Module Initialize, the library and initialize the pins, SPI
protocol parameter: Info:
******************************************************************************/
UBYTE DEV_Module_Init(void) {
  printf("/*****************DEV_Module_Init******************/ \r\n");
  DEV_GPIO_Init();
  printf("/***********************************/ \r\n");
  return 0;
}

/******************************************************************************
function:	Module exits, closes SPI and BCM2835 library
parameter:
Info:
******************************************************************************/
void DEV_Module_Exit(void) {
#ifdef RPI
#ifdef USE_BCM2835_LIB
  DEV_Digital_Write(EPD_CS_PIN, LOW);
  DEV_Digital_Write(EPD_PWR_PIN, LOW);
  DEV_Digital_Write(EPD_DC_PIN, LOW);
  DEV_Digital_Write(EPD_RST_PIN, LOW);

  bcm2835_spi_end();
  bcm2835_close();
#elif USE_WIRINGPI_LIB
  DEV_Digital_Write(EPD_CS_PIN, 0);
  DEV_Digital_Write(EPD_PWR_PIN, 0);
  DEV_Digital_Write(EPD_DC_PIN, 0);
  DEV_Digital_Write(EPD_RST_PIN, 0);
#elif USE_LGPIO_LIB
  // DEV_Digital_Write(EPD_CS_PIN, 0);
  // DEV_Digital_Write(EPD_PWR_PIN, 0);
  // DEV_Digital_Write(EPD_DC_PIN, 0);
  // DEV_Digital_Write(EPD_RST_PIN, 0);
  // lgSpiClose(SPI_Handle);
  // lgGpiochipClose(GPIO_Handle);
#elif USE_DEV_LIB
  DEV_HARDWARE_SPI_end();
  DEV_Digital_Write(EPD_CS_PIN, 0);
  DEV_Digital_Write(EPD_PWR_PIN, 0);
  DEV_Digital_Write(EPD_DC_PIN, 0);
  DEV_Digital_Write(EPD_RST_PIN, 0);
  GPIOD_Unexport(EPD_PWR_PIN);
  GPIOD_Unexport(EPD_DC_PIN);
  GPIOD_Unexport(EPD_RST_PIN);
  GPIOD_Unexport(EPD_BUSY_PIN);
  GPIOD_Unexport_GPIO();
#endif

#elif JETSON
#ifdef USE_DEV_LIB
  SYSFS_GPIO_Unexport(EPD_CS_PIN);
    SYSFS_GPIO_Unexport(EPD_PWR_PIN;
	SYSFS_GPIO_Unexport(EPD_DC_PIN);
	SYSFS_GPIO_Unexport(EPD_RST_PIN);
	SYSFS_GPIO_Unexport(EPD_BUSY_PIN);
#elif USE_HARDWARE_LIB
  Debug("not support");
#endif
#endif
}
