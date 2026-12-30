#include "clock_counter.hpp"

#include "../common/critical_section.hpp"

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

void ClockCounter::NotifyUSBStartOfFrameFromISR(u32 cycles)
{
    CriticalSection lock;

    u32 rawIndex = m_usbSofIndex & (~NEXT_ITERATION_FLAG);
    u32 totalSofTime = 0;

    if (m_usbSofIndex & NEXT_ITERATION_FLAG) {
        totalSofTime = -m_usbSofCycles.at(rawIndex);
    }

    m_usbSofCycles.at(rawIndex) = cycles;
    m_usbSofTime = totalSofTime + cycles;

    if (rawIndex == AVG_SAMPLES - 1) {
        m_usbSofIndex = NEXT_ITERATION_FLAG;
    } else {
        ++m_usbSofIndex;
    }
}

void ClockCounter::NotifyDMATransferFromISR(u32 cycles, u32 samples)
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
