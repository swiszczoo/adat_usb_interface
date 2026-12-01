#include "task.hpp"
#include "descriptors.hpp"

#include <stm32f4xx.h>

#include <cmath>
#include <tusb.h>

static uint8_t g_kupsko[1024];
static int32_t g_sine[6 * 16];

[[noreturn]] void UsbTask::TaskEntry()
{
    tusb_rhport_init_t dev_init = {
        .role = TUSB_ROLE_DEVICE,
        .speed = TUSB_SPEED_HIGH
    };
    tusb_init(BOARD_TUD_RHPORT, &dev_init);


    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 16; ++j) {
            g_sine[i * 16 + j] = sinf(i / 6.f * 2 * M_PI) * (1 << 31);
            g_sine[i * 16 + j] &= 0xFFFFFF00;
        }
    }

    while (true) {
        tud_task();

        if (tud_audio_available()) {
            uint16_t retSize = tud_audio_read(g_kupsko, 1024);
            uint16_t sampleCount = retSize / 4;

            tud_audio_write(g_sine, sizeof(g_sine));
            tud_audio_fb_set(0x0600);
        }
    }
}

extern "C" {

void OTG_HS_IRQHandler()
{
    tud_int_handler(BOARD_TUD_RHPORT);
}

bool tud_audio_set_req_ep_cb(
    uint8_t rhport, tusb_control_request_t const* p_request, uint8_t* pBuff)
{
    // unimplemented
    return false;
}

bool tud_audio_set_req_itf_cb(
    uint8_t rhport, tusb_control_request_t const* p_request, uint8_t* pBuff)
{
    // unimplemented
    return false;
}

bool tud_audio_set_req_entity_cb(
    uint8_t rhport, tusb_control_request_t const* p_request, uint8_t* pBuff)
{
    // TODO: implement
    return true;
}

bool tud_audio_get_req_ep_cb(
    uint8_t rhport, tusb_control_request_t const* p_request)
{
    return false;
}

bool tud_audio_get_req_itf_cb(
    uint8_t rhport, tusb_control_request_t const* p_request)
{
    return false;
}

static inline bool HandleEntityRequestClockSource(
    uint8_t rhport, tusb_control_request_t const* p_request, int sampleRate)
{
    uint8_t ctrlSel = TU_U16_HIGH(p_request->wValue);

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
    uint8_t rhport, tusb_control_request_t const* p_request)
{
    uint8_t ctrlSel = TU_U16_HIGH(p_request->wValue);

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
    uint8_t rhport, tusb_control_request_t const* p_request)
{
    uint8_t entityID = TU_U16_HIGH(p_request->wIndex);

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
    uint8_t func_id, uint8_t alt_itf, 
    audio_feedback_params_t* feedback_param)
{
    feedback_param->method = AUDIO_FEEDBACK_METHOD_DISABLED;
}

}
