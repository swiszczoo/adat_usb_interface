#pragma once
#include "../common/num_types.hpp"
#include "../common/optimize.hpp"
#include <stm32f4xx.h>

#include <etl/span.h>

class I2SDMADriver {
public:
    I2SDMADriver(SPI_TypeDef* mainInstance, 
        SPI_TypeDef* extInstance, int dmaRxChannel, int dmaTxChannel,
        int dmaRxStream, int dmaTxStream);

    void Init();
    void Enable();
    void Disable();

    void EnableDmaInterrupt();
    inline void TransceiveBuffers(etl::span<i32> tx, etl::span<i32> rx)
    {
        TransceiveBuffersImpl(
            reinterpret_cast<u32>(tx.data()), 
            reinterpret_cast<u32>(rx.data()), tx.size());
    }

private:
    OPTIMIZED void TransceiveBuffersImpl(u32 txPtr, u32 rxPtr, u32 size);

    SPI_TypeDef* m_mainInstance;
    SPI_TypeDef* m_extInstance;
    int m_dmaRxChannel;
    int m_dmaTxChannel;
    int m_dmaRxStream;
    int m_dmaTxStream;
};
