#pragma once
#include "../common/num_types.hpp"
#include <stm32f4xx.h>

#include <etl/span.h>

class I2CTxDMADriver {
public:
    enum {
        SPEED_STANDARD_MODE = 100000, ///< 100 kHz
        SPEED_FAST_MODE = 400000, ///< 400 kHz
    };

    I2CTxDMADriver(I2C_TypeDef* i2c, int dmaChannel, 
        int dmaStream, u32 speedHz = SPEED_FAST_MODE);

    void Init();
    void Enable();
    void Disable();

    // Memory block must be valid until transfer finishes
    // (or call FinishTransfer() to block until then)
    bool TransmitBytes(u8 slaveAddress, etl::span<const u8> memoryBlock);

    // Object must be valid until transfer finishes 
    // (or call FinishTransfer() to block until then)
    template <typename T>
    bool TransmitObject(u8 slaveAddress, const T& requestObject)
    {
        const T* begin = &requestObject;
        const T* end = begin + 1;

        return TransmitBytes(slaveAddress, etl::span<const u8>(
            reinterpret_cast<const u8*>(begin),
            reinterpret_cast<const u8*>(end)));
    }

    bool IsTransferInProgress();
    void WaitForTransferEnd();
    bool FinishTransfer();

private:
    static inline constexpr u32 TIMEOUT_CYCLES = 10000000;

    I2C_TypeDef* m_i2cInstance;
    u32 m_speedHz;
    int m_dmaChannel;
    int m_dmaStream;

    bool m_transferRequested;

    u32 m_timeoutStartCycles;
    u32 m_timeoutPrevCycles;

    void SetTimeout();
    bool CheckTimeout();
    void HandleError();
};
