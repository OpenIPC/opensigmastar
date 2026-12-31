#include "../../../include/ipu_std_datatype.h"
#include "../../../include/swdisp_task_common.h"
#include "../../../include/swdisp_task_datatype.h"
#include "../../../include/swdisp_task_roipooling.h"
#include "../../../include/hal_ipu_public.h"
#include "../../../include/hal_ipu_datatype.h"


int Get_SR256_Value(uint32_t coreIndex, uint32_t srBufId, void *sr_array)
{
    int SRCount = 2;
    int retVal  = 0;
    int SRIdx;

    for (SRIdx = 0; SRIdx < SRCount; SRIdx++)
    {
        int currentSRVal = Hal_Ipu_SrGetValue(coreIndex, E_IPU_SRV, srBufId + SRIdx, sr_array + SRIdx * 16);

        retVal |= currentSRVal;
    }

    return retVal;
}

int Set_SR256_Value(uint32_t coreIndex, uint32_t srBufId, void *sr_array)
{
    int SRCount = 2;
    int retVal  = 0;
    int SRIdx;

    for (SRIdx = 0; SRIdx < SRCount; SRIdx++)
    {
        int currentSRVal = Hal_Ipu_SrSetValue(coreIndex, E_IPU_SRV, srBufId + SRIdx, sr_array + SRIdx * 16);

        retVal |= currentSRVal;
    }

    return retVal;
}

EN_SWDISP_FUNC_STATUS sgs_swdisp_RoiPooling_param(SGS_U8 u8CoreIndex, void *param)
{
    signed char sVar1;
    unsigned short uVar2;
    unsigned short uVar3;
    unsigned short uVar4;
    unsigned short uVar5;
    signed char cVar6;
    short sVar7;
    short sVar8;
    short sVar9;
    short sVar10;
    unsigned char bVar11;
    unsigned int u32DevId;
    void *pvVar12;
    unsigned int uVar13;
    int iVar14;
    EN_SWDISP_FUNC_STATUS EVar15;
    int iVar16;
    SGS_U32 u32Index;
    unsigned int uVar17;
    unsigned int uVar18;
    int iVar19;
    unsigned int uVar20;
    unsigned int uVar21;
    int iVar22;
    unsigned int uVar23;
    unsigned int uVar24;
    unsigned int uVar25;
    int iVar26;
    int iVar27;
    unsigned int uVar28;
    unsigned int uVar29;
    unsigned int uVar30;
    unsigned int uVar31;
    unsigned int uVar32;
    unsigned int local_d0;
    unsigned int local_b8;
    unsigned int local_b0;
    unsigned int local_ac;
    unsigned int local_a4;
    int local_a0;
    int local_9c;
    uint32_t local_94;
    unsigned int local_88;
    unsigned int local_80;
    SGS_U8 u8BatchOnC;
    SGS_U32 u32RegionCoordOffset;
    uintptr_t uRegionCoordBaseAddr;
    SGS_U32 u32BrBufIdOfCoord;
    ST_IPU_RoiPoolingParam_t stIpuIsaParam;

    u32DevId = (unsigned int)u8CoreIndex;
    u32RegionCoordOffset = 0;
    uRegionCoordBaseAddr = 0;
    u8BatchOnC = 0;
    stIpuIsaParam.vp1_0 = 0;
    stIpuIsaParam.vp1_1 = 0;
    stIpuIsaParam.vp1_2 = 0;
    stIpuIsaParam.vp1_3 = 0;
    stIpuIsaParam.vp1_4 = 0;
    stIpuIsaParam.vp1_5 = 0;
    stIpuIsaParam.vp1_6 = 0;
    stIpuIsaParam.vp1_7 = 0;
    Hal_Ipu_SrGetValue(u32DevId,E_IPU_SR32,(unsigned int)*(unsigned char *)((int)param + 0xb),&u32RegionCoordOffset);
    Hal_Ipu_SrGetValue(u32DevId,E_IPU_SR8,(unsigned int)*(unsigned char *)((int)param + 0xe),&u8BatchOnC);
    local_94 = (uint32_t)*(unsigned char *)((int)param + 0xd);
    u32Index = (SGS_U32)*(unsigned char *)((int)param + 0xc);
    if (*(signed char *)((int)param + 0xd) < 0)
    {
        local_94 = local_94 & 0x7f;
        u32BrBufIdOfCoord = 0;
        Hal_Ipu_SrGetValue(u32DevId,E_IPU_SR16,u32Index,&u32BrBufIdOfCoord);
        u32Index = u32BrBufIdOfCoord;
    }
    Hal_Ipu_Get_Br(u32DevId,u32Index,(uint32_t *)&uRegionCoordBaseAddr);
    if (uRegionCoordBaseAddr == 0)
    {
        EVar15 = E_SWDISP_FUNC_INVALIDPARAM;
    }
    else
    {
        pvVar12 = Swdisp_Pa2Va(u32DevId,(((unsigned long long)(unsigned int)(uRegionCoordBaseAddr >> 0x1c) << 32) | (unsigned int)(uRegionCoordBaseAddr << 4)) );
        uVar17 = (unsigned int)*(unsigned short *)((int)param + 8);
        sVar1 = *(signed char *)((int)param + 10);
        uVar13 = uVar17 * (int)*(short *)((int)pvVar12 + u32RegionCoordOffset * 2 + 2);
        uVar18 = (1 << sVar1) - 1;
        uVar23 = uVar18 >> 1;
        uVar25 = uVar23 + 1;
        sVar7 = (short)((int)uVar13 >> sVar1);
        uVar30 = uVar23;
        if ((int)uVar13 < 0)
            uVar30 = uVar25;
        if (uVar30 < (uVar13 & uVar18))
            sVar7 = sVar7 + 1;
        iVar22 = (int)sVar7;
        uVar13 = uVar17 * (int)*(short *)((int)pvVar12 + u32RegionCoordOffset * 2 + 4);
        local_d0 = (unsigned int)(short)((int)uVar13 >> sVar1);
        uVar30 = uVar23;
        if ((int)uVar13 < 0)
            uVar30 = uVar25;
        bVar11 = uVar30 < (uVar13 & uVar18);
        if (bVar11)
            uVar13 = local_d0;
        uVar30 = uVar17 * (int)*(short *)((int)pvVar12 + u32RegionCoordOffset * 2 + 6);
        if (bVar11)
            local_d0 = (unsigned int)(short)((short)uVar13 + 1);
        sVar7 = (short)((int)uVar30 >> sVar1);
        uVar13 = uVar23;
        if ((int)uVar30 < 0)
            uVar13 = uVar25;
        if (uVar13 < (uVar30 & uVar18))
            sVar7 = sVar7 + 1;
        uVar17 = (int)*(short *)((int)pvVar12 + u32RegionCoordOffset * 2 + 8) * uVar17;
        iVar19 = (int)(short)((int)uVar17 >> sVar1);
        if ((int)uVar17 < 0)
            uVar23 = uVar25;
        bVar11 = uVar23 < (uVar18 & uVar17);
        if (bVar11)
            iVar19 = iVar19 + 1;
        iVar14 = (1 - iVar22) + (int)sVar7;
        if (bVar11)
            iVar19 = (int)(short)iVar19;
        iVar19 = iVar19 + (1 - local_d0);
        if (iVar14 < 1)
            iVar14 = 1;
        iVar27 = (int)(short)iVar14;
        if (iVar19 < 1)
            iVar19 = 1;
        iVar19 = (int)(short)iVar19;
        uVar2 = *(unsigned short *)((int)param + 4);
        uVar13 = (unsigned int)uVar2;
        uVar23 = ((int)(iVar14 << 0x10) / (int)(uVar13));
        uVar3 = *(unsigned short *)((int)param + 6);
        uVar17 = (unsigned int)uVar3;
        uVar30 = ((int)(iVar19 << 0x10) / (int)(uVar17));
        local_a0 = (int)uVar23 >> 0x10;
        if ((uVar23 & 0xffff) != 0)
            local_a0 = (int)(short)((short)(uVar23 >> 0x10) + 1);
        local_9c = (int)uVar30 >> 0x10;
        if ((uVar30 & 0xffff) != 0)
            local_9c = (int)(short)((short)(uVar30 >> 0x10) + 1);
        uVar18 = 0;
        uVar4 = *(unsigned short *)param;
        uVar25 = (unsigned int)uVar4;
        uVar5 = *(unsigned short *)((int)param + 2);
        uVar20 = (unsigned int)uVar5;
        iVar14 = 0;
        while (iVar16 = iVar14, iVar16 < (int)uVar17)
        {
            iVar14 = (int)uVar18 >> 0x1f;
            uVar29 = uVar18 >> 0x10;
            uVar18 = uVar18 + uVar30;
            uVar29 = (uVar29 | iVar14 << 0x10) + local_d0;
            uVar29 = uVar29 & ~((int)uVar29 >> 0x1f);
            uVar31 = uVar18 >> 0x10 | ((int)uVar18 >> 0x1f) << 0x10;
            if ((int)uVar25 <= (int)uVar29)
                uVar29 = uVar25;
            if ((uVar18 & 0xffff) != 0)
                uVar31 = uVar31 + 1;
            uVar21 = (uVar31 + local_d0) & ~((int)(uVar31 + local_d0) >> 0x1f);
            iVar14 = 0;
            uVar31 = 0;
            if ((int)uVar25 <= (int)uVar21)
                uVar21 = uVar25;
            while (iVar26 = iVar14, iVar14 = iVar16 + 1, iVar26 < (int)uVar13)
            {
                uVar32 = uVar31 + uVar23;
                uVar24 = uVar32 >> 0x10 | ((int)uVar32 >> 0x1f) << 0x10;
                if ((uVar32 & 0xffff) != 0)
                    uVar24 = uVar24 + 1;
                uVar28 = (uVar31 >> 0x10 | ((int)uVar31 >> 0x1f) << 0x10) + iVar22;
                uVar28 = uVar28 & ~((int)uVar28 >> 0x1f);
                uVar24 = (uVar24 + iVar22) & ~((int)(uVar24 + iVar22) >> 0x1f);
                if ((int)uVar20 <= (int)uVar28)
                    uVar28 = uVar20;
                if ((int)uVar20 <= (int)uVar24)
                    uVar24 = uVar20;
                iVar14 = iVar26 + 1;
                uVar31 = uVar32;
                if (((int)uVar28 < (int)uVar24) && ((int)uVar29 < (int)uVar21))
                {
                    local_ac = uVar29 * uVar20 + uVar28;
                    sVar7 = (short)uVar21 - (short)uVar29;
                    sVar8 = (short)uVar24 - (short)uVar28;
                    uVar23 = (unsigned int)(short)iVar16;
                    bVar11 = 0;
                    local_b0 = (unsigned int)(short)iVar26;
                    goto LAB_60005048;
                }
            }
        }
        uVar23 = 0xffffffff;
        local_ac = 0xffffffff;
        sVar8 = -1;
        sVar7 = -1;
        local_b0 = 0xffffffff;
        bVar11 = 1;
    LAB_60005048:
        local_88 = local_b0;
        iVar14 = iVar27 * local_b0 * 0x10000;
        local_b8 = 0;
        local_a4 = 0;
        uVar30 = local_b0;
        sVar9 = sVar8;
        while ((int)uVar30 < (int)uVar13)
        {
            uVar18 = ((int)(iVar14) / (int)(uVar13));
            uVar29 = ((int)((local_b0 * iVar27 + iVar27) * 0x10000 + iVar27 * local_b0 * -0x10000 + iVar14) / (int)(uVar13));
            uVar31 = uVar18 >> 0x10 | ((int)uVar18 >> 0x1f) << 0x10;
            uVar21 = uVar29 >> 0x10 | ((int)uVar29 >> 0x1f) << 0x10;
            if ((uVar29 & 0xffff) != 0)
                uVar21 = uVar21 + 1;
            uVar29 = (iVar22 + uVar31) & ~((int)(iVar22 + uVar31) >> 0x1f);
            uVar21 = (uVar21 + iVar22) & ~((int)(uVar21 + iVar22) >> 0x1f);
            if ((int)uVar20 <= (int)uVar29)
                uVar29 = uVar20;
            uVar24 = uVar20;
            if ((int)uVar21 <= (int)uVar20)
                uVar24 = uVar21;
            if ((int)uVar29 < (int)uVar24)
            {
                iVar16 = uVar24 - uVar29;
                local_88 = (unsigned int)(short)((short)(uVar30 + 1) + -1);
                sVar9 = (short)iVar16;
                if (iVar16 == local_a0)
                {
                    local_b8 = local_b8 & ~(1 << (uVar30 & 0xff));
                }
                else if (iVar16 == local_a0 + 1)
                {
                    local_b8 = (1 << (uVar30 & 0xff) & 0xffffU) | local_b8;
                }
                else if ((int)uVar21 < (int)uVar20)
                    bVar11 = 1;
                if ((uVar18 & 0xffff) != 0)
                    uVar31 = uVar31 + 1;
                uVar18 = (uVar31 + iVar22) & ~((int)(uVar31 + iVar22) >> 0x1f);
                if ((int)uVar20 <= (int)uVar18)
                    uVar18 = uVar20;
                if (uVar29 == uVar18)
                {
                    local_a4 = (1 << (uVar30 & 0xff) & 0xffffU) | local_a4;
                }
                else if (uVar18 - 1 == uVar29)
                {
                    local_a4 = local_a4 & ~(1 << (uVar30 & 0xff));
                }
                else
                    bVar11 = 1;
            }
            iVar14 = iVar14 + iVar27 * 0x10000;
            uVar30 = uVar30 + 1;
        }
        uVar13 = 0;
        uVar18 = 0;
        iVar22 = iVar19 * uVar23 * 0x10000;
        uVar30 = uVar23;
        local_80 = uVar23;
        sVar10 = sVar7;
        while ((int)uVar30 < (int)uVar17)
        {
            uVar20 = ((int)(iVar22) / (int)(uVar17));
            uVar29 = ((int)((uVar23 * iVar19 + iVar19) * 0x10000 + iVar19 * uVar23 * -0x10000 + iVar22) / (int)(uVar17));
            uVar31 = uVar20 >> 0x10 | ((int)uVar20 >> 0x1f) << 0x10;
            uVar21 = uVar29 >> 0x10 | ((int)uVar29 >> 0x1f) << 0x10;
            if ((uVar29 & 0xffff) != 0)
                uVar21 = uVar21 + 1;
            uVar29 = (local_d0 + uVar31) & ~((int)(local_d0 + uVar31) >> 0x1f);
            if ((int)uVar25 <= (int)uVar29)
                uVar29 = uVar25;
            uVar24 = (uVar21 + local_d0) & ~((int)(uVar21 + local_d0) >> 0x1f);
            uVar21 = uVar25;
            if ((int)uVar24 <= (int)uVar25)
                uVar21 = uVar24;
            if ((int)uVar29 < (int)uVar21)
            {
                iVar14 = uVar21 - uVar29;
                local_80 = (unsigned int)(short)uVar30;
                sVar10 = (short)iVar14;
                if (iVar14 == local_9c)
                {
                    uVar13 = uVar13 & ~(1 << (uVar30 & 0xff));
                }
                else if (iVar14 == local_9c + 1)
                {
                    uVar13 = uVar13 | (1 << (uVar30 & 0xff) & 0xffffU);
                }
                else if ((int)uVar24 < (int)uVar25)
                    bVar11 = 1;
                if ((uVar20 & 0xffff) != 0)
                    uVar31 = uVar31 + 1;
                uVar20 = (uVar31 + local_d0) & ~((int)(uVar31 + local_d0) >> 0x1f);
                if ((int)uVar25 <= (int)uVar20)
                    uVar20 = uVar25;
                if (uVar29 == uVar20)
                {
                    uVar18 = (1 << (uVar30 & 0xff) & 0xffffU) | uVar18;
                }
                else if (uVar20 - 1 == uVar29)
                {
                    uVar18 = uVar18 & ~(1 << (uVar30 & 0xff));
                }
                else
                    bVar11 = 1;
            }
            iVar22 = iVar22 + iVar19 * 0x10000;
            uVar30 = uVar30 + 1;
        }
        cVar6 = (signed char)uVar2;
        if (bVar11)
        {
            *(unsigned char *)((char *)&stIpuIsaParam.vp1_1 + 0) = cVar6 << 4;
        }
        else
        {
            iVar22 = (int)(signed char)((signed char)uVar3 + -1);
            stIpuIsaParam.roi_start_height = (signed char)sVar7;
            stIpuIsaParam.roi_end_width = (signed char)sVar9;
            stIpuIsaParam.roi_start_width = (signed char)sVar8;
            stIpuIsaParam.roi_end_height = (signed char)sVar10;
            stIpuIsaParam.roi_inc_height = (short)uVar13;
            stIpuIsaParam.roi_inc_width = (short)local_b8;
            stIpuIsaParam.image_height = uVar4;
            stIpuIsaParam.image_width = uVar5;
            stIpuIsaParam.roi_stride_height = (short)uVar18;
            stIpuIsaParam.roi_stride_width = (short)local_a4;
            stIpuIsaParam.roi_avg_width = (signed char)local_a0;
            *(unsigned short *)((char *)&stIpuIsaParam.vp1_6 + 0) = (short)(((unsigned int)(unsigned short)(uVar3) << 8) | (unsigned char)(cVar6));
            stIpuIsaParam.roi_avg_height = (signed char)local_9c;
            stIpuIsaParam.dummy_0_0 = (*(unsigned char *)((int)param + 0xf) & 3) << 5 | 0x200 | (stIpuIsaParam.dummy_0_0 & 0x180);
            stIpuIsaParam.vp1_1 = (((int)(signed char)(cVar6 + -1) - local_b0) & 0xf) | (((int)(signed char)(cVar6 + -1) - local_88) & 0xf) << 4 | ((iVar22 - uVar23) & 0xf) << 8 | ((iVar22 - local_80) & 0xf) << 0x1b | (stIpuIsaParam.vp1_1 & 0x80001000);
            stIpuIsaParam.vp1_2 = (local_ac & 0x3fff) | (unsigned int)u8BatchOnC << 0xe | (stIpuIsaParam.vp1_2 & 0x80000000);
            *(unsigned short *)((char *)&stIpuIsaParam.vp1_3 + 0) = (*(unsigned short *)((char *)&stIpuIsaParam.vp1_3 + 0) & 0xc000) | (uVar4 * uVar5 & 0x3fff);
        }
        Set_SR256_Value(u32DevId,local_94,&stIpuIsaParam);
        EVar15 = E_SWDISP_FUNC_SUCCESS;
    }
    return EVar15;
}
