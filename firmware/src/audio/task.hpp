#pragma once
#include "../common/freertos_task.hpp"
#include "../common/optimize.hpp"
#include "i2s_dma_driver.hpp"

#include <FreeRTOS.h>
#include <task.h>

class AudioTask : public FreeRTOSTask<AudioTask, 512> {
public:
    AudioTask()
        : FreeRTOSTask(*this)
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-cstyle-cast)
        , m_i2s2Driver(SPI2, I2S2ext, 
            I2S2_DMA_RX_CHANNEL, I2S2_DMA_TX_CHANNEL, 
            I2S2_DMA_RX_STREAM, I2S2_DMA_TX_STREAM)
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-cstyle-cast)
        , m_i2s3Driver(SPI3, I2S3ext, 
            I2S3_DMA_RX_CHANNEL, I2S3_DMA_TX_CHANNEL, 
            I2S3_DMA_RX_STREAM, I2S3_DMA_TX_STREAM)
    {
    }

    [[noreturn]] void TaskEntry();

    // Clear appropriate TC flag before calling this function
    OPTIMIZED void HandleTxDmaIsr();
    OPTIMIZED void HandleRxDmaIsr();


private:
    static constexpr int I2S2_DMA_RX_STREAM = 3;
    static constexpr int I2S2_DMA_RX_CHANNEL = 0;
    static constexpr int I2S2_DMA_TX_STREAM = 4;
    static constexpr int I2S2_DMA_TX_CHANNEL = 2;
    static constexpr int I2S3_DMA_RX_STREAM = 0;
    static constexpr int I2S3_DMA_RX_CHANNEL = 0;
    static constexpr int I2S3_DMA_TX_STREAM = 5;
    static constexpr int I2S3_DMA_TX_CHANNEL = 2;

    I2SDMADriver m_i2s2Driver;
    I2SDMADriver m_i2s3Driver;
};
