#include "mi_module_define.h"
#include "ipu_common_datatype.h"
#include "hal_ipu_private.h"
#include "hal_ipu_public.h"
#include "reg_ipu_sr.h"
#include "ipu_macros.h"

int Hal_Ipu_SrSetValue(uint32_t u32DevId, ipu_mtype eType, uint32_t u32Index, void *pSrArray)
{
    int                i;
    ipu_dev *          pDev = _gpstDev;
    reg_ipu_sr_region *psr  = pDev->sr[u32DevId];

    switch (eType)
    {
        case E_IPU_SR8:
            if (u32Index >= 16)
            {
                return -1;
            }
            psr->sr8_rw[u32Index * 2] = *(unsigned char *)pSrArray;
            break;
        case E_IPU_SR16:
            if (u32Index >= 16)
            {
                return -1;
            }
            psr->sr16_rw[u32Index] = *(unsigned short *)pSrArray;
            break;
        case E_IPU_SR32:
            if (u32Index < 16)
            {
                psr->sr32_rw[u32Index] = *(unsigned int *)pSrArray;
            }
            else
            {
                psr->sr32_ro[u32Index - 16] = *(unsigned int *)pSrArray;
            }
            break;
        case E_IPU_BR32:
            if (u32Index >= 32)
            {
                return -1;
            }
            psr->br32_ro[u32Index] = *(unsigned int *)pSrArray;
            break;
        case E_IPU_SRV:
            if (u32Index >= 8)
            {
                return -1;
            }
            for (i = 0; i < 8; i++)
            {
                psr->sr1v_rw[u32Index * 4 + i] = ((unsigned int *)pSrArray)[i];
            }
            break;
        case E_IPU_SR2V:
            if ((u32Index & 0x1) || u32Index >= 8)
            {
                return -1;
            }
            for (i = 0; i < 16; i++)
            {
                psr->sr2v_rw[u32Index * 4 + i] = ((unsigned int *)pSrArray)[i];
            }
            break;
        case E_IPU_SR4V:
            if ((u32Index & 0x3) || u32Index >= 8)
            {
                return -1;
            }
            for (i = 0; i < 32; i++)
            {
                psr->sr4v_rw[u32Index * 4 + i] = ((unsigned int *)pSrArray)[i];
            }
            break;
        default:
            return -1;
    }
    return 0;
}

int Hal_Ipu_SrGetValue(uint32_t u32DevId, ipu_mtype eType, uint32_t u32Index, void *sr_array)
{
    int                i;
    ipu_dev *          pDev = _gpstDev;
    reg_ipu_sr_region *psr  = pDev->sr[u32DevId];

    switch (eType)
    {
        case E_IPU_SR8:
            if (u32Index >= 16)
            {
                return -1;
            }
            *(unsigned char *)sr_array = psr->sr8_rw[u32Index * 2];
            break;
        case E_IPU_SR16:
            if (u32Index >= 16)
            {
                return -1;
            }
            *(unsigned short *)sr_array = psr->sr16_rw[u32Index];
            break;
        case E_IPU_SR32:
            if (u32Index < 16)
            {
                *(unsigned int *)sr_array = psr->sr32_rw[u32Index];
            }
            else
            {
                *(unsigned int *)sr_array = psr->sr32_ro[u32Index - 16];
            }
            break;
        case E_IPU_BR32:
            if (u32Index >= 32)
            {
                return -1;
            }
            *(unsigned int *)sr_array = psr->br32_ro[u32Index] << 4;
            break;
        case E_IPU_SRV:
            if (u32Index >= 8)
            {
                return -1;
            }
            for (i = 0; i < 8; i++)
            {
                ((unsigned int *)sr_array)[i] = psr->sr1v_rw[u32Index * 4 + i];
            }
            break;
        case E_IPU_SR2V:
            if ((u32Index & 0x1) || u32Index >= 8)
            {
                return -1;
            }
            for (i = 0; i < 16; i++)
            {
                ((unsigned int *)sr_array)[i] = psr->sr2v_rw[u32Index * 4 + i];
            }
            break;
        case E_IPU_SR4V:
            if ((u32Index & 0x3) || u32Index >= 8)
            {
                return -1;
            }
            for (i = 0; i < 32; i++)
            {
                ((unsigned int *)sr_array)[i] = psr->sr4v_rw[u32Index * 4 + i];
            }
            break;
        default:
            return -1;
    }
    return 0;
}

int Hal_Ipu_SrGetOffset(ipu_mtype eType, uint32_t u32Index)
{
    int s32Offset = -1;

    switch (eType)
    {
        case E_IPU_SR8:
        case E_IPU_SR16:
            if (u32Index < 16)
            {
                s32Offset = (u32Index << 1) + 0x40;
            }
            break;
        case E_IPU_SR32:
            if (u32Index < 32)
            {
                s32Offset = (u32Index << 2) + 0x80;
            }
            else if (u32Index < 48)
            {
                s32Offset = (u32Index << 2) + 0x400;
            }
            break;
        case E_IPU_BR32:
            if (u32Index < 32)
            {
                s32Offset = (u32Index << 2) + 0x600;
            }
            break;
        case E_IPU_SRV:
            if (u32Index < 16)
            {
                s32Offset = (u32Index << 4) + 0x200;
            }
            break;
        case E_IPU_SR2V:
            if ((u32Index & 0x1) == 0 && u32Index < 16)
            {
                s32Offset = (u32Index << 4) + 0x200;
            }
            break;
        case E_IPU_SR4V:
            if ((u32Index & 0x3) == 0 && u32Index < 16)
            {
                s32Offset = (u32Index << 4) + 0x200;
            }
            break;
        default:
            break;
    }
    return s32Offset;
}
