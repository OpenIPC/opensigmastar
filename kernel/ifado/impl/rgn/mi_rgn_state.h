#ifndef _IMPL_RGN_MI_RGN_STATE_H_
#define _IMPL_RGN_MI_RGN_STATE_H_

#include "mi_rgn_local.h"

typedef enum
{
    E_MI_RGN_STATE_HW_MODE = 1,
    E_MI_RGN_STATE_REBUILD = 2,
    E_MI_RGN_STATE_DRAW_WORK = 4,
    E_MI_RGN_STATE_SW_MODE = 8,
    E_MI_RGN_STATE_FREEZE = 16,
    E_MI_RGN_STATE_MASK = 31,
    E_MI_RGN_STATE_HOLD = 32,
} MI_RGN_STATE_ChnPortState_e;

#define MI_RGN_STATE_CHECKOUT(line, state, from, to)                            \
    do                                                                          \
    {                                                                           \
        if (!((state) & ((from) | (to))))                                       \
        {                                                                       \
            DBG_ERR(line, "State checkout Fail %x -> %x\n", state, to);         \
            MI_SYS_Proc_BugOn(line);                                            \
        }                                                                       \
        (state) &= ~E_MI_RGN_STATE_MASK;                                        \
        (state) |= (to);                                                        \
    } while (0)

#define MI_RGN_STATE_HOLD_SOURCE (E_MI_RGN_STATE_HW_MODE | E_MI_RGN_STATE_SW_MODE | E_MI_RGN_STATE_FREEZE)

#define MI_RGN_STATE_HOLD(line, state)                                \
    do                                                                \
    {                                                                 \
        if (!((state) & MI_RGN_STATE_HOLD_SOURCE))                    \
        {                                                             \
            DBG_ERR(line, "State hold mask Fail %x\n", state);        \
            MI_SYS_Proc_BugOn(line);                                  \
        }                                                             \
        (state) |= E_MI_RGN_STATE_HOLD;                               \
    } while (0)

#define MI_RGN_STATE_UNHOLD(line, state)                              \
    do                                                                \
    {                                                                 \
        if (!((state) & MI_RGN_STATE_HOLD_SOURCE))                    \
        {                                                             \
            DBG_ERR(line, "State hold unmask Fail %x\n", state);      \
            MI_SYS_Proc_BugOn(line);                                  \
        }                                                             \
        (state) &= E_MI_RGN_STATE_MASK;                               \
    } while (0)

#define MI_RGN_STATE_TO_REBUILD(line, state) MI_RGN_STATE_CHECKOUT(line, state, MI_RGN_STATE_HOLD_SOURCE, E_MI_RGN_STATE_REBUILD)

#endif
