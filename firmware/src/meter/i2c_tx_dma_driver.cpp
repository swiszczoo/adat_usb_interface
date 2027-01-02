#include "i2c_tx_dma_driver.hpp"

#include "../common/dma_flags.hpp"

#include <stm32f4xx_ll_dma.h>
#include <stm32f4xx_ll_i2c.h>
#include <stm32f4xx_ll_rcc.h>

#include <cassert>

// NOLINTNEXTLINE(cppcoreguidelines-pro-type-cstyle-cast)
static const auto DMA = DMA1;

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

I2CTxDMADriver::I2CTxDMADriver(I2C_TypeDef* i2c,
    int dmaChannel, int dmaStream, u32 speedHz)
    : m_i2cInstance(i2c)
    , m_speedHz(speedHz)
    , m_dmaChannel(dmaChannel)
    , m_dmaStream(dmaStream)
    , m_transferRequested(false)
    , m_timeoutStartCycles(0)
    , m_timeoutPrevCycles(0)
{
}

static u32 GetAPB1ClockHz()
{
    u32 hclkFrequency = SystemCoreClock;

    switch (LL_RCC_GetAPB1Prescaler()) {
    case LL_RCC_APB1_DIV_1:
        return hclkFrequency >> 0;
    case LL_RCC_APB1_DIV_2:
        return hclkFrequency >> 1;
    case LL_RCC_APB1_DIV_4:
        return hclkFrequency >> 2;
    case LL_RCC_APB1_DIV_8:
        return hclkFrequency >> 3;
    case LL_RCC_APB1_DIV_16:
        return hclkFrequency >> 4;
    }

    assert(false);
    return hclkFrequency;
}

void I2CTxDMADriver::Init()
{
    LL_I2C_ConfigSpeed(m_i2cInstance, GetAPB1ClockHz(),
        m_speedHz, LL_I2C_DUTYCYCLE_2);
    LL_I2C_ConfigFilters(m_i2cInstance, LL_I2C_ANALOGFILTER_DISABLE, 0);
    LL_I2C_SetMode(m_i2cInstance, LL_I2C_MODE_I2C);

    LL_DMA_SetMode(DMA, m_dmaStream, LL_DMA_MODE_NORMAL);
    LL_DMA_SetChannelSelection(DMA, m_dmaStream, DMA_CHANNEL.at(m_dmaChannel));
    LL_DMA_SetStreamPriorityLevel(DMA, m_dmaStream, LL_DMA_PRIORITY_LOW);
    LL_DMA_SetDataTransferDirection(DMA,
        m_dmaStream, LL_DMA_DIRECTION_MEMORY_TO_PERIPH);
    LL_DMA_SetPeriphAddress(DMA,
        m_dmaStream, DMAAddr(&m_i2cInstance->DR));
    LL_DMA_SetPeriphIncMode(DMA,
        m_dmaStream, LL_DMA_PERIPH_NOINCREMENT);
    LL_DMA_SetMemoryIncMode(DMA,
        m_dmaStream, LL_DMA_MEMORY_INCREMENT);
    LL_DMA_SetMemorySize(DMA, m_dmaStream, LL_DMA_MDATAALIGN_BYTE);
    LL_DMA_SetPeriphSize(DMA, m_dmaStream, LL_DMA_PDATAALIGN_BYTE);

    LL_I2C_EnableDMAReq_TX(m_i2cInstance);
}

void I2CTxDMADriver::Enable()
{
    LL_I2C_Enable(m_i2cInstance);
}

void I2CTxDMADriver::Disable()
{
    LL_I2C_Disable(m_i2cInstance);
}

bool I2CTxDMADriver::TransmitBytes(u8 slaveAddress, etl::span<const u8> memoryBlock)
{
    if (m_transferRequested) {
        FinishTransfer();
    }

    while (LL_I2C_IsActiveFlag_BUSY(m_i2cInstance)) { 
        if (LL_I2C_IsActiveFlag_MSL(m_i2cInstance)) {
            LL_I2C_GenerateStopCondition(m_i2cInstance);
        }
    }

    LL_DMA_SetMemoryAddress(DMA, m_dmaStream, DMAAddr(memoryBlock.data()));
    LL_DMA_SetDataLength(DMA, m_dmaStream, memoryBlock.size());

    LL_I2C_GenerateStartCondition(m_i2cInstance);

    // Wait for the start condition
    SetTimeout();
    while (!LL_I2C_IsActiveFlag_SB(m_i2cInstance)) { 
        if (CheckTimeout()) {
            return false;
        }
    }

    // Transmit slave address
    LL_I2C_TransmitData8(m_i2cInstance, slaveAddress);

    // Wait for the address to be transmitted
    SetTimeout();
    while (
        !LL_I2C_IsActiveFlag_ADDR(m_i2cInstance)
        && !LL_I2C_IsActiveFlag_AF(m_i2cInstance)) { 

        if (CheckTimeout()) {
            return false;
        }
    }

    // If NACK was received
    if (LL_I2C_IsActiveFlag_AF(m_i2cInstance)) {
        LL_I2C_ClearFlag_AF(m_i2cInstance);
        LL_I2C_GenerateStopCondition(m_i2cInstance);
        return false;
    }

    LL_DMA_EnableStream(DMA, m_dmaStream);
    m_transferRequested = true;

    // Clear ADDR flag by reading SR2
    if (!LL_I2C_IsActiveFlag_MSL(m_i2cInstance)) {
        m_transferRequested = false;
        LL_DMA_DisableStream(DMA, m_dmaStream);
        LL_I2C_ClearFlag_ARLO(m_i2cInstance);
        LL_I2C_GenerateStopCondition(m_i2cInstance);
        return false;
    }

    return true;
}

bool I2CTxDMADriver::IsTransferInProgress()
{
    return LL_DMA_IsEnabledStream(DMA, m_dmaStream);
}

void I2CTxDMADriver::WaitForTransferEnd()
{
    SetTimeout();
    while (IsTransferInProgress()) {
        if (CheckTimeout()) {
            return;
        }
    }
}

bool I2CTxDMADriver::FinishTransfer()
{
    WaitForTransferEnd();

    if (IsDMATEFlagSet(DMA, m_dmaStream)) {
        m_transferRequested = false;
        ClearDMATEFlag(DMA, m_dmaStream);
        LL_I2C_GenerateStopCondition(m_i2cInstance);
        LL_I2C_ClearFlag_BERR(m_i2cInstance);
        LL_I2C_ClearFlag_AF(m_i2cInstance);
        LL_I2C_ClearFlag_ARLO(m_i2cInstance);
        return false;
    }

    if (IsDMATCFlagSet(DMA, m_dmaStream)) {
        m_transferRequested = false;
        ClearDMATCFlag(DMA, m_dmaStream);

        // Wait for the last byte to be sent over wire
        while (!LL_I2C_IsActiveFlag_BTF(m_i2cInstance)) {}

        LL_I2C_GenerateStopCondition(m_i2cInstance);
        return true;
    }
    
    assert(false);
    return false;
}

void I2CTxDMADriver::SetTimeout()
{
    m_timeoutStartCycles = DWT->CYCCNT;
}

bool I2CTxDMADriver::CheckTimeout()
{
    u32 currentCycles = DWT->CYCCNT;
    
    bool thisExceeded = currentCycles - m_timeoutStartCycles > TIMEOUT_CYCLES;
    bool prevExceeded = m_timeoutPrevCycles - m_timeoutStartCycles > TIMEOUT_CYCLES;

    if (thisExceeded && prevExceeded) {
        HandleError();
        return true;
    }

    m_timeoutPrevCycles = DWT->CYCCNT;

    return false;
}

void I2CTxDMADriver::HandleError()
{
    m_transferRequested = false;

    LL_DMA_DisableStream(DMA, m_dmaStream);
    LL_I2C_ClearFlag_ARLO(m_i2cInstance);
    LL_I2C_ClearFlag_AF(m_i2cInstance);
    LL_I2C_ClearFlag_BERR(m_i2cInstance);

    if (LL_I2C_IsActiveFlag_MSL(m_i2cInstance)) {
        LL_I2C_GenerateStopCondition(m_i2cInstance);
    }
}
