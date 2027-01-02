#include "../../../../../include/ipu_std_datatype.h"
#include "../../../../../include/reg_ipu_global_ctrl.h"
#include "../../../../../include/reg_ipu_ctrl.h"
#include "../../../../../include/reg_ipu_sr.h"
#include "../../../../../include/reg_ipu_dma_para.h"
#include "../../../../../include/reg_ipu_log.h"
#include "../../../../../include/reg_ipu_dma_ctrl.h"
#include "../../../../../include/reg_ipu_mmu_ctrl.h"
#include "../../../../../include/reg_ipu_lut_ctrl.h"
#include "../../../../../include/reg_ipu_debug.h"
#include "../../../../../include/hal_ipu_datatype.h"
#include "../../../../../include/hal_ipu_common.h"


int Hal_Ipu_SrSetValue(uint32_t u32DevId, ipu_mtype eType, uint32_t u32Index, void *pSrArray)
{
    int iVar1;
    reg_ipu_sr_region *prVar2;
    int iVar3;
    unsigned int uVar4;
    int iVar5;

    prVar2 = _gpstDev->sr[u32DevId];
    switch (eType)
    {
        case E_IPU_SR8:
            if (u32Index < 0x10)
            {
                prVar2->sr8_rw[u32Index * 2] = *(unsigned char *)pSrArray;
                return 0;
            }
            return -1;
        case E_IPU_SR16:
            if (u32Index < 0x10)
            {
                prVar2->sr16_rw[u32Index] = *(unsigned short *)pSrArray;
                return 0;
            }
            break;
        case E_IPU_SR32:
            uVar4 = *(unsigned int *)pSrArray;
            if (u32Index < 0x10)
            {
                iVar3 = u32Index + 0x20;
            }
            else
                iVar3 = u32Index + 0x110;
            goto LAB_60006214;
        case E_IPU_SRV:
            if (u32Index < 8)
            {
                iVar3 = 0;
                do
                {
                    iVar1 = iVar3 * 4;
                    iVar5 = u32Index * 4 + iVar3;
                    iVar3 = iVar3 + 1;
                    *(unsigned int *)(prVar2->padding_3 + iVar5 * 4 + -0x80) = *(unsigned int *)((int)pSrArray + iVar1);
                } while (iVar3 != 4);
                return 0;
            }
            break;
        case E_IPU_SR2V:
            if (((u32Index & 1) == 0) && (u32Index < 4))
            {
                iVar3 = 0;
                do
                {
                    iVar1 = iVar3 * 4;
                    iVar5 = iVar3 + u32Index * 8;
                    iVar3 = iVar3 + 1;
                    *(unsigned int *)(prVar2->padding_3 + iVar5 * 4 + -0x80) = *(unsigned int *)((int)pSrArray + iVar1);
                } while (iVar3 != 8);
                return 0;
            }
            break;
        case E_IPU_DMA_CHANNEL:
            if (((u32Index & 3) == 0) && (u32Index < 2))
            {
                iVar3 = 0;
                do
                {
                    iVar1 = iVar3 * 4;
                    iVar5 = u32Index * 0x10 + iVar3;
                    iVar3 = iVar3 + 1;
                    *(unsigned int *)(prVar2->padding_3 + iVar5 * 4 + -0x80) = *(unsigned int *)((int)pSrArray + iVar1);
                } while (iVar3 != 0x10);
                return 0;
            }
            break;
        case E_IPU_BR32:
            if (0x1f < u32Index)
                return -1;
            uVar4 = *(unsigned int *)pSrArray;
            iVar3 = u32Index + 0x180;
        LAB_60006214:
            *(unsigned int *)(prVar2->padding_0 + iVar3 * 4) = uVar4;
            return 0;
        default:
            break;
    }
    return -1;
}

int Hal_Ipu_SrGetValue(uint32_t u32DevId, ipu_mtype eType, uint32_t u32Index, void *sr_array)
{
    reg_ipu_sr_region *prVar1;
    int iVar2;

    prVar1 = _gpstDev->sr[u32DevId];
    switch (eType)
    {
        case E_IPU_SR8:
            if (u32Index < 0x10)
            {
                *(unsigned char *)sr_array = prVar1->sr8_rw[u32Index * 2];
                return 0;
            }
            return -1;
        case E_IPU_SR16:
            if (u32Index < 0x10)
            {
                *(unsigned short *)sr_array = prVar1->sr16_rw[u32Index];
                return 0;
            }
            break;
        case E_IPU_SR32:
            if (u32Index < 0x10)
            {
                iVar2 = u32Index + 0x20;
            }
            else
                iVar2 = u32Index + 0x110;
            iVar2 = *(int *)(prVar1->padding_0 + iVar2 * 4);
            goto LAB_600062da;
        case E_IPU_SRV:
            if (u32Index < 8)
            {
                iVar2 = 0;
                do
                {
                    *(unsigned int *)((int)sr_array + iVar2 * 4) = *(unsigned int *)(prVar1->padding_3 + (u32Index * 4 + iVar2) * 4 + -0x80);
                    iVar2 = iVar2 + 1;
                } while (iVar2 != 4);
                return 0;
            }
            break;
        case E_IPU_SR2V:
            if (((u32Index & 1) == 0) && (u32Index < 4))
            {
                iVar2 = 0;
                do
                {
                    *(unsigned int *)((int)sr_array + iVar2 * 4) = *(unsigned int *)(prVar1->padding_3 + (u32Index * 8 + iVar2) * 4 + -0x80);
                    iVar2 = iVar2 + 1;
                } while (iVar2 != 8);
                return 0;
            }
            break;
        case E_IPU_DMA_CHANNEL:
            if (((u32Index & 3) == 0) && (u32Index < 2))
            {
                iVar2 = 0;
                do
                {
                    *(unsigned int *)((int)sr_array + iVar2 * 4) = *(unsigned int *)(prVar1->padding_3 + (u32Index * 0x10 + iVar2) * 4 + -0x80);
                    iVar2 = iVar2 + 1;
                } while (iVar2 != 0x10);
                return 0;
            }
            break;
        case E_IPU_BR32:
            if (0x1f < u32Index)
                return -1;
            iVar2 = prVar1->br32_ro[u32Index] << 4;
        LAB_600062da:
            *(int *)sr_array = iVar2;
            return 0;
        default:
            break;
    }
    return -1;
}
