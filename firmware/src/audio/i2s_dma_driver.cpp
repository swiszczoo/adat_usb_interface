#include "i2s_dma_driver.hpp"

#include <stm32f4xx_ll_dma.h>
#include <stm32f4xx_ll_spi.h>

#include <array>
#include <cassert>
#include <cstdint>

const std::array<uint32_t, 8> DMA_CHANNEL = {
    LL_DMA_CHANNEL_0,
    LL_DMA_CHANNEL_1,
    LL_DMA_CHANNEL_2,
    LL_DMA_CHANNEL_3,
    LL_DMA_CHANNEL_4,
    LL_DMA_CHANNEL_5,
    LL_DMA_CHANNEL_6,
    LL_DMA_CHANNEL_7,
};

I2SDMADriver::I2SDMADriver(SPI_TypeDef* mainInstance, SPI_TypeDef* extInstance, 
    int dmaRxChannel, int dmaTxChannel,
    int dmaRxStream, int dmaTxStream)
    : m_mainInstance(mainInstance)
    , m_extInstance(extInstance)
    , m_dmaRxChannel(dmaRxChannel)
    , m_dmaTxChannel(dmaTxChannel)
    , m_dmaRxStream(dmaRxStream)
    , m_dmaTxStream(dmaTxStream)
{
}

void I2SDMADriver::Init()
{
    LL_I2S_SetStandard(m_mainInstance, LL_I2S_STANDARD_MSB);
    LL_I2S_SetDataFormat(m_mainInstance, LL_I2S_DATAFORMAT_32B);
    LL_I2S_SetTransferMode(m_mainInstance, LL_I2S_MODE_SLAVE_RX);
    LL_I2S_EnableDMAReq_RX(m_mainInstance);

    LL_I2S_SetStandard(m_extInstance, LL_I2S_STANDARD_MSB);
    LL_I2S_SetDataFormat(m_extInstance, LL_I2S_DATAFORMAT_32B);
    LL_I2S_SetTransferMode(m_extInstance, LL_I2S_MODE_SLAVE_TX);
    LL_I2S_EnableDMAReq_TX(m_extInstance);

    LL_DMA_SetMode(DMA1, m_dmaRxStream, LL_DMA_MODE_NORMAL);
    LL_DMA_SetChannelSelection(DMA1, 
        m_dmaRxStream, DMA_CHANNEL.at(m_dmaRxChannel));
    LL_DMA_SetStreamPriorityLevel(DMA1, 
        m_dmaRxStream, LL_DMA_PRIORITY_VERYHIGH);
    LL_DMA_SetDataTransferDirection(DMA1, 
        m_dmaRxStream, LL_DMA_DIRECTION_PERIPH_TO_MEMORY);
    LL_DMA_SetPeriphAddress(DMA1, 
        m_dmaRxStream, reinterpret_cast<uint32_t>(&m_mainInstance->DR));
    LL_DMA_SetPeriphIncMode(DMA1, 
        m_dmaRxStream, LL_DMA_PERIPH_NOINCREMENT);
    LL_DMA_SetMemoryIncMode(DMA1, 
        m_dmaRxStream, LL_DMA_MEMORY_INCREMENT);
    LL_DMA_SetMemorySize(DMA1, m_dmaRxStream, LL_DMA_MDATAALIGN_HALFWORD);
    LL_DMA_SetPeriphSize(DMA1, m_dmaRxStream, LL_DMA_PDATAALIGN_HALFWORD);

    LL_DMA_SetMode(DMA1, m_dmaTxStream, LL_DMA_MODE_NORMAL);
    LL_DMA_SetChannelSelection(DMA1, 
        m_dmaTxStream, DMA_CHANNEL.at(m_dmaTxChannel));
    LL_DMA_SetStreamPriorityLevel(DMA1, 
        m_dmaTxStream, LL_DMA_PRIORITY_VERYHIGH);
    LL_DMA_SetDataTransferDirection(DMA1, 
        m_dmaTxStream, LL_DMA_DIRECTION_MEMORY_TO_PERIPH);
    LL_DMA_SetPeriphAddress(DMA1, 
        m_dmaTxStream, reinterpret_cast<uint32_t>(&m_extInstance->DR));
    LL_DMA_SetPeriphIncMode(DMA1, 
        m_dmaTxStream, LL_DMA_PERIPH_NOINCREMENT);
    LL_DMA_SetMemoryIncMode(DMA1, 
        m_dmaTxStream, LL_DMA_MEMORY_INCREMENT);
    LL_DMA_SetMemorySize(DMA1, m_dmaTxStream, LL_DMA_MDATAALIGN_HALFWORD);
    LL_DMA_SetPeriphSize(DMA1, m_dmaTxStream, LL_DMA_PDATAALIGN_HALFWORD);
}

void I2SDMADriver::Enable()
{
    LL_I2S_Enable(m_mainInstance);
    LL_I2S_Enable(m_extInstance);
}

void I2SDMADriver::Disable()
{
    LL_I2S_Disable(m_mainInstance);
    LL_I2S_Disable(m_extInstance);
}

void I2SDMADriver::EnableDmaInterrupt()
{
    LL_DMA_EnableIT_TC(DMA1, m_dmaTxStream);
}

void I2SDMADriver::TransceiveBuffers(std::span<std::int32_t> tx, std::span<std::int32_t> rx)
{
    assert(tx.size() == rx.size());
    
    std::size_t size = tx.size() * 2;

    LL_DMA_SetMemoryAddress(DMA1, m_dmaRxStream, 
        reinterpret_cast<uint32_t>(rx.data()));
    LL_DMA_SetMemoryAddress(DMA1, m_dmaTxStream, 
        reinterpret_cast<uint32_t>(tx.data()));
    LL_DMA_SetDataLength(DMA1, m_dmaRxStream, size);
    LL_DMA_SetDataLength(DMA1, m_dmaTxStream, size);
    LL_DMA_EnableStream(DMA1, m_dmaRxStream);
    LL_DMA_EnableStream(DMA1, m_dmaTxStream);
}
