#include "task.hpp"

#include "../common/num_types.hpp"
#include "../global/clock_counter.hpp"
#include "descriptors.hpp"

#include <stm32f4xx.h>

#include <cmath>

#include <device/dcd.h>
#include <tusb.h>

static u8 g_kupsko[1024];
static i32 g_sine[6 * 16 * 32];

[[noreturn]] void UsbTask::TaskEntry()
{
    NVIC_EnableIRQ(OTG_HS_IRQn);
    NVIC_SetPriority(OTG_HS_IRQn, 5);

    tusb_rhport_init_t dev_init = {
        .role = TUSB_ROLE_DEVICE,
        .speed = TUSB_SPEED_HIGH
    };
    tusb_init(BOARD_TUD_RHPORT, &dev_init);

    for (int i = 0; i < 6 * 32; ++i) {
        for (int j = 0; j < 16; ++j) {
            g_sine[i * 16 + j] = sinf((j + 1) * i / 6.f / 32.f * 2 * M_PI) * (float)((1L << 31));
            g_sine[i * 16 + j] &= 0xFFFFFF00;
        }
    }

    tud_audio_write(g_sine, 6 * 16 * 4);
    tud_audio_fb_set(0x0600);

    while (true) {
        tud_task();
        ReadSamplesFromHost();
        SetFeedbackEndpoint();
    }
}

void UsbTask::ReadSamplesFromHost()
{
    static constexpr u32 CHUNK_SIZE = AudioBuffer::CHANNELS_PER_BUFFER * sizeof(u32);

    u32 bytesToRead = tud_audio_available();
    u32 sampleCount = bytesToRead / 16 / sizeof(u32);

    if (sampleCount == 0) {
        return;
    }

    auto [ch1_8, ch9_16] = m_buffer.GetOutSamplesWritePtr(sampleCount);

    if (!ch1_8) {
        tud_audio_clear_ep_out_ff();
        return;
    }

    while (bytesToRead >= sizeof(u32)) {
        tud_audio_read(ch1_8, CHUNK_SIZE);
        tud_audio_read(ch9_16, CHUNK_SIZE);

        ch1_8 += AudioBuffer::CHANNELS_PER_BUFFER;
        ch9_16 += AudioBuffer::CHANNELS_PER_BUFFER;
        bytesToRead -= 2 * CHUNK_SIZE;
    }

    m_buffer.NotifyOutSamplesWritten(sampleCount);
}

void UsbTask::SetFeedbackEndpoint()
{
    m_buffer.UpdateOutputFeedbackValue();
    tud_audio_fb_set(m_buffer.GetOutputFeedbackEndpointValue());
}

extern "C" {

void OTG_HS_IRQHandler()
{
    USB_OTG_HS->GINTMSK |= USB_OTG_GINTMSK_SOFM;
    
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-cstyle-cast)
    if (USB_OTG_HS->GINTSTS & USB_OTG_GINTSTS_SOF) {
        auto& counter = ClockCounter::instance();
        counter.NotifyUSBStartOfFrameFromISR(counter.GetCycleCounter());
    }

    tud_int_handler(BOARD_TUD_RHPORT);
}

void tud_mount_cb()
{
    dcd_sof_enable(0, true);
}

void tud_umount_cb(void) 
{
}

void tud_suspend_cb(bool) 
{
}

void tud_resume_cb(void) 
{
}

bool tud_audio_set_req_ep_cb(
    u8 rhport, tusb_control_request_t const* p_request, u8* pBuff)
{
    // unimplemented
    return false;
}

bool tud_audio_set_req_itf_cb(
    u8 rhport, tusb_control_request_t const* p_request, u8* pBuff)
{
    // unimplemented
    return false;
}

bool tud_audio_set_req_entity_cb(
    u8 rhport, tusb_control_request_t const* p_request, u8* pBuff)
{
    // TODO: implement
    return true;
}

bool tud_audio_get_req_ep_cb(
    u8 rhport, tusb_control_request_t const* p_request)
{
    return false;
}

bool tud_audio_get_req_itf_cb(
    u8 rhport, tusb_control_request_t const* p_request)
{
    return false;
}

static inline bool HandleEntityRequestClockSource(
    u8 rhport, tusb_control_request_t const* p_request, int sampleRate)
{
    u8 ctrlSel = TU_U16_HIGH(p_request->wValue);

    switch (ctrlSel) {
    case AUDIO20_CS_CTRL_SAM_FREQ: {
        switch (p_request->bRequest) {
        case AUDIO20_CS_REQ_CUR: {
            audio20_control_cur_4_t response;
            response.bCur = sampleRate;

            return tud_audio_buffer_and_schedule_control_xfer(
                rhport, p_request, &response, sizeof(response));
        }
        case AUDIO20_CS_REQ_RANGE: {
            audio20_control_range_4_n_t(1) response {};
            response.wNumSubRanges = 1;
            response.subrange[0] = { sampleRate, sampleRate, 0 };

            return tud_audio_buffer_and_schedule_control_xfer(
                rhport, p_request, &response, sizeof(response));
        }
        }
    }
    case AUDIO20_CS_CTRL_CLK_VALID: {
        audio20_control_cur_1_t response;
        response.bCur = true;

        return tud_audio_buffer_and_schedule_control_xfer(
            rhport, p_request, &response, sizeof(response));
    }
    }

    return false;
}

static inline bool HandleEntityRequestClockSelector(
    u8 rhport, tusb_control_request_t const* p_request)
{
    u8 ctrlSel = TU_U16_HIGH(p_request->wValue);

    switch (ctrlSel) {
    case AUDIO20_CX_CTRL_CONTROL:
        audio20_control_cur_1_t response;
        response.bCur = 0x01;

        return tud_audio_buffer_and_schedule_control_xfer(
            rhport, p_request, &response, sizeof(response));
    }

    return false;
}

bool tud_audio_get_req_entity_cb(
    u8 rhport, tusb_control_request_t const* p_request)
{
    u8 entityID = TU_U16_HIGH(p_request->wIndex);

    switch (entityID) {
    case EntityNumber::EN_CLK48:
        return HandleEntityRequestClockSource(rhport, p_request, 48000);
    case EntityNumber::EN_CLK44:
        return HandleEntityRequestClockSource(rhport, p_request, 44100);
    case EntityNumber::EN_CLOCK_SELECTOR:
        return HandleEntityRequestClockSelector(rhport, p_request);
    }

    return false;
}

void tud_audio_feedback_params_cb(
    u8 func_id, u8 alt_itf, 
    audio_feedback_params_t* feedback_param)
{
    feedback_param->method = AUDIO_FEEDBACK_METHOD_DISABLED;
}

bool tud_audio_tx_done_isr(u8 rhport, u16 n_bytes_sent, u8 func_id, u8 ep_in,
                           u8 cur_alt_setting)
{
    const int SIZE = 6 * 16 * sizeof(u32);
    static u32 num = 0;
    ++num;
    num &= 31;
    tud_audio_write(g_sine + (num * SIZE / 4), SIZE);
    return true;
}

}
