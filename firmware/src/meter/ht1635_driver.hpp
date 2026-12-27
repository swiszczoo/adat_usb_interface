#pragma once
#include "i2c_tx_dma_driver.hpp"

class HT1635Driver {
public:
    enum class ChipMode {
        OSCILLATOR_OFF_LED_OFF = 0,
        OSCILLATOR_ON_LED_OFF = 2,
        OSCILLATOR_ON_LED_ON = 3
    };

    enum class BlinkFrequency {
        NO_BLINK,
        FREQ_2HZ,
        FREQ_1HZ,
        FREQ_HALF_HZ,
    };

    enum class DriverType {
        NMOS,
        PMOS
    };

    enum class CascadeMode {
        SLAVE_MODE = 0,
        RC_OSC_MASTER_MODE_0_NO_OUTPUT = 4,
        RC_OSC_MASTER_MODE_1_OUTPUT,
        EXT_CLK_MASTER_MODE_0_NO_OUTPUT,
        EXT_CLK_MASTER_MODE_1_OUTPUT,
    };

    enum class DutyCycle {
        PWM_1_16,
        PWM_2_16,
        PWM_3_16,
        PWM_4_16,
        PWM_5_16,
        PWM_6_16,
        PWM_7_16,
        PWM_8_16,
        PWM_9_16,
        PWM_10_16,
        PWM_11_16,
        PWM_12_16,
        PWM_13_16,
        PWM_14_16,
        PWM_15_16,
        PWM_FULL,
    };

    HT1635Driver(I2CTxDMADriver& driver, u8 slaveAddress);
    ~HT1635Driver() = default;

    HT1635Driver(const HT1635Driver&) = delete;
    HT1635Driver(HT1635Driver&&) = delete;
    HT1635Driver& operator=(const HT1635Driver&) = delete;
    HT1635Driver& operator=(HT1635Driver&&) = delete;

    void Init() { }
    bool Enable();

    bool SetChipMode(ChipMode mode);
    bool SetBlinkingFrequency(BlinkFrequency frequency);
    bool SetCommonDriverType(DriverType driver);
    bool SetCascadeMode(CascadeMode cascade);
    bool SetDutyCycle(DutyCycle duty);

    etl::span<u8> GetDisplayBuffer();
    bool SendDisplayDataAndSwapBuffers();

private:
    struct __attribute__((__packed__)) WriteBufferWithCommand {
        u8 command;
        u8 address;
        etl::array<u8, 44> ram;
    };

    I2CTxDMADriver& m_driver;
    u8 m_slaveAddress;

    bool m_secondBufferActive;

    WriteBufferWithCommand m_bufferFirst;
    WriteBufferWithCommand m_bufferSecond;
};
