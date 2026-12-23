#ifdef MI_VIF_IMPL_C

MI_BOOL MI_VIF_CHECK_IsYuv422(MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL isYuv422 = FALSE;

    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        isYuv422 = TRUE;
    }

    return isYuv422;
}

inline MI_BOOL MI_VIF_CHECK_IsBayer(MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL isBayer = FALSE;

    if (ePixelFormat >= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE && ePixelFormat <= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM)
    {
        isBayer = TRUE;
    }

    return isBayer;
}

static inline MI_S32 _MI_VIF_CHECK_HdrValid(MI_VIF_HDRType_e eHdrType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VIF_CHECK_MAX(54, eHdrType, E_MI_VIF_HDR_TYPE_MAX);

    if (MI_VIF_PLATFORM_SupportHdr(eHdrType) == FALSE)
    {
        DBG_ERR(58, "eHDRType %d not support \n", eHdrType);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VIF_CHECK_InterfaceValid(MI_VIF_IntfMode_e eIntfMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VIF_CHECK_MAX(69, eIntfMode, E_MI_VIF_MODE_MAX);

    if (MI_VIF_PLATFORM_InterfaceSupport(eIntfMode) == FALSE)
    {
        DBG_ERR(73, "intface %d not support \n", eIntfMode);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VIF_CHECK_WorkModeValid(MI_VIF_WorkMode_e eWorkMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VIF_CHECK_MAX(84, eWorkMode, E_MI_VIF_WORK_MODE_MAX);

    return s32Ret;
}

static inline MI_S32 _MI_VIF_CHECK_ClkEdgeValid(MI_VIF_ClkEdge_e eClkEdge)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VIF_CHECK_MAX(93, eClkEdge, E_MI_VIF_CLK_EDGE_MAX);

    return s32Ret;
}

static inline MI_S32 _MI_VIF_CHECK_RectValid(MI_U16 u16Width, MI_U16 u16Height)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (u16Width < MI_VIF_MIN_WIDTH || u16Height < MI_VIF_MIN_HEIGHT)
    {
        DBG_ERR(105, "rect err (%d,%d) miniwxh(%u,%u)\n", u16Width, u16Height, MI_VIF_MIN_WIDTH, MI_VIF_MIN_HEIGHT);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VIF_CHECK_FieldValid(MI_SYS_FieldType_e eField, MI_SYS_PixelFormat_e ePixel)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VIF_CHECK_MAX(116, eField, E_MI_SYS_FIELDTYPE_NUM);

    if (eField == E_MI_SYS_FIELDTYPE_BOTH && MI_VIF_CHECK_IsYuv422(ePixel) == FALSE)
    {
        DBG_ERR(120, "set Field %d, Pixel %d no suppot, Field only support yuv in \n", eField, ePixel);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VIF_CHECK_HdnValid(MI_BOOL bEnH2T1PMode, MI_SYS_PixelFormat_e ePixel)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VIF_CHECK_MAX(131, bEnH2T1PMode, 2);

    if (bEnH2T1PMode == TRUE)
    {
        if (MI_VIF_PLATFORM_SupportHdn() == FALSE)
        {
            DBG_ERR(137, "bEnH2T1PMode %d not support \n", bEnH2T1PMode);
            s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        }
        else if (MI_VIF_CHECK_IsYuv422(ePixel) == FALSE)
        {
            DBG_ERR(145, "set bEnH2T1PMode %d, Pixel %d no suppot, bEnH2T1PMode only support yuv in \n", bEnH2T1PMode, ePixel);
            s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_VIF_CHECK_FrameRateVaild(MI_VIF_FrameRate_e eFrameRate)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VIF_CHECK_MAX(157, eFrameRate, E_MI_VIF_FRAMERATE_MAX);

    return s32Ret;
}

static inline MI_S32 _MI_VIF_CHECK_CapRectVaild(MI_VIF_PORT PortId, MI_SYS_WindowRect_t *pstCapRect, MI_SYS_WindowRect_t *pstInputRect)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (_MI_VIF_CHECK_RectValid(pstCapRect->u16Width, pstCapRect->u16Height) != MI_SUCCESS)
    {
        DBG_ERR(169, "PortId %u, check cap w/h invalid\n", PortId);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    if (MI_VIF_PLATFORM_SupportOutputCrop(PortId) == FALSE)
    {
        if (pstCapRect->u16Height != pstInputRect->u16Height || pstCapRect->u16Width != pstInputRect->u16Width)
        {
            DBG_ERR(177, "not support outputcrop CapRect w/h %dx%d must equal InputRect w/h %dx%d !\n", pstCapRect->u16Width,
                    pstCapRect->u16Height, pstInputRect->u16Width, pstInputRect->u16Height);
            s32Ret = MI_ERR_VIF_INVALID_PARA;
        }
    }
    else if (PortId == 1)
    {
        if (pstCapRect->u16X + pstCapRect->u16Width > pstInputRect->u16Width
            || pstCapRect->u16Y + pstCapRect->u16Height > pstInputRect->u16Height)
        {
            DBG_ERR(191, "dev %d port%d, caprect(%d,%d,%d,%d) > srcwin(%dx%d)\n", pstCapRect->u16X, pstCapRect->u16Y, pstCapRect->u16Width,
                    pstCapRect->u16Height, pstInputRect->u16Width, pstInputRect->u16Height);
            pstCapRect->u16X      = 0;
            pstCapRect->u16Y      = 0;
            pstCapRect->u16Width  = pstInputRect->u16Width;
            pstCapRect->u16Height = pstInputRect->u16Height;
            s32Ret                = MI_ERR_VIF_INVALID_PARA;
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_VIF_CHECK_DestSizeVaild(MI_VIF_PORT PortId, MI_SYS_WindowSize_t *pstDestSize, MI_SYS_WindowRect_t *pstCapRect)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (_MI_VIF_CHECK_RectValid(pstDestSize->u16Width, pstDestSize->u16Height) != MI_SUCCESS)
    {
        DBG_ERR(214, "PortId %u, check dest rect invalid\n", PortId);
        return MI_ERR_VIF_INVALID_PARA;
    }

    if (MI_VIF_PLATFORM_SupportOutputScaling(PortId) == FALSE)
    {
        if (pstDestSize->u16Height != pstCapRect->u16Height || pstDestSize->u16Width != pstCapRect->u16Width)
        {
            DBG_ERR(223, "not support outputscaling DestSize w/h %dx%d must equal CapRect w/h %dx%d !\n", pstDestSize->u16Width,
                    pstDestSize->u16Height, pstCapRect->u16Width, pstCapRect->u16Height);
            return MI_ERR_VIF_INVALID_PARA;
        }
    }
    else if (PortId == 1)
    {
        if (pstCapRect->u16Width < pstDestSize->u16Width)
        {
            DBG_ERR(236, "port 1 only support scaling down cap width %d, dest width %d!\n", pstCapRect->u16Width, pstDestSize->u16Width);
            return MI_ERR_VIF_INVALID_PARA;
        }

        if (pstCapRect->u16Height < pstDestSize->u16Height)
        {
            DBG_ERR(244, "port 1 only support scaling down cap height %d, dest height %d!\n", pstCapRect->u16Height, pstDestSize->u16Height);
            return MI_ERR_VIF_INVALID_PARA;
        }
    }

    return s32Ret;
}

inline MI_S32 MI_VIF_CHECK_DevIdVaild(MI_VIF_DEV DevId)
{
    MI_S32       s32Ret            = MI_SUCCESS;
    MI_VIF_GROUP groupId           = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV   devIdPerGroup     = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_U32       u32GroupMaxDevNum = MI_VIF_PLATFORM_GetGroupMaxDevNum(groupId);

    if (DevId >= MI_VIF_MAX_DEV_NUM || devIdPerGroup >= u32GroupMaxDevNum)
    {
        DBG_ERR(265, "dev %d not support\n", DevId);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_VIF_CHECK_GroupCreateDevSupport(MI_VIF_DEV DevId)
{
    MI_S32       s32Ret  = MI_SUCCESS;
    MI_VIF_GROUP groupId = DevId / MI_VIF_MAX_DEV_PER_GROUP;

    if (MI_VIF_CHECK_DevIdVaild(DevId) != MI_SUCCESS)
    {
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    if (groupId >= MI_VIF_MAX_GROUP_NUM || g_pstVifModRes->stGroupRes[groupId].bCreate != TRUE)
    {
        DBG_ERR(295, "Group %d not create\n", groupId);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }

    return s32Ret;
}

inline MI_S32 MI_VIF_CHECK_GroupCreateDevPortSupport(MI_VIF_DEV DevId, MI_VIF_PORT u32PortId)
{
    MI_S32       s32Ret  = MI_SUCCESS;
    MI_VIF_GROUP groupId = DevId / MI_VIF_MAX_DEV_PER_GROUP;

    if (MI_VIF_CHECK_DevIdVaild(DevId) != MI_SUCCESS)
    {
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    if (groupId >= MI_VIF_MAX_GROUP_NUM || g_pstVifModRes->stGroupRes[groupId].bCreate != TRUE)
    {
        DBG_ERR(317, "Group %d not create\n", groupId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    if (MI_VIF_PLATFORM_OutputPortSupport(u32PortId) == FALSE)
    {
        DBG_ERR(324, "PortId %d, no support \n", u32PortId);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_VIF_CHECK_GroupAttr(MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GROUP GroupId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (GroupId >= MI_VIF_MAX_GROUP_NUM)
    {
        DBG_ERR(339, "group %d, no support \n", GroupId);
        return MI_ERR_VIF_INVALID_PARA;
    }

    if (_MI_VIF_CHECK_InterfaceValid(pstGroupAttr->eIntfMode) != MI_SUCCESS)
    {
        DBG_ERR(346, "group %d, IntfMode %d invaild\n", GroupId, pstGroupAttr->eIntfMode);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    if (_MI_VIF_CHECK_HdrValid(pstGroupAttr->eHDRType) != MI_SUCCESS)
    {
        DBG_ERR(352, "group %d, hdr %d invaild\n", GroupId, pstGroupAttr->eHDRType);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    if (_MI_VIF_CHECK_WorkModeValid(pstGroupAttr->eWorkMode) != MI_SUCCESS)
    {
        DBG_ERR(358, "group %d, workmode %d invaild\n", GroupId, pstGroupAttr->eWorkMode);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    if (_MI_VIF_CHECK_ClkEdgeValid(pstGroupAttr->eClkEdge) != MI_SUCCESS)
    {
        DBG_ERR(364, "group %d, ClkEdge %d invaild\n", GroupId, pstGroupAttr->eWorkMode);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    return s32Ret;
}

inline MI_S32 MI_VIF_CHECK_DestroyDevGroup(MI_VIF_GROUP GroupId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32DevId;

    if (GroupId >= MI_VIF_MAX_GROUP_NUM)
    {
        DBG_ERR(379, "group %d, check group support fail\n", GroupId);
        return MI_ERR_VIF_INVALID_PARA;
    }

    for (u32DevId = 0; u32DevId < MI_VIF_MAX_DEV_PER_GROUP; u32DevId++)
    {
        MI_VIF_IMPL_DevRes_t *pstDevRes = &g_pstVifModRes->stGroupRes[GroupId].stDevRes[u32DevId];

        if (pstDevRes->bEnable == TRUE)
        {
            DBG_ERR(389, "group %d, DevInGroup %d, still enable, need first disable all dev by MI_VIF_IMPL_DisableDev \n", GroupId,
                    u32DevId);
            s32Ret = MI_ERR_VIF_FAILED_DEVNOTDISABLE;
            break;
        }
    }

    return s32Ret;
}

MI_S32 MI_VIF_CHECK_DevAttr(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (MI_VIF_CHECK_GroupCreateDevSupport(DevId) != MI_SUCCESS)
    {
        DBG_ERR(406, "dev %d check groupcreate devsupport fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    if (MI_VIF_PLATFORM_DevPixelSupport(pstDevAttr->eInputPixel) == FALSE)
    {
        DBG_ERR(413, "Dev %d, inputpixel %d not support\n", DevId, pstDevAttr->eInputPixel);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    if (_MI_VIF_CHECK_RectValid(pstDevAttr->stInputRect.u16Width, pstDevAttr->stInputRect.u16Height) != MI_SUCCESS)
    {
        DBG_ERR(419, "Dev %d, check input rect invalid\n", DevId);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    if (_MI_VIF_CHECK_FieldValid(pstDevAttr->eField, pstDevAttr->eInputPixel) != MI_SUCCESS)
    {
        DBG_ERR(425, "Dev %d, check Field invalid\n", DevId);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    if (_MI_VIF_CHECK_HdnValid(pstDevAttr->bEnH2T1PMode, pstDevAttr->eInputPixel) != MI_SUCCESS)
    {
        DBG_ERR(431, "Dev %d, check bEnH2T1PMode invalid\n", DevId);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    return s32Ret;
}

MI_S32 MI_VIF_CHECK_EnableDev(MI_VIF_DEV DevId)
{
    MI_S32                  s32Ret        = MI_SUCCESS;
    MI_VIF_GROUP            groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes;

    if (MI_VIF_CHECK_GroupCreateDevSupport(DevId) != MI_SUCCESS)
    {
        DBG_ERR(448, "dev %d check groupcreate devsupport fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstGroupRes = &g_pstVifModRes->stGroupRes[groupId];

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_U32                  u32SubDevId    = groupId * MI_VIF_MAX_DEV_PER_GROUP + devIdPerGroup;

        if (pstSubDevRes->bEnable == FALSE)
        {
            if (_MI_VIF_CHECK_RectValid(pstSubDevRes->stDevAttr.stInputRect.u16Width, pstSubDevRes->stDevAttr.stInputRect.u16Height)
                != MI_SUCCESS)
            {
                DBG_ERR(466, "dev%d DevAttr input width %d, height %d, invalid, need MI_VIF_SetDevAttr first\n", u32SubDevId,
                        pstSubDevRes->stDevAttr.stInputRect.u16Width, pstSubDevRes->stDevAttr.stInputRect.u16Height);
                return MI_ERR_VIF_INVALID_PARA;
            }
        }
    }

    return s32Ret;
}

inline MI_S32 MI_VIF_CHECK_DisableDev(MI_VIF_DEV DevId, MI_BOOL *pbHavePortEnable)
{
    MI_S32                  s32Ret        = MI_SUCCESS;
    MI_VIF_GROUP            groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_PORT             u8PortId;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes;
    MI_VIF_IMPL_DevRes_t   *pstDevRes;

    if (MI_VIF_CHECK_GroupCreateDevSupport(DevId) != MI_SUCCESS)
    {
        DBG_ERR(490, "dev %d check groupcreate devsupport fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstGroupRes = &g_pstVifModRes->stGroupRes[groupId];
    pstDevRes   = &pstGroupRes->stDevRes[devIdPerGroup];

    if (pstGroupRes->bEnable == FALSE || pstDevRes->bEnable == FALSE)
    {
        DBG_WRN(499, "Group %d isEnable %d ,devIdPerGroup %d isEnable %d\n", groupId, pstGroupRes->bEnable, devIdPerGroup,
                pstDevRes->bEnable);
        return MI_VIF_DEV_ALREADY_DISABLE;
    }

    for (u8PortId = 0; u8PortId < MI_VIF_MAX_PORT_NUM; u8PortId++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u8PortId];

        if (pstPortRes->bEnable == TRUE)
        {
            *pbHavePortEnable = TRUE;
            break;
        }
    }

    return s32Ret;
}

MI_S32 MI_VIF_CHECK_EnableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_S32                  s32Ret        = MI_SUCCESS;
    MI_VIF_GROUP            groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes;
    MI_VIF_IMPL_DevRes_t   *pstDevRes;
    MI_VIF_IMPL_PortRes_t  *pstPortRes;

    if (MI_VIF_CHECK_GroupCreateDevPortSupport(DevId, PortId) != MI_SUCCESS)
    {
        DBG_ERR(530, "DevId %d, PortId %d no support \n", DevId, PortId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstGroupRes = &g_pstVifModRes->stGroupRes[groupId];
    pstDevRes   = &pstGroupRes->stDevRes[devIdPerGroup];
    pstPortRes  = &pstDevRes->stPortRes[PortId];

    if (!pstGroupRes->bEnable || !pstDevRes->bEnable)
    {
        DBG_ERR(541, "Group %d dev %d not enabled!\n", groupId, DevId);
        return MI_ERR_VIF_FAILED_DEVNOTENABLE;
    }

    if (pstPortRes->stOrgOutputPortAttr.stDestSize.u16Width == 0 || pstPortRes->stOrgOutputPortAttr.stDestSize.u16Height == 0)
    {
        DBG_ERR(549, "Dev %d port %d not set output attr!\n", DevId, PortId);
        return MI_ERR_VIF_FAILED_NOTCONFIG;
    }

    if (PortId == 1 && pstDevRes->stDevAttr.eField == E_MI_SYS_FIELDTYPE_BOTH)
    {
        DBG_ERR(558, "Dev%d Field is both, not support port1 out \n", DevId);
        return E_MI_VIF_ERR_INVALID_PORTID;
    }

    return s32Ret;
}

MI_S32 MI_VIF_CHECK_PortAttr(MI_VIF_DEV DevId, MI_VIF_PORT u32PortId, MI_VIF_OutputPortAttr_t *pstAttr)
{
    MI_S32                s32Ret        = MI_SUCCESS;
    MI_VIF_GROUP          groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV            devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_VIF_DevAttr_t     *pstDevCfgAttr;
    MI_SYS_WindowRect_t   stAfterHdnInputRect;

    if (MI_VIF_CHECK_GroupCreateDevPortSupport(DevId, u32PortId) != MI_SUCCESS)
    {
        DBG_ERR(586, "DevId %d, PortId %d no support \n", DevId, u32PortId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstDevRes     = &g_pstVifModRes->stGroupRes[groupId].stDevRes[devIdPerGroup];
    pstDevCfgAttr = &pstDevRes->stDevAttr;

    if (MI_VIF_PLATFORM_SupportCompress(pstAttr->eCompressMode) == FALSE)
    {
        DBG_ERR(596, "CompressMode %d not support\n", pstAttr->eCompressMode);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }

    if (MI_VIF_PLATFORM_OutputPortPixelSupport(u32PortId, pstAttr->ePixFormat) == FALSE)
    {
        DBG_ERR(602, "dev %d, port %d, outputpixel %d no support\n", DevId, u32PortId, pstAttr->ePixFormat);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }

    if (MI_VIF_PLATFORM_CompressRelyOnPixel(pstAttr->eCompressMode, pstDevCfgAttr->eInputPixel, pstAttr->ePixFormat) == FALSE)
    {
        DBG_ERR(609, "dev %d,port %d  CompressMode %d inputpixel outputpixel %d invaild\n", DevId, u32PortId, pstAttr->eCompressMode,
                pstDevCfgAttr->eInputPixel, pstAttr->ePixFormat);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }

    if (_MI_VIF_CHECK_FrameRateVaild(pstAttr->eFrameRate) != MI_SUCCESS)
    {
        DBG_ERR(616, "DevId %d PortId %d, FrameRate %d invaild\n", DevId, u32PortId, pstAttr->eFrameRate);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    stAfterHdnInputRect = pstDevCfgAttr->stInputRect;
    if (pstDevCfgAttr->bEnH2T1PMode == TRUE)
    {
        stAfterHdnInputRect.u16Width = pstDevCfgAttr->stInputRect.u16Width / 2;
    }

    if (pstDevCfgAttr->eField == E_MI_SYS_FIELDTYPE_BOTH)
    {
        if (u32PortId == 0)
        {
            pstAttr->ePixFormat = pstDevCfgAttr->eInputPixel;
        }
        else
        {
            DBG_ERR(638, "Dev %d Field is both, not support port1 out \n", DevId);
            s32Ret = MI_ERR_VIF_INVALID_PARA;
        }
    }

    if (MI_VIF_CHECK_IsYuv422(pstDevCfgAttr->eInputPixel) == TRUE && MI_VIF_CHECK_IsBayer(pstAttr->ePixFormat) == TRUE
        && MI_VIF_PLATFORM_SupportYuv2Bayer() == FALSE)
    {
        DBG_ERR(647, "DevId %d PortId %d not support Yuv2Bayer, inputpixel %d, outputpixel %d\n", DevId, u32PortId,
                pstDevCfgAttr->eInputPixel, pstAttr->ePixFormat);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    if (_MI_VIF_CHECK_CapRectVaild(u32PortId, &pstAttr->stCapRect, &stAfterHdnInputRect) != MI_SUCCESS)
    {
        DBG_ERR(655, "dev %d, port %d, check CapRect w/h %dx%d invalid\n", DevId, u32PortId, pstAttr->stCapRect.u16Width,
                pstAttr->stCapRect.u16Height);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    if (_MI_VIF_CHECK_DestSizeVaild(u32PortId, &pstAttr->stDestSize, &pstAttr->stCapRect) != MI_SUCCESS)
    {
        DBG_ERR(662, "dev %d, port %d, check DestSize w/h %dx%d invalid\n", DevId, u32PortId, pstAttr->stCapRect.u16Width,
                pstAttr->stCapRect.u16Height);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    return s32Ret;
}

MI_S32 MI_VIF_CHECK_BufferListAvailable(MI_VIF_DEV u32DevId, MI_VIF_PORT u32PortId, MI_PHY *phyAddr)
{
    MI_U8                  u8SkipBufferCnt    = 0;
    MI_U8                  u8ValidBufferCnt   = 0;
    MI_VIF_GROUP           u32VifGroup        = u32DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV             u32VifDevIdInGroup = u32DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_DevRes_t  *pstDevRes          = &g_pstVifModRes->stGroupRes[u32VifGroup].stDevRes[u32VifDevIdInGroup];
    MI_VIF_IMPL_PortRes_t *pstPortRes         = &pstDevRes->stPortRes[u32PortId];
    MI_S32                 s32Ret             = MI_SUCCESS;

    if (!CAM_OS_LIST_EMPTY(&pstPortRes->stBufferListHead))
    {
        struct CamOsListHead_t *pos = NULL;
        struct CamOsListHead_t *n   = NULL;

        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstPortRes->stBufferListHead)
        {
            MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo = CAM_OS_CONTAINER_OF(pos, MI_VIF_IMPL_BufferInfo_t, stBufferListNode);

            if (pstVifBufferInfo)
            {
                if (pstVifBufferInfo->bSkipFrame == TRUE)
                {
                    u8SkipBufferCnt++;
                }
                else
                {
                    u8ValidBufferCnt++;
                }
            }
        }
    }

    if (u8SkipBufferCnt + u8ValidBufferCnt >= MI_VIF_FIFO_SIZE)
    {
        MI_VIF_DEV_DBG(u32DevId, MI_VIF_DBG_DEV, 707, "dev:%d, port:%d, not queue addr, already max VIF_FIFO_SIZE %u \n", u32DevId,
                       u32PortId, u8SkipBufferCnt + u8ValidBufferCnt, MI_VIF_FIFO_SIZE);
        return MI_ERR_VIF_BUF_FULL;
    }

    if (*phyAddr == 0)
    {
        if (u8SkipBufferCnt >= MI_VIF_MAX_SKIP_BUFFER)
        {
            MI_VIF_DEV_DBG(u32DevId, MI_VIF_DBG_DEV, 719, "dev:%d, port:%d, not queue skip addr, SkipAddressCnt:%d \n", u32DevId, u32PortId,
                           u8SkipBufferCnt);
            return MI_ERR_VIF_BUF_FULL;
        }
        pstPortRes->u64Addr0Cnt++;
    }

    return s32Ret;
}

inline MI_S32 MI_VIF_CHECK_AllPortbEn(MI_VIF_DEV DevId, MI_BOOL bEn, MI_BOOL *pbEnStatus)
{
    MI_VIF_GROUP          groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV            devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_DevRes_t *pstSubDevRes  = &g_pstVifModRes->stGroupRes[groupId].stDevRes[devIdPerGroup];
    MI_U32                u32PortIndex;

    MI_VIF_CHECK_POINTER(738, pbEnStatus);

    *pbEnStatus = TRUE;
    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes = &pstSubDevRes->stPortRes[u32PortIndex];

        if (pstPortRes->bEnable != bEn)
        {
            *pbEnStatus = FALSE;
            break;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_CHECK_OutputBuffInfo(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    MI_U32                  u32PortIndex;
    MI_VIF_GROUP            groupId       = pstDevRes->u8DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = pstDevRes->u8DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];

        for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
        {
            MI_VIF_IMPL_PortRes_t        *pstSubDevPortRes    = &pstSubDevRes->stPortRes[u32PortIndex];
            MI_VIF_IMPL_CommonBuffInfo_t *pstOutputBufferInfo = &pstSubDevPortRes->stOutputBufferInfo;
            MHal_VIF_WorkMode_e           eVifWorkMode        = (pstSubDevPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
                                                                    ? E_MHAL_VIF_WORK_MODE_REALTIME
                                                                    : E_MHAL_VIF_WORK_MODE_FRAMEMODE;

            if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex])
            {
                MI_SYS_FrameData_PhySignalType eInferPhylayoutType;

                if (eVifWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE && pstGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
                {
                    if (pstSubDevPortRes->stOutputPortAttr.stDestSize.u16Height != pstOutputBufferInfo->u16BuffHeight / 2)
                    {
                        DBG_WRN(791, "Dev%d, port %d HDR FRAME mode Invalid output buffer height config %d, buff %d !!!\n",
                                pstSubDevRes->u8DevId, u32PortIndex, pstSubDevPortRes->stOutputPortAttr.stDestSize.u16Height,
                                pstOutputBufferInfo->u16BuffHeight);
                        pstOutputTask->bRewindOutputPortBuf[u32PortIndex] = TRUE;
                        return MI_ERR_VIF_INVALID_PARA;
                    }
                }
                else
                {
                    if (pstSubDevPortRes->stOutputPortAttr.stDestSize.u16Height != pstOutputBufferInfo->u16BuffHeight)
                    {
                        DBG_WRN(805, "Dev%d, port %d Invalid output buffer height config %d, buff %d!!!\n", pstSubDevRes->u8DevId,
                                u32PortIndex, pstSubDevPortRes->stOutputPortAttr.stDestSize.u16Height, pstOutputBufferInfo->u16BuffHeight);
                        pstOutputTask->bRewindOutputPortBuf[u32PortIndex] = TRUE;
                        return MI_ERR_VIF_INVALID_PARA;
                    }
                }

                if (pstSubDevPortRes->stOutputPortAttr.stDestSize.u16Width != pstOutputBufferInfo->u16BuffWidth
                    || pstSubDevPortRes->stOutputPortAttr.ePixFormat != pstOutputBufferInfo->eBuffPixel
                    || pstSubDevPortRes->stOutputPortAttr.eCompressMode != pstOutputBufferInfo->eCompressMode)
                {
                    DBG_WRN(821, "Dev%d, port %d Invalid output buffer width/pixelformat/compress for VIF output buf!!!\n",
                            pstSubDevRes->u8DevId, u32PortIndex);
                    pstOutputTask->bRewindOutputPortBuf[u32PortIndex] = TRUE;
                    return MI_ERR_VIF_INVALID_PARA;
                }

                eInferPhylayoutType = (eVifWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE) ? NORMAL_FRAME_DATA : REALTIME_FRAME_DATA;

                if (pstOutputBufferInfo->ePhylayoutType != eInferPhylayoutType
                    || (pstSubDevPortRes->u8LastPhylayoutType != 0xff
                        && pstSubDevPortRes->u8LastPhylayoutType != pstOutputBufferInfo->ePhylayoutType))
                {
                    DBG_WRN(840, "Dev%d, port %d ePhylayoutType change!!! cur:%d sys:%d last:%d\n", pstSubDevRes->u8DevId, u32PortIndex,
                            eInferPhylayoutType, pstOutputBufferInfo->ePhylayoutType, pstSubDevPortRes->u8LastPhylayoutType);
                    pstOutputTask->bRewindOutputPortBuf[u32PortIndex] = TRUE;
                    return MI_ERR_VIF_INVALID_PARA;
                }

                pstSubDevPortRes->u8LastPhylayoutType = eInferPhylayoutType;
            }
        }
    }

    return s32Ret;
}

MI_BOOL MI_VIF_CHECK_CanUnmask(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_BOOL                 bCanUnmask        = TRUE;
    MI_U64                  u64SideBandMsg    = 0;
    MI_U64                  u64SideBandMsgType;
    MI_U32                  u32IspEnqueue = 0;
    MI_VIF_GROUP            groupId       = pstDevRes->u8DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = pstDevRes->u8DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];

        if (pstSubDevRes->bNeedVifUnmask == TRUE)
        {
            if (pstOutputTask->pastOutputPortBufInfo[0] && pstOutputTask->pastOutputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME
                && pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.ePhylayoutType == REALTIME_FRAME_DATA)
            {
                mi_sys_GetOutputPortSidebandMsg(pstDevRes->hMiDev, pstOutputTask->u32ChnId, 0, 0, &u64SideBandMsg);
                u64SideBandMsgType = u64SideBandMsg >> MI_VIF_SIDEBAND_TYPE_SHIFT;
                if (u64SideBandMsgType == MI_VIF_SIDEBAND_TYPE_ISP_ENQUEUE)
                {
                    u32IspEnqueue = u64SideBandMsg & 0x1;
                }
                bCanUnmask = u32IspEnqueue;
            }
        }
    }

    return bCanUnmask;
}

MI_BOOL MI_VIF_CHECK_ParamChange(MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_BOOL bChange = FALSE;
    MI_U32  u32GroupId;
    MI_U32  u32DevPerGroup;
    MI_U32  u32PortIndex;

    MI_VIF_TRANS_GetDevIdGroupIdFromModuleDevId(pstDevRes->u8DevId, &u32GroupId, &u32DevPerGroup);

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        MI_VIF_IMPL_PortRes_t     *pstPortRes           = &pstDevRes->stPortRes[u32PortIndex];
        MI_VIF_OutputPortAttr_t   *pstOrgOutputPortAttr = &pstPortRes->stOrgOutputPortAttr;
        MI_VIF_OutputPortAttr_t   *pstOutputPortAttr    = &pstPortRes->stOutputPortAttr;
        MI_VIF_IMPL_PortCtlAttr_t *pstPortCtlAttr =
            &g_pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32GroupId].stDevCtlAttr[u32DevPerGroup].stPortCtlAttr[u32PortIndex];

        if (pstPortRes->stBindSetting.u32BindMode != E_MI_SYS_BIND_TYPE_REALTIME && pstPortCtlAttr->u8CompressMode == 0xff
            && pstOrgOutputPortAttr->eCompressMode != pstOutputPortAttr->eCompressMode)
        {
            DBG_WRN(917, "Dev%d, port %d eCompressMode param change!!!\n", pstDevRes->u8DevId, u32PortIndex);
            bChange = TRUE;
            break;
        }

        if (pstOrgOutputPortAttr->ePixFormat != pstOutputPortAttr->ePixFormat)
        {
            DBG_WRN(925, "Dev%d, port %d pixelformat param change!!!\n", pstDevRes->u8DevId, u32PortIndex);
            bChange = TRUE;
            break;
        }

        if (pstOrgOutputPortAttr->stDestSize.u16Width != pstOutputPortAttr->stDestSize.u16Width
            || pstOrgOutputPortAttr->stDestSize.u16Height != pstOutputPortAttr->stDestSize.u16Height)
        {
            DBG_WRN(934, "Dev%d, port %d output destsize param change !!!\n", pstDevRes->u8DevId, u32PortIndex);
            bChange = TRUE;
            break;
        }
    }

    return bChange;
}

MI_S32 MI_VIF_CHECK_EnqueueInfo(MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_S32  s32Ret          = MI_SUCCESS;
    MI_BOOL bAllPortDisable = FALSE;

    if (pstDevRes->bEnable == FALSE)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 964, "dev %d enable %d \n", pstDevRes->u8DevId, pstDevRes->bEnable);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    MI_VIF_CHECK_AllPortbEn(pstDevRes->u8DevId, FALSE, &bAllPortDisable);
    if (bAllPortDisable == TRUE)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 973, "dev %d all port disable \n", pstDevRes->u8DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    if (MI_VIF_CHECK_ParamChange(pstDevRes) == TRUE)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 980, "dev %d output param change, drop\n", pstDevRes->u8DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_BOOL MI_VIF_CHECK_IsFrameMode(mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_BOOL bPortHaveFrameMode = FALSE;
    MI_U32  u32PortIndex;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] && !pstOutputTask->bRewindOutputPortBuf[u32PortIndex])
        {
            if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE
                || (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_FRAME
                    && pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA))
            {
                bPortHaveFrameMode = TRUE;
                break;
            }
        }
    }

    return bPortHaveFrameMode;
}

#endif
