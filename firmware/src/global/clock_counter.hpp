#pragma once
#include "../common/critical_section.hpp"
#include "../common/num_types.hpp"
#include "../common/optimize.hpp"

#include <stm32f4xx_ll_tim.h>

#include <etl/array.h>
#include <etl/singleton.h>

namespace detail {

class ClockCounter {
private:
    friend class etl::singleton<ClockCounter>;
    ClockCounter() = default;

public:
    void Init();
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

    OPTIMIZED void NotifyUSBStartOfFrameFromISR();
    OPTIMIZED void NotifyDMATransferFromISR(u32 cycles, u32 samples);

    [[nodiscard]] u32 GetCycleCounter() const
    {
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-cstyle-cast)
        return LL_TIM_GetCounter(TIM2);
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

    u32 m_minSofTime {};
    u32 m_maxSofTime {};

    volatile u32 m_usbSofTime {};
    volatile u32 m_dmaXferTime {};

    u32 m_dmaXferLength {};

    void InitializeSOFTimer();
    void CalculateSOFTimeRange();
};

}

using ClockCounter = etl::singleton<detail::ClockCounter>;
