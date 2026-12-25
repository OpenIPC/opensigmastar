#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_SS_RC_INTERNAL_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_SS_RC_INTERNAL_H_

#include "cam_os_wrapper.h"

enum rc_log_type
{
    RC_LOG_INIT     = 1 << 0,
    RC_LOG_RQ_MODEL = 1 << 1,
    RC_LOG_BUF      = 1 << 2,
    RC_LOG_GOP      = 1 << 3,
    RC_LOG_PIC      = 1 << 4,
    RC_LOG_PIC_END  = 1 << 5,
    RC_LOG_MOTION   = 1 << 6,
};

extern unsigned int rc_log_ctrl;

#define RC_LOG(seq_param, type, fmt, ...)                                                     \
    do                                                                                        \
    {                                                                                         \
        rc_log_ctrl = (seq_param)->seq.rc_ctrl.rc_log_ctrl;                                   \
        if (rc_log_ctrl & (type))                                                             \
        {                                                                                     \
            int  rc_log_pos;                                                                  \
            char rc_log_buf[256];                                                             \
            rc_log_pos = CamOsSnprintf(rc_log_buf, sizeof(rc_log_buf), fmt, ##__VA_ARGS__);   \
            if (rc_log_pos >= (int)sizeof(rc_log_buf))                                        \
            {                                                                                 \
                rc_log_buf[254] = '\n';                                                       \
                rc_log_buf[255] = 0;                                                          \
            }                                                                                 \
            CamOsPrintString(rc_log_buf);                                                     \
        }                                                                                     \
    } while (0)

#define RC_LOG_FUNC(seq_param, type, fmt, ...) RC_LOG(seq_param, type, "    %-24s: " fmt, __FUNCTION__, ##__VA_ARGS__)

#endif
