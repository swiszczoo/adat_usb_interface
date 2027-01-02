#include "pins.hpp"

#include "common/num_types.hpp"

#include <stm32f4xx_hal_cortex.h>
#include <stm32f4xx_ll_bus.h>
#include <stm32f4xx_ll_pwr.h>
#include <stm32f4xx_ll_rcc.h>
#include <stm32f4xx_ll_system.h>
#include <stm32f4xx_ll_utils.h>

#include <array>

inline void GPIOSetAlternateFunction(const Pin& pin, u16 af)
{
    if (pin.pin < LL_GPIO_PIN_8) {
        LL_GPIO_SetAFPin_0_7(pin.port, pin.pin, af);
    } else {
        LL_GPIO_SetAFPin_8_15(pin.port, pin.pin, af);
    }
}

static void SystemClock_Config()
{
    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

    LL_FLASH_SetLatency(LL_FLASH_LATENCY_5);
    while (LL_FLASH_GetLatency() != LL_FLASH_LATENCY_5) {
    }

    LL_FLASH_EnableInstCache();
    LL_FLASH_EnableDataCache();
    LL_FLASH_EnablePrefetch();

    LL_PWR_SetRegulVoltageScaling(LL_PWR_REGU_VOLTAGE_SCALE1);
    LL_PWR_EnableOverDriveMode();
    LL_RCC_HSE_Enable();

    /* Wait till HSE is ready */
    while (LL_RCC_HSE_IsReady() != 1) {
    }
    LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSE, LL_RCC_PLLM_DIV_12,
        180, LL_RCC_PLLP_DIV_2);
    LL_RCC_PLL_Enable();

    /* Wait till PLL is ready */
    while (LL_RCC_PLL_IsReady() != 1) {
    }
    while (LL_PWR_IsActiveFlag_VOS() == 0) {
    }
    LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
    LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_4);
    LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_2);
    LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);

    /* Wait till System clock is ready */
    while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL) {
    }
    LL_SetSystemCoreClock(180000000);

    LL_RCC_ConfigMCO(LL_RCC_MCO1SOURCE_HSE, LL_RCC_MCO1_DIV_1);
    LL_RCC_SetTIMPrescaler(LL_RCC_TIM_PRESCALER_TWICE);

    LL_RCC_SetI2SClockSource(LL_RCC_I2S1_CLKSOURCE_PIN);
    while (LL_RCC_GetI2SClockSource(LL_RCC_I2S1_CLKSOURCE) != LL_RCC_I2S1_CLKSOURCE_PIN) {
    }

    LL_Init1msTick(SystemCoreClock);
}

static void InitializeULPIPins()
{
    static const std::array<const Pin, 12> USB_PINS = {
        Pins::ULPI_D0,
        Pins::ULPI_D1,
        Pins::ULPI_D2,
        Pins::ULPI_D3,
        Pins::ULPI_D4,
        Pins::ULPI_D5,
        Pins::ULPI_D6,
        Pins::ULPI_D7,
        Pins::ULPI_NXT,
        Pins::ULPI_DIR,
        Pins::ULPI_STP,
        Pins::ULPI_CLK,
    };

    for (const auto& pin : USB_PINS) {
        LL_GPIO_SetPinMode(pin.port, pin.pin, LL_GPIO_MODE_ALTERNATE);
        LL_GPIO_SetPinOutputType(pin.port, pin.pin, LL_GPIO_OUTPUT_PUSHPULL);
        LL_GPIO_SetPinSpeed(pin.port, pin.pin, LL_GPIO_SPEED_FREQ_VERY_HIGH);
        LL_GPIO_SetPinPull(pin.port, pin.pin, LL_GPIO_PULL_NO);
        GPIOSetAlternateFunction(pin, LL_GPIO_AF_10);
    }
}

static void InitializeI2SPins()
{
    LL_GPIO_SetPinMode(Pins::I2S_MCLK.port, Pins::I2S_MCLK.pin, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetPinPull(Pins::I2S_MCLK.port, Pins::I2S_MCLK.pin, LL_GPIO_PULL_NO);
    GPIOSetAlternateFunction(Pins::I2S_MCLK, LL_GPIO_AF_5); // I2S_CKIN

    // I2S2
    static const std::array<const Pin, 3> I2S2_PINS = {
        Pins::I2S2_BCLK,
        Pins::I2S2_LRCLK,
        Pins::I2S2_MOSI
    };

    for (const auto& pin : I2S2_PINS) {
        LL_GPIO_SetPinMode(pin.port, pin.pin, LL_GPIO_MODE_ALTERNATE);
        LL_GPIO_SetPinOutputType(pin.port, pin.pin, LL_GPIO_OUTPUT_PUSHPULL);
        LL_GPIO_SetPinSpeed(pin.port, pin.pin, LL_GPIO_SPEED_FREQ_VERY_HIGH);
        LL_GPIO_SetPinPull(pin.port, pin.pin, LL_GPIO_PULL_NO);
        GPIOSetAlternateFunction(pin, LL_GPIO_AF_5);
    }

    LL_GPIO_SetPinMode(Pins::I2S2_MISO.port, Pins::I2S2_MISO.pin, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetAFPin_8_15(Pins::I2S2_MISO.port, Pins::I2S2_MISO.pin, LL_GPIO_AF_6);
    LL_GPIO_SetPinOutputType(Pins::I2S2_MISO.port, Pins::I2S2_MISO.pin, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinSpeed(Pins::I2S2_MISO.port, Pins::I2S2_MISO.pin, LL_GPIO_SPEED_FREQ_VERY_HIGH);
    LL_GPIO_SetPinPull(Pins::I2S2_MISO.port, Pins::I2S2_MISO.pin, LL_GPIO_PULL_NO);

    // I2S3
    static const std::array<const Pin, 3> I2S3_PINS = {
        Pins::I2S3_BCLK,
        Pins::I2S3_LRCLK,
        Pins::I2S3_MOSI
    };

    for (const auto& pin : I2S3_PINS) {
        LL_GPIO_SetPinMode(pin.port, pin.pin, LL_GPIO_MODE_ALTERNATE);
        LL_GPIO_SetPinOutputType(pin.port, pin.pin, LL_GPIO_OUTPUT_PUSHPULL);
        LL_GPIO_SetPinSpeed(pin.port, pin.pin, LL_GPIO_SPEED_FREQ_VERY_HIGH);
        LL_GPIO_SetPinPull(pin.port, pin.pin, LL_GPIO_PULL_NO);
        GPIOSetAlternateFunction(pin, LL_GPIO_AF_6);
    }

    LL_GPIO_SetPinMode(Pins::I2S3_MISO.port, Pins::I2S3_MISO.pin, LL_GPIO_MODE_ALTERNATE);
    GPIOSetAlternateFunction(Pins::I2S3_MISO, LL_GPIO_AF_5);
    LL_GPIO_SetPinOutputType(Pins::I2S3_MISO.port, Pins::I2S3_MISO.pin, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinSpeed(Pins::I2S3_MISO.port, Pins::I2S3_MISO.pin, LL_GPIO_SPEED_FREQ_VERY_HIGH);
    LL_GPIO_SetPinPull(Pins::I2S3_MISO.port, Pins::I2S3_MISO.pin, LL_GPIO_PULL_NO);
}

static void InitializeI2CPins()
{
    LL_GPIO_SetPinMode(Pins::I2C1_SCL.port, Pins::I2C1_SCL.pin, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetPinMode(Pins::I2C1_SDA.port, Pins::I2C1_SDA.pin, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetPinOutputType(Pins::I2C1_SCL.port, Pins::I2C1_SCL.pin, LL_GPIO_OUTPUT_OPENDRAIN);
    LL_GPIO_SetPinOutputType(Pins::I2C1_SDA.port, Pins::I2C1_SDA.pin, LL_GPIO_OUTPUT_OPENDRAIN);
    LL_GPIO_SetPinPull(Pins::I2C1_SCL.port, Pins::I2C1_SCL.pin, LL_GPIO_PULL_NO);
    LL_GPIO_SetPinPull(Pins::I2C1_SDA.port, Pins::I2C1_SDA.pin, LL_GPIO_PULL_NO);
    LL_GPIO_SetPinSpeed(Pins::I2C1_SCL.port, Pins::I2C1_SCL.pin, LL_GPIO_SPEED_FREQ_HIGH);
    LL_GPIO_SetPinSpeed(Pins::I2C1_SDA.port, Pins::I2C1_SDA.pin, LL_GPIO_SPEED_FREQ_HIGH);
    GPIOSetAlternateFunction(Pins::I2C1_SCL, LL_GPIO_AF_4);
    GPIOSetAlternateFunction(Pins::I2C1_SDA, LL_GPIO_AF_4);
}

static void ConfigureUSBClock()
{
    LL_GPIO_SetPinMode(Pins::MCO1.port, Pins::MCO1.pin, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetPinOutputType(Pins::MCO1.port, Pins::MCO1.pin, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinSpeed(Pins::MCO1.port, Pins::MCO1.pin, LL_GPIO_SPEED_FREQ_VERY_HIGH);
    GPIOSetAlternateFunction(Pins::MCO1, LL_GPIO_AF_0);
}

static void ResetUSB()
{
    LL_GPIO_SetPinMode(Pins::USB_RESET.port, Pins::USB_RESET.pin, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinOutputType(Pins::USB_RESET.port, Pins::USB_RESET.pin, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinSpeed(Pins::USB_RESET.port, Pins::USB_RESET.pin, LL_GPIO_SPEED_FREQ_VERY_HIGH);
    LL_GPIO_SetPinPull(Pins::USB_RESET.port, Pins::USB_RESET.pin, LL_GPIO_PULL_NO);

    LL_GPIO_SetOutputPin(Pins::USB_RESET.port, Pins::USB_RESET.pin);
    LL_mDelay(5);
    LL_GPIO_ResetOutputPin(Pins::USB_RESET.port, Pins::USB_RESET.pin);
    LL_mDelay(5);
}

static void WaitForFPGA()
{
    LL_GPIO_SetPinMode(Pins::FPGA_CONF_DONE.port, Pins::FPGA_CONF_DONE.pin, LL_GPIO_MODE_INPUT);
    LL_GPIO_SetPinPull(Pins::FPGA_CONF_DONE.port, Pins::FPGA_CONF_DONE.pin, LL_GPIO_PULL_NO);
    while (!(LL_GPIO_ReadInputPort(Pins::FPGA_CONF_DONE.port) & Pins::FPGA_CONF_DONE.pin)) { }

    while (!(LL_GPIO_ReadInputPort(Pins::PLL_LOCKED.port) & Pins::PLL_LOCKED.pin)) { }
}

static void InitFPGA()
{
    LL_GPIO_SetPinMode(Pins::LOOPBACK.port, Pins::LOOPBACK.pin, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinSpeed(Pins::LOOPBACK.port, Pins::LOOPBACK.pin, LL_GPIO_SPEED_FREQ_HIGH);
    LL_GPIO_SetPinOutputType(Pins::LOOPBACK.port, Pins::LOOPBACK.pin, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_ResetOutputPin(Pins::LOOPBACK.port, Pins::LOOPBACK.pin);

    LL_GPIO_SetPinMode(Pins::FS_SEL.port, Pins::FS_SEL.pin, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinSpeed(Pins::FS_SEL.port, Pins::FS_SEL.pin, LL_GPIO_SPEED_FREQ_VERY_HIGH);
    LL_GPIO_SetPinOutputType(Pins::FS_SEL.port, Pins::FS_SEL.pin, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_ResetOutputPin(Pins::FS_SEL.port, Pins::FS_SEL.pin);

    LL_GPIO_SetPinMode(Pins::I2S_RESYNC_REQ.port,
        Pins::I2S_RESYNC_REQ.pin, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinSpeed(Pins::I2S_RESYNC_REQ.port,
        Pins::I2S_RESYNC_REQ.pin, LL_GPIO_SPEED_FREQ_HIGH);
    LL_GPIO_SetPinOutputType(Pins::I2S_RESYNC_REQ.port,
        Pins::I2S_RESYNC_REQ.pin, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_ResetOutputPin(Pins::I2S_RESYNC_REQ.port, Pins::I2S_RESYNC_REQ.pin);

    LL_GPIO_SetPinMode(Pins::PLL_LOCKED.port, Pins::PLL_LOCKED.pin, LL_GPIO_MODE_INPUT);
    LL_GPIO_SetPinOutputType(Pins::PLL_LOCKED.port, Pins::PLL_LOCKED.pin, LL_GPIO_OUTPUT_OPENDRAIN);
    LL_GPIO_SetPinPull(Pins::PLL_LOCKED.port, Pins::PLL_LOCKED.pin, LL_GPIO_PULL_NO);
}

static void NotifyMCUReady()
{
    LL_GPIO_SetPinMode(Pins::MCU_READY.port, Pins::MCU_READY.pin, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinSpeed(Pins::MCU_READY.port, Pins::MCU_READY.pin, LL_GPIO_SPEED_FREQ_LOW);
    LL_GPIO_SetPinOutputType(Pins::MCU_READY.port, Pins::MCU_READY.pin, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinPull(Pins::MCU_READY.port, Pins::MCU_READY.pin, LL_GPIO_PULL_NO);

    LL_GPIO_SetOutputPin(Pins::MCU_READY.port, Pins::MCU_READY.pin);
}

static void USB_Config()
{
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA
        | LL_AHB1_GRP1_PERIPH_GPIOB
        | LL_AHB1_GRP1_PERIPH_GPIOC
        | LL_AHB1_GRP1_PERIPH_GPIOD
        | LL_AHB1_GRP1_PERIPH_DMA1
        | LL_AHB1_GRP1_PERIPH_OTGHS
        | LL_AHB1_GRP1_PERIPH_OTGHSULPI);

    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_SPI2
        | LL_APB1_GRP1_PERIPH_SPI3
        | LL_APB1_GRP1_PERIPH_I2C1
        | LL_APB1_GRP1_PERIPH_TIM2
        | LL_APB1_GRP1_PERIPH_WWDG);

    InitializeULPIPins();
    InitializeI2SPins();
    InitializeI2CPins();

    ConfigureUSBClock();
    ResetUSB();
    InitFPGA();

    WaitForFPGA();
    NotifyMCUReady();
}

void HardwareInit()
{
    NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);

    SystemClock_Config();
    USB_Config();
}
