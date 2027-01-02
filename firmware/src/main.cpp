#include "hardware.hpp"

#include "audio/audio_buffer.hpp"
#include "audio/task.hpp"
#include "global/clock_counter.hpp"
#include "meter/task.hpp"
#include "trace/trace.hpp"
#include "usb/task.hpp"

#include <stm32f4xx_ll_dma.h>

#include <FreeRTOS.h>
#include <task.h>

// NOLINTBEGIN(*global-variables*)
static AudioBuffer g_audioBuffer;

static AudioTask g_audioTask;
static MeterTask g_meterTask;
static UsbTask g_usbTask { g_audioBuffer };

static volatile u32 g_dma1Stream3Cycles = 0;
static volatile u32 g_dma1Stream3Samples = 0;
// NOLINTEND(*global-variables*)

static constexpr int I2S2_DMA_RX_STREAM = 3;
static constexpr int I2S2_DMA_TX_STREAM = 4;

int main()
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    HardwareInit();

    NVIC_SetPriority(DMA1_Stream4_IRQn, 0);
    NVIC_EnableIRQ(DMA1_Stream4_IRQn);

    NVIC_SetPriority(DMA1_Stream3_IRQn, 0);
    NVIC_EnableIRQ(DMA1_Stream3_IRQn);

    NVIC_SetPriority(EXTI0_IRQn, 2);
    NVIC_EnableIRQ(EXTI0_IRQn);

    ClockCounter::create();
    ClockCounter::instance().Init();

    g_audioBuffer.SetI2SDmaStreams(
        I2S2_DMA_RX_STREAM, I2S2_DMA_TX_STREAM);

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
    while (true) { }
}

// MCU -> periph transfer complete
OPTIMIZED void DMA1_Stream4_IRQHandler()
{
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-cstyle-cast)
    LL_DMA_ClearFlag_TC4(DMA1);

    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-cstyle-cast)
    LL_DMA_ClearFlag_TC5(DMA1);

    g_audioTask.HandleTxDmaIsr();
}


static void TraceClockCounter()
{
    static Trace<1> trace;
    auto& counter = ClockCounter::instance();

    float time = 0.f;
    auto usbTime = counter.GetUsbStartOfFrameTime();
    auto dmaTime = counter.GetDmaTransferTime();

    time = static_cast<float>(usbTime) / static_cast<float>(dmaTime);

    if (counter.IsReady() && time < 7.f) {
        static float lpf = 5.5137f;
        static float ALPHA = 0.999f;
        lpf = lpf * ALPHA + time * (1 - ALPHA);
        trace.SendFloat(lpf);
    }
}

OPTIMIZED void DMA1_Stream3_IRQHandler()
{
    auto& counter = ClockCounter::instance();
    g_dma1Stream3Cycles = counter.GetCycleCounter();
    g_dma1Stream3Samples = counter.GetDmaTransferLength();

    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-cstyle-cast)
    LL_DMA_ClearFlag_TC3(DMA1);

    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-cstyle-cast)
    LL_DMA_ClearFlag_TC0(DMA1);

    g_audioTask.HandleRxDmaIsr();

    // Call a lower-priority IRQ handler for further processing
    return NVIC_SetPendingIRQ(EXTI0_IRQn);
}

OPTIMIZED void EXTI0_IRQHandler() // not a real EXTI0 IRQ handler
{
    auto& counter = ClockCounter::instance();
    u32 cycles = g_dma1Stream3Cycles;
    u32 samples = g_dma1Stream3Samples;
    
    counter.NotifyDMATransferFromISR(cycles, samples);
    TraceClockCounter();
}

}
