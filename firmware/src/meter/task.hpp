#pragma once
#include "../common/freertos_task.hpp"

#include "ht1635_driver.hpp"
#include "i2c_tx_dma_driver.hpp"
#include "marquee.hpp"

#include <etl/array.h>

class MeterTask : public FreeRTOSTask<MeterTask, 512> {
public:
    static inline constexpr int CHANNEL_COUNT = 16;

    MeterTask();

    [[noreturn]] void TaskEntry();

private:
    struct DisplayState {
        etl::array<u32, CHANNEL_COUNT> inputMeters;
        etl::array<u32, CHANNEL_COUNT> outputMeters;
        u32 statusLeds;
        u32 statusLedsBlinking;
    };

    I2CTxDMADriver m_i2cDriver;
    HT1635Driver m_inputBoardDriver;
    HT1635Driver m_outputBoardDriver;

    DisplayState m_displayState;
    Marquee m_marquee;

    void RenderDisplay(DisplayState& state);
    void MapStateToDriverBuffers(DisplayState& state);
};
