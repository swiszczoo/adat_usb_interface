#pragma once
#include <cstdint>
#include <stm32f4xx_ll_gpio.h>

struct Pin {
    GPIO_TypeDef* port;
    uint16_t pin;
};

namespace Pins {

extern const Pin ULPI_D0;
extern const Pin ULPI_D1;
extern const Pin ULPI_D2;
extern const Pin ULPI_D3;
extern const Pin ULPI_D4;
extern const Pin ULPI_D5;
extern const Pin ULPI_D6;
extern const Pin ULPI_D7;
extern const Pin ULPI_NXT;
extern const Pin ULPI_DIR;
extern const Pin ULPI_STP;
extern const Pin ULPI_CLK;
extern const Pin USB_RESET;
extern const Pin MCO1;
extern const Pin FPGA_STATUS;
extern const Pin FPGA_CONF_DONE;
extern const Pin MCU_READY;
extern const Pin FS_SEL;
extern const Pin PLL_LOCKED;
extern const Pin I2S_RESYNC_REQ;
extern const Pin LOOPBACK;
extern const Pin I2S_MCLK;
extern const Pin I2S2_BCLK;
extern const Pin I2S2_LRCLK;
extern const Pin I2S2_MISO;
extern const Pin I2S2_MOSI;
extern const Pin I2S3_BCLK;
extern const Pin I2S3_LRCLK;
extern const Pin I2S3_MISO;
extern const Pin I2S3_MOSI;
extern const Pin I2C1_SCL;
extern const Pin I2C1_SDA;

}
