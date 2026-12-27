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

    void EnableDmaInterrupts();

    OPTIMIZED inline void ReceiveBuffer(etl::span<i32> rx)
    {
        ReceiveBufferImpl(
            reinterpret_cast<u32>(rx.data()), 2 * rx.size());
    }

    OPTIMIZED inline void TransferBuffer(etl::span<i32> tx)
    {
        TransferBufferImpl(reinterpret_cast<u32>(tx.data()), 2 * tx.size());
    }

private:
    OPTIMIZED void ReceiveBufferImpl(u32 rxPtr, u32 size);
    OPTIMIZED void TransferBufferImpl(u32 txPtr, u32 size);

    SPI_TypeDef* m_mainInstance;
    SPI_TypeDef* m_extInstance;
    int m_dmaRxChannel;
    int m_dmaTxChannel;
    int m_dmaRxStream;
    int m_dmaTxStream;
};
