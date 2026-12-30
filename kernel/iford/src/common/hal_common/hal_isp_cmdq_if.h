#ifndef _IMPL_COMMON_HAL_COMMON_HAL_ISP_CMDQ_IF_H_
#define _IMPL_COMMON_HAL_COMMON_HAL_ISP_CMDQ_IF_H_


struct IspCmdqIf_t
{
    void (*RegW)(unsigned int, struct IspCmdqIf_t *, unsigned int, short unsigned int);
    void (*RegWM)(unsigned int, struct IspCmdqIf_t *, unsigned int, short unsigned int, short unsigned int);
    unsigned int (*RegWMaskMulti)(unsigned int, struct IspCmdqIf_t *, void *, short unsigned int);
    int (*RegPollWait)(unsigned int, struct IspCmdqIf_t *, unsigned int, short unsigned int, short unsigned int, unsigned int);
    void (*CmdDelay)(unsigned int, struct IspCmdqIf_t *, unsigned int);
};

typedef struct IspCmdqIf_t IspCmdqIf_t;

#endif
