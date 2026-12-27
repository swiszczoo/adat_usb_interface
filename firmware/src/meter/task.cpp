#include "task.hpp"

#include "../common/trap.hpp"

#include <stm32f4xx.h>

// NOLINTNEXTLINE(cppcoreguidelines-pro-type-cstyle-cast)
static const auto I2C = I2C1;
static constexpr int I2C_DMA_TX_CHANNEL = 1;
static constexpr int I2C_DMA_TX_STREAM = 6;
static constexpr u8 INPUT_BOARD_I2C_ADDRESS = 0xD0;
static constexpr u8 OUTPUT_BOARD_I2C_ADDRESS = 0xD2;

enum StatusLed : u8 {
    STATUS_POWER = (1 << 7), ///< Power on
    STATUS_READY = (1 << 6), ///< Ready to work (PLL locked)
    STATUS_USB = (1 << 5), ///< Is USB ready? Blink = bus is suspended
    STATUS_44100HZ = (1 << 4), ///< Current sample rate = 44.1 kHz
    STATUS_48000HZ = (1 << 3), ///< Current sample rate = 48 kHz
    STATUS_IN1_8 = (1 << 2), ///< Inputs 1-8 are synced
    STATUS_IN9_16 = (1 << 1), ///< Inputs 9-16 are synced
    STATUS_THRU = (1 << 0), ///< Through mode is active
};

MeterTask::MeterTask()
    : FreeRTOSTask(*this)
    , m_i2cDriver(I2C, I2C_DMA_TX_CHANNEL, I2C_DMA_TX_STREAM, 
        I2CTxDMADriver::SPEED_STANDARD_MODE)
    , m_inputBoardDriver(m_i2cDriver, INPUT_BOARD_I2C_ADDRESS)
    , m_outputBoardDriver(m_i2cDriver, OUTPUT_BOARD_I2C_ADDRESS)
    , m_displayState({})
{
}

static inline void ConfigureHT1635Driver(HT1635Driver& driver)
{
    static constexpr auto LED_BRIGHTNESS = HT1635Driver::DutyCycle::PWM_FULL;

    bool result = true;

    result &= driver.SetDutyCycle(LED_BRIGHTNESS);
    result &= driver.SetCommonDriverType(HT1635Driver::DriverType::NMOS);
    result &= driver.SetBlinkingFrequency(HT1635Driver::BlinkFrequency::NO_BLINK);
    result &= driver.SetCascadeMode(
        HT1635Driver::CascadeMode::RC_OSC_MASTER_MODE_0_NO_OUTPUT);

    if (!result) {
        Trap();
    }
}

void MeterTask::TaskEntry()
{
    m_i2cDriver.Init();
    m_i2cDriver.Enable();

    ConfigureHT1635Driver(m_inputBoardDriver);
    ConfigureHT1635Driver(m_outputBoardDriver);

    if (!m_inputBoardDriver.Enable()) {
        Trap();
    }

    if (!m_outputBoardDriver.Enable()) {
        Trap();
    }

    while (true) {
        RenderDisplay(m_displayState);
        MapStateToDriverBuffers(m_displayState);
    }
}

static inline u32 VuMeterFullBar(int height)
{
    return (1 << height) - 1;
}

static inline u32 VuMeterSingleStripe(int y)
{
    if (y == 0) { 
        return 0;
    }

    return 1 << (y - 1);
}

static inline bool VuMeterBlinkState()
{
    static constexpr TickType_t BLINK_PERIOD_MS = 512;

    return !!(xTaskGetTickCount() & (BLINK_PERIOD_MS >> 1));
}

void MeterTask::RenderDisplay(DisplayState& state)
{
    // TODO: add real logic for determining display contents

    state.inputMeters[0] = VuMeterFullBar(0);
    state.inputMeters[1] = VuMeterFullBar(1);
    state.inputMeters[2] = VuMeterFullBar(2);
    state.inputMeters[3] = VuMeterFullBar(3);
    state.inputMeters[4] = VuMeterFullBar(4) | VuMeterSingleStripe(7);
    state.inputMeters[5] = VuMeterFullBar(5);
    state.inputMeters[6] = VuMeterFullBar(6);
    state.inputMeters[7] = VuMeterFullBar(7);
    state.inputMeters[8] = VuMeterFullBar(8);
    state.inputMeters[9] = VuMeterFullBar(9);
    state.inputMeters[10] = VuMeterFullBar(10);
    state.inputMeters[11] = VuMeterFullBar(9);
    state.inputMeters[12] = VuMeterFullBar(8);
    state.inputMeters[13] = VuMeterFullBar(7);
    state.inputMeters[14] = VuMeterFullBar(6);
    state.inputMeters[15] = VuMeterFullBar(5);

    state.outputMeters[0] = VuMeterSingleStripe(0);
    state.outputMeters[1] = VuMeterSingleStripe(1);
    state.outputMeters[2] = VuMeterSingleStripe(2);
    state.outputMeters[3] = VuMeterSingleStripe(3);
    state.outputMeters[4] = VuMeterSingleStripe(4);
    state.outputMeters[5] = VuMeterSingleStripe(5);
    state.outputMeters[6] = VuMeterSingleStripe(6);
    state.outputMeters[7] = VuMeterSingleStripe(7);
    state.outputMeters[8] = VuMeterSingleStripe(8);
    state.outputMeters[9] = VuMeterSingleStripe(9);
    state.outputMeters[10] = VuMeterSingleStripe(10);
    state.outputMeters[11] = VuMeterSingleStripe(9);
    state.outputMeters[12] = VuMeterSingleStripe(8);
    state.outputMeters[13] = VuMeterSingleStripe(7);
    state.outputMeters[14] = VuMeterSingleStripe(6);
    state.outputMeters[15] = VuMeterSingleStripe(5);

    state.statusLeds = STATUS_POWER | STATUS_IN1_8;
    state.statusLedsBlinking = STATUS_READY | STATUS_USB;
}

static inline void MapMetersToDriverBuffer(
    etl::span<u32, MeterTask::CHANNEL_COUNT> meters, etl::span<u8> buffer)
{
    for (int i = 0; i < 20; ++i) {
        buffer[i] = 0;
    }

    for (int com = 0; com < 8; ++com) {
        int bit = (7 - com);

        for (int row = 0; row < 10; ++row) {
            int outRow = 9 - row;

            buffer[outRow] |= (meters[com] & (1 << row)) ? (1 << bit) : 0;
            buffer[outRow + 10] |= (meters[com + 8] & (1 << row)) ? (1 << bit) : 0;
        }
    }
}

void MeterTask::MapStateToDriverBuffers(DisplayState& state)
{
    auto inputBuffer = m_inputBoardDriver.GetDisplayBuffer();
    auto outputBuffer = m_outputBoardDriver.GetDisplayBuffer();

    MapMetersToDriverBuffer(state.inputMeters, inputBuffer);

    m_inputBoardDriver.SendDisplayDataAndSwapBuffers();

    MapMetersToDriverBuffer(state.outputMeters, outputBuffer);

    u32 currentStatusLeds = state.statusLeds;
    if (VuMeterBlinkState()) {
        currentStatusLeds |= state.statusLedsBlinking;
    }

    outputBuffer[20] = currentStatusLeds & STATUS_POWER;
    outputBuffer[21] = currentStatusLeds & (~STATUS_POWER);

    m_outputBoardDriver.SendDisplayDataAndSwapBuffers();
}
