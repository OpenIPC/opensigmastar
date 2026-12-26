#include "mi_module_define.h"
#include "ipu_common_datatype.h"
#include "hal_ipu_private.h"
#include "hal_ipu_public.h"
#include "reg_ipu_global_ctrl.h"
#include "reg_ipu_sys_ctrl_reg.h"
#include "ipu_macros.h"

#define IPU_CHN_PER_GROUP    32
#define IPU_CHN_LOCAL_GROUPS 4

void Hal_Ipu_SrWriteEnable(uint32_t u32DevId, IPU_WORK_MODE_TYPE eWorkMode)
{
    int      i, max;
    ipu_dev *pDev = _gpstDev;

    max = (eWorkMode != IPU_SINGLECORE_MODE) ? 2 : 1;
    for (i = 0; i < max; i++, u32DevId++)
    {
        HAL_IPU_SET(u32DevId, pDev->ipu_global_ctrl[u32DevId], sr_debug_en, sr_debug_en_used, 1);
    }
}

void Hal_Ipu_SrWriteDisable(uint32_t u32DevId, IPU_WORK_MODE_TYPE eWorkMode)
{
    int      i, max;
    ipu_dev *pDev = _gpstDev;

    max = (eWorkMode != IPU_SINGLECORE_MODE) ? 2 : 1;
    for (i = 0; i < max; i++, u32DevId++)
    {
        HAL_IPU_SET(u32DevId, pDev->ipu_global_ctrl[u32DevId], sr_debug_en, sr_debug_en_used, 0);
    }
}

void Hal_Ipu_SetBlockNum(uint32_t u32DevId, uint32_t u32BlockNum)
{
    uint32_t u32BlockNumW = u32BlockNum & 0xFF;
    uint32_t u32BlockNumH = (u32BlockNum >> 8) & 0xFF;
    ipu_dev *pDev         = _gpstDev;

    HAL_IPU_SET(u32DevId, pDev->ipu_global_ctrl[u32DevId], block_num, block_num_w, u32BlockNumW);
    HAL_IPU_SET(u32DevId, pDev->ipu_global_ctrl[u32DevId], block_num, block_num_h, u32BlockNumH);
}

void Hal_Ipu_ClearPrefetchTag4Chn(uint8_t u8ChnId)
{
    ipu_dev *          pDev     = _gpstDev;
    uint32_t           u32DevId = 0, u32Group, u32Index, u32ChnId = u8ChnId;
    volatile uint32_t *pReservedReg;

    u32Group = u32ChnId / IPU_CHN_PER_GROUP;
    u32Index = u32ChnId % IPU_CHN_PER_GROUP;
    if (u32Group < IPU_CHN_LOCAL_GROUPS)
    {
        pReservedReg = &pDev->ipu_global_ctrl[u32DevId]->ipu_global_reserved0;
    }
    else
    {
        u32Group -= IPU_CHN_LOCAL_GROUPS;
        pReservedReg = &pDev->sys_ctrl_reg->ipu_sys_ctrl_reg_reserved0;
    }
    pReservedReg[u32Group] &= ~(1 << u32Index);
}

int Hal_Ipu_GetPrefetchTag4Chn(uint32_t u32DevId, uint8_t u8ChnId)
{
    ipu_dev *          pDev = _gpstDev;
    uint32_t           u32Group, u32Index, u32ChnId = u8ChnId;
    volatile uint32_t *pReservedReg;

    u32Group = u32ChnId / IPU_CHN_PER_GROUP;
    u32Index = u32ChnId % IPU_CHN_PER_GROUP;
    if (u32Group < IPU_CHN_LOCAL_GROUPS)
    {
        pReservedReg = &pDev->ipu_global_ctrl[u32DevId]->ipu_global_reserved0;
    }
    else
    {
        u32Group -= IPU_CHN_LOCAL_GROUPS;
        pReservedReg = &pDev->sys_ctrl_reg->ipu_sys_ctrl_reg_reserved0;
    }
    return pReservedReg[u32Group] & (1 << u32Index);
}

void Hal_Ipu_SetPrefetchTag4Chn(uint32_t u32DevId, uint8_t u8ChnId)
{
    ipu_dev *          pDev = _gpstDev;
    uint32_t           u32Group, u32Index, u32ChnId = u8ChnId;
    volatile uint32_t *pReservedReg;

    u32Group = u32ChnId / IPU_CHN_PER_GROUP;
    u32Index = u32ChnId % IPU_CHN_PER_GROUP;
    if (u32Group < IPU_CHN_LOCAL_GROUPS)
    {
        pReservedReg = &pDev->ipu_global_ctrl[u32DevId]->ipu_global_reserved0;
    }
    else
    {
        u32Group -= IPU_CHN_LOCAL_GROUPS;
        pReservedReg = &pDev->sys_ctrl_reg->ipu_sys_ctrl_reg_reserved0;
    }
    HAL_IPU_SET_BITS(u32DevId, &pReservedReg[u32Group], 1 << u32Index);
}
