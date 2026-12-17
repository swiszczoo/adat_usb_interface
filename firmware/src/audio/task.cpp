#include "task.hpp"

#include "../pins.hpp"

#include <cmath>
#include <cstdint>

#include <stm32f4xx_ll_gpio.h>

static std::int32_t g_sine[48 * 8];
static std::int32_t g_rx1[48 * 8];
static std::int32_t g_rx2[48 * 8];

[[noreturn]] void AudioTask::TaskEntry()
{
    m_i2s2Driver.Init();
    m_i2s3Driver.Init();

    m_i2s2Driver.EnableDmaInterrupt();

    for (int i = 0; i < 48; ++i) {
        g_sine[8 * i] = sinf(i / 48.f * 2 * M_PI) * (float)((1L << 29));
        g_sine[8 * i] = __REV(__REV16(g_sine[8 * i]));

        for (int j = 1; j < 8; ++j) {
            g_sine[8 * i + j] = g_sine[8 * i];
        }
    }

    m_i2s2Driver.TransceiveBuffers(g_sine, g_rx1);
    m_i2s3Driver.TransceiveBuffers(g_sine, g_rx2);

    m_i2s2Driver.Enable();
    m_i2s3Driver.Enable();

    LL_GPIO_SetOutputPin(Pins::I2S_RESYNC_REQ.port, Pins::I2S_RESYNC_REQ.pin);

    vTaskSuspend(xTaskGetCurrentTaskHandle());

    while (true) {}
}

OPTIMIZED void AudioTask::HandleDmaIsr()
{
    m_i2s2Driver.TransceiveBuffers(g_sine, g_rx1);
    m_i2s3Driver.TransceiveBuffers(g_sine, g_rx2);
}

