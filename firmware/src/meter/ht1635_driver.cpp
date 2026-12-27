#include "ht1635_driver.hpp"

#include <etl/array.h>

HT1635Driver::HT1635Driver(I2CTxDMADriver& driver, u8 slaveAddress)
    : m_driver(driver)
    , m_slaveAddress(slaveAddress)
    , m_secondBufferActive(false)
    , m_bufferFirst({})
    , m_bufferSecond({})
{
    static constexpr u8 WRITE_RAM_COMMAND = 0b10000000;

    m_bufferFirst.command = WRITE_RAM_COMMAND;
    m_bufferSecond.command = WRITE_RAM_COMMAND;

    m_bufferFirst.address = 0;
    m_bufferSecond.address = 0;

    static_assert(sizeof(HT1635Driver::WriteBufferWithCommand) == 46, 
        "invalid WriteBufferWithCommand size");
}

bool HT1635Driver::Enable()
{
    bool result = SendDisplayDataAndSwapBuffers();
    if (!result) {
        return false;
    }

    return SetChipMode(ChipMode::OSCILLATOR_ON_LED_ON);
}

bool HT1635Driver::SetChipMode(ChipMode mode)
{
    static constexpr u8 SYSTEM_MODE_COMMAND = 0b10000010;

    etl::array<u8, 2> systemModePacket {
        SYSTEM_MODE_COMMAND,
        static_cast<u8>(mode)
    };
    
    bool result = m_driver.TransmitBytes(
        m_slaveAddress, systemModePacket);

    if (!result) {
        return false;
    }

    return m_driver.FinishTransfer();
}

bool HT1635Driver::SetBlinkingFrequency(BlinkFrequency frequency)
{
    static constexpr u8 BLINKING_FREQUENCY_COMMAND = 0b10000100;

    etl::array<u8, 2> blinkFrequencyPacket {
        BLINKING_FREQUENCY_COMMAND,
        static_cast<u8>(frequency)
    };

    bool result = m_driver.TransmitBytes(
        m_slaveAddress, blinkFrequencyPacket);

    if (!result) {
        return false;
    }

    return m_driver.FinishTransfer();
}

bool HT1635Driver::SetCommonDriverType(DriverType driver)
{
    static constexpr u8 COM_OPTION_COMMAND = 0b10001000;

    etl::array<u8, 2> comOptionPacket {
        COM_OPTION_COMMAND,
        static_cast<u8>(driver)
    };

    bool result = m_driver.TransmitBytes(
        m_slaveAddress, comOptionPacket);

    if (!result) {
        return false;
    }

    return m_driver.FinishTransfer();
}

bool HT1635Driver::SetCascadeMode(CascadeMode cascade)
{
    static constexpr u8 CASCADE_SET_MODE_COMMAND = 0b10100000;

    etl::array<u8, 2> cascadeSetModePacket {
        CASCADE_SET_MODE_COMMAND,
        static_cast<u8>(cascade)
    };

    bool result = m_driver.TransmitBytes(
        m_slaveAddress, cascadeSetModePacket);

    if (!result) {
        return false;
    }

    return m_driver.FinishTransfer();
}

bool HT1635Driver::SetDutyCycle(DutyCycle duty)
{
    static constexpr u8 PWM_DUTY_COMMAND = 0b11000000;

    etl::array<u8, 2> pwmDutyPacket {
        PWM_DUTY_COMMAND,
        static_cast<u8>(duty)
    };

    bool result = m_driver.TransmitBytes(
        m_slaveAddress, pwmDutyPacket);

    if (!result) {
        return false;
    }

    return m_driver.FinishTransfer();
}

etl::span<u8> HT1635Driver::GetDisplayBuffer()
{
    return m_secondBufferActive ? m_bufferSecond.ram : m_bufferFirst.ram;
}

bool HT1635Driver::SendDisplayDataAndSwapBuffers()
{
    WriteBufferWithCommand& activeBuffer 
        = m_secondBufferActive ? m_bufferSecond : m_bufferFirst;

    bool result = m_driver.TransmitObject(
        m_slaveAddress, activeBuffer);
    m_secondBufferActive ^= true;

    return result;
}
