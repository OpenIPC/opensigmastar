#ifndef _CHIP_COMMON_CUS3A_DRV_PUB_CUS3A_COMMON_H_
#define _CHIP_COMMON_CUS3A_DRV_PUB_CUS3A_COMMON_H_


typedef enum
{
    E_ALGO_TYPE_AE = 0,
    E_ALGO_TYPE_AWB = 1,
    E_ALGO_TYPE_AF = 2,
    E_ALGO_TYPE_MAX = 3,
} CUS3A_ALGO_TYPE_e;

typedef struct
{
    CUS3A_ALGO_TYPE_e eType;
    u8 bEn;
} ISP_ALGO_ACK_t;

typedef struct
{
    u32 uDev;
    u32 uCmd;
    u32 uCh;
    union
    {
        ISP_ALGO_ACK_t tAlgoAck;
    };
} CUS3A_CMD_t;

#endif
