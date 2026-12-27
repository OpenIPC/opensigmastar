#ifndef _IPU_MACROS_H_
#define _IPU_MACROS_H_

#include <linux/stddef.h>
#include "mhal_cmdq.h"
#include "hal_ipu_datatype.h"
#include "hal_ipu_common.h"

#ifndef FALSE
#define FALSE 0
#endif
#ifndef TRUE
#define TRUE 1
#endif

#define CANCEL_TASK_CORE_READY  1
#define CANCEL_TASK_IPU_DONE    3
#define CANCEL_TASK_IPU_RUNNING 2
#define CANCEL_TASK_NOT_FOUND   -1
#define CANCEL_TASK_OK          0
#define CANCEL_TASK_VARIABLE    4
#define CORE_STAT_BUSY    0x2
#define CORE_STAT_OFFLINE 0x4
#define CORE_STAT_SUSPEND 0x1
#define IPU_CORE_NUM 2
#define IPU_BR32_NUM 64
#define IPU_ROI_COORD_NUM 5
#define IPU_SR32_NUM 32
#define IPU_SRV_NUM  8

#define IPU_CMDQ_BANK_REG  0x15305A
#define IPU_CMDQ_BASE_ADDR 0x1B3000

#define HAL_IPU_GET(u32DevId, block, reg, field) \
    ({                                           \
        uint32_t __u32RegValue = 0;              \
        if ((u32DevId) < IPU_CORE_NUM)           \
        {                                        \
            __u32RegValue = (block)->field;      \
        }                                        \
        __u32RegValue;                           \
    })

#define HAL_IPU_SET(u32DevId, block, reg, field, value)                                                                                                                                    \
    do                                                                                                                                                                                     \
    {                                                                                                                                                                                      \
        ipu_dev *__pstRegDev = _gpstDev;                                                                                                                                                   \
        if ((u32DevId) < IPU_CORE_NUM)                                                                                                                                                     \
        {                                                                                                                                                                                  \
            if (__pstRegDev->access_reg_method[u32DevId] != E_ACCESS_REG_BY_BIT_FIELD)                                                                                                     \
            {                                                                                                                                                                              \
                uint32_t      __u32Shift      = 0;                                                                                                                                         \
                uint32_t      __u32Mask       = 0;                                                                                                                                         \
                uint32_t      __u32Bank       = 0;                                                                                                                                         \
                uint32_t      __u32OffsetAddr = 0;                                                                                                                                         \
                ulong         __ulRegAddr     = (ulong) & (block)->reg;                                                                                                                    \
                typeof(block) __pstMaskReg;                                                                                                                                                \
                if (__pstRegDev->access_reg_method[u32DevId] == E_ACCESS_REG_BY_CMDQ)                                                                                                      \
                {                                                                                                                                                                          \
                    __ulRegAddr -= (ulong)__pstRegDev->pIpuBase;                                                                                                                           \
                    __u32Bank       = __ulRegAddr >> 9;                                                                                                                                    \
                    __u32OffsetAddr = IPU_CMDQ_BASE_ADDR + ((__ulRegAddr >> 1) & 0xFE);                                                                                                    \
                    ((MHAL_CMDQ_CmdqInterface_t *)__pstRegDev->pPrivate)->MHAL_CMDQ_WriteRegX32Cmdq(__pstRegDev->pPrivate, IPU_CMDQ_BANK_REG, __u32Bank);                                  \
                    __pstMaskReg = (typeof(block))((ulong)&__u32Mask - offsetof(typeof(*(block)), reg));                                                                                   \
                    __pstMaskReg->field = ~0;                                                                                                                                              \
                    for (__u32Shift = 0; __u32Shift < 32; __u32Shift++)                                                                                                                    \
                    {                                                                                                                                                                      \
                        if (__pstMaskReg->reg & (1 << __u32Shift))                                                                                                                         \
                        {                                                                                                                                                                  \
                            break;                                                                                                                                                         \
                        }                                                                                                                                                                  \
                    }                                                                                                                                                                      \
                    ((MHAL_CMDQ_CmdqInterface_t *)__pstRegDev->pPrivate)->MHAL_CMDQ_WriteRegX32CmdqMask(__pstRegDev->pPrivate, __u32OffsetAddr, (value) << __u32Shift, __pstMaskReg->reg); \
                }                                                                                                                                                                          \
            }                                                                                                                                                                              \
            else                                                                                                                                                                           \
            {                                                                                                                                                                              \
                (block)->field = value;                                                                                                                                                    \
            }                                                                                                                                                                              \
        }                                                                                                                                                                                  \
    } while (0)

#define IPU_POLL_INTERVAL_US 10
#define IPU_POLL_TRY         100000

#define HAL_IPU_POLL(u32DevId, block, reg, field, value)                                                                                                                                 \
    ({                                                                                                                                                                                   \
        ipu_dev *__pstRegDev  = _gpstDev;                                                                                                                                                \
        int      __s32PollRet = 0;                                                                                                                                                       \
        if ((u32DevId) < IPU_CORE_NUM)                                                                                                                                                   \
        {                                                                                                                                                                                \
            if (__pstRegDev->access_reg_method[u32DevId] != E_ACCESS_REG_BY_BIT_FIELD)                                                                                                   \
            {                                                                                                                                                                            \
                uint32_t      __u32Shift      = 0;                                                                                                                                       \
                uint32_t      __u32Mask       = 0;                                                                                                                                       \
                uint32_t      __u32Bank       = 0;                                                                                                                                       \
                uint32_t      __u32OffsetAddr = 0;                                                                                                                                       \
                ulong         __ulRegAddr     = (ulong) & (block)->reg;                                                                                                                  \
                typeof(block) __pstMaskReg;                                                                                                                                              \
                if (__pstRegDev->access_reg_method[u32DevId] == E_ACCESS_REG_BY_CMDQ)                                                                                                    \
                {                                                                                                                                                                        \
                    __ulRegAddr -= (ulong)__pstRegDev->pIpuBase;                                                                                                                         \
                    __u32Bank       = __ulRegAddr >> 9;                                                                                                                                  \
                    __u32OffsetAddr = IPU_CMDQ_BASE_ADDR + ((__ulRegAddr >> 1) & 0xFE);                                                                                                  \
                    ((MHAL_CMDQ_CmdqInterface_t *)__pstRegDev->pPrivate)->MHAL_CMDQ_WriteRegX32Cmdq(__pstRegDev->pPrivate, IPU_CMDQ_BANK_REG, __u32Bank);                                \
                    __pstMaskReg = (typeof(block))((ulong)&__u32Mask - offsetof(typeof(*(block)), reg));                                                                                 \
                    __pstMaskReg->field = ~0;                                                                                                                                            \
                    for (__u32Shift = 0; __u32Shift < 32; __u32Shift++)                                                                                                                  \
                    {                                                                                                                                                                    \
                        if (__pstMaskReg->reg & (1 << __u32Shift))                                                                                                                       \
                        {                                                                                                                                                                \
                            break;                                                                                                                                                       \
                        }                                                                                                                                                                \
                    }                                                                                                                                                                    \
                    ((MHAL_CMDQ_CmdqInterface_t *)__pstRegDev->pPrivate)->MHAL_CMDQ_PollRegX32Bits(__pstRegDev->pPrivate, __u32OffsetAddr, (value) << __u32Shift, __pstMaskReg->reg, 1); \
                }                                                                                                                                                                        \
            }                                                                                                                                                                            \
            else                                                                                                                                                                         \
            {                                                                                                                                                                            \
                uint32_t __u32Try = IPU_POLL_TRY;                                                                                                                                        \
                while ((block)->field != (value))                                                                                                                                        \
                {                                                                                                                                                                        \
                    if (!__u32Try--)                                                                                                                                                     \
                    {                                                                                                                                                                    \
                        __s32PollRet = -1;                                                                                                                                               \
                        break;                                                                                                                                                           \
                    }                                                                                                                                                                    \
                    CamOsUsDelay(IPU_POLL_INTERVAL_US);                                                                                                                                  \
                }                                                                                                                                                                        \
            }                                                                                                                                                                            \
        }                                                                                                                                                                                \
        __s32PollRet;                                                                                                                                                                    \
    })

#define HAL_IPU_SET_REG(u32DevId, regAddr, value)                                                                                                                                        \
    do                                                                                                                                                                                   \
    {                                                                                                                                                                                    \
        ipu_dev *__pstRegDev = _gpstDev;                                                                                                                                                 \
        if ((u32DevId) < IPU_CORE_NUM)                                                                                                                                                   \
        {                                                                                                                                                                                \
            if (__pstRegDev->access_reg_method[u32DevId] != E_ACCESS_REG_BY_BIT_FIELD)                                                                                                   \
            {                                                                                                                                                                            \
                uint32_t __u32Bank       = 0;                                                                                                                                            \
                uint32_t __u32OffsetAddr = 0;                                                                                                                                            \
                ulong    __ulRegAddr     = (regAddr);                                                                                                                                    \
                if (__pstRegDev->access_reg_method[u32DevId] == E_ACCESS_REG_BY_CMDQ)                                                                                                    \
                {                                                                                                                                                                        \
                    __ulRegAddr -= (ulong)__pstRegDev->pIpuBase;                                                                                                                         \
                    __u32Bank       = __ulRegAddr >> 9;                                                                                                                                  \
                    __u32OffsetAddr = (__ulRegAddr >> 1) & 0xFE;                                                                                                                         \
                    ((MHAL_CMDQ_CmdqInterface_t *)__pstRegDev->pPrivate)->MHAL_CMDQ_WriteRegX32Cmdq(__pstRegDev->pPrivate, IPU_CMDQ_BANK_REG, __u32Bank);                                \
                    ((MHAL_CMDQ_CmdqInterface_t *)__pstRegDev->pPrivate)->MHAL_CMDQ_WriteRegX32CmdqMask(__pstRegDev->pPrivate, IPU_CMDQ_BASE_ADDR + __u32OffsetAddr, value, 0xFFFFFFFF); \
                }                                                                                                                                                                        \
            }                                                                                                                                                                            \
            else                                                                                                                                                                         \
            {                                                                                                                                                                            \
                *(volatile uint32_t *)(regAddr) = value;                                                                                                                                 \
            }                                                                                                                                                                            \
        }                                                                                                                                                                                \
    } while (0)

#define HAL_IPU_SET_BITS(u32DevId, pu32Reg, bits)                                                                                                                                 \
    do                                                                                                                                                                            \
    {                                                                                                                                                                             \
        ipu_dev *__pstRegDev = _gpstDev;                                                                                                                                          \
        if ((u32DevId) < IPU_CORE_NUM)                                                                                                                                            \
        {                                                                                                                                                                         \
            if (__pstRegDev->access_reg_method[u32DevId] != E_ACCESS_REG_BY_BIT_FIELD)                                                                                            \
            {                                                                                                                                                                     \
                uint32_t __u32Bank       = 0;                                                                                                                                     \
                uint32_t __u32OffsetAddr = 0;                                                                                                                                     \
                ulong    __ulRegAddr     = (ulong)(pu32Reg);                                                                                                                      \
                if (__pstRegDev->access_reg_method[u32DevId] == E_ACCESS_REG_BY_CMDQ)                                                                                             \
                {                                                                                                                                                                 \
                    __ulRegAddr -= (ulong)__pstRegDev->pIpuBase;                                                                                                                  \
                    __u32Bank       = __ulRegAddr >> 9;                                                                                                                           \
                    __u32OffsetAddr = (__ulRegAddr >> 1) & 0xFE;                                                                                                                  \
                    ((MHAL_CMDQ_CmdqInterface_t *)__pstRegDev->pPrivate)->MHAL_CMDQ_WriteRegX32Cmdq(__pstRegDev->pPrivate, IPU_CMDQ_BANK_REG, __u32Bank);                         \
                    ((MHAL_CMDQ_CmdqInterface_t *)__pstRegDev->pPrivate)->MHAL_CMDQ_WriteRegX32CmdqMask(__pstRegDev->pPrivate, IPU_CMDQ_BASE_ADDR + __u32OffsetAddr, bits, bits); \
                }                                                                                                                                                                 \
            }                                                                                                                                                                     \
            else                                                                                                                                                                  \
            {                                                                                                                                                                     \
                *(pu32Reg) |= bits;                                                                                                                                               \
            }                                                                                                                                                                     \
        }                                                                                                                                                                         \
    } while (0)

#define DBG_ERR(line, fmt, args...) MI_PRINT(1, 1, "", "\x1b[1;31m", line, fmt, ##args)
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

#define MI_IPU_MAX_CHN 48
#define IPU_ALIGN_UP(x, a) (((x) + (typeof(x))(a) - 1) & ~((typeof(x))(a) - 1))
#define TASK_PRIO_MAX  40
#define TASK_PRIO_MIN  -10
#define TASK_PRIO_NUM  (TASK_PRIO_MAX - TASK_PRIO_MIN)
#define TASK_STATUS_CANCELED    0x08
#define TASK_STATUS_CORE_READY  0x10
#define TASK_STATUS_DEAD        0x04
#define TASK_STATUS_FINISHED    0x100
#define TASK_STATUS_IPU_DONE    0x40
#define TASK_STATUS_IPU_RUNNING 0x20
#define TASK_STATUS_RUNNING     0x02
#define TASK_STATUS_VARIABLE    0x80
#define TASK_STATUS_WAITING     0x01

uint32_t MI_IPU_TASK_SwdispGetSize(uint32_t u32DevId, uint64_t PhyAddr);

void sgs_swdisp_init(void);
void sgs_swdisp_deinit(void);
void sgs_swdisp_setOfflineInfo(uint32_t u32CoreId, void *pFuncZone, uint32_t u32FuncEntryNum, uint32_t u32ParamSize);
void sgs_swdisp_clearOfflineInfo(uint32_t u32CoreId);
void sgs_swdisp_removeOfflineInfo(void *pFuncZone);

#endif
