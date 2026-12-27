#include "hardware.hpp"

#include "audio/task.hpp"
#include "meter/task.hpp"
#include "usb/task.hpp"

#include <stm32f4xx_ll_dma.h>

#include <FreeRTOS.h>
#include <task.h>

// NOLINTBEGIN(*global-variables*)
static AudioTask g_audioTask;
static MeterTask g_meterTask;
static UsbTask g_usbTask;
// NOLINTEND(*global-variables*)

int main()
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    HardwareInit();

    NVIC_EnableIRQ(DMA1_Stream4_IRQn);
    NVIC_SetPriority(DMA1_Stream4_IRQn, 0);

    NVIC_EnableIRQ(DMA1_Stream3_IRQn);
    NVIC_SetPriority(DMA1_Stream3_IRQn, 0);

    g_audioTask.CreateTask(3, "Audio Task");
    g_meterTask.CreateTask(1, "Meter Task");
    g_usbTask.CreateTask(2, "Usb Task");

    vTaskStartScheduler();
    return 0;
}

// Interrupt handlers

extern "C" {

void HardFault_Handler()
{
    while (true) {}
}

//MCU -> periph transfer complete
OPTIMIZED void DMA1_Stream4_IRQHandler()
{
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-cstyle-cast)
    u32 start = DWT->CYCCNT;

    LL_DMA_ClearFlag_TC4(DMA1);
    volatile u32 middle = DWT->CYCCNT - start;
    g_audioTask.HandleTxDmaIsr();

    volatile u32 time = DWT->CYCCNT - start;
    __asm("bkpt #0");
}

OPTIMIZED void DMA1_Stream3_IRQHandler()
{
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-cstyle-cast)
    LL_DMA_ClearFlag_TC3(DMA1);
    g_audioTask.HandleRxDmaIsr();
}



}
