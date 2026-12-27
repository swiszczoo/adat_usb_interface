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
        ReceiveBuffer(
            reinterpret_cast<u32>(rx.data()), rx.size());
    }

    OPTIMIZED inline void TransferBuffer(etl::span<i32> tx)
    {
        TransferBuffer(reinterpret_cast<u32>(tx.data()), tx.size());
    }

    OPTIMIZED void ReceiveBuffer(u32 rxPtr, u32 size);
    OPTIMIZED void TransferBuffer(u32 txPtr, u32 size);

private:

    SPI_TypeDef* m_mainInstance;
    SPI_TypeDef* m_extInstance;
    int m_dmaRxChannel;
    int m_dmaTxChannel;
    int m_dmaRxStream;
    int m_dmaTxStream;
};
