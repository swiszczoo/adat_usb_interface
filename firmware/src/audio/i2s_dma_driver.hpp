#pragma once
#include <stm32f4xx.h>

#include <cstdint>
#include <span>

class I2SDMADriver {
public:
    I2SDMADriver(SPI_TypeDef* mainInstance, 
        SPI_TypeDef* extInstance, int dmaRxChannel, int dmaTxChannel,
        int dmaRxStream, int dmaTxStream);

    void Init();
    void Enable();
    void Disable();

    void EnableDmaInterrupt();
    void TransceiveBuffers(std::span<std::int32_t> tx, std::span<std::int32_t> rx);

private:
    SPI_TypeDef* m_mainInstance;
    SPI_TypeDef* m_extInstance;
    int m_dmaRxChannel;
    int m_dmaTxChannel;
    int m_dmaRxStream;
    int m_dmaTxStream;
};
