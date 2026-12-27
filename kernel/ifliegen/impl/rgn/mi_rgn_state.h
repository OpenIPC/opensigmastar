#ifndef _MI_RGN_STATE_H_
#define _MI_RGN_STATE_H_

typedef enum
{
    E_MI_RGN_STATE_HW_MODE = 1,
    E_MI_RGN_STATE_REBUILD = 2,
    E_MI_RGN_STATE_DRAW_WORK = 4,
    E_MI_RGN_STATE_SW_MODE = 8,
    E_MI_RGN_STATE_PENDING = 16,
    E_MI_RGN_STATE_MASK = 31,
} MI_RGN_STATE_ChnPortState_e;

#endif
