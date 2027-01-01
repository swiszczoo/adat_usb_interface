#pragma once
#include "../common/critical_section.hpp"
#include "../common/num_types.hpp"
#include "../common/optimize.hpp"

#include <stm32f4xx.h>

#include <etl/array.h>
#include <etl/singleton.h>

namespace detail {

class ClockCounter {
private:
    friend class etl::singleton<ClockCounter>;
    ClockCounter() = default;

public:
    void Reset();

    [[nodiscard]] bool IsReady() const
    {
        CriticalSection lock;
        return (m_usbSofIndex & NEXT_ITERATION_FLAG) && (m_dmaXferIndex & NEXT_ITERATION_FLAG);
    }

    // Use a critical section if you want to synchronize with GetDmaTransferTime()
    [[nodiscard]] u32 GetUsbStartOfFrameTime() const
    {
        return m_usbSofTime / AVG_SAMPLES;
    }

    // Use a critical section if you want to synchronize with GetUsbStartOfFrameTime()
    [[nodiscard]] u32 GetDmaTransferTime() const
    {
        return m_dmaXferTime;
    }

    OPTIMIZED void NotifyUSBStartOfFrameFromISR(u32 cycles);
    OPTIMIZED void NotifyDMATransferFromISR(u32 cycles, u32 samples);

    u32 GetCycleCounter()
    {
        return DWT->CYCCNT;
    }

    void SetDmaTransferLength(u32 length)
    {
        m_dmaXferLength = length;
    }

    [[nodiscard]] u32 GetDmaTransferLength() const
    {
        return m_dmaXferLength;
    }

private:
    static inline constexpr int AVG_SAMPLES = 64;
    static inline constexpr u32 NEXT_ITERATION_FLAG = (1U << 31);

    etl::array<u32, AVG_SAMPLES> m_usbSofCycles {};
    etl::array<u32, AVG_SAMPLES> m_dmaXferCycles {};
    etl::array<u32, AVG_SAMPLES> m_dmaXferSamples {};
    u32 m_usbSofIndex {};
    u32 m_dmaXferIndex {};
    u32 m_dmaXferSamplesSum {};

    volatile u32 m_usbSofTime {};
    volatile u32 m_dmaXferTime {};

    u32 m_dmaXferLength {};
};

}

using ClockCounter = etl::singleton<detail::ClockCounter>;
