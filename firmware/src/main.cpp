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
    HardwareInit();

    NVIC_EnableIRQ(DMA1_Stream4_IRQn);
    NVIC_SetPriority(DMA1_Stream4_IRQn, 0);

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

void DMA1_Stream4_IRQHandler()
{
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-cstyle-cast)
    LL_DMA_ClearFlag_TC4(DMA1);
    g_audioTask.HandleDmaIsr();
}

}
