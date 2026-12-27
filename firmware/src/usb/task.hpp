#pragma once
#include "../audio/audio_buffer.hpp"
#include "../common/freertos_task.hpp"

#include <FreeRTOS.h>
#include <task.h>

class UsbTask : public FreeRTOSTask<UsbTask, 512> {
public:
    UsbTask(AudioBuffer& buffer)
        : FreeRTOSTask(*this)
        , m_buffer(buffer)
    {
    }

    [[noreturn]] void TaskEntry();

private:
    AudioBuffer& m_buffer;

    void ReadSamplesFromHost();
    void SetFeedbackEndpoint();
};
