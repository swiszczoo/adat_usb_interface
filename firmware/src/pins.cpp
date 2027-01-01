#include "pins.hpp"

// NOLINTBEGIN(cppcoreguidelines-pro-type-cstyle-cast)

namespace Pins {

const Pin ULPI_D0 = { GPIOA, LL_GPIO_PIN_3 };
const Pin ULPI_D1 = { GPIOB, LL_GPIO_PIN_0 };
const Pin ULPI_D2 = { GPIOB, LL_GPIO_PIN_1 };
const Pin ULPI_D3 = { GPIOB, LL_GPIO_PIN_10 };
const Pin ULPI_D4 = { GPIOB, LL_GPIO_PIN_11 };
const Pin ULPI_D5 = { GPIOB, LL_GPIO_PIN_12 };
const Pin ULPI_D6 = { GPIOB, LL_GPIO_PIN_13 };
const Pin ULPI_D7 = { GPIOB, LL_GPIO_PIN_5 };
const Pin ULPI_NXT = { GPIOC, LL_GPIO_PIN_3 };
const Pin ULPI_DIR = { GPIOC, LL_GPIO_PIN_2 };
const Pin ULPI_STP = { GPIOC, LL_GPIO_PIN_0 };
const Pin ULPI_CLK = { GPIOA, LL_GPIO_PIN_5 };
const Pin USB_RESET = { GPIOA, LL_GPIO_PIN_6 };
const Pin MCO1 = { GPIOA, LL_GPIO_PIN_8 };
const Pin FPGA_STATUS = { GPIOD, LL_GPIO_PIN_5 };
const Pin FPGA_CONF_DONE = { GPIOD, LL_GPIO_PIN_6 };
const Pin MCU_READY = { GPIOD, LL_GPIO_PIN_7 };
const Pin FS_SEL = { GPIOD, LL_GPIO_PIN_8 };
const Pin PLL_LOCKED = { GPIOD, LL_GPIO_PIN_9 };
const Pin I2S_RESYNC_REQ = { GPIOD, LL_GPIO_PIN_10 };
const Pin LOOPBACK = { GPIOD, LL_GPIO_PIN_14 };
const Pin I2S_MCLK = { GPIOC, LL_GPIO_PIN_9 };
const Pin I2S2_BCLK = { GPIOD, LL_GPIO_PIN_3 };
const Pin I2S2_LRCLK = { GPIOB, LL_GPIO_PIN_9 };
const Pin I2S2_MISO = { GPIOB, LL_GPIO_PIN_14 };
const Pin I2S2_MOSI = { GPIOB, LL_GPIO_PIN_15 };
const Pin I2S3_BCLK = { GPIOC, LL_GPIO_PIN_10 };
const Pin I2S3_LRCLK = { GPIOA, LL_GPIO_PIN_4 };
const Pin I2S3_MISO = { GPIOC, LL_GPIO_PIN_11 };
const Pin I2S3_MOSI = { GPIOC, LL_GPIO_PIN_12 };
const Pin I2C1_SCL = { GPIOB, LL_GPIO_PIN_6 };
const Pin I2C1_SDA = { GPIOB, LL_GPIO_PIN_7 };

}

// NOLINTEND(cppcoreguidelines-pro-type-cstyle-cast)
