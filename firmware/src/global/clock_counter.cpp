#include "clock_counter.hpp"

#include <FreeRTOSConfig.h>

namespace detail {

void ClockCounter::Reset()
{
    CriticalSection lock;

    m_usbSofIndex = 0;
    m_dmaXferIndex = 0;
    m_dmaXferSamplesSum = 0;
    m_usbSofTime = 0;
    m_dmaXferTime = 0;
}

OPTIMIZED void ClockCounter::NotifyUSBStartOfFrameFromISR(u32 cycles)
{
    static constexpr u32 MIN_SOF_TIME = configCPU_CLOCK_HZ / 10000 * AVG_SAMPLES;
    static constexpr u32 MAX_SOF_TIME = configCPU_CLOCK_HZ / 5000 * AVG_SAMPLES;

    CriticalSection lock;

    u32 rawIndex = m_usbSofIndex & (~NEXT_ITERATION_FLAG);
    u32 totalSofTime = 0;

    if (m_usbSofIndex & NEXT_ITERATION_FLAG) {
        totalSofTime = -m_usbSofCycles.at(rawIndex);
    }

    m_usbSofCycles.at(rawIndex) = cycles;

    totalSofTime += cycles;
    m_usbSofTime = totalSofTime;

    if (m_usbSofIndex & NEXT_ITERATION_FLAG) {
        // If total SOF time is definitely invalid, restart everything
        if (totalSofTime < MIN_SOF_TIME || totalSofTime > MAX_SOF_TIME) {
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

}
