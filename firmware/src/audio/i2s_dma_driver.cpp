#include "i2s_dma_driver.hpp"

#include "../common/dma_flags.hpp"

#include <stm32f4xx_ll_dma.h>
#include <stm32f4xx_ll_spi.h>

#include <array>
#include <cstdint>

static const std::array<uint32_t, 8> DMA_CHANNEL = {
    LL_DMA_CHANNEL_0,
    LL_DMA_CHANNEL_1,
    LL_DMA_CHANNEL_2,
    LL_DMA_CHANNEL_3,
    LL_DMA_CHANNEL_4,
    LL_DMA_CHANNEL_5,
    LL_DMA_CHANNEL_6,
    LL_DMA_CHANNEL_7,
};

// NOLINTNEXTLINE(cppcoreguidelines-pro-type-cstyle-cast)
static const auto DMA = DMA1;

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

    LL_DMA_SetMode(DMA, m_dmaRxStream, LL_DMA_MODE_NORMAL);
    LL_DMA_SetChannelSelection(DMA, 
        m_dmaRxStream, DMA_CHANNEL.at(m_dmaRxChannel));
    LL_DMA_SetStreamPriorityLevel(DMA, 
        m_dmaRxStream, LL_DMA_PRIORITY_VERYHIGH);
    LL_DMA_SetDataTransferDirection(DMA, 
        m_dmaRxStream, LL_DMA_DIRECTION_PERIPH_TO_MEMORY);
    LL_DMA_SetPeriphAddress(DMA, 
        m_dmaRxStream, DMAAddr(&m_mainInstance->DR));
    LL_DMA_SetPeriphIncMode(DMA, 
        m_dmaRxStream, LL_DMA_PERIPH_NOINCREMENT);
    LL_DMA_SetMemoryIncMode(DMA, 
        m_dmaRxStream, LL_DMA_MEMORY_INCREMENT);
    LL_DMA_SetMemorySize(DMA, m_dmaRxStream, LL_DMA_MDATAALIGN_HALFWORD);
    LL_DMA_SetPeriphSize(DMA, m_dmaRxStream, LL_DMA_PDATAALIGN_HALFWORD);

    LL_DMA_SetMode(DMA, m_dmaTxStream, LL_DMA_MODE_NORMAL);
    LL_DMA_SetChannelSelection(DMA, 
        m_dmaTxStream, DMA_CHANNEL.at(m_dmaTxChannel));
    LL_DMA_SetStreamPriorityLevel(DMA, 
        m_dmaTxStream, LL_DMA_PRIORITY_VERYHIGH);
    LL_DMA_SetDataTransferDirection(DMA, 
        m_dmaTxStream, LL_DMA_DIRECTION_MEMORY_TO_PERIPH);
    LL_DMA_SetPeriphAddress(DMA, 
        m_dmaTxStream, DMAAddr(&m_extInstance->DR));
    LL_DMA_SetPeriphIncMode(DMA, 
        m_dmaTxStream, LL_DMA_PERIPH_NOINCREMENT);
    LL_DMA_SetMemoryIncMode(DMA, 
        m_dmaTxStream, LL_DMA_MEMORY_INCREMENT);
    LL_DMA_SetMemorySize(DMA, m_dmaTxStream, LL_DMA_MDATAALIGN_HALFWORD);
    LL_DMA_SetPeriphSize(DMA, m_dmaTxStream, LL_DMA_PDATAALIGN_HALFWORD);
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

void I2SDMADriver::EnableDmaInterrupts()
{
    LL_DMA_EnableIT_TC(DMA, m_dmaTxStream);
    LL_DMA_EnableIT_TC(DMA, m_dmaRxStream);
}

OPTIMIZED void I2SDMADriver::ReceiveBufferImpl(u32 rxPtr, u32 size)
{
    LL_DMA_SetMemoryAddress(DMA, m_dmaRxStream, rxPtr);
    LL_DMA_SetDataLength(DMA, m_dmaRxStream, size);
    LL_DMA_EnableStream(DMA, m_dmaRxStream);
}

OPTIMIZED void I2SDMADriver::TransferBufferImpl(u32 txPtr, u32 size)
{
    LL_DMA_SetMemoryAddress(DMA, m_dmaTxStream, txPtr);
    LL_DMA_SetDataLength(DMA, m_dmaTxStream, size);
    LL_DMA_EnableStream(DMA, m_dmaTxStream);
}
