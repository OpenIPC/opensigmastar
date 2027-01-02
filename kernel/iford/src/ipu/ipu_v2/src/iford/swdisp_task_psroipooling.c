#include "../../../include/ipu_std_datatype.h"
#include "../../../include/swdisp_task_common.h"
#include "../../../include/swdisp_task_datatype.h"
#include "../../../include/swdisp_task_psroipooling.h"
#include "../../../include/hal_ipu_public.h"
#include "../../../include/hal_ipu_datatype.h"


EN_SWDISP_FUNC_STATUS sgs_swdisp_PsRoiPooling_param(SGS_U8 u8CoreIndex, void *param)
{
    unsigned short uVar1;
    unsigned short uVar2;
    signed char sVar3;
    short sVar4;
    short sVar5;
    signed char cVar6;
    SGS_U8 SVar7;
    SGS_U8 SVar8;
    SGS_U8 SVar9;
    unsigned int u32DevId;
    void *pvVar10;
    unsigned int uVar11;
    signed char cVar12;
    int iVar13;
    int iVar14;
    int iVar15;
    unsigned int uVar16;
    int a;
    unsigned int a_00;
    int a_01;
    int a_02;
    unsigned int uVar17;
    unsigned int uVar18;
    int iVar19;
    unsigned int uVar20;
    unsigned int uVar21;
    unsigned int b;
    ST_Swdisp_PsRoiPoolingParam_t *pInputParam = (void *)param;

    unsigned int aVar22;
    signed char cVar23;
    unsigned long long uVar24;
    unsigned int local_88;
    short local_84;
    SGS_U8 u8BatchOnC;
    SGS_U8 u8OutputPosIdx;
    SGS_U8 u8Policy;
    SGS_U8 u8WorkCoreCount;
    SGS_U16 u16RegionIndex;
    SGS_U32 u32RegionCoordOffset;
    uintptr_t uRegionCoordBaseAddr;
    ST_IPU_RoiPoolingParam_t stIpuIsaParam;
    u32DevId = (unsigned int)u8CoreIndex;
    u32RegionCoordOffset = 0;
    uRegionCoordBaseAddr = 0;
    u8BatchOnC = 0;
    u8OutputPosIdx = 0;
    u8Policy = 0;
    u16RegionIndex = 0;
    stIpuIsaParam.vp1_0 = 0;
    stIpuIsaParam.vp1_1 = 0;
    stIpuIsaParam.vp1_2 = 0;
    stIpuIsaParam.vp1_3 = 0;
    stIpuIsaParam.vp1_4 = 0;
    stIpuIsaParam.vp1_5 = 0;
    stIpuIsaParam.vp1_6 = 0;
    stIpuIsaParam.vp1_7 = 0;
    u8WorkCoreCount = 1;
    Hal_Ipu_SrGetValue(u32DevId,E_IPU_SR32,(unsigned int)pInputParam->sr32BufIdRoiCoordOffset,&u32RegionCoordOffset) ;
    Hal_Ipu_SrGetValue(u32DevId,E_IPU_SR8,(unsigned int)pInputParam->sr8BufIdBatchOnC,&u8BatchOnC);
    Hal_Ipu_SrGetValue(u32DevId,E_IPU_SR8,(unsigned int)pInputParam->sr8OutputPosIdx,&u8OutputPosIdx);
    Hal_Ipu_SrGetValue(u32DevId,E_IPU_SR8,(unsigned int)pInputParam->sr8ProcessPolicy,&u8Policy);
    Hal_Ipu_SrGetValue(u32DevId,E_IPU_SR16,(unsigned int)pInputParam->sr16RegionIndex,&u16RegionIndex);
    Hal_Ipu_SrGetValue(u32DevId,E_IPU_SR8,(unsigned int)pInputParam->sr8WorkCoreCount,&u8WorkCoreCount);
    Hal_Ipu_Get_Br(u32DevId,(unsigned int)pInputParam->br32BufIdRoiCoordBase,(uint32_t *)&uRegionCoordBaseAddr);
    if (uRegionCoordBaseAddr == 0)
        return E_SWDISP_FUNC_INVALIDPARAM;
    pvVar10 = Swdisp_Pa2Va(u32DevId,(((unsigned long long)(unsigned int)(uRegionCoordBaseAddr >> 0x1c) << 32) | (unsigned int)(uRegionCoordBaseAddr << 4)));
    iVar15 = pInputParam->s32ZeroPoint;
    sVar3 = pInputParam->u8Rcshift;
    uVar17 = (1 << sVar3) - 1;
    uVar16 = (unsigned int)pInputParam->u16Scale;
    iVar13 = uVar16 * (int)*(short *)((int)pvVar10 + u32RegionCoordOffset * 2 + 2);
    uVar21 = (unsigned int)pInputParam->u16OutputWidth;
    iVar14 = uVar16 * (int)*(short *)((int)pvVar10 + u32RegionCoordOffset * 2 + 4);
    iVar19 = ((int)*(short *)((int)pvVar10 + u32RegionCoordOffset * 2 + 6) * uVar16 + uVar16) - iVar13 ;
    if (iVar19 < iVar15)
        iVar19 = iVar15;
    a = ((int)*(short *)((int)pvVar10 + u32RegionCoordOffset * 2 + 8) * uVar16 + uVar16) - iVar14;
    if (a < iVar15)
        a = iVar15;
    uVar16 = ((int)(iVar19) / (int)(uVar21));
    b = (unsigned int)pInputParam->u16OutputHeight;
    uVar11 = ((int)(a) / (int)(b));
    SVar8 = u8OutputPosIdx;
    a_00 = (unsigned int)u8OutputPosIdx;
    uVar24 = (((unsigned long long)(unsigned int)((int)(a_00) % (int)(uVar21)) << 32) | (unsigned int)((int)(a_00) / (int)(uVar21)));
    a_01 = (int)uVar24 * a + a;
    iVar15 = ((int)(a_01) / (int)(b));
    sVar4 = (short)((iVar15 + iVar14) >> sVar3);
    if (((iVar15 + iVar14) & uVar17) != 0)
        sVar4 = sVar4 + 1;
    local_88 = (unsigned int)sVar4;
    a_02 = (int)(uVar24 >> 0x20) * iVar19;
    iVar15 = ((int)(a_02) / (int)(uVar21));
    iVar19 = ((int)(a_02 + iVar19) / (int)(uVar21));
    SVar9 = u8Policy;
    SVar7 = u8BatchOnC;
    uVar21 = (unsigned int)(short)((iVar15 + iVar13) >> sVar3);
    uVar1 = pInputParam->u16FmapHeight;
    uVar20 = (unsigned int)uVar1;
    sVar4 = (short)((iVar19 + iVar13) >> sVar3);
    cVar23 = (signed char)((int)uVar11 >> sVar3);
    if (((iVar19 + iVar13) & uVar17) != 0)
        sVar4 = sVar4 + 1;
    if ((uVar11 & uVar17) != 0)
        cVar23 = cVar23 + 1;
    uVar11 = (int)sVar4 & ~((int)sVar4 >> 0x1f);
    uVar2 = pInputParam->u16FmapWidth;
    uVar18 = (unsigned int)uVar2;
    uVar21 = uVar21 & ~((int)uVar21 >> 0x1f);
    cVar12 = (signed char)((int)uVar16 >> sVar3);
    if ((uVar16 & uVar17) != 0)
        cVar12 = cVar12 + 1;
    if ((int)uVar18 <= (int)uVar21)
        uVar21 = uVar18;
    sVar4 = (short)uVar21;
    if ((int)uVar18 <= (int)uVar11)
        uVar11 = uVar18;
    local_84 = (short)uVar11;
    uVar16 = (unsigned int)u8BatchOnC;
    if (sVar4 < local_84)
    {
        iVar19 = ((int)(a_01 - a) / (int)(b));
        local_88 = local_88 & ~((int)local_88 >> 0x1f);
        uVar17 = (unsigned int)(short)((iVar19 + iVar14) >> sVar3);
        uVar17 = uVar17 & ~((int)uVar17 >> 0x1f);
        if ((int)uVar20 <= (int)uVar17)
            uVar17 = uVar20;
        sVar5 = (short)uVar17;
        if ((int)uVar20 <= (int)local_88)
            local_88 = uVar20;
        if ((short)local_88 <= sVar5)
            goto LAB_600056fc;
        cVar6 = (signed char)local_88 - (signed char)uVar17;
        stIpuIsaParam.roi_start_height = cVar6;
        stIpuIsaParam.roi_end_height = cVar6;
        stIpuIsaParam.roi_avg_height = cVar23;
        stIpuIsaParam.roi_avg_width = cVar12;
        aVar22 = stIpuIsaParam.vp1_1 & 0x87fff000;
        stIpuIsaParam.image_height = uVar1;
        stIpuIsaParam.image_width = uVar2;
        stIpuIsaParam.vp1_7 = 0;
        cVar23 = (signed char)uVar11 - (signed char)uVar21;
        stIpuIsaParam.vp1_5 = 0;
        *(unsigned short *)((char *)&stIpuIsaParam.vp1_6 + 0) = 0x101;
        stIpuIsaParam.roi_end_width = cVar23;
        stIpuIsaParam.roi_start_width = cVar23;
        stIpuIsaParam.vp1_1 = aVar22;
        if (SVar9 == 0)
        {
            *(unsigned short *)((char *)&stIpuIsaParam.vp1_2 + 0) = (*(unsigned short *)((char *)&stIpuIsaParam.vp1_2 + 0) & 0xc000) | ((sVar5 * uVar2 + (unsigned short)SVar8 * (unsigned short)SVar7 * uVar2 * uVar1 + sVar4) & 0x3fff);
            uVar17 = ((unsigned int)(a_00) / (unsigned int)((unsigned int)u8WorkCoreCount));
            uVar17 = uVar17 & 0xff;
        }
        else
        {
            if (SVar9 != 1)
                goto LAB_60005674;
            *(unsigned short *)((char *)&stIpuIsaParam.vp1_2 + 0) = (*(unsigned short *)((char *)&stIpuIsaParam.vp1_2 + 0) & 0xc000) | ((sVar4 + uVar2 * sVar5) & 0x3fff);
            uVar17 = ((int)((unsigned int)u16RegionIndex) / (int)((unsigned int)u8WorkCoreCount));
        }
    }
    else
    {
    LAB_600056fc:
        stIpuIsaParam.image_height = uVar1;
        stIpuIsaParam.image_width = uVar2;
        stIpuIsaParam.roi_avg_width = cVar12;
        *(unsigned short *)((char *)&stIpuIsaParam.vp1_6 + 0) = 0x101;
        stIpuIsaParam.roi_avg_height = cVar23;
        *(unsigned char *)((char *)&stIpuIsaParam.vp1_1 + 0) = 0x10;
        stIpuIsaParam.vp1_2 = stIpuIsaParam.vp1_2 & 0xffffc000;
        if (SVar9 == 0)
        {
            uVar17 = ((unsigned int)(a_00) / (unsigned int)((unsigned int)u8WorkCoreCount));
            uVar17 = uVar17 & 0xff;
            aVar22 = stIpuIsaParam.vp1_1;
        }
        else
        {
            if (SVar9 != 1)
                goto LAB_60005674;
            uVar17 = ((int)((unsigned int)u16RegionIndex) / (int)((unsigned int)u8WorkCoreCount));
            aVar22 = stIpuIsaParam.vp1_1;
        }
    }
    stIpuIsaParam.vp1_1 = (aVar22 & 0xf8001fff) | (uVar17 * uVar16 & 0x3fff) << 0xd;
LAB_60005674:
    *(unsigned short *)((char *)&stIpuIsaParam.vp1_3 + 0) = (*(unsigned short *)((char *)&stIpuIsaParam.vp1_3 + 0) & 0xc000) | (uVar1 * uVar2 & 0x3fff);
    uVar16 = stIpuIsaParam.vp1_2 & 0xc0003fff;
    stIpuIsaParam.vp1_2 = ((uVar16 & 0xff000000) | ((uVar16 | (unsigned int)SVar7 << 14) & 0xffffff)) & 0xbfffffff;
    stIpuIsaParam.dummy_0_0 = (pInputParam->u8DataFormat & 3) << 5 | 0x200 | (stIpuIsaParam.dummy_0_0 & 0x180);
    Set_SR256_Value(u32DevId,(unsigned int)pInputParam->sr256BufIdResult,&stIpuIsaParam);
    return E_SWDISP_FUNC_SUCCESS;
}
