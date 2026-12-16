/**
  ******************************************************************************
  * @file    network.c
  * @author  AST Embedded Analytics Research Platform
  * @date    2026-08-07T17:42:34+0000
  * @brief   AI Tool Automatic Code Generator for Embedded NN computing
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  ******************************************************************************
  */

#include "ai_lite_inspect.h"
#include "ai_platform_interface.h"
#include "layers.h"
#include "core_convert.h"
#include "network.h"
#include "network_details.h"
#include "network_data.h"
#include "stai_events.h"

#include "ai_lite_inspect.h"

#include "lite_operators.h"
/*****************************************************************************/
#define STAI_INTERNAL_API_MAJOR               (1)
#define STAI_INTERNAL_API_MINOR               (0)
#define STAI_INTERNAL_API_MICRO               (0)

#define STAI_MAGIC                            (0xB1C00100)

/*****************************************************************************/
#define _STAI_CONCAT_ARG(a, b)     a ## b
#define STAI_CONCAT(a, b)         _STAI_CONCAT_ARG(a, b)

/*!  STAI_CAST SECTION                       *********************************/
#define STAI_CAST(type, expr) \
  ((type)(expr))


/*****************************************************************************/
#define STAI_SIZE(_size) \
  ((stai_size)(_size))

/*****************************************************************************/
#define STAI_INIT_BUFFER(_flags, _size, _address) \
  { \
    .size = (_size), \
    .address = (uintptr_t)(_address), \
    .flags = (_flags), \
  }

#define STAI_INIT_TENSOR(_name, _flags, _fmt, _size_bytes, _shape, _scale, _zeropoint) \
  { \
    .size_bytes = (_size_bytes), \
    .flags = (_flags), \
    .format = (stai_format)(_fmt), \
    .shape = STAI_PACK(_shape), \
    .scale = STAI_PACK(_scale), \
    .zeropoint = STAI_PACK(_zeropoint), \
    .name = (_name) \
  }

#define STAI_INIT_ARRAY(_size, _ptr) \
  { .size = STAI_SIZE(_size), .data = STAI_PACK(_ptr) }


#define STAI_CAST_ARRAY(_type, _size, _ptr) \
  { .size = STAI_SIZE(_size), .data = (_type)STAI_PACK(_ptr) }


#define STAI_DECLARE_ARRAY(_type, _size, ...) \
  { .size = STAI_SIZE(_size), .data = (_type[_size]) { STAI_PACK(__VA_ARGS__) } }


#define STAI_EMPTY_ARRAY() \
  { .size = 0, .data = NULL }


#define STAI_INIT_VERSION(_major, _minor, _micro) \
  { .major = (_major), .minor = (_minor), .micro = (_micro), .reserved = 0x0 }

/*****************************************************************************/
/**  Getters and setters  **/

#define STAI_GET_ARRAY_SIZE(nd_array) \
  (nd_array.size)


#define STAI_GET_ARRAY_ELEM(nd_array, pos) \
  (nd_array.data[(pos)])

#define _STAI_SET_ERROR(net_ctx, cond, value, exit) { \
  if (!(net_ctx)) { return STAI_ERROR_NETWORK_INVALID_CONTEXT_HANDLE; } \
  if (((uintptr_t)net_ctx) & (_STAI_CONTEXT_ALIGNMENT-1)) { return STAI_ERROR_NETWORK_INVALID_CONTEXT_ALIGNMENT; } \
  if (((value) >= STAI_ERROR_GENERIC) && (cond)) { \
    if ((net_ctx)->_return_code == STAI_SUCCESS) { \
      (net_ctx)->_return_code = (value); \
    } \
    return (exit); \
  } \
}

/*****************************************************************************/
/* TODO REMOVE THESE TWO MACROS */
#define STAI_EVENT_NODE_START_CB
#define STAI_EVENT_NODE_STOP_CB

#ifdef STAI_EVENT_NODE_START_CB
#ifndef _STAI_NETWORK_EVENT_NODE_START_CB
  #define _STAI_NETWORK_EVENT_NODE_START_CB(_node_id, _buffers_size, ...) \
  if (net_ctx->_callback) { \
    const stai_event_node_start_stop _start_event = { \
      .node_id=(_node_id), \
      .buffers={ \
        .size=(_buffers_size), \
        .data=(stai_ptr const*)(const stai_ptr[_buffers_size])STAI_PACK(__VA_ARGS__) \
      } \
    }; \
    net_ctx->_callback(net_ctx->_callback_cookie, STAI_EVENT_NODE_START, (const void*)&_start_event); \
  }
#endif
#else
  #define _STAI_NETWORK_EVENT_NODE_START_CB(_node_id, _buffers_size, ...) \
    do { /* _STAI_NETWORK_EVENT_NODE_START_CB() */ } while(0);
#endif      /* STAI_EVENT_NODE_START_CB */

#ifdef STAI_EVENT_NODE_STOP_CB
#ifndef _STAI_NETWORK_EVENT_NODE_STOP_CB
  #define _STAI_NETWORK_EVENT_NODE_STOP_CB(_node_id, _buffers_size, ...) \
  if (net_ctx->_callback) { \
    const stai_event_node_start_stop _stop_event = { \
      .node_id=(_node_id), \
      .buffers={ \
        .size=(_buffers_size), \
        .data=(stai_ptr const*)(stai_ptr[_buffers_size])STAI_PACK(__VA_ARGS__) \
      } \
    }; \
    net_ctx->_callback(net_ctx->_callback_cookie, STAI_EVENT_NODE_STOP, (const void*)&_stop_event); \
  }
#endif
#else
  #define _STAI_NETWORK_EVENT_NODE_STOP_CB(_node_id, _buffers_size, ...) \
    do { /* _STAI_NETWORK_EVENT_NODE_STOP_CB() */ } while(0);
#endif      /* STAI_EVENT_NODE_STOP_CB */


/*****************************************************************************/
#define _STAI_NETWORK_MODEL_SIGNATURE     "0x8067b54293bd69d0678f5e652b443a67"
#define _STAI_NETWORK_DATETIME            "2026-08-07T17:42:34+0000"
#define _STAI_NETWORK_COMPILE_DATETIME    __DATE__ " " __TIME__

#define _STAI_CONTEXT_ALIGNMENT        STAI_NETWORK_CONTEXT_ALIGNMENT

/*****************************************************************************/
#define g_network_activations_1     (NULL)




#if defined(HAVE_NETWORK_INFO)
/*****************************************************************************/
static const stai_network_info g_network_info = {
  .model_signature = _STAI_NETWORK_MODEL_SIGNATURE,
  .c_compile_datetime = _STAI_NETWORK_COMPILE_DATETIME,
  .c_model_name = STAI_NETWORK_MODEL_NAME,
  .c_model_datetime = _STAI_NETWORK_DATETIME,
  .c_model_signature = 0x0,
  .runtime_version = STAI_INIT_VERSION(12, 0, 1),
  .tool_version = STAI_INIT_VERSION(4, 0, 1),
  .api_version = STAI_INIT_VERSION(1, 0, 0),
  .n_macc = STAI_NETWORK_MACC_NUM,
  .n_nodes = STAI_NETWORK_NODES_NUM,
  .flags = STAI_NETWORK_FLAGS,
  .n_inputs = STAI_NETWORK_IN_NUM,
  .n_outputs = STAI_NETWORK_OUT_NUM,
  .n_activations = STAI_NETWORK_ACTIVATIONS_NUM,
  .n_weights = STAI_NETWORK_WEIGHTS_NUM,
  .n_states = STAI_NETWORK_STATES_NUM,
  .inputs = (stai_tensor[STAI_NETWORK_IN_NUM]) {
    STAI_INIT_TENSOR(
      STAI_NETWORK_IN_1_NAME,
      STAI_NETWORK_IN_1_FLAGS,
      STAI_NETWORK_IN_1_FORMAT,
      STAI_NETWORK_IN_1_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 4, 1, 128, 128, 3),
      STAI_DECLARE_ARRAY(float, 1, 0.007750865072011948f),
      STAI_DECLARE_ARRAY(int16_t, 1, 129)),
    },
    .outputs = (stai_tensor[STAI_NETWORK_OUT_NUM]) {
    STAI_INIT_TENSOR(
      STAI_NETWORK_OUT_1_NAME,
      STAI_NETWORK_OUT_1_FLAGS,
      STAI_NETWORK_OUT_1_FORMAT,
      STAI_NETWORK_OUT_1_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 2, 1, 4),
      STAI_DECLARE_ARRAY(float, 1, 0.00390625f),
      STAI_DECLARE_ARRAY(int16_t, 1, 0)),
    },
  .activations = (stai_tensor[STAI_NETWORK_ACTIVATIONS_NUM]) {
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_ACTIVATION_1_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_ACTIVATION_1_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 102656),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    },
  .weights = (stai_tensor[STAI_NETWORK_WEIGHTS_NUM]) {
    STAI_INIT_TENSOR(
      (NULL),
      STAI_NETWORK_WEIGHT_1_FLAGS,
      STAI_FORMAT_U8,
      STAI_NETWORK_WEIGHT_1_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 219584),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    },

  .states = NULL
};
#endif

#define _STAI_CONTEXT_ACQUIRE(_net_ctx, _net_handle) \
  _stai_network_context* _net_ctx = (_stai_network_context*)(_net_handle); \
  STAI_ASSERT(_net_ctx != NULL) \
  _STAI_SET_ERROR(_net_ctx, _net_ctx->_magic != STAI_MAGIC, \
                  STAI_ERROR_NETWORK_INVALID_CONTEXT_HANDLE, _net_ctx->_return_code)


/*****************************************************************************/
static
void _stai_network_check(_stai_network_context* net_ctx)
{
  stai_size idx;

// Check activations status
  for (idx=0; idx<STAI_NETWORK_ACTIVATIONS_NUM; idx++) {
    if (net_ctx->_activations[idx] == NULL) break;
  }
  net_ctx->_flags |= (idx == STAI_NETWORK_ACTIVATIONS_NUM) ? STAI_FLAG_ACTIVATIONS : STAI_FLAG_NONE;
// Check inputs status
  for (idx=0; idx<STAI_NETWORK_IN_NUM; idx++) {
    if (net_ctx->_inputs[idx] == NULL) break;
  }
  net_ctx->_flags |= (idx == STAI_NETWORK_IN_NUM) ? STAI_FLAG_INPUTS : STAI_FLAG_NONE;

  // Check outputs status
  for (idx=0; idx<STAI_NETWORK_OUT_NUM; idx++) {
    if (net_ctx->_outputs[idx] == NULL) break;
  }
  net_ctx->_flags |= (idx == STAI_NETWORK_OUT_NUM) ? STAI_FLAG_OUTPUTS : STAI_FLAG_NONE;

// Check weights status
  for (idx=0; idx<STAI_NETWORK_WEIGHTS_NUM; idx++) {
    if (net_ctx->_weights[idx] == NULL) break;
  }
  net_ctx->_flags |= (idx == STAI_NETWORK_WEIGHTS_NUM) ? STAI_FLAG_WEIGHTS : STAI_FLAG_NONE;
STAI_PRINT("  [_stai_network_check] flags: 0x%08x\n", net_ctx->_flags)
}


/*****************************************************************************/
STAI_API_ENTRY
stai_return_code stai_network_init(
  stai_network* network)
{
  /* Memory where to store internal context is provided by applications as a raw byte buffer */
  _stai_network_context* net_ctx = (_stai_network_context*)(network);
  net_ctx->_return_code = STAI_SUCCESS;
  STAI_PRINT("[Entering Network Init] network(%p) context_size(%d)\n", net_ctx, (int32_t)sizeof(_stai_network_context))

  _STAI_SET_ERROR(net_ctx, STAI_NETWORK_CONTEXT_SIZE != sizeof(_stai_network_context),
                 STAI_ERROR_NETWORK_INVALID_CONTEXT_SIZE, net_ctx->_return_code)

  {
    const _stai_network_context _network_context = {
      ._magic = STAI_MAGIC,
      ._signature = STAI_NETWORK_MODEL_SIGNATURE,
      ._flags = STAI_NETWORK_FLAGS,
      ._return_code = STAI_SUCCESS,
      ._callback = NULL,
      ._callback_cookie = NULL,
      ._activations = {
      (stai_ptr)g_network_activations_1
      },
      ._weights = {
      (stai_ptr)g_network_weights_array
      },
      ._inputs = {
    NULL},
      ._outputs = {
    NULL},
    };

    // Deep copy of internal context to opaque buffer provided by app
    *net_ctx = _network_context;

    _stai_network_check(net_ctx);
  }

  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_deinit(
  stai_network* network)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)

  /*  Reset flags to initial state  */
  net_ctx->_flags = STAI_NETWORK_FLAGS;
  return net_ctx->_return_code;
}

/*****************************************************************************/



/* Int quant #0 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_1_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #1 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_2_pad_before_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #2 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_3_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #3 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_4_pad_before_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #4 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_5_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #5 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_6_pad_before_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #6 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_7_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #7 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_8_pad_before_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #8 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_9_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #9 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_10_pad_before_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #10 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_11_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #11 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_12_pad_before_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #12 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_13_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #13 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_14_pad_before_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #14 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_15_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #15 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_16_pad_before_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #16 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_17_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #17 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_18_pad_before_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #18 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_19_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #19 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_20_pad_before_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #20 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_21_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #21 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_22_pad_before_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #22 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_23_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #23 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_24_pad_before_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #24 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_25_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #25 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_26_pad_before_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #26 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(conv2d_27_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0235294122248888f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #27 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(pool_28_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.022058824077248573f),
    AI_PACK_INTQ_ZP(-128)))

/* Int quant #28 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(gemm_29_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.10703546553850174f),
    AI_PACK_INTQ_ZP(22)))

/* Int quant #29 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(gemm_29_weights_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 4,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.004851359874010086f, 0.004257512278854847f, 0.004277342930436134f, 0.005210523959249258f),
    AI_PACK_INTQ_ZP(0, 0, 0, 0)))



/* Array#0 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_1_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 34848, AI_STATIC)

/* Array#1 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_2_pad_before_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 34848, AI_STATIC)

/* Array#2 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_3_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 69696, AI_STATIC)

/* Array#3 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_4_pad_before_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 69696, AI_STATIC)

/* Array#4 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_5_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 36992, AI_STATIC)

/* Array#5 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_6_pad_before_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 36992, AI_STATIC)

/* Array#6 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_7_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 36992, AI_STATIC)

/* Array#7 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_8_pad_before_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 36992, AI_STATIC)

/* Array#8 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_9_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 20736, AI_STATIC)

/* Array#9 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_10_pad_before_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 20736, AI_STATIC)

/* Array#10 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_11_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 20736, AI_STATIC)

/* Array#11 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_12_pad_before_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 20736, AI_STATIC)

/* Array#12 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_13_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 12800, AI_STATIC)

/* Array#13 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_14_pad_before_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 12800, AI_STATIC)

/* Array#14 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_15_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 12800, AI_STATIC)

/* Array#15 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_16_pad_before_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 12800, AI_STATIC)

/* Array#16 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_17_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 12800, AI_STATIC)

/* Array#17 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_18_pad_before_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 12800, AI_STATIC)

/* Array#18 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_19_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 12800, AI_STATIC)

/* Array#19 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_20_pad_before_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 12800, AI_STATIC)

/* Array#20 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_21_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 12800, AI_STATIC)

/* Array#21 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_22_pad_before_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 12800, AI_STATIC)

/* Array#22 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_23_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 12800, AI_STATIC)

/* Array#23 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_24_pad_before_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 12800, AI_STATIC)

/* Array#24 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_25_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 9216, AI_STATIC)

/* Array#25 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_26_pad_before_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 9216, AI_STATIC)

/* Array#26 */
AI_ARRAY_OBJ_DECLARE(
  conv2d_27_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 4096, AI_STATIC)

/* Array#27 */
AI_ARRAY_OBJ_DECLARE(
  pool_28_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 256, AI_STATIC)

/* Array#28 */
AI_ARRAY_OBJ_DECLARE(
  gemm_29_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 4, AI_STATIC)

/* Array#29 */
AI_ARRAY_OBJ_DECLARE(
  gemm_29_weights_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 1024, AI_STATIC)

/* Array#30 */
AI_ARRAY_OBJ_DECLARE(
  gemm_29_bias_array, AI_ARRAY_FORMAT_S32,
  NULL, NULL, 4, AI_STATIC)

/* Array#31 */
AI_ARRAY_OBJ_DECLARE(
  gemm_29_scratch0_array, AI_ARRAY_FORMAT_S16,
  NULL, NULL, 276, AI_STATIC)



/* Tensor #0 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_1_output, AI_STATIC,
  46, 0x1,
  AI_SHAPE_INIT(4, 1, 8, 64, 64), AI_STRIDE_INIT(4, 1, 64*64, 1, 64),
  1, &conv2d_1_output_array, &conv2d_1_output_array_intq)

/* Tensor #1 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_2_pad_before_output, AI_STATIC,
  87, 0x1,
  AI_SHAPE_INIT(4, 1, 8, 66, 66), AI_STRIDE_INIT(4, 1, 66*66, 1, 66),
  1, &conv2d_2_pad_before_output_array, &conv2d_2_pad_before_output_array_intq)

/* Tensor #2 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_3_output, AI_STATIC,
  91, 0x1,
  AI_SHAPE_INIT(4, 1, 16, 64, 64), AI_STRIDE_INIT(4, 1, 64*64, 1, 64),
  1, &conv2d_3_output_array, &conv2d_3_output_array_intq)

/* Tensor #3 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_4_pad_before_output, AI_STATIC,
  96, 0x1,
  AI_SHAPE_INIT(4, 1, 16, 66, 66), AI_STRIDE_INIT(4, 1, 66*66, 1, 66),
  1, &conv2d_4_pad_before_output_array, &conv2d_4_pad_before_output_array_intq)

/* Tensor #4 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_5_output, AI_STATIC,
  100, 0x1,
  AI_SHAPE_INIT(4, 1, 32, 32, 32), AI_STRIDE_INIT(4, 1, 32*32, 1, 32),
  1, &conv2d_5_output_array, &conv2d_5_output_array_intq)

/* Tensor #5 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_6_pad_before_output, AI_STATIC,
  105, 0x1,
  AI_SHAPE_INIT(4, 1, 32, 34, 34), AI_STRIDE_INIT(4, 1, 34*34, 1, 34),
  1, &conv2d_6_pad_before_output_array, &conv2d_6_pad_before_output_array_intq)

/* Tensor #6 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_7_output, AI_STATIC,
  109, 0x1,
  AI_SHAPE_INIT(4, 1, 32, 32, 32), AI_STRIDE_INIT(4, 1, 32*32, 1, 32),
  1, &conv2d_7_output_array, &conv2d_7_output_array_intq)

/* Tensor #7 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_8_pad_before_output, AI_STATIC,
  114, 0x1,
  AI_SHAPE_INIT(4, 1, 32, 34, 34), AI_STRIDE_INIT(4, 1, 34*34, 1, 34),
  1, &conv2d_8_pad_before_output_array, &conv2d_8_pad_before_output_array_intq)

/* Tensor #8 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_10_pad_before_output, AI_STATIC,
  2, 0x1,
  AI_SHAPE_INIT(4, 1, 64, 18, 18), AI_STRIDE_INIT(4, 1, 18*18, 1, 18),
  1, &conv2d_10_pad_before_output_array, &conv2d_10_pad_before_output_array_intq)

/* Tensor #9 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_9_output, AI_STATIC,
  118, 0x1,
  AI_SHAPE_INIT(4, 1, 64, 16, 16), AI_STRIDE_INIT(4, 1, 16*16, 1, 16),
  1, &conv2d_9_output_array, &conv2d_9_output_array_intq)

/* Tensor #10 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_11_output, AI_STATIC,
  6, 0x1,
  AI_SHAPE_INIT(4, 1, 64, 16, 16), AI_STRIDE_INIT(4, 1, 16*16, 1, 16),
  1, &conv2d_11_output_array, &conv2d_11_output_array_intq)

/* Tensor #11 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_12_pad_before_output, AI_STATIC,
  11, 0x1,
  AI_SHAPE_INIT(4, 1, 64, 18, 18), AI_STRIDE_INIT(4, 1, 18*18, 1, 18),
  1, &conv2d_12_pad_before_output_array, &conv2d_12_pad_before_output_array_intq)

/* Tensor #12 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_13_output, AI_STATIC,
  15, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 8, 8), AI_STRIDE_INIT(4, 1, 8*8, 1, 8),
  1, &conv2d_13_output_array, &conv2d_13_output_array_intq)

/* Tensor #13 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_14_pad_before_output, AI_STATIC,
  20, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 10, 10), AI_STRIDE_INIT(4, 1, 10*10, 1, 10),
  1, &conv2d_14_pad_before_output_array, &conv2d_14_pad_before_output_array_intq)

/* Tensor #14 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_15_output, AI_STATIC,
  24, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 8, 8), AI_STRIDE_INIT(4, 1, 8*8, 1, 8),
  1, &conv2d_15_output_array, &conv2d_15_output_array_intq)

/* Tensor #15 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_16_pad_before_output, AI_STATIC,
  29, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 10, 10), AI_STRIDE_INIT(4, 1, 10*10, 1, 10),
  1, &conv2d_16_pad_before_output_array, &conv2d_16_pad_before_output_array_intq)

/* Tensor #16 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_17_output, AI_STATIC,
  33, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 8, 8), AI_STRIDE_INIT(4, 1, 8*8, 1, 8),
  1, &conv2d_17_output_array, &conv2d_17_output_array_intq)

/* Tensor #17 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_18_pad_before_output, AI_STATIC,
  38, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 10, 10), AI_STRIDE_INIT(4, 1, 10*10, 1, 10),
  1, &conv2d_18_pad_before_output_array, &conv2d_18_pad_before_output_array_intq)

/* Tensor #18 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_19_output, AI_STATIC,
  42, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 8, 8), AI_STRIDE_INIT(4, 1, 8*8, 1, 8),
  1, &conv2d_19_output_array, &conv2d_19_output_array_intq)

/* Tensor #19 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_20_pad_before_output, AI_STATIC,
  51, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 10, 10), AI_STRIDE_INIT(4, 1, 10*10, 1, 10),
  1, &conv2d_20_pad_before_output_array, &conv2d_20_pad_before_output_array_intq)

/* Tensor #20 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_21_output, AI_STATIC,
  55, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 8, 8), AI_STRIDE_INIT(4, 1, 8*8, 1, 8),
  1, &conv2d_21_output_array, &conv2d_21_output_array_intq)

/* Tensor #21 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_22_pad_before_output, AI_STATIC,
  60, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 10, 10), AI_STRIDE_INIT(4, 1, 10*10, 1, 10),
  1, &conv2d_22_pad_before_output_array, &conv2d_22_pad_before_output_array_intq)

/* Tensor #22 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_23_output, AI_STATIC,
  64, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 8, 8), AI_STRIDE_INIT(4, 1, 8*8, 1, 8),
  1, &conv2d_23_output_array, &conv2d_23_output_array_intq)

/* Tensor #23 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_24_pad_before_output, AI_STATIC,
  69, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 10, 10), AI_STRIDE_INIT(4, 1, 10*10, 1, 10),
  1, &conv2d_24_pad_before_output_array, &conv2d_24_pad_before_output_array_intq)

/* Tensor #24 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_25_output, AI_STATIC,
  73, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 4, 4), AI_STRIDE_INIT(4, 1, 4*4, 1, 4),
  1, &conv2d_25_output_array, &conv2d_25_output_array_intq)

/* Tensor #25 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_26_pad_before_output, AI_STATIC,
  78, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 6, 6), AI_STRIDE_INIT(4, 1, 6*6, 1, 6),
  1, &conv2d_26_pad_before_output_array, &conv2d_26_pad_before_output_array_intq)

/* Tensor #26 */
AI_TENSOR_OBJ_DECLARE(
  conv2d_27_output, AI_STATIC,
  82, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 4, 4), AI_STRIDE_INIT(4, 1, 1, 256, 1024),
  1, &conv2d_27_output_array, &conv2d_27_output_array_intq)

/* Tensor #27 */
AI_TENSOR_OBJ_DECLARE(
  pool_28_output, AI_STATIC,
  129, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 1), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &pool_28_output_array, &pool_28_output_array_intq)

/* Tensor #28 */
AI_TENSOR_OBJ_DECLARE(
  gemm_29_bias, AI_STATIC,
  123, 0x0,
  AI_SHAPE_INIT(4, 1, 4, 1, 1), AI_STRIDE_INIT(4, 4, 4, 16, 16),
  1, &gemm_29_bias_array, NULL)

/* Tensor #29 */
AI_TENSOR_OBJ_DECLARE(
  gemm_29_output, AI_STATIC,
  124, 0x1,
  AI_SHAPE_INIT(4, 1, 4, 1, 1), AI_STRIDE_INIT(4, 1, 1, 4, 4),
  1, &gemm_29_output_array, &gemm_29_output_array_intq)

/* Tensor #30 */
AI_TENSOR_OBJ_DECLARE(
  gemm_29_scratch0, AI_STATIC,
  125, 0x0,
  AI_SHAPE_INIT(4, 1, 276, 1, 1), AI_STRIDE_INIT(4, 2, 2, 552, 552),
  1, &gemm_29_scratch0_array, NULL)

/* Tensor #31 */
AI_TENSOR_OBJ_DECLARE(
  gemm_29_weights, AI_STATIC,
  126, 0x1,
  AI_SHAPE_INIT(4, 256, 4, 1, 1), AI_STRIDE_INIT(4, 1, 256, 1024, 1024),
  1, &gemm_29_weights_array, &gemm_29_weights_array_intq)



AI_STATIC_CONST ai_i8 conv2d_2_pad_before_value_data[] = { -128 };
AI_ARRAY_OBJ_DECLARE(
    conv2d_2_pad_before_value, AI_ARRAY_FORMAT_S8,
    conv2d_2_pad_before_value_data, conv2d_2_pad_before_value_data, 1, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  conv2d_2_pad_before_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_1_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_2_pad_before_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  conv2d_2_pad_before_layer, 2,
  PAD_TYPE, 0x0, NULL,
  pad, forward_pad,
  &conv2d_2_pad_before_chain,
  NULL, &conv2d_2_pad_before_layer, AI_STATIC, 
  .value = &conv2d_2_pad_before_value, 
  .mode = AI_PAD_8BIT_CH1ST_CONSTANT, 
  .pads = AI_SHAPE_INIT(4, 1, 1, 1, 1), 
)


AI_STATIC_CONST ai_i8 conv2d_4_pad_before_value_data[] = { -128 };
AI_ARRAY_OBJ_DECLARE(
    conv2d_4_pad_before_value, AI_ARRAY_FORMAT_S8,
    conv2d_4_pad_before_value_data, conv2d_4_pad_before_value_data, 1, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  conv2d_4_pad_before_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_3_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_4_pad_before_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  conv2d_4_pad_before_layer, 4,
  PAD_TYPE, 0x0, NULL,
  pad, forward_pad,
  &conv2d_4_pad_before_chain,
  NULL, &conv2d_4_pad_before_layer, AI_STATIC, 
  .value = &conv2d_4_pad_before_value, 
  .mode = AI_PAD_8BIT_CH1ST_CONSTANT, 
  .pads = AI_SHAPE_INIT(4, 0, 0, 2, 2), 
)


AI_STATIC_CONST ai_i8 conv2d_6_pad_before_value_data[] = { -128 };
AI_ARRAY_OBJ_DECLARE(
    conv2d_6_pad_before_value, AI_ARRAY_FORMAT_S8,
    conv2d_6_pad_before_value_data, conv2d_6_pad_before_value_data, 1, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  conv2d_6_pad_before_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_5_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_6_pad_before_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  conv2d_6_pad_before_layer, 6,
  PAD_TYPE, 0x0, NULL,
  pad, forward_pad,
  &conv2d_6_pad_before_chain,
  NULL, &conv2d_6_pad_before_layer, AI_STATIC, 
  .value = &conv2d_6_pad_before_value, 
  .mode = AI_PAD_8BIT_CH1ST_CONSTANT, 
  .pads = AI_SHAPE_INIT(4, 1, 1, 1, 1), 
)


AI_STATIC_CONST ai_i8 conv2d_8_pad_before_value_data[] = { -128 };
AI_ARRAY_OBJ_DECLARE(
    conv2d_8_pad_before_value, AI_ARRAY_FORMAT_S8,
    conv2d_8_pad_before_value_data, conv2d_8_pad_before_value_data, 1, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  conv2d_8_pad_before_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_7_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_8_pad_before_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  conv2d_8_pad_before_layer, 8,
  PAD_TYPE, 0x0, NULL,
  pad, forward_pad,
  &conv2d_8_pad_before_chain,
  NULL, &conv2d_8_pad_before_layer, AI_STATIC, 
  .value = &conv2d_8_pad_before_value, 
  .mode = AI_PAD_8BIT_CH1ST_CONSTANT, 
  .pads = AI_SHAPE_INIT(4, 0, 0, 2, 2), 
)


AI_STATIC_CONST ai_i8 conv2d_10_pad_before_value_data[] = { -128 };
AI_ARRAY_OBJ_DECLARE(
    conv2d_10_pad_before_value, AI_ARRAY_FORMAT_S8,
    conv2d_10_pad_before_value_data, conv2d_10_pad_before_value_data, 1, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  conv2d_10_pad_before_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_9_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_10_pad_before_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  conv2d_10_pad_before_layer, 10,
  PAD_TYPE, 0x0, NULL,
  pad, forward_pad,
  &conv2d_10_pad_before_chain,
  NULL, &conv2d_10_pad_before_layer, AI_STATIC, 
  .value = &conv2d_10_pad_before_value, 
  .mode = AI_PAD_8BIT_CH1ST_CONSTANT, 
  .pads = AI_SHAPE_INIT(4, 1, 1, 1, 1), 
)


AI_STATIC_CONST ai_i8 conv2d_12_pad_before_value_data[] = { -128 };
AI_ARRAY_OBJ_DECLARE(
    conv2d_12_pad_before_value, AI_ARRAY_FORMAT_S8,
    conv2d_12_pad_before_value_data, conv2d_12_pad_before_value_data, 1, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  conv2d_12_pad_before_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_11_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_12_pad_before_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  conv2d_12_pad_before_layer, 12,
  PAD_TYPE, 0x0, NULL,
  pad, forward_pad,
  &conv2d_12_pad_before_chain,
  NULL, &conv2d_12_pad_before_layer, AI_STATIC, 
  .value = &conv2d_12_pad_before_value, 
  .mode = AI_PAD_8BIT_CH1ST_CONSTANT, 
  .pads = AI_SHAPE_INIT(4, 0, 0, 2, 2), 
)


AI_STATIC_CONST ai_i8 conv2d_14_pad_before_value_data[] = { -128 };
AI_ARRAY_OBJ_DECLARE(
    conv2d_14_pad_before_value, AI_ARRAY_FORMAT_S8,
    conv2d_14_pad_before_value_data, conv2d_14_pad_before_value_data, 1, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  conv2d_14_pad_before_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_13_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_14_pad_before_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  conv2d_14_pad_before_layer, 14,
  PAD_TYPE, 0x0, NULL,
  pad, forward_pad,
  &conv2d_14_pad_before_chain,
  NULL, &conv2d_14_pad_before_layer, AI_STATIC, 
  .value = &conv2d_14_pad_before_value, 
  .mode = AI_PAD_8BIT_CH1ST_CONSTANT, 
  .pads = AI_SHAPE_INIT(4, 1, 1, 1, 1), 
)


AI_STATIC_CONST ai_i8 conv2d_16_pad_before_value_data[] = { -128 };
AI_ARRAY_OBJ_DECLARE(
    conv2d_16_pad_before_value, AI_ARRAY_FORMAT_S8,
    conv2d_16_pad_before_value_data, conv2d_16_pad_before_value_data, 1, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  conv2d_16_pad_before_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_15_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_16_pad_before_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  conv2d_16_pad_before_layer, 16,
  PAD_TYPE, 0x0, NULL,
  pad, forward_pad,
  &conv2d_16_pad_before_chain,
  NULL, &conv2d_16_pad_before_layer, AI_STATIC, 
  .value = &conv2d_16_pad_before_value, 
  .mode = AI_PAD_8BIT_CH1ST_CONSTANT, 
  .pads = AI_SHAPE_INIT(4, 1, 1, 1, 1), 
)


AI_STATIC_CONST ai_i8 conv2d_18_pad_before_value_data[] = { -128 };
AI_ARRAY_OBJ_DECLARE(
    conv2d_18_pad_before_value, AI_ARRAY_FORMAT_S8,
    conv2d_18_pad_before_value_data, conv2d_18_pad_before_value_data, 1, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  conv2d_18_pad_before_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_17_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_18_pad_before_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  conv2d_18_pad_before_layer, 18,
  PAD_TYPE, 0x0, NULL,
  pad, forward_pad,
  &conv2d_18_pad_before_chain,
  NULL, &conv2d_18_pad_before_layer, AI_STATIC, 
  .value = &conv2d_18_pad_before_value, 
  .mode = AI_PAD_8BIT_CH1ST_CONSTANT, 
  .pads = AI_SHAPE_INIT(4, 1, 1, 1, 1), 
)


AI_STATIC_CONST ai_i8 conv2d_20_pad_before_value_data[] = { -128 };
AI_ARRAY_OBJ_DECLARE(
    conv2d_20_pad_before_value, AI_ARRAY_FORMAT_S8,
    conv2d_20_pad_before_value_data, conv2d_20_pad_before_value_data, 1, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  conv2d_20_pad_before_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_19_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_20_pad_before_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  conv2d_20_pad_before_layer, 20,
  PAD_TYPE, 0x0, NULL,
  pad, forward_pad,
  &conv2d_20_pad_before_chain,
  NULL, &conv2d_20_pad_before_layer, AI_STATIC, 
  .value = &conv2d_20_pad_before_value, 
  .mode = AI_PAD_8BIT_CH1ST_CONSTANT, 
  .pads = AI_SHAPE_INIT(4, 1, 1, 1, 1), 
)


AI_STATIC_CONST ai_i8 conv2d_22_pad_before_value_data[] = { -128 };
AI_ARRAY_OBJ_DECLARE(
    conv2d_22_pad_before_value, AI_ARRAY_FORMAT_S8,
    conv2d_22_pad_before_value_data, conv2d_22_pad_before_value_data, 1, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  conv2d_22_pad_before_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_21_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_22_pad_before_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  conv2d_22_pad_before_layer, 22,
  PAD_TYPE, 0x0, NULL,
  pad, forward_pad,
  &conv2d_22_pad_before_chain,
  NULL, &conv2d_22_pad_before_layer, AI_STATIC, 
  .value = &conv2d_22_pad_before_value, 
  .mode = AI_PAD_8BIT_CH1ST_CONSTANT, 
  .pads = AI_SHAPE_INIT(4, 1, 1, 1, 1), 
)


AI_STATIC_CONST ai_i8 conv2d_24_pad_before_value_data[] = { -128 };
AI_ARRAY_OBJ_DECLARE(
    conv2d_24_pad_before_value, AI_ARRAY_FORMAT_S8,
    conv2d_24_pad_before_value_data, conv2d_24_pad_before_value_data, 1, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  conv2d_24_pad_before_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_23_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_24_pad_before_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  conv2d_24_pad_before_layer, 24,
  PAD_TYPE, 0x0, NULL,
  pad, forward_pad,
  &conv2d_24_pad_before_chain,
  NULL, &conv2d_24_pad_before_layer, AI_STATIC, 
  .value = &conv2d_24_pad_before_value, 
  .mode = AI_PAD_8BIT_CH1ST_CONSTANT, 
  .pads = AI_SHAPE_INIT(4, 0, 0, 2, 2), 
)


AI_STATIC_CONST ai_i8 conv2d_26_pad_before_value_data[] = { -128 };
AI_ARRAY_OBJ_DECLARE(
    conv2d_26_pad_before_value, AI_ARRAY_FORMAT_S8,
    conv2d_26_pad_before_value_data, conv2d_26_pad_before_value_data, 1, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  conv2d_26_pad_before_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_25_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_26_pad_before_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  conv2d_26_pad_before_layer, 26,
  PAD_TYPE, 0x0, NULL,
  pad, forward_pad,
  &conv2d_26_pad_before_chain,
  NULL, &conv2d_26_pad_before_layer, AI_STATIC, 
  .value = &conv2d_26_pad_before_value, 
  .mode = AI_PAD_8BIT_CH1ST_CONSTANT, 
  .pads = AI_SHAPE_INIT(4, 1, 1, 1, 1), 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  pool_28_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &conv2d_27_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &pool_28_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  pool_28_layer, 28,
  POOL_TYPE, 0x0, NULL,
  pool, forward_ap_integer_INT8,
  &pool_28_chain,
  NULL, &pool_28_layer, AI_STATIC, 
  .pool_size = AI_SHAPE_2D_INIT(4, 4), 
  .pool_stride = AI_SHAPE_2D_INIT(4, 4), 
  .pool_pad = AI_SHAPE_INIT(4, 0, 0, 0, 0), 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  gemm_29_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &pool_28_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &gemm_29_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &gemm_29_weights, &gemm_29_bias),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &gemm_29_scratch0)
)

AI_LAYER_OBJ_DECLARE(
  gemm_29_layer, 29,
  DENSE_TYPE, 0x0, NULL,
  dense, forward_dense_integer_SSSA_ch,
  &gemm_29_chain,
  NULL, &gemm_29_layer, AI_STATIC, 
)
/**  Hybrid layers declarations section  *************************************/
void forward_lite_pad_conv2d_2_pad_before(_stai_network_context* net_ctx)
{
  conv2d_1_output_array.data = AI_PTR(net_ctx->_activations[0] + 49348);
  conv2d_1_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 49348);
  conv2d_2_pad_before_output_array.data = AI_PTR(net_ctx->_activations[0] + 49348);
  conv2d_2_pad_before_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 49348);
  _STAI_NETWORK_EVENT_NODE_START_CB(2, 1, { conv2d_1_output.data->data});
  forward_pad(&conv2d_2_pad_before_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(2, 1, { conv2d_2_pad_before_output.data->data});
}
void forward_lite_pad_conv2d_4_pad_before(_stai_network_context* net_ctx)
{
  conv2d_3_output_array.data = AI_PTR(net_ctx->_activations[0] + 32960);
  conv2d_3_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 32960);
  conv2d_4_pad_before_output_array.data = AI_PTR(net_ctx->_activations[0] + 32960);
  conv2d_4_pad_before_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 32960);
  _STAI_NETWORK_EVENT_NODE_START_CB(4, 1, { conv2d_3_output.data->data});
  forward_pad(&conv2d_4_pad_before_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(4, 1, { conv2d_4_pad_before_output.data->data});
}
void forward_lite_pad_conv2d_6_pad_before(_stai_network_context* net_ctx)
{
  conv2d_5_output_array.data = AI_PTR(net_ctx->_activations[0] + 16928);
  conv2d_5_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 16928);
  conv2d_6_pad_before_output_array.data = AI_PTR(net_ctx->_activations[0] + 16928);
  conv2d_6_pad_before_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 16928);
  _STAI_NETWORK_EVENT_NODE_START_CB(6, 1, { conv2d_5_output.data->data});
  forward_pad(&conv2d_6_pad_before_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(6, 1, { conv2d_6_pad_before_output.data->data});
}
void forward_lite_pad_conv2d_8_pad_before(_stai_network_context* net_ctx)
{
  conv2d_7_output_array.data = AI_PTR(net_ctx->_activations[0] + 448);
  conv2d_7_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 448);
  conv2d_8_pad_before_output_array.data = AI_PTR(net_ctx->_activations[0] + 448);
  conv2d_8_pad_before_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 448);
  _STAI_NETWORK_EVENT_NODE_START_CB(8, 1, { conv2d_7_output.data->data});
  forward_pad(&conv2d_8_pad_before_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(8, 1, { conv2d_8_pad_before_output.data->data});
}
void forward_lite_pad_conv2d_10_pad_before(_stai_network_context* net_ctx)
{
  conv2d_9_output_array.data = AI_PTR(net_ctx->_activations[0] + 768);
  conv2d_9_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 768);
  conv2d_10_pad_before_output_array.data = AI_PTR(net_ctx->_activations[0] + 768);
  conv2d_10_pad_before_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 768);
  _STAI_NETWORK_EVENT_NODE_START_CB(10, 1, { conv2d_9_output.data->data});
  forward_pad(&conv2d_10_pad_before_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(10, 1, { conv2d_10_pad_before_output.data->data});
}
void forward_lite_pad_conv2d_12_pad_before(_stai_network_context* net_ctx)
{
  conv2d_11_output_array.data = AI_PTR(net_ctx->_activations[0] + 896);
  conv2d_11_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 896);
  conv2d_12_pad_before_output_array.data = AI_PTR(net_ctx->_activations[0] + 896);
  conv2d_12_pad_before_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 896);
  _STAI_NETWORK_EVENT_NODE_START_CB(12, 1, { conv2d_11_output.data->data});
  forward_pad(&conv2d_12_pad_before_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(12, 1, { conv2d_12_pad_before_output.data->data});
}
void forward_lite_pad_conv2d_14_pad_before(_stai_network_context* net_ctx)
{
  conv2d_13_output_array.data = AI_PTR(net_ctx->_activations[0] + 1536);
  conv2d_13_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1536);
  conv2d_14_pad_before_output_array.data = AI_PTR(net_ctx->_activations[0] + 1536);
  conv2d_14_pad_before_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1536);
  _STAI_NETWORK_EVENT_NODE_START_CB(14, 1, { conv2d_13_output.data->data});
  forward_pad(&conv2d_14_pad_before_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(14, 1, { conv2d_14_pad_before_output.data->data});
}
void forward_lite_pad_conv2d_16_pad_before(_stai_network_context* net_ctx)
{
  conv2d_15_output_array.data = AI_PTR(net_ctx->_activations[0] + 1792);
  conv2d_15_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1792);
  conv2d_16_pad_before_output_array.data = AI_PTR(net_ctx->_activations[0] + 1792);
  conv2d_16_pad_before_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1792);
  _STAI_NETWORK_EVENT_NODE_START_CB(16, 1, { conv2d_15_output.data->data});
  forward_pad(&conv2d_16_pad_before_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(16, 1, { conv2d_16_pad_before_output.data->data});
}
void forward_lite_pad_conv2d_18_pad_before(_stai_network_context* net_ctx)
{
  conv2d_17_output_array.data = AI_PTR(net_ctx->_activations[0] + 1792);
  conv2d_17_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1792);
  conv2d_18_pad_before_output_array.data = AI_PTR(net_ctx->_activations[0] + 1792);
  conv2d_18_pad_before_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1792);
  _STAI_NETWORK_EVENT_NODE_START_CB(18, 1, { conv2d_17_output.data->data});
  forward_pad(&conv2d_18_pad_before_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(18, 1, { conv2d_18_pad_before_output.data->data});
}
void forward_lite_pad_conv2d_20_pad_before(_stai_network_context* net_ctx)
{
  conv2d_19_output_array.data = AI_PTR(net_ctx->_activations[0] + 1792);
  conv2d_19_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1792);
  conv2d_20_pad_before_output_array.data = AI_PTR(net_ctx->_activations[0] + 1792);
  conv2d_20_pad_before_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1792);
  _STAI_NETWORK_EVENT_NODE_START_CB(20, 1, { conv2d_19_output.data->data});
  forward_pad(&conv2d_20_pad_before_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(20, 1, { conv2d_20_pad_before_output.data->data});
}
void forward_lite_pad_conv2d_22_pad_before(_stai_network_context* net_ctx)
{
  conv2d_21_output_array.data = AI_PTR(net_ctx->_activations[0] + 1792);
  conv2d_21_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1792);
  conv2d_22_pad_before_output_array.data = AI_PTR(net_ctx->_activations[0] + 1792);
  conv2d_22_pad_before_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1792);
  _STAI_NETWORK_EVENT_NODE_START_CB(22, 1, { conv2d_21_output.data->data});
  forward_pad(&conv2d_22_pad_before_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(22, 1, { conv2d_22_pad_before_output.data->data});
}
void forward_lite_pad_conv2d_24_pad_before(_stai_network_context* net_ctx)
{
  conv2d_23_output_array.data = AI_PTR(net_ctx->_activations[0] + 1792);
  conv2d_23_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1792);
  conv2d_24_pad_before_output_array.data = AI_PTR(net_ctx->_activations[0] + 1792);
  conv2d_24_pad_before_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1792);
  _STAI_NETWORK_EVENT_NODE_START_CB(24, 1, { conv2d_23_output.data->data});
  forward_pad(&conv2d_24_pad_before_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(24, 1, { conv2d_24_pad_before_output.data->data});
}
void forward_lite_pad_conv2d_26_pad_before(_stai_network_context* net_ctx)
{
  conv2d_25_output_array.data = AI_PTR(net_ctx->_activations[0] + 3072);
  conv2d_25_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 3072);
  conv2d_26_pad_before_output_array.data = AI_PTR(net_ctx->_activations[0] + 3072);
  conv2d_26_pad_before_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 3072);
  _STAI_NETWORK_EVENT_NODE_START_CB(26, 1, { conv2d_25_output.data->data});
  forward_pad(&conv2d_26_pad_before_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(26, 1, { conv2d_26_pad_before_output.data->data});
}
void forward_lite_ap_integer_INT8_pool_28(_stai_network_context* net_ctx)
{
  conv2d_27_output_array.data = AI_PTR(net_ctx->_activations[0] + 3584);
  conv2d_27_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 3584);
  pool_28_output_array.data = AI_PTR(net_ctx->_activations[0] + 0);
  pool_28_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 0);
  _STAI_NETWORK_EVENT_NODE_START_CB(28, 1, { conv2d_27_output.data->data});
  forward_ap_integer_INT8(&pool_28_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(28, 1, { pool_28_output.data->data});
}
void forward_lite_dense_integer_SSSA_ch_gemm_29(_stai_network_context* net_ctx)
{
  pool_28_output_array.data = AI_PTR(net_ctx->_activations[0] + 0);
  pool_28_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 0);
  gemm_29_weights_array.data = AI_PTR(net_ctx->_weights[0] + 218544);
  gemm_29_weights_array.data_start = AI_PTR(net_ctx->_weights[0] + 218544);
  gemm_29_bias_array.data = AI_PTR(net_ctx->_weights[0] + 219568);
  gemm_29_bias_array.data_start = AI_PTR(net_ctx->_weights[0] + 219568);
  gemm_29_scratch0_array.data = AI_PTR(net_ctx->_activations[0] + 256);
  gemm_29_scratch0_array.data_start = AI_PTR(net_ctx->_activations[0] + 256);
  gemm_29_output_array.data = AI_PTR(net_ctx->_activations[0] + 808);
  gemm_29_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 808);
  _STAI_NETWORK_EVENT_NODE_START_CB(29, 1, { pool_28_output.data->data});
  forward_dense_integer_SSSA_ch(&gemm_29_layer);
  _STAI_NETWORK_EVENT_NODE_STOP_CB(29, 1, { gemm_29_output.data->data});
}

/*****************************************************************************/


static const ai_u32 conversion_0_t_in_0_shape_h_w_ch_d_prod_const_u32 = 49152;
static const ai_u8 conversion_0_t_in_0_fmt_zero_const_u8 = 129;
static const ai_i8 conversion_0_t_out_0_fmt_zero_const_s8 = 1;

static const ai_u16 conv2d_1_t_in_0_shape_w_const_u16 = 128;
static const ai_u16 conv2d_1_t_out_0_shape_ch_const_u16 = 8;
static const ai_u16 conv2d_1_t_weight_0_shape_w_const_u16 = 3;
static const ai_i32 conv2d_1_l_pad_W_0_const_s32 = 0;
static const ai_u16 conv2d_1_l_stride_0_const_u16 = 2;
static const ai_i8 conv2d_1_t_in_0_fmt_zero_const_s8 = 1;
static const ai_i8 conv2d_1_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_1_t_in_0_fmt_scale_const_f32 = 0.007750865072011948f;
static const ai_float conv2d_1_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_1_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.016252843663096428f, 0.001196682802401483f, 0.002911775838583708f, 1.5073260328790639e-07f, 0.003825216554105282f, 0.0024013814982026815f, 0.009759228676557541f, 1.0915103487718625e-08f);
static const ai_layer_format_type conv2d_1_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_FIRST_SAME;
static const ai_u16 conv2d_1_t_out_0_shape_w_const_u16 = 64;


static const ai_u16 conv2d_2_t_in_0_shape_w_const_u16 = 66;
static const ai_u16 conv2d_2_t_in_0_shape_h_const_u16 = 66;
static const ai_u16 conv2d_2_t_in_0_shape_ch_const_u16 = 8;
static const ai_u16 conv2d_2_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_2_l_stride_0_const_u16 = 1;
static const ai_i8 conv2d_2_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_2_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_2_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_2_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_2_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.016435964033007622f, 0.012701201252639294f, 0.006872890517115593f, 0.5573070049285889f, 0.007078693248331547f, 0.011117813177406788f, 0.014346200972795486f, 0.04770585522055626f);
static const ai_u16 conv2d_2_t_out_0_shape_w_const_u16 = 64;
static const ai_u16 conv2d_2_t_out_0_shape_h_const_u16 = 64;

static const ai_u16 conv2d_3_t_in_0_shape_w_const_u16 = 64;
static const ai_u16 conv2d_3_t_in_0_shape_h_const_u16 = 64;
static const ai_u16 conv2d_3_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_3_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_3_t_in_0_shape_ch_const_u16 = 8;
static const ai_u16 conv2d_3_t_out_0_shape_ch_const_u16 = 16;
static const ai_i8 conv2d_3_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_3_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_3_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_3_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_3_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.004979289136826992f, 1.4241002155301885e-08f, 0.006715286057442427f, 6.39666808410766e-08f, 7.330169182750979e-08f, 0.0069267284125089645f, 0.003010100917890668f, 0.004023302812129259f, 3.9694473485951676e-08f, 0.008002539165318012f, 2.28384386957714e-08f, 1.0044245435381072e-08f, 0.004596333485096693f, 0.006783027667552233f, 6.932487650601615e-08f, 6.46138076376701e-08f);
static const ai_layer_format_type conv2d_3_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_FIRST_SAME2;


static const ai_u16 conv2d_4_t_in_0_shape_w_const_u16 = 66;
static const ai_u16 conv2d_4_t_in_0_shape_h_const_u16 = 66;
static const ai_u16 conv2d_4_t_in_0_shape_ch_const_u16 = 16;
static const ai_u16 conv2d_4_l_stride_1_const_u16 = 2;
static const ai_u16 conv2d_4_l_stride_0_const_u16 = 2;
static const ai_i8 conv2d_4_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_4_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_4_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_4_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_4_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.007340559270232916f, 0.10311706364154816f, 0.008056567050516605f, 0.19242076575756073f, 0.3812832236289978f, 0.0068455650471150875f, 0.03410542383790016f, 0.010261381044983864f, 0.13068662583827972f, 0.00818390678614378f, 0.009563369676470757f, 0.006582767236977816f, 0.01298107486218214f, 0.006377149373292923f, 0.11802739650011063f, 0.23880471289157867f);
static const ai_u16 conv2d_4_t_out_0_shape_w_const_u16 = 32;
static const ai_u16 conv2d_4_t_out_0_shape_h_const_u16 = 32;

static const ai_u16 conv2d_5_t_in_0_shape_w_const_u16 = 32;
static const ai_u16 conv2d_5_t_in_0_shape_h_const_u16 = 32;
static const ai_u16 conv2d_5_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_5_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_5_t_in_0_shape_ch_const_u16 = 16;
static const ai_u16 conv2d_5_t_out_0_shape_ch_const_u16 = 32;
static const ai_i8 conv2d_5_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_5_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_5_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_5_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_5_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.010298825800418854f, 0.15206974744796753f, 0.008090648800134659f, 0.02144956775009632f, 0.012965427711606026f, 0.010400546714663506f, 0.02131074294447899f, 2.995957260054638e-08f, 0.0009007916669361293f, 0.009554415009915829f, 3.937008052901092e-09f, 0.007426966447383165f, 0.007744732312858105f, 0.008421867154538631f, 0.007030407898128033f, 0.006293292157351971f, 0.009402831085026264f, 0.005178255029022694f, 0.007473469246178865f, 0.06236020103096962f, 0.01224771048873663f, 0.016007572412490845f, 0.01267798151820898f, 0.0562116801738739f, 0.006620375905185938f, 0.03463160991668701f, 0.012260839343070984f, 0.005107353441417217f, 0.010801034979522228f, 0.008324984461069107f, 0.014663253910839558f, 0.009577431716024876f);
static const ai_layer_format_type conv2d_5_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_FIRST_SAME;


static const ai_u16 conv2d_6_t_in_0_shape_w_const_u16 = 34;
static const ai_u16 conv2d_6_t_in_0_shape_h_const_u16 = 34;
static const ai_u16 conv2d_6_t_in_0_shape_ch_const_u16 = 32;
static const ai_u16 conv2d_6_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_6_l_stride_0_const_u16 = 1;
static const ai_i8 conv2d_6_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_6_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_6_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_6_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_6_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.025592783465981483f, 0.004020921885967255f, 0.01182361226528883f, 0.006062070839107037f, 0.007238590624183416f, 0.024814685806632042f, 0.005099301692098379f, 0.0015436506364494562f, 0.0044408030807971954f, 0.056162938475608826f, 0.003725477959960699f, 0.08044135570526123f, 0.09086429327726364f, 0.014713197015225887f, 0.012069218792021275f, 0.012100566178560257f, 0.07451440393924713f, 0.023692987859249115f, 0.011575998738408089f, 0.004947436507791281f, 0.016533369198441505f, 0.012037578970193863f, 0.010555291548371315f, 0.006474986672401428f, 0.01762598380446434f, 0.005095650441944599f, 0.007806990761309862f, 0.12438493967056274f, 0.0052565475925803185f, 0.010767104104161263f, 0.005525826942175627f, 0.009780075401067734f);
static const ai_u16 conv2d_6_t_out_0_shape_w_const_u16 = 32;
static const ai_u16 conv2d_6_t_out_0_shape_h_const_u16 = 32;

static const ai_u16 conv2d_7_t_in_0_shape_w_const_u16 = 32;
static const ai_u16 conv2d_7_t_in_0_shape_h_const_u16 = 32;
static const ai_u16 conv2d_7_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_7_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_7_t_in_0_shape_ch_const_u16 = 32;
static const ai_u16 conv2d_7_t_out_0_shape_ch_const_u16 = 32;
static const ai_i8 conv2d_7_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_7_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_7_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_7_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_7_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0034221720416098833f, 0.00316471210680902f, 0.0064771901816129684f, 0.009203302673995495f, 0.0018866658210754395f, 0.003923105541616678f, 0.001862286007963121f, 0.003713799873366952f, 0.00500264298170805f, 0.002646957989782095f, 0.0072114369831979275f, 0.007402662653476f, 0.003627070691436529f, 0.006729483138769865f, 0.00812576711177826f, 0.004470583982765675f, 0.006044419016689062f, 0.0029002006631344557f, 0.006996659096330404f, 3.937008052901092e-09f, 0.003460910404101014f, 0.01039743609726429f, 0.003917698748409748f, 0.00702890707179904f, 0.004686418920755386f, 0.0026946545112878084f, 0.009808465838432312f, 0.005068785510957241f, 0.0018960045417770743f, 0.002327021211385727f, 0.008750845678150654f, 0.002173344139009714f);
static const ai_layer_format_type conv2d_7_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_FIRST_SAME2;


static const ai_u16 conv2d_8_t_in_0_shape_w_const_u16 = 34;
static const ai_u16 conv2d_8_t_in_0_shape_h_const_u16 = 34;
static const ai_u16 conv2d_8_t_in_0_shape_ch_const_u16 = 32;
static const ai_u16 conv2d_8_l_stride_1_const_u16 = 2;
static const ai_u16 conv2d_8_l_stride_0_const_u16 = 2;
static const ai_i8 conv2d_8_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_8_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_8_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_8_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_8_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.004843106493353844f, 0.0032429853454232216f, 0.005281358025968075f, 0.0019741940777748823f, 0.009365921840071678f, 0.0043515777215361595f, 0.006513181608170271f, 0.003248923923820257f, 0.004440109245479107f, 0.003328693099319935f, 0.0034447251819074154f, 0.0023770614061504602f, 0.005124919582158327f, 0.003604474011808634f, 0.0025882229674607515f, 0.0034935337025672197f, 0.004366913810372353f, 0.006128757260739803f, 0.00451616058126092f, 0.004784958902746439f, 0.005155229475349188f, 0.0027740737423300743f, 0.005297995638102293f, 0.0031456248834729195f, 0.0024078001733869314f, 0.006990266498178244f, 0.004261442925781012f, 0.0032189469784498215f, 0.009945751167833805f, 0.007491059601306915f, 0.0029822278302162886f, 0.0037611413281410933f);
static const ai_u16 conv2d_8_t_out_0_shape_w_const_u16 = 16;
static const ai_u16 conv2d_8_t_out_0_shape_h_const_u16 = 16;

static const ai_u16 conv2d_9_t_in_0_shape_w_const_u16 = 16;
static const ai_u16 conv2d_9_t_in_0_shape_h_const_u16 = 16;
static const ai_u16 conv2d_9_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_9_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_9_t_in_0_shape_ch_const_u16 = 32;
static const ai_u16 conv2d_9_t_out_0_shape_ch_const_u16 = 64;
static const ai_i8 conv2d_9_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_9_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_9_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_9_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_9_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.00540504464879632f, 0.005713696591556072f, 0.01700379140675068f, 0.006115129217505455f, 0.00479335431009531f, 0.016958508640527725f, 0.006106936372816563f, 0.0037697837688028812f, 0.00718684121966362f, 0.013203729875385761f, 0.004805031698197126f, 0.006638785358518362f, 0.010788548737764359f, 0.009345117956399918f, 0.011341256089508533f, 0.007997480221092701f, 0.005047271028161049f, 0.0035200489219278097f, 0.007879608310759068f, 0.01244401466101408f, 0.011951693333685398f, 0.00370633602142334f, 0.005322981160134077f, 0.0030107649508863688f, 0.0042892699129879475f, 0.0037769698537886143f, 0.0073558492586016655f, 0.012211652472615242f, 0.005277388263493776f, 0.008791609667241573f, 0.003585376776754856f, 0.003930664621293545f, 0.0064730169251561165f, 0.0034984834492206573f, 0.004381799139082432f, 0.011570893228054047f, 0.006469065323472023f, 0.004834158346056938f, 0.002653987379744649f, 0.005767042748630047f, 0.008545871824026108f, 0.00637478195130825f, 0.0040197852067649364f, 0.008723674342036247f, 0.011503244750201702f, 0.0074036139994859695f, 0.006191400811076164f, 0.009325007908046246f, 0.006903824396431446f, 0.010450555011630058f, 0.0045190248638391495f, 0.0028564126696437597f, 0.006331775337457657f, 0.007719010580331087f, 0.029540829360485077f, 0.004838707856833935f, 0.008924780413508415f, 0.0038264140021055937f, 0.004664985928684473f, 0.00641549751162529f, 0.005532370880246162f, 0.006684372201561928f, 0.006380151025950909f, 0.005273707211017609f);
static const ai_layer_format_type conv2d_9_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_FIRST_SAME;


static const ai_u16 conv2d_10_t_in_0_shape_w_const_u16 = 18;
static const ai_u16 conv2d_10_t_in_0_shape_h_const_u16 = 18;
static const ai_u16 conv2d_10_t_in_0_shape_ch_const_u16 = 64;
static const ai_u16 conv2d_10_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_10_l_stride_0_const_u16 = 1;
static const ai_i8 conv2d_10_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_10_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_10_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_10_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_10_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.007075718138366938f, 0.008330115117132664f, 0.003686912590637803f, 0.008828630670905113f, 0.014821931719779968f, 0.0027475119568407536f, 0.008234339766204357f, 0.011092571541666985f, 0.013046306557953358f, 0.005396544001996517f, 0.009602278470993042f, 0.01312329526990652f, 0.0023141514975577593f, 0.006912345066666603f, 0.009373841807246208f, 0.006814132910221815f, 0.00940583273768425f, 0.023493776097893715f, 0.008606066927313805f, 0.004933991003781557f, 0.0031608487479388714f, 0.011416563764214516f, 0.013184208422899246f, 0.019104938954114914f, 0.015955613926053047f, 0.010910240933299065f, 0.004036981612443924f, 0.00414614612236619f, 0.010291428305208683f, 0.004185952711850405f, 0.019825683906674385f, 0.009106396697461605f, 0.009632062166929245f, 0.0196063369512558f, 0.018537741154432297f, 0.0036511383950710297f, 0.005225002765655518f, 0.00681055523455143f, 0.016224591061472893f, 0.00838050153106451f, 0.006163455545902252f, 0.007163895294070244f, 0.011579827405512333f, 0.006769175641238689f, 0.005135068669915199f, 0.011251571588218212f, 0.014596647582948208f, 0.009903287515044212f, 0.008048469200730324f, 0.004597896244376898f, 0.004768868442624807f, 0.01422763429582119f, 0.005974883213639259f, 0.005384864751249552f, 0.005981327034533024f, 0.008578465320169926f, 0.007009740918874741f, 0.003966746386140585f, 0.010802993550896645f, 0.013825713656842709f, 0.01877349242568016f, 0.01383060123771429f, 0.006442103069275618f, 0.01014274824410677f);
static const ai_u16 conv2d_10_t_out_0_shape_w_const_u16 = 16;
static const ai_u16 conv2d_10_t_out_0_shape_h_const_u16 = 16;

static const ai_u16 conv2d_11_t_in_0_shape_w_const_u16 = 16;
static const ai_u16 conv2d_11_t_in_0_shape_h_const_u16 = 16;
static const ai_u16 conv2d_11_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_11_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_11_t_in_0_shape_ch_const_u16 = 64;
static const ai_u16 conv2d_11_t_out_0_shape_ch_const_u16 = 64;
static const ai_i8 conv2d_11_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_11_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_11_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_11_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_11_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.011208158917725086f, 0.008502751588821411f, 0.004690187983214855f, 0.005523142870515585f, 0.002214451553300023f, 0.012200231663882732f, 0.0026210069190710783f, 0.008264428935945034f, 0.013053261674940586f, 0.0028782510198652744f, 0.003712531179189682f, 0.003992912359535694f, 0.0038296643178910017f, 0.012022459879517555f, 0.0033887592144310474f, 0.006782170385122299f, 0.008197089657187462f, 0.0015396341914311051f, 0.013289238326251507f, 0.006085951812565327f, 0.009345470927655697f, 0.003457240527495742f, 0.014494986273348331f, 0.010823747143149376f, 0.010192448273301125f, 0.00768600357696414f, 0.0023830425925552845f, 0.005387075245380402f, 0.0031971826683729887f, 0.003128936979919672f, 0.005569811910390854f, 0.007151336874812841f, 0.008676956407725811f, 0.007750856224447489f, 0.003927558194845915f, 0.005281851161271334f, 0.004486890509724617f, 0.0047401306219398975f, 0.0030271748546510935f, 0.03071344643831253f, 0.005607641767710447f, 0.009615842252969742f, 0.007160590495914221f, 0.007590508088469505f, 0.00780229177325964f, 0.01194434892386198f, 0.011109459213912487f, 0.0036790110170841217f, 0.005574657116085291f, 0.00697117717936635f, 0.008769826032221317f, 0.008379621431231499f, 0.01842312328517437f, 0.0017399685457348824f, 0.01860426925122738f, 0.004407059866935015f, 0.005923675838857889f, 0.005055935122072697f, 0.006210315972566605f, 0.004269127268344164f, 0.0030348023865371943f, 0.017556000500917435f, 0.008867708966135979f, 0.0037373676896095276f);
static const ai_layer_format_type conv2d_11_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_FIRST_SAME2;


static const ai_u16 conv2d_12_t_in_0_shape_w_const_u16 = 18;
static const ai_u16 conv2d_12_t_in_0_shape_h_const_u16 = 18;
static const ai_u16 conv2d_12_t_in_0_shape_ch_const_u16 = 64;
static const ai_u16 conv2d_12_l_stride_1_const_u16 = 2;
static const ai_u16 conv2d_12_l_stride_0_const_u16 = 2;
static const ai_i8 conv2d_12_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_12_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_12_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_12_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_12_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.004338770639151335f, 0.002890254370868206f, 0.0020842156372964382f, 0.0032565195579081774f, 0.004390388261526823f, 0.0018239100463688374f, 0.003643165109679103f, 0.002906091045588255f, 0.0017610443755984306f, 0.005085034761577845f, 0.006048702169209719f, 0.0037550856359302998f, 0.0026500935200601816f, 0.0013766747433692217f, 0.0023770639672875404f, 0.0022383492905646563f, 0.0021336351055651903f, 0.010268067941069603f, 0.0037842635065317154f, 0.0029141257982701063f, 0.0022476196754723787f, 0.002479917136952281f, 0.00226835859939456f, 0.002069992246106267f, 0.002134659793227911f, 0.003924313932657242f, 0.0037680265959352255f, 0.0026319604367017746f, 0.0026852283626794815f, 0.003994261380285025f, 0.006807470694184303f, 0.0016998701030388474f, 0.0045081134885549545f, 0.0035081389360129833f, 0.005408086813986301f, 0.0028943961951881647f, 0.002777614165097475f, 0.005108813755214214f, 0.0031555613968521357f, 0.0016720335697755218f, 0.0026594584342092276f, 0.002600930631160736f, 0.006920006591826677f, 0.0037059946916997433f, 0.001765097607858479f, 0.0016522279474884272f, 0.004870116710662842f, 0.007024737074971199f, 0.003427945775911212f, 0.0037348917685449123f, 0.0018980696331709623f, 0.003331738291308284f, 0.0021339270751923323f, 0.00727158784866333f, 0.001392918056808412f, 0.004247058182954788f, 0.0034351053182035685f, 0.004227654542773962f, 0.003941954113543034f, 0.0029869768768548965f, 0.0031789462082087994f, 0.0011767473770305514f, 0.0028410390950739384f, 0.003960840404033661f);
static const ai_u16 conv2d_12_t_out_0_shape_w_const_u16 = 8;
static const ai_u16 conv2d_12_t_out_0_shape_h_const_u16 = 8;

static const ai_u16 conv2d_13_t_in_0_shape_w_const_u16 = 8;
static const ai_u16 conv2d_13_t_in_0_shape_h_const_u16 = 8;
static const ai_u16 conv2d_13_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_13_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_13_t_in_0_shape_ch_const_u16 = 64;
static const ai_u16 conv2d_13_t_out_0_shape_ch_const_u16 = 128;
static const ai_i8 conv2d_13_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_13_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_13_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_13_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_13_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0050013926811516285f, 0.00408962881192565f, 0.009823806583881378f, 0.003392471233382821f, 0.0047371103428304195f, 0.006428535096347332f, 0.0024579099845141172f, 0.0054967585019767284f, 0.0032836017198860645f, 0.005965699441730976f, 0.003311397274956107f, 0.004912360105663538f, 0.013047963380813599f, 0.006370921153575182f, 0.00518222339451313f, 0.013571418821811676f, 0.007357143796980381f, 0.005330323241651058f, 0.0034881040919572115f, 0.009247715584933758f, 0.011423850432038307f, 0.003971422556787729f, 0.0059188720770180225f, 0.006908128038048744f, 0.006210607942193747f, 0.0027247152756899595f, 0.008083582855761051f, 0.0018846157472580671f, 0.003937331028282642f, 0.0034098413307219744f, 0.002575400285422802f, 0.001716243801638484f, 0.007763934321701527f, 0.005353103391826153f, 0.004630063194781542f, 0.006480068899691105f, 0.006818643771111965f, 0.003686165204271674f, 0.0037924516946077347f, 0.0020679228473454714f, 0.004856431856751442f, 0.003511986928060651f, 0.006739221978932619f, 0.002744153840467334f, 0.0024911724030971527f, 0.008308878168463707f, 0.0018072592793032527f, 0.006840343587100506f, 0.004764554090797901f, 0.008939689956605434f, 0.0036957263946533203f, 0.0021747436840087175f, 0.004510872066020966f, 0.002334522781893611f, 0.003245447762310505f, 0.008453908376395702f, 0.0027165981009602547f, 0.004784727934747934f, 0.012398014776408672f, 0.00530898617580533f, 0.004514673259109259f, 0.005698539316654205f, 0.005849457811564207f, 0.007627727463841438f, 0.0066533805802464485f, 0.0035821700002998114f, 0.0019197060028091073f, 0.004931122530251741f, 0.00432722270488739f, 0.004108627326786518f, 0.002285218331962824f, 0.0026374671142548323f, 0.008389369584619999f, 0.005200955085456371f, 0.004371785558760166f, 0.006897252518683672f, 0.004437456373125315f, 0.006558300461620092f, 0.0022142936941236258f, 0.006019789259880781f, 0.004389956593513489f, 0.0033380533568561077f, 0.006983881816267967f, 0.004778154194355011f, 0.0031984341330826283f, 0.00509985676035285f, 0.0030466082971543074f, 0.00296722911298275f, 0.011327864602208138f, 0.004034437704831362f, 0.002371178474277258f, 0.002515757456421852f, 0.0023345022927969694f, 0.0040334006771445274f, 0.015437036752700806f, 0.004028921015560627f, 0.003478121478110552f, 0.0030869808979332447f, 0.0024449729826301336f, 0.003167932154610753f, 0.005211715120822191f, 0.007542680483311415f, 0.0024023186415433884f, 0.004299018997699022f, 0.008454703725874424f, 0.005123206414282322f, 0.0019437257433310151f, 0.009495903737843037f, 0.00472513772547245f, 0.003141258144751191f, 0.004077689256519079f, 0.006274877116084099f, 0.0073583307676017284f, 0.006924324668943882f, 0.006476538721472025f, 0.0028875854332000017f, 0.003998372703790665f, 0.002687003230676055f, 0.007440180517733097f, 0.002602910390123725f, 0.0027959069702774286f, 0.007999693043529987f, 0.006641946267336607f, 0.008467474952340126f, 0.006306253839284182f, 0.003328140825033188f, 0.0048958961851894855f, 0.005842222832143307f);
static const ai_layer_format_type conv2d_13_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_FIRST_SAME;


static const ai_u16 conv2d_14_t_in_0_shape_w_const_u16 = 10;
static const ai_u16 conv2d_14_t_in_0_shape_h_const_u16 = 10;
static const ai_u16 conv2d_14_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 conv2d_14_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_14_l_stride_0_const_u16 = 1;
static const ai_i8 conv2d_14_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_14_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_14_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_14_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_14_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.008345977403223515f, 0.0058421483263373375f, 0.005742064211517572f, 0.015234087593853474f, 0.013818418607115746f, 0.003014089772477746f, 0.016890941187739372f, 0.01670869067311287f, 0.019480446353554726f, 0.01166375633329153f, 0.008621723391115665f, 0.02266152761876583f, 0.005714165512472391f, 0.0038060983642935753f, 0.012953315861523151f, 0.006418037228286266f, 0.011635423637926579f, 0.0060457494109869f, 0.011559554375708103f, 0.006375743076205254f, 0.0017504921415820718f, 0.012303166091442108f, 0.01405956968665123f, 0.009384961798787117f, 0.009657616727054119f, 0.010759762488305569f, 0.0039205229841172695f, 0.015832481905817986f, 0.010313482023775578f, 0.028033994138240814f, 0.010320786386728287f, 0.029452208429574966f, 0.00979042798280716f, 0.014980880543589592f, 0.0076112281531095505f, 0.008886250667273998f, 0.00835639052093029f, 0.007411255035549402f, 0.018384000286459923f, 0.021632689982652664f, 0.00810807291418314f, 0.015635184943675995f, 0.008027351461350918f, 0.01024711038917303f, 0.013011468574404716f, 0.0067569417878985405f, 0.00886616762727499f, 0.014875228516757488f, 0.009568165987730026f, 0.005960462614893913f, 0.007482369430363178f, 0.012541676871478558f, 0.008209878578782082f, 0.012265074998140335f, 0.013682317920029163f, 0.0027139235753566027f, 0.026868199929594994f, 0.016722217202186584f, 0.0047018034383654594f, 0.006828047800809145f, 0.009919284842908382f, 0.0086014773696661f, 0.01195780374109745f, 0.00885078962892294f, 0.009628914296627045f, 0.00785740464925766f, 0.01624053157866001f, 0.010228069499135017f, 0.011209848336875439f, 0.022345229983329773f, 0.01602061465382576f, 0.01050249021500349f, 0.00665257265791297f, 0.013368920423090458f, 0.014304631389677525f, 0.007475553546100855f, 0.007574677933007479f, 0.016200080513954163f, 0.011704621836543083f, 0.008587505668401718f, 0.007687194738537073f, 0.009791667573153973f, 0.018073508515954018f, 0.018000684678554535f, 0.007477282080799341f, 0.006392361596226692f, 0.01032450795173645f, 0.008205832913517952f, 0.007097763940691948f, 0.0075302040204405785f, 0.01447348017245531f, 0.019345222041010857f, 0.024543367326259613f, 0.011122850701212883f, 0.004988411907106638f, 0.008200070820748806f, 0.010582558810710907f, 0.0056695593520998955f, 0.010060739703476429f, 0.008928490802645683f, 0.018961090594530106f, 0.011310944333672523f, 0.009847708977758884f, 0.012770935893058777f, 0.007674653083086014f, 0.009535464458167553f, 0.016298683360219002f, 0.008493335917592049f, 0.011549584567546844f, 0.008400550112128258f, 0.006161643657833338f, 0.008942932821810246f, 0.008869098499417305f, 0.011236571706831455f, 0.009127752855420113f, 0.008978222496807575f, 0.021504148840904236f, 0.01028723269701004f, 0.01636980101466179f, 0.01109454408288002f, 0.009405824355781078f, 0.007811110001057386f, 0.012940309941768646f, 0.00482686934992671f, 0.0031570850405842066f, 0.013606667518615723f, 0.021592365577816963f, 0.0054948776960372925f);
static const ai_u16 conv2d_14_t_out_0_shape_w_const_u16 = 8;
static const ai_u16 conv2d_14_t_out_0_shape_h_const_u16 = 8;

static const ai_u16 conv2d_15_t_in_0_shape_w_const_u16 = 8;
static const ai_u16 conv2d_15_t_in_0_shape_h_const_u16 = 8;
static const ai_u16 conv2d_15_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_15_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_15_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 conv2d_15_t_out_0_shape_ch_const_u16 = 128;
static const ai_i8 conv2d_15_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_15_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_15_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_15_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_15_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0026765738148242235f, 0.004785490222275257f, 0.0029204462189227343f, 0.00315471482463181f, 0.004458174575120211f, 0.0027723852545022964f, 0.009959189221262932f, 0.003487391397356987f, 0.004576667211949825f, 0.0017475507920607924f, 0.003969159908592701f, 0.0031068548560142517f, 0.0047109900042414665f, 0.005114730913192034f, 0.006925635971128941f, 0.0032965876162052155f, 0.0008124821470119059f, 0.0036040761042386293f, 0.0029370158445090055f, 0.0027592373080551624f, 0.003212870331481099f, 0.0035135052166879177f, 0.005849242676049471f, 0.004189165309071541f, 0.0020146328024566174f, 0.0029625569004565477f, 0.003305024467408657f, 0.003603419754654169f, 0.00904882699251175f, 0.0046015153639018536f, 0.0028617647476494312f, 0.004244360141456127f, 0.004633408971130848f, 0.0021102007012814283f, 0.003799920668825507f, 0.0022742440924048424f, 0.0054738628678023815f, 0.003147713141515851f, 0.0036865239962935448f, 0.004976287018507719f, 0.0023567017633467913f, 0.0010108266724273562f, 0.0025527984835207462f, 0.002646045759320259f, 0.0063662962056696415f, 0.006196998525410891f, 0.0020068001467734575f, 0.0015768187586218119f, 0.003403588430956006f, 0.005005601327866316f, 0.0025959748309105635f, 0.002215587766841054f, 0.005001104436814785f, 0.002082045888528228f, 0.004169130232185125f, 0.002538410946726799f, 0.002324990928173065f, 0.00527576170861721f, 0.0026777726598083973f, 0.007443510927259922f, 0.0035431799478828907f, 0.0028399478178471327f, 0.00327974371612072f, 0.0037931986153125763f, 0.013572231866419315f, 0.002813206985592842f, 0.003197834827005863f, 0.006286900956183672f, 0.0016357752028852701f, 0.0031422313768416643f, 0.005880091339349747f, 0.0036679755430668592f, 0.0046668569557368755f, 0.003776764729991555f, 0.005236024037003517f, 0.003320435294881463f, 0.005129439290612936f, 0.004064322914928198f, 0.0032090661115944386f, 0.004536177031695843f, 0.002663928084075451f, 0.0033754706382751465f, 0.0036918874830007553f, 0.0028583332896232605f, 0.005675100721418858f, 0.0031542833894491196f, 0.00395209901034832f, 0.0050545972771942616f, 0.004769863560795784f, 0.0007779650040902197f, 0.002358563942834735f, 0.0045620715245604515f, 0.0029841868672519922f, 0.0025852203834801912f, 0.00430469261482358f, 0.003380019450560212f, 0.0006438815034925938f, 0.0019474707078188658f, 0.0023173708468675613f, 0.00471610389649868f, 0.005410569254308939f, 0.0058939578011631966f, 0.0025889547541737556f, 0.0039011973422020674f, 0.0038238863926380873f, 0.0012683067470788956f, 0.005916119087487459f, 0.001362679759040475f, 0.0020153981167823076f, 0.0031631281599402428f, 0.0044707017950713634f, 0.006089892704039812f, 0.010704671032726765f, 0.004008227959275246f, 0.005634131375700235f, 0.0033388244919478893f, 0.0014271517284214497f, 0.005413737613707781f, 0.0036270010750740767f, 0.002677903976291418f, 0.004673624876886606f, 0.00560292974114418f, 0.007085372228175402f, 0.0020474903285503387f, 0.0035925970878452063f, 0.004070166032761335f, 0.003166499314829707f, 0.002606599824503064f);
static const ai_layer_format_type conv2d_15_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_FIRST_SAME;


static const ai_u16 conv2d_16_t_in_0_shape_w_const_u16 = 10;
static const ai_u16 conv2d_16_t_in_0_shape_h_const_u16 = 10;
static const ai_u16 conv2d_16_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 conv2d_16_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_16_l_stride_0_const_u16 = 1;
static const ai_i8 conv2d_16_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_16_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_16_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_16_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_16_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.011012316681444645f, 0.007535587064921856f, 0.007654142566025257f, 0.006825667340308428f, 0.004567365162074566f, 0.01088679302483797f, 0.006199194118380547f, 0.004341334570199251f, 0.007288740016520023f, 0.003949649631977081f, 0.004343614913523197f, 0.005631630774587393f, 0.006899554748088121f, 0.007664004806429148f, 0.0019025214714929461f, 0.007282998878508806f, 0.042737074196338654f, 0.0074927909299731255f, 0.014306576922535896f, 0.012004675343632698f, 0.010186385363340378f, 0.00927328784018755f, 0.017577091231942177f, 0.005463398993015289f, 0.01768750697374344f, 0.014945843257009983f, 0.013631651178002357f, 0.006978785619139671f, 0.0038875348400324583f, 0.008080901578068733f, 0.0026718401350080967f, 0.006412580609321594f, 0.00342344562523067f, 0.018204335123300552f, 0.006674645934253931f, 0.013048296794295311f, 0.005341365467756987f, 0.008260419592261314f, 0.009272622875869274f, 0.006093810312449932f, 0.010731528513133526f, 0.017960963770747185f, 0.008394601754844189f, 0.009704777039587498f, 0.0038090425077825785f, 0.00460051279515028f, 0.00959704164415598f, 0.012783820740878582f, 0.007472511380910873f, 0.0017427774146199226f, 0.009403987787663937f, 0.00869897659868002f, 0.0059377700090408325f, 0.006643717177212238f, 0.0077909138053655624f, 0.008914463222026825f, 0.006913648918271065f, 0.007421435788273811f, 0.010767719708383083f, 0.0036043121945112944f, 0.007240583188831806f, 0.009020294062793255f, 0.0031307570170611143f, 0.0017911904724314809f, 0.002668994478881359f, 0.00439821183681488f, 0.005902993027120829f, 0.006263090763241053f, 0.0070736645720899105f, 0.012122886255383492f, 0.008696173317730427f, 0.007781303022056818f, 0.006574877072125673f, 0.00797026976943016f, 0.002207949524745345f, 0.003927717451006174f, 0.005576144903898239f, 0.00400787265971303f, 0.0035955931525677443f, 0.008172375150024891f, 0.004555816296488047f, 0.008687196299433708f, 0.0060948836617171764f, 0.014378351159393787f, 0.007492986507713795f, 0.005146513227373362f, 0.009024028666317463f, 0.00796729139983654f, 0.0076782056130468845f, 0.04986931011080742f, 0.008281390182673931f, 0.005294801201671362f, 0.009586877189576626f, 0.007403169292956591f, 0.004448994528502226f, 0.004644581116735935f, 0.030532054603099823f, 0.017288440838456154f, 0.003500215942040086f, 0.004347766283899546f, 0.0021272823214530945f, 0.00557416956871748f, 0.009344957768917084f, 0.0048495144583284855f, 0.007931200787425041f, 0.030318763107061386f, 0.0049438378773629665f, 0.016203178092837334f, 0.010950583964586258f, 0.00911044143140316f, 0.006279161665588617f, 0.003920280374586582f, 0.007755816448479891f, 0.0059030428528785706f, 0.0028405608609318733f, 0.0053508649580180645f, 0.02261626161634922f, 0.002289958531036973f, 0.0126716997474432f, 0.011575202457606792f, 0.006397672463208437f, 0.005518616642802954f, 0.012429672293365002f, 0.008270390331745148f, 0.0030788194853812456f, 0.006835106294602156f, 0.0069009652361273766f, 0.010169430635869503f);
static const ai_u16 conv2d_16_t_out_0_shape_w_const_u16 = 8;
static const ai_u16 conv2d_16_t_out_0_shape_h_const_u16 = 8;

static const ai_u16 conv2d_17_t_in_0_shape_w_const_u16 = 8;
static const ai_u16 conv2d_17_t_in_0_shape_h_const_u16 = 8;
static const ai_u16 conv2d_17_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_17_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_17_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 conv2d_17_t_out_0_shape_ch_const_u16 = 128;
static const ai_i8 conv2d_17_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_17_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_17_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_17_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_17_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0018778947414830327f, 0.003722457680851221f, 0.005612689070403576f, 0.0038017339538782835f, 0.0026483682449907064f, 0.002233565552160144f, 0.00200771726667881f, 0.0019135077018290758f, 0.003002897836267948f, 0.005140179302543402f, 0.004287241958081722f, 0.0012746975990012288f, 0.003226210828870535f, 0.008228475227952003f, 0.0025213779881596565f, 0.005794605240225792f, 0.003990211058408022f, 0.002690733876079321f, 0.0062704444862902164f, 0.001721491920761764f, 0.001939287525601685f, 0.003981316927820444f, 0.005092739127576351f, 0.0033869289327412844f, 0.004519261885434389f, 0.004606354515999556f, 0.003471914678812027f, 0.0072960881516337395f, 0.002242053160443902f, 0.005228557623922825f, 0.0029452997259795666f, 0.006040690932422876f, 0.0030274728778749704f, 0.0035387391690164804f, 0.002595344092696905f, 0.0017484340351074934f, 0.004106135573238134f, 0.004576080944389105f, 0.002335293684154749f, 0.0033101828303188086f, 0.004058303777128458f, 0.008632136508822441f, 0.007300863042473793f, 0.003219436854124069f, 0.0033195121213793755f, 0.0028687294106930494f, 0.005130993202328682f, 0.0028385960031300783f, 0.002188395941630006f, 0.005717405583709478f, 0.0023672557435929775f, 0.004080095794051886f, 0.0027955807745456696f, 0.003726382739841938f, 0.004514703061431646f, 0.0018862474244087934f, 0.002457171445712447f, 0.003972467500716448f, 0.004038495942950249f, 0.002805836731567979f, 0.003520064288750291f, 0.004946282133460045f, 0.0032330984249711037f, 0.0027053372468799353f, 0.002514382591471076f, 0.004137699492275715f, 0.0015448080375790596f, 0.0025915412697941065f, 0.0031165650580078363f, 0.004383215680718422f, 0.0015520978486165404f, 0.004317459650337696f, 0.0031715084332972765f, 0.002554271835833788f, 0.006384593900293112f, 0.0019778679125010967f, 0.0073087941855192184f, 0.003418563399463892f, 0.0028178647626191378f, 0.0029918006621301174f, 0.0024145320057868958f, 0.004180137068033218f, 0.002363329054787755f, 0.0034326016902923584f, 0.004481930751353502f, 0.005266821477562189f, 0.0020249115768820047f, 0.005351487547159195f, 0.004650069400668144f, 0.0030029062181711197f, 0.004813315346837044f, 0.0029294921550899744f, 0.002558699809014797f, 0.003397730877622962f, 0.0046438733115792274f, 0.0030242919456213713f, 0.003806530497968197f, 0.0016123205423355103f, 0.0034683519043028355f, 0.0028976239264011383f, 0.001774989883415401f, 0.003763340413570404f, 0.003870646934956312f, 0.003618782851845026f, 0.002761706244200468f, 0.004102632869035006f, 0.0052506159991025925f, 0.00562236737459898f, 0.008358207531273365f, 0.004304536152631044f, 0.005612341221421957f, 0.002741909818723798f, 0.00788026861846447f, 0.006045235786587f, 0.0057785389944911f, 0.0029558311216533184f, 0.0029732107650488615f, 0.004012609366327524f, 0.004865389317274094f, 0.0022055362351238728f, 0.0029681907035410404f, 0.0029703699983656406f, 0.004554874263703823f, 0.0036339685320854187f, 0.004363141022622585f, 0.0018695382168516517f, 0.0031314599327743053f, 0.002365740016102791f);
static const ai_layer_format_type conv2d_17_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_FIRST_SAME;


static const ai_u16 conv2d_18_t_in_0_shape_w_const_u16 = 10;
static const ai_u16 conv2d_18_t_in_0_shape_h_const_u16 = 10;
static const ai_u16 conv2d_18_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 conv2d_18_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_18_l_stride_0_const_u16 = 1;
static const ai_i8 conv2d_18_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_18_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_18_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_18_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_18_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.00933993048965931f, 0.007395883556455374f, 0.0015095965936779976f, 0.007896517403423786f, 0.009035063907504082f, 0.007328808773308992f, 0.015984058380126953f, 0.011433052830398083f, 0.0039253076538443565f, 0.009122521616518497f, 0.0028698386158794165f, 0.017060689628124237f, 0.0019188241567462683f, 0.0027005455922335386f, 0.010114512406289577f, 0.005016091279685497f, 0.003496102523058653f, 0.012199162505567074f, 0.004782071802765131f, 0.009375041350722313f, 0.018499821424484253f, 0.0036232571583241224f, 0.006520754192024469f, 0.004217511974275112f, 0.007560702972114086f, 0.003445537993684411f, 0.00495159812271595f, 0.003069769823923707f, 0.010016818530857563f, 0.006149535533040762f, 0.007189328782260418f, 0.004986345302313566f, 0.016576077789068222f, 0.004650783259421587f, 0.01846027746796608f, 0.007083159405738115f, 0.0031542684882879257f, 0.006948092952370644f, 0.013410118408501148f, 0.004063143394887447f, 0.013457758352160454f, 0.003287327941507101f, 0.0033820730168372393f, 0.007753662299364805f, 0.002134731039404869f, 0.008417804725468159f, 0.002016431884840131f, 0.00767059251666069f, 0.0053650992922484875f, 0.009043943136930466f, 0.013988235965371132f, 0.009252818301320076f, 0.0076245809905231f, 0.0077133639715611935f, 0.004958278965204954f, 0.008153771981596947f, 0.011588855646550655f, 0.008112126030027866f, 0.004313784651458263f, 0.007012124639004469f, 0.00727949570864439f, 0.005479739513248205f, 0.0021725562401115894f, 0.006936678662896156f, 0.006531926803290844f, 0.003919619135558605f, 0.010044153779745102f, 0.0060353633016347885f, 0.004432295449078083f, 0.005599243100732565f, 0.009011462330818176f, 0.008510863408446312f, 0.0034759994596242905f, 0.006281845737248659f, 0.005808747839182615f, 0.009999750182032585f, 0.0035376909654587507f, 0.007679841015487909f, 0.0049163661897182465f, 0.0031512416899204254f, 0.0034536002203822136f, 0.0037553394213318825f, 0.006429652217775583f, 0.0037787233013659716f, 0.003356937551870942f, 0.0015116323484107852f, 0.009202488698065281f, 0.0038943190593272448f, 0.008941961452364922f, 0.010179894976317883f, 0.003604000899940729f, 0.006552401464432478f, 0.008047442883253098f, 0.014396816492080688f, 0.004042406566441059f, 0.006794961169362068f, 0.0072214058600366116f, 0.014083456248044968f, 0.0038628103211522102f, 0.008183576166629791f, 0.02110917679965496f, 0.0045276060700416565f, 0.009829981252551079f, 0.008327264338731766f, 0.007089085411280394f, 0.003943311516195536f, 0.004098194185644388f, 0.0020375216845422983f, 0.00425624568015337f, 0.00362841272726655f, 0.004718751646578312f, 0.0096309594810009f, 0.004269067198038101f, 0.0029460061341524124f, 0.003625990357249975f, 0.006072032731026411f, 0.010438153520226479f, 0.006389637943357229f, 0.0022345525212585926f, 0.009034942835569382f, 0.008446731604635715f, 0.006911080330610275f, 0.0038814200088381767f, 0.006597121246159077f, 0.011924444697797298f, 0.009628300555050373f, 0.011696664616465569f, 0.00919627770781517f);
static const ai_u16 conv2d_18_t_out_0_shape_w_const_u16 = 8;
static const ai_u16 conv2d_18_t_out_0_shape_h_const_u16 = 8;

static const ai_u16 conv2d_19_t_in_0_shape_w_const_u16 = 8;
static const ai_u16 conv2d_19_t_in_0_shape_h_const_u16 = 8;
static const ai_u16 conv2d_19_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_19_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_19_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 conv2d_19_t_out_0_shape_ch_const_u16 = 128;
static const ai_i8 conv2d_19_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_19_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_19_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_19_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_19_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.00176112144254148f, 0.0032142132986336946f, 0.002992095658555627f, 0.002898563863709569f, 0.0031298219691962004f, 0.002206221455708146f, 0.003807048313319683f, 0.0041692242957651615f, 0.0047171288169920444f, 0.0020502929110080004f, 0.003713526064530015f, 0.0034431866370141506f, 0.0028335938695818186f, 0.004770808387547731f, 0.00631669070571661f, 0.00623850105330348f, 0.004702103789895773f, 0.003559185191988945f, 0.0038466702681034803f, 0.003237585537135601f, 0.0013898995239287615f, 0.0024913791567087173f, 0.003922681789845228f, 0.004459807649254799f, 0.004343588836491108f, 0.0037635357584804296f, 0.002784495474770665f, 0.00363349262624979f, 0.003716179868206382f, 0.003001014469191432f, 0.004597493447363377f, 0.002475005341693759f, 0.003195154946297407f, 0.0033251075074076653f, 0.0028192608151584864f, 0.003908997867256403f, 0.0035044781398028135f, 0.0014149905182421207f, 0.002926712855696678f, 0.004993229638785124f, 0.004335393197834492f, 0.0032691778615117073f, 0.004289287142455578f, 0.003360335249453783f, 0.0026438115164637566f, 0.008194479160010815f, 0.007748343516141176f, 0.004957692231982946f, 0.003505112137645483f, 0.0028464198112487793f, 0.0027040636632591486f, 0.0033226017840206623f, 0.007173033431172371f, 0.000866822199895978f, 0.005232183262705803f, 0.00714490283280611f, 0.0006722997641190886f, 0.0034656680654734373f, 0.005407313350588083f, 0.0037446217611432076f, 0.002749582752585411f, 0.004295766353607178f, 0.0022937452886253595f, 0.0018858960829675198f, 0.002682640217244625f, 0.004745975136756897f, 0.003009849227964878f, 0.00261765462346375f, 0.0025516964960843325f, 0.004016128368675709f, 0.0032816738821566105f, 0.0044371881522238255f, 0.0021962656173855066f, 0.005039342679083347f, 0.0023577422834932804f, 0.003461691318079829f, 0.0022752205841243267f, 0.005419130437076092f, 0.002707086503505707f, 0.003121078945696354f, 0.0048539116978645325f, 0.003334888257086277f, 0.004230978898704052f, 0.004289599601179361f, 0.002786884317174554f, 0.005387838929891586f, 0.004334283992648125f, 0.002720701042562723f, 0.005090230144560337f, 0.0043129827827215195f, 0.005783304572105408f, 0.0038735615089535713f, 0.003309644525870681f, 0.0024616848677396774f, 0.0099747683852911f, 0.00361418048851192f, 0.006309758871793747f, 0.0027049421332776546f, 0.0033349739387631416f, 0.005886150058358908f, 0.0031871104147285223f, 0.0035050653386861086f, 0.0022554979659616947f, 0.007832720875740051f, 0.005022164899855852f, 0.0038147135637700558f, 0.0017262216424569488f, 0.006115267518907785f, 0.004596777725964785f, 0.004174267873167992f, 0.0028426083736121655f, 0.00231290515512228f, 0.002020707353949547f, 0.004916963167488575f, 0.003223118605092168f, 0.002730186562985182f, 0.003431190038099885f, 0.0025347210466861725f, 0.003653645282611251f, 0.006161297671496868f, 0.0035346352960914373f, 0.0020771287381649017f, 0.004753482062369585f, 0.0033929848577827215f, 0.0036075906828045845f, 0.004368139896541834f, 0.003315567271783948f, 0.003174483310431242f);
static const ai_layer_format_type conv2d_19_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_FIRST_SAME;


static const ai_u16 conv2d_20_t_in_0_shape_w_const_u16 = 10;
static const ai_u16 conv2d_20_t_in_0_shape_h_const_u16 = 10;
static const ai_u16 conv2d_20_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 conv2d_20_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_20_l_stride_0_const_u16 = 1;
static const ai_i8 conv2d_20_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_20_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_20_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_20_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_20_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.009095706045627594f, 0.004900550935417414f, 0.008869006298482418f, 0.005677864421159029f, 0.009141798131167889f, 0.00806866493076086f, 0.00884760357439518f, 0.006010506767779589f, 0.0049758004024624825f, 0.005991632118821144f, 0.007467714603990316f, 0.00879517663270235f, 0.0081922123208642f, 0.0027621923945844173f, 0.00466270511969924f, 0.0070416806265711784f, 0.009066490456461906f, 0.0029207251500338316f, 0.0053161149844527245f, 0.004829793237149715f, 0.011255475692451f, 0.006786241661757231f, 0.0038777710869908333f, 0.007011305540800095f, 0.0029123255517333746f, 0.0028386348858475685f, 0.005136534105986357f, 0.004811674822121859f, 0.007915467955172062f, 0.003718350548297167f, 0.003472186392173171f, 0.007301270961761475f, 0.005657403729856014f, 0.006238930393010378f, 0.005753140896558762f, 0.0045113894157111645f, 0.003304857760667801f, 0.017440136522054672f, 0.008570521138608456f, 0.0038917488418519497f, 0.0031877311412245035f, 0.007877394556999207f, 0.0032309649977833033f, 0.0043732705526053905f, 0.008614525198936462f, 0.002645342145115137f, 0.0034048508387058973f, 0.006076161749660969f, 0.0027932131197303534f, 0.007179206237196922f, 0.008813120424747467f, 0.007612589746713638f, 0.006759307347238064f, 0.021106557920575142f, 0.008506588637828827f, 0.0044566853903234005f, 0.04467660188674927f, 0.005250917281955481f, 0.0014623163733631372f, 0.006267564371228218f, 0.008821018040180206f, 0.007571237161755562f, 0.009013564325869083f, 0.01414957270026207f, 0.005965373013168573f, 0.006428657565265894f, 0.008046673610806465f, 0.012564826756715775f, 0.012696415185928345f, 0.0012634467566385865f, 0.005432650912553072f, 0.00746341934427619f, 0.0077467747032642365f, 0.005614791065454483f, 0.007202447392046452f, 0.0059743598103523254f, 0.003965805750340223f, 0.008382217958569527f, 0.016017034649848938f, 0.0012922869063913822f, 0.004285742528736591f, 0.0041913194581866264f, 0.003444141009822488f, 0.005159046500921249f, 0.009525017812848091f, 0.008126931264996529f, 0.0034900647588074207f, 0.01383629348129034f, 0.006052216049283743f, 0.002459727693349123f, 0.004152236040681601f, 0.004763258621096611f, 0.006078321952372789f, 0.006935077253729105f, 0.0015787533484399319f, 0.010372750461101532f, 0.00378141226246953f, 0.009154473431408405f, 0.007585878483951092f, 0.0026858269702643156f, 0.008303829468786716f, 0.005977677181363106f, 0.0036938749253749847f, 0.0022187961731106043f, 0.007075299043208361f, 0.004494159948080778f, 0.013424803502857685f, 0.001443015062250197f, 0.0031377002596855164f, 0.006362067069858313f, 0.0047842455096542835f, 0.010319805704057217f, 0.008334742859005928f, 0.015438197180628777f, 0.004737070761620998f, 0.00882581528276205f, 0.00193456478882581f, 0.004416764248162508f, 0.005697785411030054f, 0.0017339395126327872f, 0.007044330704957247f, 0.00880806241184473f, 0.002476917812600732f, 0.008054284378886223f, 0.006055571138858795f, 0.008829555474221706f, 0.00923111755400896f, 0.0038120069075375795f);
static const ai_u16 conv2d_20_t_out_0_shape_w_const_u16 = 8;
static const ai_u16 conv2d_20_t_out_0_shape_h_const_u16 = 8;

static const ai_u16 conv2d_21_t_in_0_shape_w_const_u16 = 8;
static const ai_u16 conv2d_21_t_in_0_shape_h_const_u16 = 8;
static const ai_u16 conv2d_21_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_21_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_21_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 conv2d_21_t_out_0_shape_ch_const_u16 = 128;
static const ai_i8 conv2d_21_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_21_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_21_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_21_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_21_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.004321535583585501f, 0.015653079375624657f, 0.0038053204771131277f, 0.003668899880722165f, 0.002932208124548197f, 0.0017722351476550102f, 0.0036665911320596933f, 0.003861493431031704f, 0.007701144553720951f, 0.0035142155829817057f, 0.0022226807195693254f, 0.00333006726577878f, 0.003370337886735797f, 0.004055194556713104f, 0.003453690093010664f, 0.007982263341546059f, 0.030920280143618584f, 0.0032931785099208355f, 0.0029851850122213364f, 0.003135471139103174f, 0.0022038158494979143f, 0.005430262070149183f, 0.0035519907251000404f, 0.003909958992153406f, 0.0028675394132733345f, 0.0024043272715061903f, 0.0034357954282313585f, 0.004231962375342846f, 0.00311940792016685f, 0.0042367903515696526f, 0.004893151577562094f, 0.003698295447975397f, 0.005109746940433979f, 0.0037052484694868326f, 0.0031110080890357494f, 0.005750997923314571f, 0.004532848484814167f, 0.00400880491361022f, 0.0018165509682148695f, 0.0023014761973172426f, 0.005739063490182161f, 0.001725494978018105f, 0.00452793575823307f, 0.005093301646411419f, 0.002461544470861554f, 0.006510300096124411f, 0.002804656745865941f, 0.013276299461722374f, 0.0032801481429487467f, 0.00381271168589592f, 0.007217985577881336f, 0.004338698461651802f, 0.003430655226111412f, 0.0029340959154069424f, 0.002864094916731119f, 0.0024248880799859762f, 0.007842950522899628f, 0.00496999965980649f, 0.0037277459632605314f, 0.004824015777558088f, 0.007237693294882774f, 0.003232700517401099f, 0.00347095332108438f, 0.00364259397611022f, 0.0033224362414330244f, 0.0025560285430401564f, 0.0028706234879791737f, 0.002835265826433897f, 0.003205291461199522f, 0.0056645930744707584f, 0.005553847178816795f, 0.0036191719118505716f, 0.00386631372384727f, 0.006507399957627058f, 0.0025490601547062397f, 0.004965254105627537f, 0.0031677098013460636f, 0.005312328226864338f, 0.0033383090049028397f, 0.0020446705166250467f, 0.005221544299274683f, 0.002448771381750703f, 0.0029978412203490734f, 0.0032641335856169462f, 0.003981475252658129f, 0.0023114110808819532f, 0.003460387699306011f, 0.0038046028930693865f, 0.002782594645395875f, 0.005638366565108299f, 0.003948241006582975f, 0.0032921626698225737f, 0.004589724820107222f, 0.004508686251938343f, 0.0030866656452417374f, 0.002333488082513213f, 0.0023409517016261816f, 0.0082905488088727f, 0.0031640061642974615f, 0.003599727526307106f, 0.0022934123408049345f, 0.003967353608459234f, 0.0029138450045138597f, 0.0034936447627842426f, 0.0036040327977389097f, 0.0032894040923565626f, 0.0038162432610988617f, 0.010247504338622093f, 0.003110413206741214f, 0.005310654174536467f, 0.0034382508601993322f, 0.004754460882395506f, 0.003702424932271242f, 0.004065286368131638f, 0.0016898051835596561f, 0.004363581538200378f, 0.0032757422886788845f, 0.0048841857351362705f, 0.008358717896044254f, 0.003624587319791317f, 0.003569349879398942f, 0.0028358360286802053f, 0.005193387623876333f, 0.0079396553337574f, 0.0015325049171224236f, 0.003813364077359438f, 0.003496592165902257f, 0.0034767540637403727f);
static const ai_layer_format_type conv2d_21_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_FIRST_SAME;


static const ai_u16 conv2d_22_t_in_0_shape_w_const_u16 = 10;
static const ai_u16 conv2d_22_t_in_0_shape_h_const_u16 = 10;
static const ai_u16 conv2d_22_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 conv2d_22_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_22_l_stride_0_const_u16 = 1;
static const ai_i8 conv2d_22_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_22_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_22_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_22_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_22_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.004814173094928265f, 0.0032572164200246334f, 0.0046669612638652325f, 0.0063420734368264675f, 0.008070331066846848f, 0.009748563170433044f, 0.004034495912492275f, 0.008116410113871098f, 0.0014034139458090067f, 0.0062231938354671f, 0.013012993149459362f, 0.0062250131741166115f, 0.005712045822292566f, 0.005137286614626646f, 0.005766154266893864f, 0.008022508583962917f, 0.0015648994594812393f, 0.0018825639272108674f, 0.004620787221938372f, 0.008091483265161514f, 0.013866418972611427f, 0.0029411150608211756f, 0.007007974199950695f, 0.002546606818214059f, 0.005716737359762192f, 0.004212972708046436f, 0.0026168397162109613f, 0.0051229046657681465f, 0.003821783233433962f, 0.001407821080647409f, 0.007921405136585236f, 0.00647191284224391f, 0.008240780793130398f, 0.0029010437428951263f, 0.0068929921835660934f, 0.00807188544422388f, 0.005830715410411358f, 0.006335265468806028f, 0.00977330468595028f, 0.004471946507692337f, 0.0017536379164084792f, 0.010811305604875088f, 0.007473043166100979f, 0.0020408048294484615f, 0.005991806276142597f, 0.009568275883793831f, 0.005223729647696018f, 0.0034217536449432373f, 0.006815982051193714f, 0.009484387002885342f, 0.0016711195930838585f, 0.009243333712220192f, 0.004645485896617174f, 0.006273351144045591f, 0.005259220954030752f, 0.010929808020591736f, 0.0017473374027758837f, 0.005418857559561729f, 0.006659119389951229f, 0.004238206427544355f, 0.0036166624631732702f, 0.007903268560767174f, 0.0030578640289604664f, 0.003195669036358595f, 0.004130175337195396f, 0.005406048148870468f, 0.005790541414171457f, 0.003681532572954893f, 0.003926044330000877f, 0.007631218992173672f, 0.002173321321606636f, 0.006537831854075193f, 0.0023928198497742414f, 0.002398109994828701f, 0.007284360937774181f, 0.0026808935217559338f, 0.013749551959335804f, 0.007750397548079491f, 0.0036004476714879274f, 0.008479873649775982f, 0.005705672781914473f, 0.008671093732118607f, 0.00811784714460373f, 0.0021803630515933037f, 0.0070803603157401085f, 0.006701498758047819f, 0.004792236723005772f, 0.0026983662974089384f, 0.0046758889220654964f, 0.0038415149319916964f, 0.005158304236829281f, 0.004235681612044573f, 0.005141217727214098f, 0.007002594415098429f, 0.009223262779414654f, 0.008032074198126793f, 0.009202918037772179f, 0.0036528538912534714f, 0.0059930565766990185f, 0.0013547540875151753f, 0.013804541900753975f, 0.006765265483409166f, 0.00860166922211647f, 0.0069550927728414536f, 0.011139421723783016f, 0.00918197724968195f, 0.007211778778582811f, 0.0014248891966417432f, 0.00717500876635313f, 0.0017807651311159134f, 0.004981535952538252f, 0.007174451369792223f, 0.007301634177565575f, 0.0033068943303078413f, 0.007908869534730911f, 0.0021975324489176273f, 0.003751057432964444f, 0.007877594791352749f, 0.0018470373470336199f, 0.005648331716656685f, 0.0037346170283854008f, 0.004942239262163639f, 0.005003945901989937f, 0.005924246273934841f, 0.014284639619290829f, 0.0016437822487205267f, 0.004866472911089659f, 0.007201629225164652f);
static const ai_u16 conv2d_22_t_out_0_shape_w_const_u16 = 8;
static const ai_u16 conv2d_22_t_out_0_shape_h_const_u16 = 8;

static const ai_u16 conv2d_23_t_in_0_shape_w_const_u16 = 8;
static const ai_u16 conv2d_23_t_in_0_shape_h_const_u16 = 8;
static const ai_u16 conv2d_23_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_23_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_23_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 conv2d_23_t_out_0_shape_ch_const_u16 = 128;
static const ai_i8 conv2d_23_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_23_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_23_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_23_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_23_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0028763259761035442f, 0.003226280678063631f, 0.0029935017228126526f, 0.0032961731776595116f, 0.0030722222290933132f, 0.003121591405943036f, 0.004062022548168898f, 0.003362651914358139f, 0.003972826991230249f, 0.0036663685459643602f, 0.003765694098547101f, 0.0028256720397621393f, 0.0033328586723655462f, 0.0031189743895083666f, 0.00814528577029705f, 0.00275370548479259f, 0.002617878606542945f, 0.0027635942678898573f, 0.0026848204433918f, 0.005930464714765549f, 0.0031207839492708445f, 0.00350585556589067f, 0.005523439962416887f, 0.002914999844506383f, 0.003369993530213833f, 0.0035683554597198963f, 0.003413500962778926f, 0.00393224461004138f, 0.0024041796568781137f, 0.0051244101487100124f, 0.0032630686182528734f, 0.0036507388576865196f, 0.004632226657122374f, 0.0036816878709942102f, 0.002978234551846981f, 0.0028126114048063755f, 0.0037300847470760345f, 0.0038781207986176014f, 0.0036106216721236706f, 0.0034046138171106577f, 0.005709497258067131f, 0.002795653883367777f, 0.0033944181632250547f, 0.0033316370099782944f, 0.004832677077502012f, 0.012196386232972145f, 0.0024303977843374014f, 0.0026814870070666075f, 0.0034368732012808323f, 0.0029737534932792187f, 0.002921103034168482f, 0.004033203702419996f, 0.0035668823402374983f, 0.0031997435726225376f, 0.0043449439108371735f, 0.004437006078660488f, 0.0037331325002014637f, 0.003294999711215496f, 0.0039766705594956875f, 0.0036588700022548437f, 0.003986295312643051f, 0.002823739778250456f, 0.0036401073448359966f, 0.0031768903136253357f, 0.0033142983447760344f, 0.0035508477594703436f, 0.003815611358731985f, 0.003517206059768796f, 0.0022488699760288f, 0.009205187670886517f, 0.004142227116972208f, 0.0036557584535330534f, 0.005259488709270954f, 0.0029515407513827085f, 0.004251551348716021f, 0.004749600775539875f, 0.0035570506006479263f, 0.0027244803495705128f, 0.0025774522218853235f, 0.0031316436361521482f, 0.0037631362210959196f, 0.004071405157446861f, 0.0032639058772474527f, 0.0024780314415693283f, 0.003724038600921631f, 0.0068450127728283405f, 0.0027617269661277533f, 0.003768682712689042f, 0.0038017602637410164f, 0.003030346240848303f, 0.0038022054359316826f, 0.0034713544882833958f, 0.0021502035669982433f, 0.0033961120061576366f, 0.002604371402412653f, 0.006171031855046749f, 0.002949969144538045f, 0.002903238171711564f, 0.0022816495038568974f, 0.0033945695031434298f, 0.0032069494482129812f, 0.0033081253059208393f, 0.002669866196811199f, 0.0027767778374254704f, 0.004837129730731249f, 0.004516161046922207f, 0.003037771675735712f, 0.0030333942268043756f, 0.001095662359148264f, 0.0031466097570955753f, 0.005011337343603373f, 0.003037191927433014f, 0.004542672075331211f, 0.0025278087705373764f, 0.004202862735837698f, 0.0030214721336960793f, 0.002934178803116083f, 0.005259537138044834f, 0.0032111455220729113f, 0.0031509038526564837f, 0.004602752160280943f, 0.003084407886490226f, 0.0036468456964939833f, 0.013955388218164444f, 0.0067034559324383736f, 0.003283693455159664f, 0.0047280918806791306f, 0.00319856870919466f);
static const ai_layer_format_type conv2d_23_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_FIRST_SAME2;


static const ai_u16 conv2d_24_t_in_0_shape_w_const_u16 = 10;
static const ai_u16 conv2d_24_t_in_0_shape_h_const_u16 = 10;
static const ai_u16 conv2d_24_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 conv2d_24_l_stride_1_const_u16 = 2;
static const ai_u16 conv2d_24_l_stride_0_const_u16 = 2;
static const ai_i8 conv2d_24_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_24_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_24_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_24_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_24_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.003288618288934231f, 0.0038014224264770746f, 0.003035956295207143f, 0.003202053252607584f, 0.0034036808647215366f, 0.0026525454595685005f, 0.0020839872304350138f, 0.003353713545948267f, 0.002862285589799285f, 0.00443817675113678f, 0.0022117802873253822f, 0.0036432258784770966f, 0.003945442847907543f, 0.0024507828056812286f, 0.0014027354773133993f, 0.0033469735644757748f, 0.002458806848153472f, 0.002915083896368742f, 0.004534256644546986f, 0.005106765776872635f, 0.003059118753299117f, 0.0036800543311983347f, 0.0025949107948690653f, 0.0033212597481906414f, 0.00411915872246027f, 0.0035221409052610397f, 0.0031226566061377525f, 0.002740135183557868f, 0.0026280521415174007f, 0.001855357433669269f, 0.003419066546484828f, 0.004024059511721134f, 0.0033821798861026764f, 0.003990470431745052f, 0.004040952306240797f, 0.0026046966668218374f, 0.0028629389125853777f, 0.0032541349064558744f, 0.002945604268461466f, 0.0020519960671663284f, 0.0012778965756297112f, 0.0027413778007030487f, 0.002360624959692359f, 0.0020202987361699343f, 0.0026863757520914078f, 0.0016154090408235788f, 0.0036425867583602667f, 0.004164780955761671f, 0.0028348297346383333f, 0.002986902603879571f, 0.0036523519083857536f, 0.002832799917086959f, 0.004354441072791815f, 0.003377590561285615f, 0.0024587875232100487f, 0.003569125896319747f, 0.0032281202729791403f, 0.0036213346756994724f, 0.004480296280235052f, 0.0018467196496203542f, 0.006366739980876446f, 0.004592434037476778f, 0.005069676786661148f, 0.004912649746984243f, 0.002660607686266303f, 0.0036541989538818598f, 0.003771871328353882f, 0.0038646531756967306f, 0.004997945390641689f, 0.004107089713215828f, 0.002793494611978531f, 0.004068583715707064f, 0.0015914092073217034f, 0.0027139075100421906f, 0.004548585508018732f, 0.0032798852771520615f, 0.003391698468476534f, 0.0035262068267911673f, 0.002384517341852188f, 0.004012010525912046f, 0.0027759296353906393f, 0.002878530416637659f, 0.0025880313478410244f, 0.0035170705523341894f, 0.0034394576214253902f, 0.001827422995120287f, 0.0028005328495055437f, 0.00563281262293458f, 0.0034350608475506306f, 0.0037779873237013817f, 0.0031191357411444187f, 0.0021611868869513273f, 0.0043345605954527855f, 0.002350081689655781f, 0.003418788779526949f, 0.002346497029066086f, 0.002695353701710701f, 0.0026746930088847876f, 0.0023747740779072046f, 0.0039825355634093285f, 0.004338251426815987f, 0.0032503849361091852f, 0.0049567813985049725f, 0.00428013363853097f, 0.0019264142028987408f, 0.0033305094111710787f, 0.0037377311382442713f, 0.00479560112580657f, 0.010220035910606384f, 0.0037214781623333693f, 0.0012721242383122444f, 0.0031245476566255093f, 0.004890353884547949f, 0.005644646938890219f, 0.0017017603386193514f, 0.00299477344378829f, 0.00408987607806921f, 0.0018262715311720967f, 0.0032873915042728186f, 0.004958294332027435f, 0.004238784313201904f, 0.002459255512803793f, 0.003010114189237356f, 0.02133060060441494f, 0.0025873573031276464f, 0.0025475032161921263f, 0.0023299874737858772f, 0.0036030320916324854f);
static const ai_u16 conv2d_24_t_out_0_shape_w_const_u16 = 4;
static const ai_u16 conv2d_24_t_out_0_shape_h_const_u16 = 4;

static const ai_u16 conv2d_25_t_in_0_shape_w_const_u16 = 4;
static const ai_u16 conv2d_25_t_in_0_shape_h_const_u16 = 4;
static const ai_u16 conv2d_25_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_25_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_25_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 conv2d_25_t_out_0_shape_ch_const_u16 = 256;
static const ai_i8 conv2d_25_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_25_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_25_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_25_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_25_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0030896130483597517f, 0.0034962953068315983f, 0.00399386789649725f, 0.002832000143826008f, 0.0039803022518754005f, 0.00821438804268837f, 0.0025785467587411404f, 0.004211633000522852f, 0.003879841882735491f, 0.005869472865015268f, 0.003015513764694333f, 0.002880243817344308f, 0.0055545722134411335f, 0.003341597504913807f, 0.004278894048184156f, 0.0025310134515166283f, 0.002402844140306115f, 0.0030118338763713837f, 0.00747616495937109f, 0.003284716745838523f, 0.0025112528819590807f, 0.007724147755652666f, 0.0029667115304619074f, 0.00367750134319067f, 0.0029345129150897264f, 0.0025128971319645643f, 0.0030928209889680147f, 0.004184660967439413f, 0.0032098819501698017f, 0.006413235794752836f, 0.005807758774608374f, 0.0038805920630693436f, 0.026914848014712334f, 0.0031387649942189455f, 0.007202334702014923f, 0.0014745010994374752f, 0.0028048218227922916f, 0.006235724315047264f, 0.0042611681856215f, 0.0038293979596346617f, 0.0031988085247576237f, 0.005711339879781008f, 0.003789536189287901f, 0.0024173755664378405f, 0.0019177269423380494f, 0.0054343645460903645f, 0.0037457917351275682f, 0.003779116552323103f, 0.0037314039655029774f, 0.0046932087279856205f, 0.0025718281976878643f, 0.0024301682133227587f, 0.0030264875385910273f, 0.0057255481369793415f, 0.010766863822937012f, 0.004542686510831118f, 0.004957082215696573f, 0.003145630704239011f, 0.0036301622167229652f, 0.0032828107941895723f, 0.003515063552185893f, 0.0035848289262503386f, 0.0047197178937494755f, 0.005757531616836786f, 0.0030605224892497063f, 0.004929461982101202f, 0.003904291894286871f, 0.003231512615457177f, 0.004961778875440359f, 0.0040940577164292336f, 0.0035427925176918507f, 0.005408596247434616f, 0.005425361450761557f, 0.0033161260653287172f, 0.006320017855614424f, 0.0038918773643672466f, 0.0036395771894603968f, 0.0023290952667593956f, 0.004866031929850578f, 0.004294442478567362f, 0.0030242432840168476f, 0.001871932647190988f, 0.0036123257596045732f, 0.003781451378017664f, 0.0025449919048696756f, 0.0024730246514081955f, 0.00437755323946476f, 0.003388047683984041f, 0.003977328073233366f, 0.005949732381850481f, 0.002599590690806508f, 0.003649102756753564f, 0.0036356812343001366f, 0.0029795709997415543f, 0.0029460827354341745f, 0.003592548193410039f, 0.003490845672786236f, 0.0029387683607637882f, 0.0036699038464576006f, 0.002847743919119239f, 0.004129362758249044f, 0.0034955053124576807f, 0.003263503313064575f, 0.0030838947277516127f, 0.0037092301063239574f, 0.004167015664279461f, 0.004883832763880491f, 0.003954658750444651f, 0.003186426591128111f, 0.003729869145900011f, 0.004199523478746414f, 0.004132225178182125f, 0.0037588493432849646f, 0.0032823060173541307f, 0.009680530987679958f, 0.0031760060228407383f, 0.003476547310128808f, 0.003847536165267229f, 0.0026930219028145075f, 0.005221171770244837f, 0.0032387517858296633f, 0.0039223176427185535f, 0.0038445573300123215f, 0.003839443437755108f, 0.0029655033722519875f, 0.00301295961253345f, 0.005485008470714092f, 0.003575091017410159f, 0.005781325977295637f, 0.002919253893196583f, 0.003919806331396103f, 0.004515818785876036f, 0.003381906310096383f, 0.004066201392561197f, 0.0034849545918405056f, 0.002954153809696436f, 0.0036223470233380795f, 0.0028916916344314814f, 0.0051743583753705025f, 0.002970772096887231f, 0.004378790035843849f, 0.0036930700298398733f, 0.002518066670745611f, 0.006743846461176872f, 0.005473949946463108f, 0.0025920202024281025f, 0.003560177516192198f, 0.0036626257933676243f, 0.007589374203234911f, 0.003887210739776492f, 0.0020353361032903194f, 0.006729027256369591f, 0.0042778728529810905f, 0.003166890237480402f, 0.005376310087740421f, 0.004257491324096918f, 0.0033908027689903975f, 0.003527409164234996f, 0.0028734798543155193f, 0.004228739533573389f, 0.003219564678147435f, 0.0023698939476162195f, 0.0031897479202598333f, 0.0035180600825697184f, 0.0023038331419229507f, 0.003623714204877615f, 0.003942784387618303f, 0.0029073257464915514f, 0.004462717100977898f, 0.0025718780234456062f, 0.006236953195184469f, 0.0052817584946751595f, 0.0035830209963023663f, 0.0065521434880793095f, 0.0038167452439665794f, 0.002294156700372696f, 0.004121734295040369f, 0.003976214211434126f, 0.0031434858683496714f, 0.003402176545932889f, 0.0027794272173196077f, 0.004491183441132307f, 0.0023808309342712164f, 0.005860738456249237f, 0.005663252901285887f, 0.002252131700515747f, 0.0034889369271695614f, 0.0029956221114844084f, 0.003103427356109023f, 0.0023322736378759146f, 0.002098970115184784f, 0.0034172593150287867f, 0.002600553445518017f, 0.002804120536893606f, 0.0036515030078589916f, 0.008254685439169407f, 0.003607026068493724f, 0.009818565100431442f, 0.0035383901558816433f, 0.003612636821344495f, 0.001971075078472495f, 0.0030963977333158255f, 0.0031818330753594637f, 0.004517722874879837f, 0.005287285428494215f, 0.003783766645938158f, 0.003566466271877289f, 0.003822725499048829f, 0.004167584702372551f, 0.00341410911642015f, 0.00274726003408432f, 0.0022867063526064157f, 0.0036023384891450405f, 0.002560218097642064f, 0.00458150589838624f, 0.004263979382812977f, 0.004351595416665077f, 0.0034713647328317165f, 0.003300744341686368f, 0.0036129336804151535f, 0.004710383713245392f, 0.0032422945369035006f, 0.003608087310567498f, 0.003339987713843584f, 0.0047606066800653934f, 0.00662118149921298f, 0.004733098205178976f, 0.003211165778338909f, 0.00426690187305212f, 0.0040672156028449535f, 0.00202825921587646f, 0.00316229579038918f, 0.004526230040937662f, 0.00278473854996264f, 0.0027272929437458515f, 0.003703759051859379f, 0.0035190198104828596f, 0.0038020333740860224f, 0.0030135803390294313f, 0.003598518669605255f, 0.0035400711931288242f, 0.0039778524078428745f, 0.0033918421249836683f, 0.002612134674564004f, 0.003220529993996024f, 0.005205409601330757f, 0.005167273338884115f, 0.0027705547399818897f, 0.005036111455410719f, 0.0028063354548066854f, 0.00519259599968791f, 0.002576414030045271f, 0.004160324111580849f, 0.005192715208977461f, 0.011443911120295525f, 0.0041153826750814915f);
static const ai_layer_format_type conv2d_25_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_FIRST_SAME;


static const ai_u16 conv2d_26_t_in_0_shape_w_const_u16 = 6;
static const ai_u16 conv2d_26_t_in_0_shape_h_const_u16 = 6;
static const ai_u16 conv2d_26_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 conv2d_26_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_26_l_stride_0_const_u16 = 1;
static const ai_i8 conv2d_26_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_26_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_26_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_26_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_26_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.00579585088416934f, 0.008444491773843765f, 0.00230675982311368f, 0.005419834516942501f, 0.005221095867455006f, 0.002605219604447484f, 0.010958829894661903f, 0.0025960123166441917f, 0.002971482230350375f, 0.002274100435897708f, 0.0024460325948894024f, 0.0036776517517864704f, 0.002779388101771474f, 0.0029026679694652557f, 0.0027338850777596235f, 0.0028125704266130924f, 0.004358927719295025f, 0.004932296462357044f, 0.0024526750203222036f, 0.0028929952532052994f, 0.005823848769068718f, 0.0023202397860586643f, 0.0033205081708729267f, 0.002230466576293111f, 0.009716806933283806f, 0.012116414494812489f, 0.003181456821039319f, 0.0033295953180640936f, 0.00457023223862052f, 0.002282477915287018f, 0.0024739326909184456f, 0.003220331622287631f, 0.003947126679122448f, 0.0033447262831032276f, 0.004810776561498642f, 0.009348195046186447f, 0.005597966723144054f, 0.0025994982570409775f, 0.0021415611263364553f, 0.002717729890719056f, 0.014690879732370377f, 0.004141854587942362f, 0.005163515917956829f, 0.0027503620367497206f, 0.006392440292984247f, 0.0030572405084967613f, 0.009183085523545742f, 0.0022374102845788f, 0.002018497558310628f, 0.0016310688806697726f, 0.006070559378713369f, 0.007076953072100878f, 0.0022967380937188864f, 0.004909645300358534f, 0.003154035424813628f, 0.0024620192125439644f, 0.005078866146504879f, 0.005330439656972885f, 0.002734319306910038f, 0.00288547039963305f, 0.0028663030825555325f, 0.0021069953218102455f, 0.002515652449801564f, 0.008426380343735218f, 0.0028863847255706787f, 0.006413836497813463f, 0.003090193960815668f, 0.003251554910093546f, 0.0029239135328680277f, 0.0031098579056560993f, 0.0030878563411533833f, 0.003079852554947138f, 0.002670230809599161f, 0.0028241262771189213f, 0.0030674494337290525f, 0.0022307655308395624f, 0.009999649599194527f, 0.0035075482446700335f, 0.002750994870439172f, 0.005464215762913227f, 0.0028139015194028616f, 0.014388223178684711f, 0.0029447164852172136f, 0.0026324582286179066f, 0.0054295724257826805f, 0.004034612327814102f, 0.002446885919198394f, 0.0026928770821541548f, 0.002359422156587243f, 0.0021467518527060747f, 0.006514226086437702f, 0.002758265007287264f, 0.002982374280691147f, 0.0034915623255074024f, 0.004643735475838184f, 0.0033050519414246082f, 0.002266609575599432f, 0.007123293820768595f, 0.004271454177796841f, 0.005718651227653027f, 0.003231517970561981f, 0.002665795385837555f, 0.002492070198059082f, 0.002861494431272149f, 0.003045746125280857f, 0.0030361409299075603f, 0.0026011995505541563f, 0.0025431064423173666f, 0.002920716069638729f, 0.0024962001480162144f, 0.0030825806315988302f, 0.006639671046286821f, 0.005068378988653421f, 0.0032992090564221144f, 0.0020902256947010756f, 0.002660042140632868f, 0.0030734443571418524f, 0.0046339635737240314f, 0.007953064516186714f, 0.004272915422916412f, 0.002208129735663533f, 0.0035069254226982594f, 0.0028096381574869156f, 0.003146436298266053f, 0.0048669204115867615f, 0.003228199202567339f, 0.0019636263605207205f, 0.002588999457657337f, 0.01945667900145054f, 0.0034318522084504366f, 0.002350889379158616f, 0.003444432746618986f, 0.004440243821591139f, 0.003176596947014332f, 0.006007561460137367f, 0.004229253623634577f, 0.010264141485095024f, 0.0026280940510332584f, 0.00407466571778059f, 0.0032856480684131384f, 0.003890060354024172f, 0.0027334783226251602f, 0.005061968695372343f, 0.0020843769889324903f, 0.005666494369506836f, 0.003332092659547925f, 0.0081362035125494f, 0.00297673256136477f, 0.002056910889223218f, 0.0025478738825768232f, 0.008768954314291477f, 0.0024102255702018738f, 0.005179115105420351f, 0.003993861842900515f, 0.0020297723822295666f, 0.0025254799984395504f, 0.002583008259534836f, 0.0029097809456288815f, 0.0028520699124783278f, 0.00948856770992279f, 0.004114145878702402f, 0.006088891066610813f, 0.0024306336417794228f, 0.0028925209771841764f, 0.004600964020937681f, 0.002316861180588603f, 0.0025470254477113485f, 0.0028671505860984325f, 0.002464500954374671f, 0.004391095135360956f, 0.002510588150471449f, 0.002649270463734865f, 0.007736692205071449f, 0.002861222019419074f, 0.0027489783242344856f, 0.004813032690435648f, 0.002164609497413039f, 0.00486805010586977f, 0.003380928188562393f, 0.002851996337994933f, 0.01831452175974846f, 0.002589000156149268f, 0.003644531359896064f, 0.002027936978265643f, 0.004881672561168671f, 0.0031843569595366716f, 0.0026310314424335957f, 0.0027147349901497364f, 0.020364932715892792f, 0.01232729759067297f, 0.007401253562420607f, 0.002717432798817754f, 0.0025470287073403597f, 0.003856421448290348f, 0.004803694784641266f, 0.003781770123168826f, 0.0024913824163377285f, 0.021860765293240547f, 0.01475717406719923f, 0.008900618180632591f, 0.014382923021912575f, 0.0049319202080369f, 0.004229405429214239f, 0.00300506129860878f, 0.0019846640061587095f, 0.0027629872784018517f, 0.0029060153756290674f, 0.003491303650662303f, 0.002033600118011236f, 0.00269521027803421f, 0.0046135978773236275f, 0.0024737317580729723f, 0.0033091765362769365f, 0.011042808182537556f, 0.0020682483445852995f, 0.002294665900990367f, 0.0021581589244306087f, 0.0039657847955822945f, 0.0030415337532758713f, 0.0027849064208567142f, 0.0019053885480389f, 0.0027256018947809935f, 0.002042169217020273f, 0.0033680961932986975f, 0.0021876359824091196f, 0.008667529560625553f, 0.002247396158054471f, 0.0023622571025043726f, 0.008551475591957569f, 0.003973847720772028f, 0.004083241801708937f, 0.0025939985644072294f, 0.010760407894849777f, 0.014659362845122814f, 0.0031617337372153997f, 0.002561126835644245f, 0.013002999126911163f, 0.0023241350427269936f, 0.0029365243390202522f, 0.005367900710552931f, 0.0024891600478440523f, 0.011784646660089493f, 0.013411998748779297f, 0.013158582150936127f, 0.004142903257161379f, 0.0029533307533711195f, 0.002226003212854266f, 0.0033202129416167736f, 0.0053603812120854855f, 0.00352712394669652f, 0.003205994376912713f, 0.0028621593955904245f, 0.003408177988603711f, 0.0033722128719091415f, 0.028703410178422928f, 0.0031063079368323088f);
static const ai_u16 conv2d_26_t_out_0_shape_w_const_u16 = 4;
static const ai_u16 conv2d_26_t_out_0_shape_h_const_u16 = 4;

static const ai_u16 conv2d_27_t_in_0_shape_w_const_u16 = 4;
static const ai_u16 conv2d_27_t_in_0_shape_h_const_u16 = 4;
static const ai_u16 conv2d_27_l_stride_1_const_u16 = 1;
static const ai_u16 conv2d_27_l_stride_0_const_u16 = 1;
static const ai_u16 conv2d_27_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 conv2d_27_t_out_0_shape_ch_const_u16 = 256;
static const ai_i8 conv2d_27_t_in_0_fmt_zero_const_s8 = -128;
static const ai_i8 conv2d_27_t_out_0_fmt_zero_const_s8 = -128;
static const ai_float conv2d_27_t_in_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_27_t_out_0_fmt_scale_const_f32 = 0.0235294122248888f;
static const ai_float conv2d_27_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.010352374985814095f, 0.017325809225440025f, 0.016414526849985123f, 0.012710071168839931f, 0.021361978724598885f, 0.012681316584348679f, 0.01692298613488674f, 0.024922402575612068f, 0.017606375738978386f, 0.013006656430661678f, 0.012822098098695278f, 0.015165864489972591f, 0.013970311731100082f, 0.01646597310900688f, 0.015062376856803894f, 0.014513669535517693f, 0.015016625635325909f, 0.01624113693833351f, 0.01686800643801689f, 0.013048776425421238f, 0.012358617037534714f, 0.013192732818424702f, 0.011966613121330738f, 0.012961839325726032f, 0.011855823919177055f, 0.03487199917435646f, 0.010100853629410267f, 0.010564865544438362f, 0.012676868587732315f, 0.02282874286174774f, 0.013026757165789604f, 0.01772158220410347f, 0.01677599363029003f, 0.011829739436507225f, 0.011874435469508171f, 0.015343425795435905f, 0.012796937488019466f, 0.013068072497844696f, 0.01434246078133583f, 0.012849308550357819f, 0.01345753949135542f, 0.015211359597742558f, 0.015447864308953285f, 0.014234472066164017f, 0.015602474100887775f, 0.013455994427204132f, 0.013289345428347588f, 0.011506247334182262f, 0.015501468442380428f, 0.012140973471105099f, 0.01885415054857731f, 0.04465155676007271f, 0.011654931120574474f, 0.015729494392871857f, 0.0134503785520792f, 0.02020266279578209f, 0.012382508255541325f, 0.01939048245549202f, 0.017346348613500595f, 0.01641281321644783f, 0.012578700669109821f, 0.013264454901218414f, 0.016589639708399773f, 0.017165783792734146f, 0.008931603282690048f, 0.01457719411700964f, 0.015677932649850845f, 0.011406292207539082f, 0.017496366053819656f, 0.011292152106761932f, 0.013823083601891994f, 0.01373339258134365f, 0.01632683537900448f, 0.02079947106540203f, 0.01311954390257597f, 0.010201279073953629f, 0.009981203824281693f, 0.0190122053027153f, 0.01894226297736168f, 0.01262004766613245f, 0.02131783217191696f, 0.025911740958690643f, 0.015245072543621063f, 0.021254554390907288f, 0.014312629587948322f, 0.012113331817090511f, 0.012995489872992039f, 0.015454641543328762f, 0.012814822606742382f, 0.017791111022233963f, 0.022044498473405838f, 0.01577213779091835f, 0.0146249420940876f, 0.02555018663406372f, 0.020182710140943527f, 0.010393370874226093f, 0.013915075920522213f, 0.014039075933396816f, 0.013557140715420246f, 0.013318434357643127f, 0.010662241838872433f, 0.012355852872133255f, 0.012972787022590637f, 0.011287265457212925f, 0.017977656796574593f, 0.012795264832675457f, 0.01739465817809105f, 0.0131068741902709f, 0.01360455434769392f, 0.014013477601110935f, 0.01679997704923153f, 0.013439018279314041f, 0.014498097822070122f, 0.02083861082792282f, 0.014385927468538284f, 0.02204068936407566f, 0.011226099915802479f, 0.015042160637676716f, 0.01172042079269886f, 0.009678464382886887f, 0.014140009880065918f, 0.011843391694128513f, 0.014596951194107533f, 0.017025427892804146f, 0.0161762498319149f, 0.012221235781908035f, 0.013627197593450546f, 0.05219068005681038f, 0.016484150663018227f, 0.019207920879125595f, 0.016687629744410515f, 0.015941927209496498f, 0.019827017560601234f, 0.03976425155997276f, 0.015309104695916176f, 0.024391334503889084f, 0.012519755400717258f, 0.014413765631616116f, 0.06772073358297348f, 0.014962198212742805f, 0.011380840092897415f, 0.014353477396070957f, 0.01290360651910305f, 0.01181928999722004f, 0.014961247332394123f, 0.010600796900689602f, 0.01684333011507988f, 0.013235188089311123f, 0.017857050523161888f, 0.013434543274343014f, 0.01749647781252861f, 0.010802598670125008f, 0.022616716101765633f, 0.01325677614659071f, 0.012814016081392765f, 0.015782702714204788f, 0.011111106723546982f, 0.02744380012154579f, 0.01076776534318924f, 0.013944736681878567f, 0.015408501960337162f, 0.014430488459765911f, 0.013561844825744629f, 0.0150340236723423f, 0.009676961228251457f, 0.013500524684786797f, 0.013610338792204857f, 0.017040733247995377f, 0.013108925893902779f, 0.017384741455316544f, 0.014905755408108234f, 0.01454752217978239f, 0.01675623655319214f, 0.017189081758260727f, 0.015646779909729958f, 0.016288116574287415f, 0.015730425715446472f, 0.012923653237521648f, 0.012354083359241486f, 0.0149535546079278f, 0.01428742241114378f, 0.013391864486038685f, 0.014279920607805252f, 0.0131281903013587f, 0.012438934296369553f, 0.014594278298318386f, 0.01266076136380434f, 0.02969534508883953f, 0.013641654513776302f, 0.022057557478547096f, 0.011140869930386543f, 0.011354475282132626f, 0.012502504512667656f, 0.015288390219211578f, 0.011105576530098915f, 0.01715092360973358f, 0.010789440013468266f, 0.012939635664224625f, 0.018035870045423508f, 0.015037143602967262f, 0.014550791122019291f, 0.013910703361034393f, 0.012105914764106274f, 0.01392703503370285f, 0.012601688504219055f, 0.021405832841992378f, 0.012380111962556839f, 0.011129137128591537f, 0.014224291779100895f, 0.013362766243517399f, 0.016779348254203796f, 0.013582279905676842f, 0.01241900585591793f, 0.01835671439766884f, 0.01360295433551073f, 0.012409723363816738f, 0.012455721385776997f, 0.01829695515334606f, 0.011233274824917316f, 0.015051480382680893f, 0.01348186656832695f, 0.014083662070333958f, 0.01475257147103548f, 0.01222730241715908f, 0.01753341779112816f, 0.017311103641986847f, 0.015163128264248371f, 0.019543660804629326f, 0.02450811304152012f, 0.019020918756723404f, 0.011315281502902508f, 0.013298993930220604f, 0.01926286518573761f, 0.03176045045256615f, 0.01202553603798151f, 0.01474699005484581f, 0.012971778400242329f, 0.01642199046909809f, 0.012118622660636902f, 0.011975805275142193f, 0.013740289956331253f, 0.014501431956887245f, 0.016556134447455406f, 0.011347743682563305f, 0.010568827390670776f, 0.0192821454256773f, 0.013538033701479435f, 0.017865614965558052f, 0.011087074875831604f, 0.019338158890604973f, 0.012676353566348553f, 0.015244310721755028f, 0.012661578133702278f, 0.012149768881499767f, 0.014661135151982307f, 0.01127169094979763f);
static const ai_layer_format_type conv2d_27_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;



static const ai_u32 nl_30_t_in_0_shape_ch_prod_const_u32 = 4;

static const ai_u32 conversion_31_t_in_0_shape_h_w_ch_d_prod_const_u32 = 4;
static const ai_i8 conversion_31_t_in_0_fmt_zero_const_s8 = -128;
static const ai_u8 conversion_31_t_out_0_fmt_zero_const_u8 = 0;
STAI_API_ENTRY
stai_return_code stai_network_run(
  stai_network* network,
  const stai_run_mode mode)
{
   STAI_UNUSED(mode)
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)

  _STAI_SET_ERROR(net_ctx, (net_ctx->_flags & STAI_FLAG_ACTIVATIONS) != STAI_FLAG_ACTIVATIONS,
        STAI_ERROR_NETWORK_INVALID_ACTIVATIONS_PTR, net_ctx->_return_code)

  _STAI_SET_ERROR(net_ctx, (net_ctx->_flags & STAI_FLAG_INPUTS) != STAI_FLAG_INPUTS,
                  STAI_ERROR_NETWORK_INVALID_IN_PTR, net_ctx->_return_code)
  _STAI_SET_ERROR(net_ctx, (net_ctx->_flags & STAI_FLAG_OUTPUTS) != STAI_FLAG_OUTPUTS,
                  STAI_ERROR_NETWORK_INVALID_OUT_PTR, net_ctx->_return_code)

  _STAI_SET_ERROR(net_ctx, (net_ctx->_flags & STAI_FLAG_WEIGHTS) != STAI_FLAG_WEIGHTS,
                  STAI_ERROR_NETWORK_INVALID_WEIGHTS_PTR, net_ctx->_return_code)


  /* LITE_KERNEL_SECTION BEGIN conversion_0 */
  {
      const ai_u8* conversion_0_t_in_0_ptr_const_u8 = (ai_u8*)(net_ctx->_inputs[0] + 0);
    ai_i8* conversion_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 192);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(0, 1, {(stai_ptr) conversion_0_t_in_0_ptr_const_u8});
    
  forward_lite_node_convert_integer_iu8os8(conversion_0_t_in_0_ptr_const_u8, conversion_0_t_out_0_ptr_s8, conversion_0_t_in_0_shape_h_w_ch_d_prod_const_u32, 1.0f, conversion_0_t_in_0_fmt_zero_const_u8, conversion_0_t_out_0_fmt_zero_const_s8);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(0, 1, {(stai_ptr) conversion_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conversion_0 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_1 */
  {
      const ai_i8* conv2d_1_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 192);
    const ai_i8* conv2d_1_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 0);
    const ai_i32* conv2d_1_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 216);
    ai_i8* conv2d_1_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 49348);
    ai_i16* conv2d_1_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 97848);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(1, 1, {(stai_ptr) conv2d_1_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_rgb_sssa8_ch(conv2d_1_t_in_0_ptr_const_s8, conv2d_1_t_in_0_shape_w_const_u16, conv2d_1_t_weight_0_ptr_const_s8, conv2d_1_t_out_0_shape_ch_const_u16, conv2d_1_t_weight_0_shape_w_const_u16, conv2d_1_l_pad_W_0_const_s32, conv2d_1_l_stride_0_const_u16, conv2d_1_t_weight_1_ptr_const_s32, conv2d_1_t_in_0_fmt_zero_const_s8, conv2d_1_t_out_0_fmt_zero_const_s8, conv2d_1_t_in_0_fmt_scale_const_f32, conv2d_1_t_out_0_fmt_scale_const_f32, conv2d_1_t_weight_0_fmt_scale_const_f32, conv2d_1_l_out_ch_format_const_layer_format_type, conv2d_1_t_out_0_ptr_s8, conv2d_1_t_out_0_shape_w_const_u16, 652, conv2d_1_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(1, 1, {(stai_ptr) conv2d_1_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_1 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_2_pad_before */
  {
    
  forward_lite_pad_conv2d_2_pad_before(net_ctx);
  }
  /* LITE_KERNEL_SECTION END conv2d_2_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_2 */
  {
      const ai_i8* conv2d_2_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 49348);
    const ai_i8* conv2d_2_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 248);
    const ai_i32* conv2d_2_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 320);
    ai_i8* conv2d_2_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 192);
    ai_i16* conv2d_2_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 84196);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(2, 1, {(stai_ptr) conv2d_2_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_ch1st_sssa8_ch(conv2d_2_t_in_0_ptr_const_s8, conv2d_2_t_in_0_shape_w_const_u16, conv2d_2_t_in_0_shape_h_const_u16, conv2d_2_t_in_0_shape_ch_const_u16, conv2d_2_t_weight_0_ptr_const_s8, conv2d_2_l_stride_1_const_u16, conv2d_2_l_stride_0_const_u16, conv2d_2_t_weight_1_ptr_const_s32, conv2d_2_t_in_0_fmt_zero_const_s8, conv2d_2_t_out_0_fmt_zero_const_s8, conv2d_2_t_in_0_fmt_scale_const_f32, conv2d_2_t_out_0_fmt_scale_const_f32, conv2d_2_t_weight_0_fmt_scale_const_f32, conv2d_2_t_out_0_ptr_s8, conv2d_2_t_out_0_shape_w_const_u16, conv2d_2_t_out_0_shape_h_const_u16, 0, 272, conv2d_2_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(2, 1, {(stai_ptr) conv2d_2_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_2 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_3 */
  {
      const ai_i8* conv2d_3_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 192);
    const ai_i8* conv2d_3_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 352);
    const ai_i32* conv2d_3_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 480);
    ai_i8* conv2d_3_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 32960);
    ai_i16* conv2d_3_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 0);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(3, 1, {(stai_ptr) conv2d_3_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_3_t_in_0_ptr_const_s8, conv2d_3_t_in_0_shape_w_const_u16, conv2d_3_t_in_0_shape_h_const_u16, conv2d_3_l_stride_1_const_u16, conv2d_3_l_stride_0_const_u16, conv2d_3_t_in_0_shape_ch_const_u16, conv2d_3_t_weight_0_ptr_const_s8, conv2d_3_t_out_0_shape_ch_const_u16, conv2d_3_t_weight_1_ptr_const_s32, conv2d_3_t_in_0_fmt_zero_const_s8, conv2d_3_t_out_0_fmt_zero_const_s8, conv2d_3_t_in_0_fmt_scale_const_f32, conv2d_3_t_out_0_fmt_scale_const_f32, conv2d_3_t_weight_0_fmt_scale_const_f32, conv2d_3_l_out_ch_format_const_layer_format_type, conv2d_3_t_out_0_ptr_s8, 1, 192, conv2d_3_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(3, 1, {(stai_ptr) conv2d_3_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_3 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_4_pad_before */
  {
    
  forward_lite_pad_conv2d_4_pad_before(net_ctx);
  }
  /* LITE_KERNEL_SECTION END conv2d_4_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_4 */
  {
      const ai_i8* conv2d_4_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 32960);
    const ai_i8* conv2d_4_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 544);
    const ai_i32* conv2d_4_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 688);
    ai_i8* conv2d_4_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 544);
    ai_i16* conv2d_4_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 0);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(4, 1, {(stai_ptr) conv2d_4_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_ch1st_sssa8_ch(conv2d_4_t_in_0_ptr_const_s8, conv2d_4_t_in_0_shape_w_const_u16, conv2d_4_t_in_0_shape_h_const_u16, conv2d_4_t_in_0_shape_ch_const_u16, conv2d_4_t_weight_0_ptr_const_s8, conv2d_4_l_stride_1_const_u16, conv2d_4_l_stride_0_const_u16, conv2d_4_t_weight_1_ptr_const_s32, conv2d_4_t_in_0_fmt_zero_const_s8, conv2d_4_t_out_0_fmt_zero_const_s8, conv2d_4_t_in_0_fmt_scale_const_f32, conv2d_4_t_out_0_fmt_scale_const_f32, conv2d_4_t_weight_0_fmt_scale_const_f32, conv2d_4_t_out_0_ptr_s8, conv2d_4_t_out_0_shape_w_const_u16, conv2d_4_t_out_0_shape_h_const_u16, 0, 544, conv2d_4_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(4, 1, {(stai_ptr) conv2d_4_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_4 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_5 */
  {
      const ai_i8* conv2d_5_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 544);
    const ai_i8* conv2d_5_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 752);
    const ai_i32* conv2d_5_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 1264);
    ai_i8* conv2d_5_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 16928);
    ai_i16* conv2d_5_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 0);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(5, 1, {(stai_ptr) conv2d_5_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_5_t_in_0_ptr_const_s8, conv2d_5_t_in_0_shape_w_const_u16, conv2d_5_t_in_0_shape_h_const_u16, conv2d_5_l_stride_1_const_u16, conv2d_5_l_stride_0_const_u16, conv2d_5_t_in_0_shape_ch_const_u16, conv2d_5_t_weight_0_ptr_const_s8, conv2d_5_t_out_0_shape_ch_const_u16, conv2d_5_t_weight_1_ptr_const_s32, conv2d_5_t_in_0_fmt_zero_const_s8, conv2d_5_t_out_0_fmt_zero_const_s8, conv2d_5_t_in_0_fmt_scale_const_f32, conv2d_5_t_out_0_fmt_scale_const_f32, conv2d_5_t_weight_0_fmt_scale_const_f32, conv2d_5_l_out_ch_format_const_layer_format_type, conv2d_5_t_out_0_ptr_s8, 1, 384, conv2d_5_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(5, 1, {(stai_ptr) conv2d_5_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_5 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_6_pad_before */
  {
    
  forward_lite_pad_conv2d_6_pad_before(net_ctx);
  }
  /* LITE_KERNEL_SECTION END conv2d_6_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_6 */
  {
      const ai_i8* conv2d_6_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 16928);
    const ai_i8* conv2d_6_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 1392);
    const ai_i32* conv2d_6_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 1680);
    ai_i8* conv2d_6_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 53920);
    ai_i16* conv2d_6_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 0);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(6, 1, {(stai_ptr) conv2d_6_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_ch1st_sssa8_ch(conv2d_6_t_in_0_ptr_const_s8, conv2d_6_t_in_0_shape_w_const_u16, conv2d_6_t_in_0_shape_h_const_u16, conv2d_6_t_in_0_shape_ch_const_u16, conv2d_6_t_weight_0_ptr_const_s8, conv2d_6_l_stride_1_const_u16, conv2d_6_l_stride_0_const_u16, conv2d_6_t_weight_1_ptr_const_s32, conv2d_6_t_in_0_fmt_zero_const_s8, conv2d_6_t_out_0_fmt_zero_const_s8, conv2d_6_t_in_0_fmt_scale_const_f32, conv2d_6_t_out_0_fmt_scale_const_f32, conv2d_6_t_weight_0_fmt_scale_const_f32, conv2d_6_t_out_0_ptr_s8, conv2d_6_t_out_0_shape_w_const_u16, conv2d_6_t_out_0_shape_h_const_u16, 0, 1088, conv2d_6_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(6, 1, {(stai_ptr) conv2d_6_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_6 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_7 */
  {
      const ai_i8* conv2d_7_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 53920);
    const ai_i8* conv2d_7_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 1808);
    const ai_i32* conv2d_7_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 2832);
    ai_i8* conv2d_7_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 448);
    ai_i16* conv2d_7_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 0);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(7, 1, {(stai_ptr) conv2d_7_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_7_t_in_0_ptr_const_s8, conv2d_7_t_in_0_shape_w_const_u16, conv2d_7_t_in_0_shape_h_const_u16, conv2d_7_l_stride_1_const_u16, conv2d_7_l_stride_0_const_u16, conv2d_7_t_in_0_shape_ch_const_u16, conv2d_7_t_weight_0_ptr_const_s8, conv2d_7_t_out_0_shape_ch_const_u16, conv2d_7_t_weight_1_ptr_const_s32, conv2d_7_t_in_0_fmt_zero_const_s8, conv2d_7_t_out_0_fmt_zero_const_s8, conv2d_7_t_in_0_fmt_scale_const_f32, conv2d_7_t_out_0_fmt_scale_const_f32, conv2d_7_t_weight_0_fmt_scale_const_f32, conv2d_7_l_out_ch_format_const_layer_format_type, conv2d_7_t_out_0_ptr_s8, 1, 448, conv2d_7_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(7, 1, {(stai_ptr) conv2d_7_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_7 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_8_pad_before */
  {
    
  forward_lite_pad_conv2d_8_pad_before(net_ctx);
  }
  /* LITE_KERNEL_SECTION END conv2d_8_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_8 */
  {
      const ai_i8* conv2d_8_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 448);
    const ai_i8* conv2d_8_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 2960);
    const ai_i32* conv2d_8_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 3248);
    ai_i8* conv2d_8_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 38528);
    ai_i16* conv2d_8_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 37440);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(8, 1, {(stai_ptr) conv2d_8_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_ch1st_sssa8_ch(conv2d_8_t_in_0_ptr_const_s8, conv2d_8_t_in_0_shape_w_const_u16, conv2d_8_t_in_0_shape_h_const_u16, conv2d_8_t_in_0_shape_ch_const_u16, conv2d_8_t_weight_0_ptr_const_s8, conv2d_8_l_stride_1_const_u16, conv2d_8_l_stride_0_const_u16, conv2d_8_t_weight_1_ptr_const_s32, conv2d_8_t_in_0_fmt_zero_const_s8, conv2d_8_t_out_0_fmt_zero_const_s8, conv2d_8_t_in_0_fmt_scale_const_f32, conv2d_8_t_out_0_fmt_scale_const_f32, conv2d_8_t_weight_0_fmt_scale_const_f32, conv2d_8_t_out_0_ptr_s8, conv2d_8_t_out_0_shape_w_const_u16, conv2d_8_t_out_0_shape_h_const_u16, 0, 1088, conv2d_8_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(8, 1, {(stai_ptr) conv2d_8_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_8 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_9 */
  {
      const ai_i8* conv2d_9_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 38528);
    const ai_i8* conv2d_9_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 3376);
    const ai_i32* conv2d_9_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 5424);
    ai_i8* conv2d_9_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 768);
    ai_i16* conv2d_9_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 0);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(9, 1, {(stai_ptr) conv2d_9_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_9_t_in_0_ptr_const_s8, conv2d_9_t_in_0_shape_w_const_u16, conv2d_9_t_in_0_shape_h_const_u16, conv2d_9_l_stride_1_const_u16, conv2d_9_l_stride_0_const_u16, conv2d_9_t_in_0_shape_ch_const_u16, conv2d_9_t_weight_0_ptr_const_s8, conv2d_9_t_out_0_shape_ch_const_u16, conv2d_9_t_weight_1_ptr_const_s32, conv2d_9_t_in_0_fmt_zero_const_s8, conv2d_9_t_out_0_fmt_zero_const_s8, conv2d_9_t_in_0_fmt_scale_const_f32, conv2d_9_t_out_0_fmt_scale_const_f32, conv2d_9_t_weight_0_fmt_scale_const_f32, conv2d_9_l_out_ch_format_const_layer_format_type, conv2d_9_t_out_0_ptr_s8, 1, 768, conv2d_9_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(9, 1, {(stai_ptr) conv2d_9_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_9 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_10_pad_before */
  {
    
  forward_lite_pad_conv2d_10_pad_before(net_ctx);
  }
  /* LITE_KERNEL_SECTION END conv2d_10_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_10 */
  {
      const ai_i8* conv2d_10_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 768);
    const ai_i8* conv2d_10_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 5680);
    const ai_i32* conv2d_10_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 6256);
    ai_i8* conv2d_10_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 23680);
    ai_i16* conv2d_10_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 21504);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(10, 1, {(stai_ptr) conv2d_10_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_ch1st_sssa8_ch(conv2d_10_t_in_0_ptr_const_s8, conv2d_10_t_in_0_shape_w_const_u16, conv2d_10_t_in_0_shape_h_const_u16, conv2d_10_t_in_0_shape_ch_const_u16, conv2d_10_t_weight_0_ptr_const_s8, conv2d_10_l_stride_1_const_u16, conv2d_10_l_stride_0_const_u16, conv2d_10_t_weight_1_ptr_const_s32, conv2d_10_t_in_0_fmt_zero_const_s8, conv2d_10_t_out_0_fmt_zero_const_s8, conv2d_10_t_in_0_fmt_scale_const_f32, conv2d_10_t_out_0_fmt_scale_const_f32, conv2d_10_t_weight_0_fmt_scale_const_f32, conv2d_10_t_out_0_ptr_s8, conv2d_10_t_out_0_shape_w_const_u16, conv2d_10_t_out_0_shape_h_const_u16, 0, 2176, conv2d_10_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(10, 1, {(stai_ptr) conv2d_10_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_10 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_11 */
  {
      const ai_i8* conv2d_11_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 23680);
    const ai_i8* conv2d_11_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 6512);
    const ai_i32* conv2d_11_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 10608);
    ai_i8* conv2d_11_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 896);
    ai_i16* conv2d_11_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 0);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(11, 1, {(stai_ptr) conv2d_11_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_11_t_in_0_ptr_const_s8, conv2d_11_t_in_0_shape_w_const_u16, conv2d_11_t_in_0_shape_h_const_u16, conv2d_11_l_stride_1_const_u16, conv2d_11_l_stride_0_const_u16, conv2d_11_t_in_0_shape_ch_const_u16, conv2d_11_t_weight_0_ptr_const_s8, conv2d_11_t_out_0_shape_ch_const_u16, conv2d_11_t_weight_1_ptr_const_s32, conv2d_11_t_in_0_fmt_zero_const_s8, conv2d_11_t_out_0_fmt_zero_const_s8, conv2d_11_t_in_0_fmt_scale_const_f32, conv2d_11_t_out_0_fmt_scale_const_f32, conv2d_11_t_weight_0_fmt_scale_const_f32, conv2d_11_l_out_ch_format_const_layer_format_type, conv2d_11_t_out_0_ptr_s8, 1, 896, conv2d_11_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(11, 1, {(stai_ptr) conv2d_11_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_11 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_12_pad_before */
  {
    
  forward_lite_pad_conv2d_12_pad_before(net_ctx);
  }
  /* LITE_KERNEL_SECTION END conv2d_12_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_12 */
  {
      const ai_i8* conv2d_12_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 896);
    const ai_i8* conv2d_12_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 10864);
    const ai_i32* conv2d_12_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 11440);
    ai_i8* conv2d_12_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 23808);
    ai_i16* conv2d_12_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 21632);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(12, 1, {(stai_ptr) conv2d_12_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_ch1st_sssa8_ch(conv2d_12_t_in_0_ptr_const_s8, conv2d_12_t_in_0_shape_w_const_u16, conv2d_12_t_in_0_shape_h_const_u16, conv2d_12_t_in_0_shape_ch_const_u16, conv2d_12_t_weight_0_ptr_const_s8, conv2d_12_l_stride_1_const_u16, conv2d_12_l_stride_0_const_u16, conv2d_12_t_weight_1_ptr_const_s32, conv2d_12_t_in_0_fmt_zero_const_s8, conv2d_12_t_out_0_fmt_zero_const_s8, conv2d_12_t_in_0_fmt_scale_const_f32, conv2d_12_t_out_0_fmt_scale_const_f32, conv2d_12_t_weight_0_fmt_scale_const_f32, conv2d_12_t_out_0_ptr_s8, conv2d_12_t_out_0_shape_w_const_u16, conv2d_12_t_out_0_shape_h_const_u16, 0, 2176, conv2d_12_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(12, 1, {(stai_ptr) conv2d_12_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_12 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_13 */
  {
      const ai_i8* conv2d_13_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 23808);
    const ai_i8* conv2d_13_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 11696);
    const ai_i32* conv2d_13_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 19888);
    ai_i8* conv2d_13_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1536);
    ai_i16* conv2d_13_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 0);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(13, 1, {(stai_ptr) conv2d_13_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_13_t_in_0_ptr_const_s8, conv2d_13_t_in_0_shape_w_const_u16, conv2d_13_t_in_0_shape_h_const_u16, conv2d_13_l_stride_1_const_u16, conv2d_13_l_stride_0_const_u16, conv2d_13_t_in_0_shape_ch_const_u16, conv2d_13_t_weight_0_ptr_const_s8, conv2d_13_t_out_0_shape_ch_const_u16, conv2d_13_t_weight_1_ptr_const_s32, conv2d_13_t_in_0_fmt_zero_const_s8, conv2d_13_t_out_0_fmt_zero_const_s8, conv2d_13_t_in_0_fmt_scale_const_f32, conv2d_13_t_out_0_fmt_scale_const_f32, conv2d_13_t_weight_0_fmt_scale_const_f32, conv2d_13_l_out_ch_format_const_layer_format_type, conv2d_13_t_out_0_ptr_s8, 1, 1536, conv2d_13_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(13, 1, {(stai_ptr) conv2d_13_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_13 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_14_pad_before */
  {
    
  forward_lite_pad_conv2d_14_pad_before(net_ctx);
  }
  /* LITE_KERNEL_SECTION END conv2d_14_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_14 */
  {
      const ai_i8* conv2d_14_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1536);
    const ai_i8* conv2d_14_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 20400);
    const ai_i32* conv2d_14_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 21552);
    ai_i8* conv2d_14_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 18688);
    ai_i16* conv2d_14_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 14336);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(14, 1, {(stai_ptr) conv2d_14_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_ch1st_sssa8_ch(conv2d_14_t_in_0_ptr_const_s8, conv2d_14_t_in_0_shape_w_const_u16, conv2d_14_t_in_0_shape_h_const_u16, conv2d_14_t_in_0_shape_ch_const_u16, conv2d_14_t_weight_0_ptr_const_s8, conv2d_14_l_stride_1_const_u16, conv2d_14_l_stride_0_const_u16, conv2d_14_t_weight_1_ptr_const_s32, conv2d_14_t_in_0_fmt_zero_const_s8, conv2d_14_t_out_0_fmt_zero_const_s8, conv2d_14_t_in_0_fmt_scale_const_f32, conv2d_14_t_out_0_fmt_scale_const_f32, conv2d_14_t_weight_0_fmt_scale_const_f32, conv2d_14_t_out_0_ptr_s8, conv2d_14_t_out_0_shape_w_const_u16, conv2d_14_t_out_0_shape_h_const_u16, 0, 4352, conv2d_14_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(14, 1, {(stai_ptr) conv2d_14_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_14 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_15 */
  {
      const ai_i8* conv2d_15_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 18688);
    const ai_i8* conv2d_15_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 22064);
    const ai_i32* conv2d_15_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 38448);
    ai_i8* conv2d_15_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1792);
    ai_i16* conv2d_15_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 0);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(15, 1, {(stai_ptr) conv2d_15_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_15_t_in_0_ptr_const_s8, conv2d_15_t_in_0_shape_w_const_u16, conv2d_15_t_in_0_shape_h_const_u16, conv2d_15_l_stride_1_const_u16, conv2d_15_l_stride_0_const_u16, conv2d_15_t_in_0_shape_ch_const_u16, conv2d_15_t_weight_0_ptr_const_s8, conv2d_15_t_out_0_shape_ch_const_u16, conv2d_15_t_weight_1_ptr_const_s32, conv2d_15_t_in_0_fmt_zero_const_s8, conv2d_15_t_out_0_fmt_zero_const_s8, conv2d_15_t_in_0_fmt_scale_const_f32, conv2d_15_t_out_0_fmt_scale_const_f32, conv2d_15_t_weight_0_fmt_scale_const_f32, conv2d_15_l_out_ch_format_const_layer_format_type, conv2d_15_t_out_0_ptr_s8, 1, 1792, conv2d_15_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(15, 1, {(stai_ptr) conv2d_15_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_15 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_16_pad_before */
  {
    
  forward_lite_pad_conv2d_16_pad_before(net_ctx);
  }
  /* LITE_KERNEL_SECTION END conv2d_16_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_16 */
  {
      const ai_i8* conv2d_16_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1792);
    const ai_i8* conv2d_16_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 38960);
    const ai_i32* conv2d_16_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 40112);
    ai_i8* conv2d_16_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 18944);
    ai_i16* conv2d_16_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 14592);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(16, 1, {(stai_ptr) conv2d_16_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_ch1st_sssa8_ch(conv2d_16_t_in_0_ptr_const_s8, conv2d_16_t_in_0_shape_w_const_u16, conv2d_16_t_in_0_shape_h_const_u16, conv2d_16_t_in_0_shape_ch_const_u16, conv2d_16_t_weight_0_ptr_const_s8, conv2d_16_l_stride_1_const_u16, conv2d_16_l_stride_0_const_u16, conv2d_16_t_weight_1_ptr_const_s32, conv2d_16_t_in_0_fmt_zero_const_s8, conv2d_16_t_out_0_fmt_zero_const_s8, conv2d_16_t_in_0_fmt_scale_const_f32, conv2d_16_t_out_0_fmt_scale_const_f32, conv2d_16_t_weight_0_fmt_scale_const_f32, conv2d_16_t_out_0_ptr_s8, conv2d_16_t_out_0_shape_w_const_u16, conv2d_16_t_out_0_shape_h_const_u16, 0, 4352, conv2d_16_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(16, 1, {(stai_ptr) conv2d_16_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_16 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_17 */
  {
      const ai_i8* conv2d_17_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 18944);
    const ai_i8* conv2d_17_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 40624);
    const ai_i32* conv2d_17_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 57008);
    ai_i8* conv2d_17_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1792);
    ai_i16* conv2d_17_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 0);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(17, 1, {(stai_ptr) conv2d_17_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_17_t_in_0_ptr_const_s8, conv2d_17_t_in_0_shape_w_const_u16, conv2d_17_t_in_0_shape_h_const_u16, conv2d_17_l_stride_1_const_u16, conv2d_17_l_stride_0_const_u16, conv2d_17_t_in_0_shape_ch_const_u16, conv2d_17_t_weight_0_ptr_const_s8, conv2d_17_t_out_0_shape_ch_const_u16, conv2d_17_t_weight_1_ptr_const_s32, conv2d_17_t_in_0_fmt_zero_const_s8, conv2d_17_t_out_0_fmt_zero_const_s8, conv2d_17_t_in_0_fmt_scale_const_f32, conv2d_17_t_out_0_fmt_scale_const_f32, conv2d_17_t_weight_0_fmt_scale_const_f32, conv2d_17_l_out_ch_format_const_layer_format_type, conv2d_17_t_out_0_ptr_s8, 1, 1792, conv2d_17_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(17, 1, {(stai_ptr) conv2d_17_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_17 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_18_pad_before */
  {
    
  forward_lite_pad_conv2d_18_pad_before(net_ctx);
  }
  /* LITE_KERNEL_SECTION END conv2d_18_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_18 */
  {
      const ai_i8* conv2d_18_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1792);
    const ai_i8* conv2d_18_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 57520);
    const ai_i32* conv2d_18_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 58672);
    ai_i8* conv2d_18_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 18944);
    ai_i16* conv2d_18_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 14592);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(18, 1, {(stai_ptr) conv2d_18_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_ch1st_sssa8_ch(conv2d_18_t_in_0_ptr_const_s8, conv2d_18_t_in_0_shape_w_const_u16, conv2d_18_t_in_0_shape_h_const_u16, conv2d_18_t_in_0_shape_ch_const_u16, conv2d_18_t_weight_0_ptr_const_s8, conv2d_18_l_stride_1_const_u16, conv2d_18_l_stride_0_const_u16, conv2d_18_t_weight_1_ptr_const_s32, conv2d_18_t_in_0_fmt_zero_const_s8, conv2d_18_t_out_0_fmt_zero_const_s8, conv2d_18_t_in_0_fmt_scale_const_f32, conv2d_18_t_out_0_fmt_scale_const_f32, conv2d_18_t_weight_0_fmt_scale_const_f32, conv2d_18_t_out_0_ptr_s8, conv2d_18_t_out_0_shape_w_const_u16, conv2d_18_t_out_0_shape_h_const_u16, 0, 4352, conv2d_18_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(18, 1, {(stai_ptr) conv2d_18_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_18 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_19 */
  {
      const ai_i8* conv2d_19_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 18944);
    const ai_i8* conv2d_19_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 59184);
    const ai_i32* conv2d_19_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 75568);
    ai_i8* conv2d_19_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1792);
    ai_i16* conv2d_19_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 0);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(19, 1, {(stai_ptr) conv2d_19_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_19_t_in_0_ptr_const_s8, conv2d_19_t_in_0_shape_w_const_u16, conv2d_19_t_in_0_shape_h_const_u16, conv2d_19_l_stride_1_const_u16, conv2d_19_l_stride_0_const_u16, conv2d_19_t_in_0_shape_ch_const_u16, conv2d_19_t_weight_0_ptr_const_s8, conv2d_19_t_out_0_shape_ch_const_u16, conv2d_19_t_weight_1_ptr_const_s32, conv2d_19_t_in_0_fmt_zero_const_s8, conv2d_19_t_out_0_fmt_zero_const_s8, conv2d_19_t_in_0_fmt_scale_const_f32, conv2d_19_t_out_0_fmt_scale_const_f32, conv2d_19_t_weight_0_fmt_scale_const_f32, conv2d_19_l_out_ch_format_const_layer_format_type, conv2d_19_t_out_0_ptr_s8, 1, 1792, conv2d_19_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(19, 1, {(stai_ptr) conv2d_19_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_19 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_20_pad_before */
  {
    
  forward_lite_pad_conv2d_20_pad_before(net_ctx);
  }
  /* LITE_KERNEL_SECTION END conv2d_20_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_20 */
  {
      const ai_i8* conv2d_20_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1792);
    const ai_i8* conv2d_20_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 76080);
    const ai_i32* conv2d_20_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 77232);
    ai_i8* conv2d_20_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 18944);
    ai_i16* conv2d_20_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 14592);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(20, 1, {(stai_ptr) conv2d_20_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_ch1st_sssa8_ch(conv2d_20_t_in_0_ptr_const_s8, conv2d_20_t_in_0_shape_w_const_u16, conv2d_20_t_in_0_shape_h_const_u16, conv2d_20_t_in_0_shape_ch_const_u16, conv2d_20_t_weight_0_ptr_const_s8, conv2d_20_l_stride_1_const_u16, conv2d_20_l_stride_0_const_u16, conv2d_20_t_weight_1_ptr_const_s32, conv2d_20_t_in_0_fmt_zero_const_s8, conv2d_20_t_out_0_fmt_zero_const_s8, conv2d_20_t_in_0_fmt_scale_const_f32, conv2d_20_t_out_0_fmt_scale_const_f32, conv2d_20_t_weight_0_fmt_scale_const_f32, conv2d_20_t_out_0_ptr_s8, conv2d_20_t_out_0_shape_w_const_u16, conv2d_20_t_out_0_shape_h_const_u16, 0, 4352, conv2d_20_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(20, 1, {(stai_ptr) conv2d_20_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_20 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_21 */
  {
      const ai_i8* conv2d_21_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 18944);
    const ai_i8* conv2d_21_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 77744);
    const ai_i32* conv2d_21_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 94128);
    ai_i8* conv2d_21_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1792);
    ai_i16* conv2d_21_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 0);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(21, 1, {(stai_ptr) conv2d_21_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_21_t_in_0_ptr_const_s8, conv2d_21_t_in_0_shape_w_const_u16, conv2d_21_t_in_0_shape_h_const_u16, conv2d_21_l_stride_1_const_u16, conv2d_21_l_stride_0_const_u16, conv2d_21_t_in_0_shape_ch_const_u16, conv2d_21_t_weight_0_ptr_const_s8, conv2d_21_t_out_0_shape_ch_const_u16, conv2d_21_t_weight_1_ptr_const_s32, conv2d_21_t_in_0_fmt_zero_const_s8, conv2d_21_t_out_0_fmt_zero_const_s8, conv2d_21_t_in_0_fmt_scale_const_f32, conv2d_21_t_out_0_fmt_scale_const_f32, conv2d_21_t_weight_0_fmt_scale_const_f32, conv2d_21_l_out_ch_format_const_layer_format_type, conv2d_21_t_out_0_ptr_s8, 1, 1792, conv2d_21_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(21, 1, {(stai_ptr) conv2d_21_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_21 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_22_pad_before */
  {
    
  forward_lite_pad_conv2d_22_pad_before(net_ctx);
  }
  /* LITE_KERNEL_SECTION END conv2d_22_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_22 */
  {
      const ai_i8* conv2d_22_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1792);
    const ai_i8* conv2d_22_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 94640);
    const ai_i32* conv2d_22_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 95792);
    ai_i8* conv2d_22_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 18944);
    ai_i16* conv2d_22_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 14592);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(22, 1, {(stai_ptr) conv2d_22_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_ch1st_sssa8_ch(conv2d_22_t_in_0_ptr_const_s8, conv2d_22_t_in_0_shape_w_const_u16, conv2d_22_t_in_0_shape_h_const_u16, conv2d_22_t_in_0_shape_ch_const_u16, conv2d_22_t_weight_0_ptr_const_s8, conv2d_22_l_stride_1_const_u16, conv2d_22_l_stride_0_const_u16, conv2d_22_t_weight_1_ptr_const_s32, conv2d_22_t_in_0_fmt_zero_const_s8, conv2d_22_t_out_0_fmt_zero_const_s8, conv2d_22_t_in_0_fmt_scale_const_f32, conv2d_22_t_out_0_fmt_scale_const_f32, conv2d_22_t_weight_0_fmt_scale_const_f32, conv2d_22_t_out_0_ptr_s8, conv2d_22_t_out_0_shape_w_const_u16, conv2d_22_t_out_0_shape_h_const_u16, 0, 4352, conv2d_22_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(22, 1, {(stai_ptr) conv2d_22_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_22 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_23 */
  {
      const ai_i8* conv2d_23_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 18944);
    const ai_i8* conv2d_23_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 96304);
    const ai_i32* conv2d_23_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 112688);
    ai_i8* conv2d_23_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1792);
    ai_i16* conv2d_23_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 0);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(23, 1, {(stai_ptr) conv2d_23_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_23_t_in_0_ptr_const_s8, conv2d_23_t_in_0_shape_w_const_u16, conv2d_23_t_in_0_shape_h_const_u16, conv2d_23_l_stride_1_const_u16, conv2d_23_l_stride_0_const_u16, conv2d_23_t_in_0_shape_ch_const_u16, conv2d_23_t_weight_0_ptr_const_s8, conv2d_23_t_out_0_shape_ch_const_u16, conv2d_23_t_weight_1_ptr_const_s32, conv2d_23_t_in_0_fmt_zero_const_s8, conv2d_23_t_out_0_fmt_zero_const_s8, conv2d_23_t_in_0_fmt_scale_const_f32, conv2d_23_t_out_0_fmt_scale_const_f32, conv2d_23_t_weight_0_fmt_scale_const_f32, conv2d_23_l_out_ch_format_const_layer_format_type, conv2d_23_t_out_0_ptr_s8, 1, 1792, conv2d_23_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(23, 1, {(stai_ptr) conv2d_23_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_23 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_24_pad_before */
  {
    
  forward_lite_pad_conv2d_24_pad_before(net_ctx);
  }
  /* LITE_KERNEL_SECTION END conv2d_24_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_24 */
  {
      const ai_i8* conv2d_24_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1792);
    const ai_i8* conv2d_24_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 113200);
    const ai_i32* conv2d_24_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 114352);
    ai_i8* conv2d_24_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 18944);
    ai_i16* conv2d_24_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 14592);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(24, 1, {(stai_ptr) conv2d_24_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_ch1st_sssa8_ch(conv2d_24_t_in_0_ptr_const_s8, conv2d_24_t_in_0_shape_w_const_u16, conv2d_24_t_in_0_shape_h_const_u16, conv2d_24_t_in_0_shape_ch_const_u16, conv2d_24_t_weight_0_ptr_const_s8, conv2d_24_l_stride_1_const_u16, conv2d_24_l_stride_0_const_u16, conv2d_24_t_weight_1_ptr_const_s32, conv2d_24_t_in_0_fmt_zero_const_s8, conv2d_24_t_out_0_fmt_zero_const_s8, conv2d_24_t_in_0_fmt_scale_const_f32, conv2d_24_t_out_0_fmt_scale_const_f32, conv2d_24_t_weight_0_fmt_scale_const_f32, conv2d_24_t_out_0_ptr_s8, conv2d_24_t_out_0_shape_w_const_u16, conv2d_24_t_out_0_shape_h_const_u16, 0, 4352, conv2d_24_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(24, 1, {(stai_ptr) conv2d_24_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_24 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_25 */
  {
      const ai_i8* conv2d_25_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 18944);
    const ai_i8* conv2d_25_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 114864);
    const ai_i32* conv2d_25_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 147632);
    ai_i8* conv2d_25_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 3072);
    ai_i16* conv2d_25_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 0);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(25, 1, {(stai_ptr) conv2d_25_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_25_t_in_0_ptr_const_s8, conv2d_25_t_in_0_shape_w_const_u16, conv2d_25_t_in_0_shape_h_const_u16, conv2d_25_l_stride_1_const_u16, conv2d_25_l_stride_0_const_u16, conv2d_25_t_in_0_shape_ch_const_u16, conv2d_25_t_weight_0_ptr_const_s8, conv2d_25_t_out_0_shape_ch_const_u16, conv2d_25_t_weight_1_ptr_const_s32, conv2d_25_t_in_0_fmt_zero_const_s8, conv2d_25_t_out_0_fmt_zero_const_s8, conv2d_25_t_in_0_fmt_scale_const_f32, conv2d_25_t_out_0_fmt_scale_const_f32, conv2d_25_t_weight_0_fmt_scale_const_f32, conv2d_25_l_out_ch_format_const_layer_format_type, conv2d_25_t_out_0_ptr_s8, 1, 3072, conv2d_25_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(25, 1, {(stai_ptr) conv2d_25_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_25 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_26_pad_before */
  {
    
  forward_lite_pad_conv2d_26_pad_before(net_ctx);
  }
  /* LITE_KERNEL_SECTION END conv2d_26_pad_before */
  /* LITE_KERNEL_SECTION BEGIN conv2d_26 */
  {
      const ai_i8* conv2d_26_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 3072);
    const ai_i8* conv2d_26_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 148656);
    const ai_i32* conv2d_26_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 150960);
    ai_i8* conv2d_26_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 20992);
    ai_i16* conv2d_26_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 12288);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(26, 1, {(stai_ptr) conv2d_26_t_in_0_ptr_const_s8});
    
  forward_lite_dw_3x3_ch1st_sssa8_ch(conv2d_26_t_in_0_ptr_const_s8, conv2d_26_t_in_0_shape_w_const_u16, conv2d_26_t_in_0_shape_h_const_u16, conv2d_26_t_in_0_shape_ch_const_u16, conv2d_26_t_weight_0_ptr_const_s8, conv2d_26_l_stride_1_const_u16, conv2d_26_l_stride_0_const_u16, conv2d_26_t_weight_1_ptr_const_s32, conv2d_26_t_in_0_fmt_zero_const_s8, conv2d_26_t_out_0_fmt_zero_const_s8, conv2d_26_t_in_0_fmt_scale_const_f32, conv2d_26_t_out_0_fmt_scale_const_f32, conv2d_26_t_weight_0_fmt_scale_const_f32, conv2d_26_t_out_0_ptr_s8, conv2d_26_t_out_0_shape_w_const_u16, conv2d_26_t_out_0_shape_h_const_u16, 0, 8704, conv2d_26_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(26, 1, {(stai_ptr) conv2d_26_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_26 */
  /* LITE_KERNEL_SECTION BEGIN conv2d_27 */
  {
      const ai_i8* conv2d_27_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 20992);
    const ai_i8* conv2d_27_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 151984);
    const ai_i32* conv2d_27_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 217520);
    ai_i8* conv2d_27_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 3584);
    ai_i16* conv2d_27_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 0);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(27, 1, {(stai_ptr) conv2d_27_t_in_0_ptr_const_s8});
    
  forward_lite_pw_sssa8_ch(conv2d_27_t_in_0_ptr_const_s8, conv2d_27_t_in_0_shape_w_const_u16, conv2d_27_t_in_0_shape_h_const_u16, conv2d_27_l_stride_1_const_u16, conv2d_27_l_stride_0_const_u16, conv2d_27_t_in_0_shape_ch_const_u16, conv2d_27_t_weight_0_ptr_const_s8, conv2d_27_t_out_0_shape_ch_const_u16, conv2d_27_t_weight_1_ptr_const_s32, conv2d_27_t_in_0_fmt_zero_const_s8, conv2d_27_t_out_0_fmt_zero_const_s8, conv2d_27_t_in_0_fmt_scale_const_f32, conv2d_27_t_out_0_fmt_scale_const_f32, conv2d_27_t_weight_0_fmt_scale_const_f32, conv2d_27_l_out_ch_format_const_layer_format_type, conv2d_27_t_out_0_ptr_s8, 1, 3584, conv2d_27_t_scratch_0_ptr_s16);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(27, 1, {(stai_ptr) conv2d_27_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END conv2d_27 */
  /* LITE_KERNEL_SECTION BEGIN pool_28 */
  {
    
  forward_lite_ap_integer_INT8_pool_28(net_ctx);
  }
  /* LITE_KERNEL_SECTION END pool_28 */
  /* LITE_KERNEL_SECTION BEGIN gemm_29 */
  {
    
  forward_lite_dense_integer_SSSA_ch_gemm_29(net_ctx);
  }
  /* LITE_KERNEL_SECTION END gemm_29 */
  /* LITE_KERNEL_SECTION BEGIN nl_30 */
  {
      ai_i8* nl_30_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 0);
    const ai_i8* nl_30_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 808);
    ai_i32* nl_30_t_scratch_0_ptr_s32 = (ai_i32*)(net_ctx->_activations[0] + 812);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(30, 1, {(stai_ptr) nl_30_t_in_0_ptr_const_s8});
    
  forward_lite_nl_softmax_is8os8(nl_30_t_out_0_ptr_s8, nl_30_t_in_0_ptr_const_s8, nl_30_t_in_0_shape_ch_prod_const_u32, 1, 4, 1838855296, 23, -248, nl_30_t_scratch_0_ptr_s32);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(30, 1, {(stai_ptr) nl_30_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END nl_30 */
  /* LITE_KERNEL_SECTION BEGIN conversion_31 */
  {
      const ai_i8* conversion_31_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 0);
    ai_u8* conversion_31_t_out_0_ptr_u8 = (ai_u8*)(net_ctx->_outputs[0] + 0);
  
  _STAI_NETWORK_EVENT_NODE_START_CB(31, 1, {(stai_ptr) conversion_31_t_in_0_ptr_const_s8});
    
  forward_lite_node_convert_integer_is8ou8(conversion_31_t_in_0_ptr_const_s8, conversion_31_t_out_0_ptr_u8, conversion_31_t_in_0_shape_h_w_ch_d_prod_const_u32, 1.0f, conversion_31_t_in_0_fmt_zero_const_s8, conversion_31_t_out_0_fmt_zero_const_u8);
    
  _STAI_NETWORK_EVENT_NODE_STOP_CB(31, 1, {(stai_ptr) conversion_31_t_out_0_ptr_u8});
  }
  /* LITE_KERNEL_SECTION END conversion_31 */
  return net_ctx->_return_code;
}

/*****************************************************************************/
/*  Getters APIs Section  */
STAI_API_ENTRY
stai_size stai_network_get_context_size()
{
  return (stai_size)STAI_NETWORK_CONTEXT_SIZE;
}

#if defined(HAVE_NETWORK_INFO)
STAI_API_ENTRY
stai_return_code stai_network_get_info(
  stai_network* network,
  stai_network_info* info)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, info==NULL, STAI_ERROR_NETWORK_INVALID_INFO, net_ctx->_return_code)

  // Copy of network info struct
  *info = g_network_info;

  return STAI_SUCCESS;
}
#endif


STAI_API_ENTRY
stai_return_code stai_network_get_activations(
  stai_network* network, stai_ptr* activations, stai_size* n_activations)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)

  _STAI_SET_ERROR(net_ctx, !n_activations, STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  *n_activations = STAI_NETWORK_ACTIVATIONS_NUM;
for (stai_size idx=0; activations && (idx<STAI_NETWORK_ACTIVATIONS_NUM); idx++) {
    // get address of the activations buffers
    activations[idx] = net_ctx->_activations[idx];
  }return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_get_weights(
  stai_network* network, stai_ptr* weights, stai_size* n_weights)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, !n_weights, STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  *n_weights = STAI_NETWORK_WEIGHTS_NUM;
for (stai_size idx=0; weights && (idx<STAI_NETWORK_WEIGHTS_NUM); idx++) {
    // get address of the weights buffers
    weights[idx] = net_ctx->_weights[idx];
  }return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_get_inputs(
  stai_network* network, stai_ptr* inputs, stai_size* n_inputs)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, !n_inputs, STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  *n_inputs = STAI_NETWORK_IN_NUM;
  for (stai_size idx=0; inputs && (idx<STAI_NETWORK_IN_NUM); idx++) {
    inputs[idx] = net_ctx->_inputs[idx];
  }
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_get_outputs(
  stai_network* network, stai_ptr* outputs, stai_size* n_outputs)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, !n_outputs, STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  *n_outputs = STAI_NETWORK_OUT_NUM;
  for (stai_size idx=0; outputs && (idx<STAI_NETWORK_OUT_NUM); idx++) {
    outputs[idx] = net_ctx->_outputs[idx];
  }
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_get_error(
  stai_network* network)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)

  /* return 1st generated error or STAI_SUCCESS if no errors so far */
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_get_states(
  stai_network* network, stai_ptr* states, stai_size* n_states)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, !n_states, STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  /* get the number of internals states (supporting multi-heap also for internal states) */
  *n_states = STAI_NETWORK_STATES_NUM;

  STAI_UNUSED(states)
return net_ctx->_return_code;
}


/*****************************************************************************/
/*  Setters APIs Section  */

STAI_API_ENTRY
stai_return_code stai_network_set_activations(
  stai_network* network,
  const stai_ptr* activations,
  const stai_size n_activations)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
const uintptr_t _activations_alignment[] = STAI_NETWORK_ACTIVATIONS_ALIGNMENTS;
  STAI_PRINT("  [stai_network_set_activations] network(%p) activations[%d]: %p\n\n", net_ctx, n_activations, activations)
  _STAI_SET_ERROR(net_ctx, !activations,
                  STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  _STAI_SET_ERROR(net_ctx, n_activations!=STAI_NETWORK_ACTIVATIONS_NUM,
                  STAI_ERROR_NETWORK_INVALID_ACTIVATIONS_NUM, net_ctx->_return_code)

  for (stai_size idx=0; activations && idx<STAI_NETWORK_ACTIVATIONS_NUM; idx++) {
    STAI_PRINT("  activation[%d]: %p\n", idx, activations[idx])
    _STAI_SET_ERROR(net_ctx, activations[idx]==NULL,
                    STAI_ERROR_NETWORK_INVALID_ACTIVATIONS_PTR, net_ctx->_return_code)
    _STAI_SET_ERROR(net_ctx, ((uintptr_t)activations[idx]) & (_activations_alignment[idx]-1),
                    STAI_ERROR_INVALID_BUFFER_ALIGNMENT, net_ctx->_return_code)
    net_ctx->_activations[idx] = activations[idx];
  }
  net_ctx->_inputs[0] = activations[0] + 49348;

  net_ctx->_outputs[0] = activations[0] + 4;
_stai_network_check(net_ctx);
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_set_weights(
  stai_network* network,
  const stai_ptr* weights,
  const stai_size n_weights)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
const uintptr_t _weights_alignment[] = STAI_NETWORK_WEIGHTS_ALIGNMENTS;
  _STAI_SET_ERROR(net_ctx, !weights,
                  STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  _STAI_SET_ERROR(net_ctx, n_weights!=STAI_NETWORK_WEIGHTS_NUM,
                  STAI_ERROR_NETWORK_INVALID_WEIGHTS_NUM, net_ctx->_return_code)
  for (stai_size idx=0; weights && idx<STAI_NETWORK_WEIGHTS_NUM; idx++) {
    STAI_PRINT("  weight[%d]: %p\n", idx, weights[idx])
    _STAI_SET_ERROR(net_ctx, weights[idx]==NULL,
                    STAI_ERROR_NETWORK_INVALID_WEIGHTS_PTR, net_ctx->_return_code)
    _STAI_SET_ERROR(net_ctx, ((uintptr_t)weights[idx]) & (_weights_alignment[idx]-1),
                    STAI_ERROR_INVALID_BUFFER_ALIGNMENT, net_ctx->_return_code)
    net_ctx->_weights[idx] = weights[idx];
  }_stai_network_check(net_ctx);
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_set_inputs(
  stai_network* network,
  const stai_ptr* inputs,
  const stai_size n_inputs)
{
  const uintptr_t _inputs_alignment[] = STAI_NETWORK_IN_ALIGNMENTS;
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, !inputs,
                  STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  _STAI_SET_ERROR(net_ctx, n_inputs!=STAI_NETWORK_IN_NUM,
                  STAI_ERROR_NETWORK_INVALID_IN_NUM, net_ctx->_return_code)

  for (stai_size idx=0; inputs && idx<STAI_NETWORK_IN_NUM; idx++) {
    STAI_PRINT("  input[%d]: %p\n", idx, inputs[idx])
    _STAI_SET_ERROR(net_ctx, inputs[idx]==NULL,
                    STAI_ERROR_NETWORK_INVALID_IN_PTR, net_ctx->_return_code)
    _STAI_SET_ERROR(net_ctx, ((uintptr_t)inputs[idx]) & (_inputs_alignment[idx]-1),
                    STAI_ERROR_INVALID_BUFFER_ALIGNMENT, net_ctx->_return_code)
    net_ctx->_inputs[idx] = inputs[idx];
  }

  _stai_network_check(net_ctx);
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_set_outputs(
  stai_network* network,
  const stai_ptr* outputs,
  const stai_size n_outputs)
{
  const uintptr_t _outputs_alignment[] = STAI_NETWORK_OUT_ALIGNMENTS;
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, !outputs,
                  STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  _STAI_SET_ERROR(net_ctx, n_outputs!=STAI_NETWORK_OUT_NUM,
                  STAI_ERROR_NETWORK_INVALID_OUT_NUM, net_ctx->_return_code)

  for (stai_size idx=0; outputs && idx<n_outputs; idx++) {
    STAI_PRINT("  output[%d]: %p\n", idx, outputs[idx])
    _STAI_SET_ERROR(net_ctx, outputs[idx]==NULL,
                    STAI_ERROR_NETWORK_INVALID_OUT_PTR, net_ctx->_return_code)
    _STAI_SET_ERROR(net_ctx, ((uintptr_t)outputs[idx]) & (_outputs_alignment[idx]-1),
                    STAI_ERROR_INVALID_BUFFER_ALIGNMENT, net_ctx->_return_code)
    net_ctx->_outputs[idx] = outputs[idx];
  }

  _stai_network_check(net_ctx);
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_network_set_states(
  stai_network* network,
  const stai_ptr* states,
  const stai_size n_states)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)

  STAI_UNUSED(states)
  STAI_UNUSED(n_states)
_stai_network_check(net_ctx);
  return net_ctx->_return_code;
}

STAI_API_ENTRY
stai_return_code stai_network_set_callback(
  stai_network* network, const stai_event_cb cb, void* cb_cookie)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  STAI_PRINT("  set_callback %p cb %p cookie %p\n", net_ctx, cb, cb_cookie)
  // _STAI_SET_ERROR(net_ctx, cb==NULL, STAI_ERROR_NETWORK_INVALID_CALLBACK, net_ctx->_return_code)
  net_ctx->_callback = cb;
  net_ctx->_callback_cookie = cb_cookie;
  return net_ctx->_return_code;
}

#undef _STAI_SET_ERROR
#undef _STAI_CONTEXT_ALIGNMENT
#undef _STAI_CONTEXT_ACQUIRE
#undef _STAI_NETWORK_EVENT_NODE_START_CB
#undef _STAI_NETWORK_EVENT_NODE_STOP_CB
#undef _STAI_NETWORK_MODEL_SIGNATURE
#undef _STAI_NETWORK_DATETIME
#undef _STAI_NETWORK_COMPILE_DATETIME

