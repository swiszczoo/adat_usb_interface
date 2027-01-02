#include "clock_counter.hpp"

#include <stm32f4xx_ll_rcc.h>

namespace detail {

// NOLINTNEXTLINE(cppcoreguidelines-pro-type-cstyle-cast)
static const auto TIM = TIM2;

void ClockCounter::Init()
{
    InitializeSOFTimer();
    CalculateSOFTimeRange();
}

void ClockCounter::Reset()
{
    CriticalSection lock;

    m_usbSofIndex = 0;
    m_dmaXferIndex = 0;
    m_dmaXferSamplesSum = 0;
    m_usbSofTime = 0;
    m_dmaXferTime = 0;
}

static inline u32 GetCapturedCycles()
{
    u32 cycles = LL_TIM_IC_GetCaptureCH1(TIM);
    LL_TIM_ClearFlag_CC1(TIM);
    return cycles;
}

static inline bool IsSOFMissed()
{
    return LL_TIM_IsActiveFlag_CC1OVR(TIM);
}

static inline void ClearSOFMissedFlag()
{
    LL_TIM_ClearFlag_CC1OVR(TIM);
}

OPTIMIZED void ClockCounter::NotifyUSBStartOfFrameFromISR()
{
    u32 cycles = GetCapturedCycles();

    CriticalSection lock;

    u32 rawIndex = m_usbSofIndex & (~NEXT_ITERATION_FLAG);
    u32 totalSofTime = 0;

    if (m_usbSofIndex & NEXT_ITERATION_FLAG) {
        totalSofTime = -m_usbSofCycles.at(rawIndex);
    }

    m_usbSofCycles.at(rawIndex) = cycles;

    totalSofTime += cycles;
    m_usbSofTime = totalSofTime;

    // If SOF has been missed, restart everything
    if (IsSOFMissed()) {
        ClearSOFMissedFlag();
        m_usbSofIndex = 0;
        return;
    }

    if (m_usbSofIndex & NEXT_ITERATION_FLAG) {
        // If total SOF time is definitely invalid, restart everything
        if (totalSofTime < m_minSofTime || totalSofTime > m_maxSofTime) {
            m_usbSofIndex = 0;
            return;
        }
    }

    if (rawIndex == AVG_SAMPLES - 1) {
        m_usbSofIndex = NEXT_ITERATION_FLAG;
    } else {
        ++m_usbSofIndex;
    }
}

OPTIMIZED void ClockCounter::NotifyDMATransferFromISR(u32 cycles, u32 samples)
{
    u32 cycleCounter = GetCycleCounter();

    CriticalSection lock;

    u32 rawIndex = m_dmaXferIndex & (AVG_SAMPLES - 1);
    u32 totalSamples = m_dmaXferSamplesSum;
    u32 totalDmaTime = 0;
    
    if (m_dmaXferIndex & NEXT_ITERATION_FLAG) {
        totalDmaTime = -m_dmaXferCycles.at(rawIndex);
        totalSamples -= m_dmaXferSamples.at(rawIndex);
    }

    totalSamples += samples;

    m_dmaXferCycles.at(rawIndex) = cycles;
    m_dmaXferSamples.at(rawIndex) = samples;

    m_dmaXferSamplesSum = totalSamples;
    m_dmaXferTime = (totalDmaTime + cycles) / totalSamples;

    if (rawIndex == AVG_SAMPLES - 1) {
        m_dmaXferIndex = NEXT_ITERATION_FLAG;
    } else {
        ++m_dmaXferIndex;
    }
}

void ClockCounter::InitializeSOFTimer()
{
    LL_TIM_SetClockSource(TIM, LL_TIM_CLOCKSOURCE_INTERNAL);
    LL_TIM_SetSlaveMode(TIM, LL_TIM_SLAVEMODE_DISABLED);
    LL_TIM_SetRemap(TIM, LL_TIM_TIM2_ITR1_RMP_OTG_HS_SOF);
    LL_TIM_SetTriggerInput(TIM, LL_TIM_TS_ITR1);
    LL_TIM_IC_SetActiveInput(TIM, LL_TIM_CHANNEL_CH1, LL_TIM_ACTIVEINPUT_TRC);
    LL_TIM_IC_SetPolarity(TIM, LL_TIM_CHANNEL_CH1, LL_TIM_IC_POLARITY_RISING);
    LL_TIM_IC_SetPrescaler(TIM, LL_TIM_CHANNEL_CH1, LL_TIM_ICPSC_DIV1);
    LL_TIM_CC_EnableChannel(TIM, LL_TIM_CHANNEL_CH1);
}


static u32 GetAPB1ClockHz()
{
    u32 hclkFrequency = SystemCoreClock;

    switch (LL_RCC_GetAPB1Prescaler()) {
    case LL_RCC_APB1_DIV_1:
        return hclkFrequency >> 0;
    case LL_RCC_APB1_DIV_2:
        return hclkFrequency >> 1;
    case LL_RCC_APB1_DIV_4:
        return hclkFrequency >> 2;
    case LL_RCC_APB1_DIV_8:
        return hclkFrequency >> 3;
    case LL_RCC_APB1_DIV_16:
        return hclkFrequency >> 4;
    }

    assert(false);
    return hclkFrequency;
}

void ClockCounter::CalculateSOFTimeRange()
{
    u32 busClockHz = GetAPB1ClockHz();
    
    m_minSofTime = busClockHz / 10000 * AVG_SAMPLES;
    m_maxSofTime = busClockHz / 5000 * AVG_SAMPLES;
}

}
