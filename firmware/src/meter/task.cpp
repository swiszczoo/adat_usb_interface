#include "task.hpp"

#include "../common/trap.hpp"

#include <stm32f4xx.h>

// NOLINTNEXTLINE(cppcoreguidelines-pro-type-cstyle-cast)
static const auto I2C = I2C1;
static constexpr int I2C_DMA_TX_CHANNEL = 1;
static constexpr int I2C_DMA_TX_STREAM = 6;
static constexpr u8 INPUT_BOARD_I2C_ADDRESS = 0xD0;
static constexpr u8 OUTPUT_BOARD_I2C_ADDRESS = 0xD2;

static constexpr char MARQUEE_TEXT[] = "RETHERA 07.01.2027 KONCERT WSTEP FREE";
static constexpr TickType_t MARQUEE_STEP_PERIOD = pdMS_TO_TICKS(70);

// Invisible columns between the boards, so that the text keeps its shape
// while crossing the physical gap on the front panel
static constexpr int BOARD_GAP_COLUMNS = 3;
static constexpr int OUTPUT_BOARD_FIRST_COLUMN
    = MeterTask::CHANNEL_COUNT + BOARD_GAP_COLUMNS;
static constexpr int MARQUEE_VIEW_WIDTH
    = OUTPUT_BOARD_FIRST_COLUMN + MeterTask::CHANNEL_COUNT;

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
    , m_marquee(MARQUEE_TEXT, MARQUEE_VIEW_WIDTH)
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

    TickType_t lastWakeTime = xTaskGetTickCount();

    while (true) {
        RenderDisplay(m_displayState);
        MapStateToDriverBuffers(m_displayState);
        m_marquee.Advance();

        vTaskDelayUntil(&lastWakeTime, MARQUEE_STEP_PERIOD);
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

    for (int i = 0; i < CHANNEL_COUNT; ++i) {
        state.inputMeters[i] = m_marquee.GetColumn(i);
        state.outputMeters[i]
            = m_marquee.GetColumn(OUTPUT_BOARD_FIRST_COLUMN + i);
    }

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

    // Release the bus before the task goes to sleep
    if (m_outputBoardDriver.SendDisplayDataAndSwapBuffers()) {
        m_i2cDriver.FinishTransfer();
    }
}
