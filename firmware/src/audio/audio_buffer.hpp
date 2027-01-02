#pragma once
#include "audio_queue.hpp"
#include "../common/num_types.hpp"

#include <stm32f4xx_ll_dma.h>

#include <etl/circular_buffer.h>

#include <utility>

class AudioBuffer {
public:
    static inline constexpr u32 CHANNELS_PER_BUFFER = 8;

    void SetI2SDmaStreams(int rxStream, int txStream)
    {
        m_dmaRxStream = rxStream;
        m_dmaTxStream = txStream;
    }

    std::pair<i32*, i32*> GetOutSamplesWritePtr(u32 sampleCount)
    {
        sampleCount *= CHANNELS_PER_BUFFER;

        if (m_outQueue.GetN() >= QUEUE_SIZE - sampleCount) {
            return { nullptr, nullptr };
        } else {
            return m_outQueue.GetWritePtr(sampleCount);
        }
    }

    void NotifyOutSamplesWritten(u32 sampleCount)
    {
        sampleCount *= CHANNELS_PER_BUFFER;
        m_outQueue.NotifyWrite(sampleCount);
        m_outPacketSizes.push(sampleCount);
    }

    void UpdateOutputFeedbackValue()
    {
        u32 baseFeedback = 0;
    }

    u32 GetOutputFeedbackEndpointValue() const
    {
        return m_feedbackOut;
    }

private:
    static inline constexpr u32 QUEUE_SIZE = 1024;
    static inline constexpr u32 SETPOINT = 192;
    static inline constexpr u32 MAX_DEVIATION = 96;

    AudioQueue<QUEUE_SIZE> m_inQueue;
    AudioQueue<QUEUE_SIZE> m_outQueue;
    etl::circular_buffer<u32, QUEUE_SIZE> m_outPacketSizes;

    int m_dmaRxStream { 0 };
    int m_dmaTxStream { 0 }; 

    bool m_prefilledIn { false };
    bool m_prefilledOut { false };

    u32 m_feedbackIn {};
    u32 m_feedbackOut { 0x0600 };
};
