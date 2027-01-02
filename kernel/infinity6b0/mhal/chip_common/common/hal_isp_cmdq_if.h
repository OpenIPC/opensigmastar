#ifndef _MHAL_CHIP_COMMON_COMMON_HAL_ISP_CMDQ_IF_H_
#define _MHAL_CHIP_COMMON_COMMON_HAL_ISP_CMDQ_IF_H_


struct IspCmdqIf_t
{
    void (*RegW)(struct IspCmdqIf_t *, unsigned int, short unsigned int);
    void (*RegWM)(struct IspCmdqIf_t *, unsigned int, short unsigned int, short unsigned int);
    unsigned int (*RegWMaskMulti)(struct IspCmdqIf_t *, void *, short unsigned int);
    int (*RegPollWait)(struct IspCmdqIf_t *, unsigned int, short unsigned int, short unsigned int, unsigned int);
    void (*CmdDelay)(struct IspCmdqIf_t *, unsigned int);
};

typedef struct IspCmdqIf_t IspCmdqIf_t;

#endif
