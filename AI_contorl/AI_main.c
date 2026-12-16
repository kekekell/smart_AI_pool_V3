#include "AI_main.h"
#include "main.h"
#include <string.h>
#include "network.h"
#include "stai.h"

#define INPUT_W  128
#define INPUT_H  128
#define INPUT_C  3
#define INPUT_SIZE  (INPUT_W * INPUT_H * INPUT_C)

static STAI_NETWORK_CONTEXT_DECLARE(net_ctx, STAI_NETWORK_CONTEXT_SIZE);
ALIGN_32BYTES(static uint8_t activations_buf[STAI_NETWORK_ACTIVATIONS_SIZE_BYTES])
    __attribute__((section(".ai_activations")));

static stai_ptr g_inputs[1] = {0};
static stai_ptr g_outputs[1] = {0};
static AI_Result g_result = {-1, 0.0f, "unknown"};

static const char* const kLabels[4] = {"black", "clean", "foam", "something"};

static float dequantize_u8(uint8_t qval, float scale, int16_t zp) {
    return (float)((int32_t)qval - zp) * scale;
}

const char* AI_Label(int index) {
    if (index < 0 || index > 3) return "unknown";
    return kLabels[index];
}

int AI_Init(void) {
    stai_return_code ret;

    ret = stai_runtime_init();
    if (ret != STAI_SUCCESS) return -1;

    ret = stai_network_init(net_ctx);
    if (ret != STAI_SUCCESS) return -2;

    stai_ptr act = (stai_ptr)activations_buf;
    ret = stai_network_set_activations(net_ctx, &act, 1);
    if (ret != STAI_SUCCESS) return -3;

    stai_size n;
    stai_network_get_inputs(net_ctx, g_inputs, &n);
    stai_network_get_outputs(net_ctx, g_outputs, &n);

    return 0;
}

int AI_Run(const uint8_t* rgb888_data) {
    if (!g_inputs[0] || !g_outputs[0]) return -1;
    if (!rgb888_data) return -2;

    __builtin_assume_aligned(rgb888_data, 4);
    memcpy(g_inputs[0], rgb888_data, INPUT_SIZE);

    stai_return_code ret = stai_network_run(net_ctx, STAI_MODE_SYNC);
    if (ret != STAI_SUCCESS) return -3;

    uint8_t* out = (uint8_t*)g_outputs[0];
    float confs[4];
    int max_idx = 0;

    for (int i = 0; i < 4; i++) {
        confs[i] = dequantize_u8(out[i], 0.00390625f, 0);
        if (confs[i] > confs[max_idx]) max_idx = i;
    }

    g_result.index = max_idx;
    g_result.confidence = confs[max_idx];
    g_result.label = kLabels[max_idx];

    return 0;
}

AI_Result AI_GetResult(void) {
    return g_result;
}
