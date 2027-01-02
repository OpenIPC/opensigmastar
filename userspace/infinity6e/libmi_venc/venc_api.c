#define MI_MODULE_NAME "venc"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_venc_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_sys.h"
#include "mi_venc.h"
#include "mi_print.h"
#include "mi_syscall.h"
#include "venc_ioctl.h"

typedef struct _MI_VENC_RingPoolInfo_s
{
    MI_HANDLE hHandle;
    MI_S32 s32Fd;
    MI_PHY PA;
    void *VA;
    MI_U32 u32Size;
} _MI_VENC_RingPoolInfo_t;

typedef struct _MI_VENC_UsrChnInfo_s
{
    _MI_VENC_RingPoolInfo_t stRingPoolInfo;
    MI_U32 u32ChnFrameSliceId;
    MI_BOOL bLockInit;
    CamOsMutex_t stMutex;
    CamOsMutex_t stCustomMapMutex;
    CamOsMutex_t stFrameHistoMutex;
} _MI_VENC_UsrChnInfo_t;

typedef struct MI_VENC_CustomMapInfo_s
{
    MI_BOOL bEnabelHistoStaticInfo;
    MI_U32 u32MaxCustMapSize;
    MI_PHY phyAddr[2];
    void *virAddr[2];
    MI_BOOL bAvailable[2];
} _MI_VENC_CustomMapInfo_t;

static _MI_VENC_UsrChnInfo_t _astUsrChnInfo[16];
static _MI_VENC_CustomMapInfo_t _astCustomMap[16];
static MI_VENC_FrameHistoStaticInfo_t _astFrameHistoStaticInfo[16];

MI_MODULE_DEFINE()

MI_S32 MI_VENC_GetChnDevid(MI_VENC_CHN VeChn, MI_U32 *pu32Devid)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetChnDevid_t stGetChnDevid;

    if (pu32Devid == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (VeChn < 0 || VeChn > 15)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    memset(&stGetChnDevid, 0, sizeof(MI_VENC_GetChnDevid_t));
    stGetChnDevid.VeChn = VeChn;
    *pu32Devid = -1;
    s32Ret = MI_SYSCALL(MI_VENC_GET_CHN_DEVID, &stGetChnDevid);
    if (s32Ret == MI_SUCCESS)
    {
        *pu32Devid = stGetChnDevid.u32DevId;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetModParam(MI_VENC_ModParam_t *pstModParam)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_ModParam_t stSetModParam;

    memset(&stSetModParam, 0, sizeof(MI_VENC_ModParam_t));
    stSetModParam = *pstModParam;
    s32Ret = MI_SYSCALL(MI_VENC_SET_MOD_PARAM, &stSetModParam.eVencModType);
    return s32Ret;
}

MI_S32 MI_VENC_GetModParam(MI_VENC_ModParam_t *pstModParam)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_ModParam_t stGetModParam;

    memset(&stGetModParam, 0, sizeof(MI_VENC_ModParam_t));
    s32Ret = MI_SYSCALL(MI_VENC_GET_MOD_PARAM, &stGetModParam.eVencModType);
    return s32Ret;
}

MI_S32 MI_VENC_CreateChn(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_CreateChn_t stCreateChn;

    if (VeChn < 0 || VeChn > 15)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    /* The locks stay when the channel goes: another thread may still use them. */
    if (_astUsrChnInfo[VeChn].bLockInit == 0)
    {
        CamOsMutexInit(&_astUsrChnInfo[VeChn].stMutex);
        CamOsMutexInit(&_astUsrChnInfo[VeChn].stCustomMapMutex);
        CamOsMutexInit(&_astUsrChnInfo[VeChn].stFrameHistoMutex);
        _astUsrChnInfo[VeChn].bLockInit = 1;
    }
    if (pstAttr == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stCreateChn, 0, sizeof(MI_VENC_CreateChn_t));
    stCreateChn.VeChn = VeChn;
    stCreateChn.stAttr = *pstAttr;
    s32Ret = MI_SYSCALL(MI_VENC_CREATE_CHN, &stCreateChn);
    if (s32Ret == MI_SUCCESS)
    {
        _astUsrChnInfo[VeChn].stRingPoolInfo.hHandle = 0;
        _astUsrChnInfo[VeChn].stRingPoolInfo.PA = 0;
        _astUsrChnInfo[VeChn].stRingPoolInfo.u32Size = 0;
        _astUsrChnInfo[VeChn].stRingPoolInfo.VA = NULL;
    }
    if (s32Ret == MI_ERR_VENC_EXIST)
    {
        s32Ret = 0;
    }
    _astUsrChnInfo[VeChn].u32ChnFrameSliceId = 0;
    return s32Ret;
}

MI_S32 MI_VENC_DupChn(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (VeChn < 0 || VeChn > 15)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    if (s32Ret == MI_SUCCESS)
    {
        _astUsrChnInfo[VeChn].stRingPoolInfo.hHandle = 0;
        _astUsrChnInfo[VeChn].stRingPoolInfo.PA = 0;
        _astUsrChnInfo[VeChn].stRingPoolInfo.u32Size = 0;
        _astUsrChnInfo[VeChn].stRingPoolInfo.VA = NULL;
    }
    s32Ret = MI_VENC_StartRecvPic(VeChn);
    return s32Ret;
}

MI_S32 MI_VENC_FreeCustomMap(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_S32 s32CustMapIdx = 0;

    if (VeChn < 0 || VeChn > 15)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    if (CamOsMutexLock(&_astUsrChnInfo[VeChn].stCustomMapMutex) != 0)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    for (s32CustMapIdx = 0; s32CustMapIdx <= 1; s32CustMapIdx++)
    {
        if (_astCustomMap[VeChn].virAddr[s32CustMapIdx] != NULL)
        {
            s32Ret = MI_SYS_Munmap(_astCustomMap[VeChn].virAddr[s32CustMapIdx], _astCustomMap[VeChn].u32MaxCustMapSize);
            if (s32Ret != MI_SUCCESS)
            {
                CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stCustomMapMutex);
                return s32Ret;
            }
        }
        _astCustomMap[VeChn].virAddr[s32CustMapIdx] = NULL;
        _astCustomMap[VeChn].phyAddr[s32CustMapIdx] = 0;
        _astCustomMap[VeChn].bAvailable[s32CustMapIdx] = 0;
    }
    CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stCustomMapMutex);
    return s32Ret;
}

MI_S32 MI_VENC_DestroyChn(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_CHN stDestroyChn = 0;

    if (VeChn < 0 || VeChn > 15)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    stDestroyChn = VeChn;
    MI_VENC_FreeCustomMap(VeChn);
    if (CamOsMutexLock(&_astUsrChnInfo[VeChn].stMutex) != 0)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    if (_astUsrChnInfo[VeChn].stRingPoolInfo.VA != NULL)
    {
        MI_SYS_FlushInvCache(_astUsrChnInfo[VeChn].stRingPoolInfo.VA, _astUsrChnInfo[VeChn].stRingPoolInfo.u32Size);
        s32Ret = MI_SYS_Munmap(_astUsrChnInfo[VeChn].stRingPoolInfo.VA, _astUsrChnInfo[VeChn].stRingPoolInfo.u32Size);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stMutex);
            return -1;
        }
    }
    _astUsrChnInfo[VeChn].stRingPoolInfo.hHandle = 0;
    _astUsrChnInfo[VeChn].stRingPoolInfo.PA = 0;
    _astUsrChnInfo[VeChn].stRingPoolInfo.u32Size = 0;
    _astUsrChnInfo[VeChn].stRingPoolInfo.VA = NULL;
    s32Ret = MI_SYSCALL(MI_VENC_DESTROY_CHN, &stDestroyChn);
    CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stMutex);
    _astUsrChnInfo[VeChn].u32ChnFrameSliceId = 0;
    return s32Ret;
}

MI_S32 MI_VENC_ResetChn(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_CHN stResetChn = 0;

    stResetChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_RESET_CHN, &stResetChn);
    return s32Ret;
}

MI_S32 MI_VENC_StartRecvPic(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_CHN stStartRecvPic = 0;

    stStartRecvPic = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_START_RECV_PIC, &stStartRecvPic);
    return s32Ret;
}

MI_S32 MI_VENC_StartRecvPicEx(MI_VENC_CHN VeChn, MI_VENC_RecvPicParam_t *pstRecvParam)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_StartRecvPicEx_t stStartRecvPicEx;

    if (pstRecvParam == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stStartRecvPicEx, 0, sizeof(MI_VENC_StartRecvPicEx_t));
    stStartRecvPicEx.VeChn = VeChn;
    stStartRecvPicEx.stRecvParam.s32RecvPicNum = pstRecvParam->s32RecvPicNum;
    s32Ret = MI_SYSCALL(MI_VENC_START_RECV_PIC_EX, &stStartRecvPicEx);
    return s32Ret;
}

MI_S32 MI_VENC_StopRecvPic(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_U32 cnt = 0;
    MI_VENC_CHN stStopRecvPic = 0;

    stStopRecvPic = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_STOP_RECV_PIC, &stStopRecvPic);
    while (s32Ret == MI_ERR_VENC_BUSY && cnt <= 99)
    {
        s32Ret = MI_SYSCALL(MI_VENC_STOP_RECV_PIC, &stStopRecvPic);
        CamOsMsSleep(10);
        cnt++;
    }
    return s32Ret;
}

MI_S32 MI_VENC_Query(MI_VENC_CHN VeChn, MI_VENC_ChnStat_t *pstStat)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_Query_t stQuery;

    if (pstStat == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stQuery, 0, sizeof(MI_VENC_Query_t));
    stQuery.VeChn = VeChn;
    stQuery.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_QUERY, &stQuery);
    if (s32Ret == MI_SUCCESS)
    {
        *pstStat = stQuery.stStat;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetChnAttr(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetChnAttr_t stSetChnAttr;

    if (pstAttr == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetChnAttr, 0, sizeof(MI_VENC_SetChnAttr_t));
    stSetChnAttr.VeChn = VeChn;
    stSetChnAttr.stAttr = *pstAttr;
    s32Ret = MI_SYSCALL(MI_VENC_SET_CHN_ATTR, &stSetChnAttr);
    return s32Ret;
}

MI_S32 MI_VENC_GetChnAttr(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetChnAttr_t stGetChnAttr;

    if (pstAttr == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetChnAttr, 0, sizeof(MI_VENC_GetChnAttr_t));
    stGetChnAttr.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_CHN_ATTR, &stGetChnAttr);
    if (s32Ret == MI_SUCCESS)
    {
        *pstAttr = stGetChnAttr.stAttr;
    }
    return s32Ret;
}

MI_S32 _MI_VENC_ParseNalu(MI_VENC_ModType_e eModType, MI_VENC_Stream_t *pstStream, MI_U8 *pData)
{
    MI_U32 u32ParseLen;
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstStream == NULL || pData == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    u32ParseLen = pstStream->pstPack->u32Len;
    if (u32ParseLen > 1800)
    {
        u32ParseLen = 1800;
    }
    if (eModType == E_MI_VENC_MODTYPE_H264E)
    {
        {
            MI_U32 u32Code = -1;
            MI_U8 u8NaluType;
            MI_U32 i;
            MI_U32 u32Idx = 0;
            MI_BOOL bFoundLastNalu = 0;
            if (u32ParseLen <= 3)
            {
                pstStream->pstPack->stDataType.eH264EType = E_MI_VENC_H264E_NALU_MAX;
                return 0;
            }
            u32Code = (((*pData) << 16) | (pData[1] << 8)) | pData[2];
            for (i = 0; i < (u32ParseLen - 4) && bFoundLastNalu == 0; i++)
            {
                u32Code = (u32Code << 8) + (pData[i + 3]);
                if (u32Code == 1)
                {
                    u8NaluType = (pData[i + 4]) & 31;
                }
                else
                {
                    if ((u32Code & ~ 255) != 256)
                    {
                        continue;
                    }
                    u8NaluType = (MI_U8)u32Code & 31;
                }
                switch (u8NaluType)
                {
                    case 1:
                    case 5:
                        bFoundLastNalu = 1;
                        break;
                    case 2:
                    case 3:
                    case 4:
                    case 9:
                    case 10:
                    case 11:
                    case 12:
                    case 13:
                    default:
                        bFoundLastNalu = 1;
                        s32Ret = MI_ERR_VENC_UNDEFINED;
                        break;
                    case 6:
                    case 7:
                    case 8:
                    case 14:
                        break;
                }
                if (bFoundLastNalu == 1)
                {
                    pstStream->pstPack->stDataType.eH264EType = u8NaluType;
                    pstStream->pstPack->asackInfo[u32Idx].u32PackLength = pstStream->pstPack->u32Len - i;
                }
                pstStream->pstPack->asackInfo[u32Idx].stPackType.eH264EType = u8NaluType;
                pstStream->pstPack->asackInfo[u32Idx].u32PackOffset = i;
                if (u32Idx != 0)
                {
                    pstStream->pstPack->asackInfo[u32Idx - 1].u32PackLength = pstStream->pstPack->asackInfo[u32Idx].u32PackOffset - (pstStream->pstPack->asackInfo[u32Idx - 1].u32PackOffset);
                }
                u32Code = -1;
                u32Idx++;
                if (u32Idx > 7)
                {
                    DBG_ERR(556, "seq:%d, too much NALU in one frame\n", pstStream->u32Seq);
                    break;
                }
            }
            pstStream->pstPack->u32DataNum = u32Idx;
        }
    }
    else if (eModType == E_MI_VENC_MODTYPE_H265E)
    {
        {
            MI_U32 u32Code = -1;
            MI_U8 u8NaluType;
            MI_U32 i;
            MI_U32 u32Idx = 0;
            MI_BOOL bFoundLastNalu = 0;
            if (u32ParseLen <= 3)
            {
                pstStream->pstPack->stDataType.eH264EType = 40;
                return 0;
            }
            u32Code = (((*pData) << 16) | (pData[1] << 8)) | pData[2];
            for (i = 0; i < (u32ParseLen - 4) && bFoundLastNalu == 0; i++)
            {
                u32Code = (u32Code << 8) + (pData[i + 3]);
                if (u32Code == 1)
                {
                    u8NaluType = (pData[i + 4] & 0x7e) >> 1;
                }
                else
                {
                    if ((u32Code & ~ 255) != 256)
                    {
                        continue;
                    }
                    u8NaluType = ((MI_U8)(u32Code >> 1)) & 63;
                }
                switch (u8NaluType)
                {
                    case 0:
                    case 1:
                    case 2:
                        u8NaluType = 1;
                        bFoundLastNalu = 1;
                        break;
                    case 19:
                        bFoundLastNalu = 1;
                        break;
                    case 3:
                    case 4:
                    case 5:
                    case 6:
                    case 7:
                    case 8:
                    case 9:
                    case 10:
                    case 11:
                    case 12:
                    case 13:
                    case 14:
                    case 15:
                    case 16:
                    case 17:
                    case 18:
                    case 20:
                    case 21:
                    case 22:
                    case 23:
                    case 24:
                    case 25:
                    case 26:
                    case 27:
                    case 28:
                    case 29:
                    case 30:
                    case 31:
                    case 35:
                    case 36:
                    case 37:
                    case 38:
                    default:
                        bFoundLastNalu = 1;
                        s32Ret = MI_ERR_VENC_UNDEFINED;
                        break;
                    case 32:
                    case 33:
                    case 34:
                    case 39:
                        break;
                }
                if (bFoundLastNalu == 1)
                {
                    pstStream->pstPack->stDataType.eH264EType = u8NaluType;
                    pstStream->pstPack->asackInfo[u32Idx].u32PackLength = pstStream->pstPack->u32Len - i;
                }
                pstStream->pstPack->asackInfo[u32Idx].stPackType.eH264EType = u8NaluType;
                pstStream->pstPack->asackInfo[u32Idx].u32PackOffset = i;
                if (u32Idx != 0)
                {
                    pstStream->pstPack->asackInfo[u32Idx - 1].u32PackLength = pstStream->pstPack->asackInfo[u32Idx].u32PackOffset - (pstStream->pstPack->asackInfo[u32Idx - 1].u32PackOffset);
                }
                u32Code = -1;
                u32Idx++;
                if (u32Idx > 7)
                {
                    DBG_ERR(633, "seq:%d, too much NALU in one frame\n", pstStream->u32Seq);
                    break;
                }
            }
            pstStream->pstPack->u32DataNum = u32Idx;
        }
    }
    return s32Ret;
}

MI_S32 MI_VENC_GetStream(MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret;
    MI_U32 u32Devid;
    MI_U32 i = 0;
    MI_VENC_ModType_e eModType = 0;
    MI_VENC_RingPoolGetHeadRecord_t stRingPoolRecord;
    void *pVirAddr;
    MI_VENC_GetStream_t stGetStream;
    MI_VENC_ReleaseStream_t stReleaseStream;
    MI_VENC_RingPoolGetInfo_t stRingPoolInfo;
    MI_VENC_RingPoolGetHandle_t stRingPoolHandle;

    if (pstStream == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (s32MilliSec < -1)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    s32Ret = MI_VENC_GetChnDevid(VeChn, &u32Devid);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (pstStream->pstPack == NULL || pstStream->u32PackCount == 0)
    {
        pstStream->u32Seq = 671;
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstStream == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetStream, 0, sizeof(MI_VENC_GetStream_t));
    stGetStream.VeChn = VeChn;
    if (pstStream == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stReleaseStream, 0, sizeof(MI_VENC_ReleaseStream_t));
    stReleaseStream.VeChn = VeChn;
    if (CamOsMutexLock(&_astUsrChnInfo[VeChn].stMutex) != 0)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    memset(&stRingPoolInfo, 0, sizeof(MI_VENC_RingPoolGetInfo_t));
    memset(&stRingPoolHandle, 0, sizeof(MI_VENC_RingPoolGetHandle_t));
    stRingPoolHandle.u32ChnId = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_STREAM, &stRingPoolHandle);
    if (s32Ret != MI_SUCCESS)
    {
        pstStream->u32Seq = 690;
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stMutex);
        return s32Ret;
    }
    if (_astUsrChnInfo[VeChn].stRingPoolInfo.hHandle == 0)
    {
        _astUsrChnInfo[VeChn].stRingPoolInfo.hHandle = stRingPoolHandle.hHandle;
    }
    else
    {
        if (_astUsrChnInfo[VeChn].stRingPoolInfo.hHandle != stRingPoolHandle.hHandle)
        {
            if (_astUsrChnInfo[VeChn].stRingPoolInfo.VA != NULL)
            {
                s32Ret = MI_SYS_Munmap(_astUsrChnInfo[VeChn].stRingPoolInfo.VA, _astUsrChnInfo[VeChn].stRingPoolInfo.u32Size);
                if (s32Ret != MI_SUCCESS)
                {
                    CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stMutex);
                    return -1;
                }
            }
            _astUsrChnInfo[VeChn].stRingPoolInfo.VA = NULL;
            _astUsrChnInfo[VeChn].stRingPoolInfo.u32Size = 0;
        }
        _astUsrChnInfo[VeChn].stRingPoolInfo.hHandle = stRingPoolHandle.hHandle;
    }
    if (_astUsrChnInfo[VeChn].stRingPoolInfo.VA == NULL)
    {
        stRingPoolInfo.hHandle = _astUsrChnInfo[VeChn].stRingPoolInfo.hHandle;
        s32Ret = MI_SYSCALL(MI_VENC_RING_POOL_GET_INFO, &stRingPoolInfo);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stMutex);
            return -1;
        }
        _astUsrChnInfo[VeChn].stRingPoolInfo.PA = stRingPoolInfo.PA;
        _astUsrChnInfo[VeChn].stRingPoolInfo.u32Size = stRingPoolInfo.u32Length;
        s32Ret = MI_SYS_Mmap(stRingPoolInfo.PA, stRingPoolInfo.u32Length, &_astUsrChnInfo[VeChn].stRingPoolInfo.VA, 1);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stMutex);
            return -1;
        }
        MI_SYS_FlushInvCache(_astUsrChnInfo[VeChn].stRingPoolInfo.VA, stRingPoolInfo.u32Length);
    }
    stRingPoolRecord.u32MaxMsToWait = s32MilliSec;
    stRingPoolRecord.hHandle = _astUsrChnInfo[VeChn].stRingPoolInfo.hHandle;
    do
    {
        s32Ret = MI_SYSCALL(MI_VENC_RING_POOL_GET_HEAD_RECORD, &stRingPoolRecord);
        if (s32Ret == MI_SUCCESS)
        {
            pVirAddr = _astUsrChnInfo[VeChn].stRingPoolInfo.VA + (stRingPoolRecord.PA - _astUsrChnInfo[VeChn].stRingPoolInfo.PA);
            MI_SYS_FlushInvCache(pVirAddr, stRingPoolRecord.u32Length);
            pstStream->hMiSys = (MI_SYS_BUF_HANDLE)pVirAddr;
            pstStream->u32Seq = stRingPoolRecord.u64SeqNum;
            eModType = (stRingPoolRecord.u64ExtFlags >> 1) & 7;
            if ((stRingPoolRecord.u64ExtFlags & 1) != 0)
            {
                pstStream->pstPack[i].bFrameEnd = 1;
                _astUsrChnInfo[VeChn].u32ChnFrameSliceId++;
                pstStream->pstPack[i].asackInfo[0].u32SliceId = _astUsrChnInfo[VeChn].u32ChnFrameSliceId;
                _astUsrChnInfo[VeChn].u32ChnFrameSliceId = 0;
                if (eModType == E_MI_VENC_MODTYPE_H264E)
                {
                    pstStream->stH264Info.eRefType = (stRingPoolRecord.u64ExtFlags >> 4) & 7;
                }
                else if (eModType == E_MI_VENC_MODTYPE_H265E)
                {
                    pstStream->stH264Info.u32Intra4MbNum = (stRingPoolRecord.u64ExtFlags >> 4) & 7;
                }
            }
            else
            {
                _astUsrChnInfo[VeChn].u32ChnFrameSliceId++;
                pstStream->pstPack[i].asackInfo[0].u32SliceId = _astUsrChnInfo[VeChn].u32ChnFrameSliceId;
                pstStream->pstPack[i].bFrameEnd = 0;
            }
            pstStream->pstPack[i].phyAddr = stRingPoolRecord.PA;
            pstStream->pstPack[i].pu8Addr = pVirAddr;
            pstStream->pstPack[i].u32Offset = 0;
            pstStream->pstPack[i].u32Len = stRingPoolRecord.u32Length;
            pstStream->pstPack[i].u64PTS = stRingPoolRecord.u64Pts;
            pstStream->pstPack[i].u32DataNum = 0;
            if (stRingPoolRecord.bEndOfStream != 0)
            {
                pstStream->pstPack[i].bFrameEnd |= 2;
            }
            if (i != 0)
            {
                continue;
            }
            s32Ret = MI_SYSCALL(MI_VENC_GET_STREAM_11, &stGetStream);
            if (s32Ret != MI_SUCCESS)
            {
                MI_SYSCALL(MI_VENC_RING_POOL_GET_HEAD_RECORD_73, &stRingPoolRecord.hHandle);
                pstStream->hMiSys = 0;
                MI_SYSCALL(MI_VENC_RELEASE_STREAM, &stReleaseStream);
                CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stMutex);
                return s32Ret;
            }
            s32Ret = _MI_VENC_ParseNalu(eModType, pstStream, pVirAddr);
            if (s32Ret == MI_SUCCESS)
            {
                continue;
            }
            MI_SYSCALL(MI_VENC_RING_POOL_GET_HEAD_RECORD_73, &stRingPoolRecord.hHandle);
            pstStream->hMiSys = 0;
            s32Ret = MI_ERR_VENC_UNDEFINED;
            MI_SYSCALL(MI_VENC_RELEASE_STREAM, &stReleaseStream);
            CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stMutex);
            return s32Ret;
        }
        if (i != 0)
        {
            /* The rest of the frame did not come: the caller gets an error and releases nothing. */
            while (i-- != 0)
            {
                MI_SYSCALL(MI_VENC_RING_POOL_GET_HEAD_RECORD_73, &stRingPoolRecord.hHandle);
            }
            pstStream->hMiSys = 0;
            MI_SYSCALL(MI_VENC_RELEASE_STREAM, &stReleaseStream);
        }
        CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stMutex);
        return s32Ret;
    } while ((pstStream->pstPack[i++].bFrameEnd) == 0 && i < pstStream->u32PackCount);
    CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stMutex);
    return s32Ret;
}

MI_S32 MI_VENC_ReleaseStream(MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_ReleaseStream_t stReleaseStream;
    MI_U32 u32PackIdx = 0;

    if (VeChn < 0 || VeChn > 15)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    if (pstStream == NULL || pstStream->hMiSys == 0)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stReleaseStream, 0, sizeof(MI_VENC_ReleaseStream_t));
    stReleaseStream.VeChn = VeChn;
    if (CamOsMutexLock(&_astUsrChnInfo[VeChn].stMutex) != 0)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    if (_astUsrChnInfo[VeChn].stRingPoolInfo.hHandle == 0)
    {
        pstStream->u32Seq = 939;
        CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stMutex);
        return 0;
    }
    if (pstStream->pstPack == NULL)
    {
        DBG_ERR(946, "chn%u pstPack is null\n", VeChn);
        CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stMutex);
        return MI_ERR_VENC_NULL_PTR;
    }
    if (pstStream->u32PackCount == 0)
    {
        DBG_ERR(952, "chn%u pack count is zero\n", VeChn);
    }
    for (u32PackIdx = 0; u32PackIdx < pstStream->u32PackCount; u32PackIdx++)
    {
        if (pstStream->pstPack[u32PackIdx].pu8Addr != NULL)
        {
            MI_SYS_FlushInvCache(pstStream->pstPack[u32PackIdx].pu8Addr, pstStream->pstPack[u32PackIdx].u32Len);
        }
        else DBG_WRN(959, "pstPack[%d] has reset zero\n", u32PackIdx);
        s32Ret = MI_SYSCALL(MI_VENC_RING_POOL_GET_HEAD_RECORD_73, &_astUsrChnInfo[VeChn].stRingPoolInfo.hHandle);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stMutex);
            return s32Ret;
        }
        /* MI_VENC_GetStream stopped here too, whatever the size of the table. */
        if (pstStream->pstPack[u32PackIdx].bFrameEnd != 0)
        {
            break;
        }
    }
    pstStream->hMiSys = 0;
    CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stMutex);
    s32Ret = MI_SYSCALL(MI_VENC_RELEASE_STREAM, &stReleaseStream);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    return s32Ret;
}

MI_S32 MI_VENC_InsertUserData(MI_VENC_CHN VeChn, MI_U8 *pu8Data, MI_U32 u32Len)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_InsertUserData_t stInsertUserData;

    if (pu8Data == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stInsertUserData, 0, sizeof(MI_VENC_InsertUserData_t));
    stInsertUserData.VeChn = VeChn;
    stInsertUserData.u8Data = pu8Data;
    stInsertUserData.u32Len = u32Len;
    s32Ret = MI_SYSCALL(MI_VENC_INSERT_USER_DATA, &stInsertUserData);
    return s32Ret;
}

MI_S32 MI_VENC_SetMaxStreamCnt(MI_VENC_CHN VeChn, MI_U32 u32MaxStrmCnt)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetMaxStreamCnt_t stSetMaxStreamCnt;

    memset(&stSetMaxStreamCnt, 0, sizeof(MI_VENC_SetMaxStreamCnt_t));
    stSetMaxStreamCnt.VeChn = VeChn;
    stSetMaxStreamCnt.u32MaxStrmCnt = u32MaxStrmCnt;
    if (u32MaxStrmCnt == 0)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    s32Ret = MI_SYSCALL(MI_VENC_SET_MAX_STREAM_CNT, &stSetMaxStreamCnt);
    return s32Ret;
}

MI_S32 MI_VENC_GetMaxStreamCnt(MI_VENC_CHN VeChn, MI_U32 *pu32MaxStrmCnt)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetMaxStreamCnt_t stGetMaxStreamCnt;

    if (pu32MaxStrmCnt == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetMaxStreamCnt, 0, sizeof(MI_VENC_GetMaxStreamCnt_t));
    stGetMaxStreamCnt.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_MAX_STREAM_CNT, &stGetMaxStreamCnt);
    if (s32Ret == MI_SUCCESS)
    {
        *pu32MaxStrmCnt = stGetMaxStreamCnt.u32MaxStrmCnt;
    }
    return s32Ret;
}

MI_S32 MI_VENC_RequestIdr(MI_VENC_CHN VeChn, MI_BOOL bInstant)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_RequestIdr_t stRequestIdr;

    if (CamOsMutexLock(&_astUsrChnInfo[VeChn].stMutex) != 0)
    {
        DBG_ERR(1098, "chn%d\n", VeChn);
        return MI_ERR_VENC_NOT_PERM;
    }
    memset(&stRequestIdr, 0, sizeof(MI_VENC_RequestIdr_t));
    stRequestIdr.VeChn = VeChn;
    stRequestIdr.bInstant = bInstant;
    s32Ret = MI_SYSCALL(MI_VENC_REQUEST_IDR, &stRequestIdr);
    CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stMutex);
    return s32Ret;
}

MI_S32 MI_VENC_EnableIdr(MI_VENC_CHN VeChn, MI_BOOL bEnableIdr)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_EnableIdr_t stEnableIdr;

    memset(&stEnableIdr, 0, sizeof(MI_VENC_EnableIdr_t));
    stEnableIdr.VeChn = VeChn;
    stEnableIdr.bEnableIdr = bEnableIdr;
    s32Ret = MI_SYSCALL(MI_VENC_ENABLE_IDR, &stEnableIdr);
    return s32Ret;
}

MI_S32 MI_VENC_SetH264IdrPicId(MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetH264IdrPicId_t stSetH264IdrPicId;

    if (pstH264eIdrPicIdCfg == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetH264IdrPicId, 0, sizeof(MI_VENC_SetH264IdrPicId_t));
    stSetH264IdrPicId.VeChn = VeChn;
    stSetH264IdrPicId.stH264eIdrPicIdCfg = *pstH264eIdrPicIdCfg;
    s32Ret = MI_SYSCALL(MI_VENC_SET_H264_IDR_PIC_ID, &stSetH264IdrPicId);
    return s32Ret;
}

MI_S32 MI_VENC_GetH264IdrPicId(MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetH264IdrPicId_t stGetH264IdrPicId;

    if (pstH264eIdrPicIdCfg == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetH264IdrPicId, 0, sizeof(MI_VENC_GetH264IdrPicId_t));
    stGetH264IdrPicId.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H264_IDR_PIC_ID, &stGetH264IdrPicId);
    if (s32Ret == MI_SUCCESS)
    {
        *pstH264eIdrPicIdCfg = stGetH264IdrPicId.stH264eIdrPicIdCfg;
    }
    return s32Ret;
}

MI_S32 MI_VENC_GetFd(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_SYS_ChnPort_t stChnPort;
    MI_S32 s32Fd = -1;

    memset(&stChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    stChnPort.eModId = E_MI_MODULE_ID_VENC;
    stChnPort.u32ChnId = VeChn;
    s32Ret = MI_VENC_GetChnDevid(VeChn, &stChnPort.u32DevId);
    if (s32Ret != MI_SUCCESS)
    {
        return -1;
    }
    s32Fd = _astUsrChnInfo[VeChn].stRingPoolInfo.s32Fd;
    if (s32Fd <= 0)
    {
        MI_VENC_GetPollData_t stGetPollData;
        stGetPollData.VeChn = VeChn;
        s32Fd = open("/dev/mi_poll", 2);
        if (s32Fd < 0)
        {
            return -1;
        }
        s32Ret = MI_SYSCALL(MI_VENC_GET_FD, &stGetPollData);
        if (s32Ret != MI_SUCCESS)
        {
            close(s32Fd);
            return -1;
        }
        s32Ret = ioctl(s32Fd, 0, stGetPollData.pPrivateData);
        if (s32Ret != MI_SUCCESS)
        {
            close(s32Fd);
            return -1;
        }
        _astUsrChnInfo[VeChn].stRingPoolInfo.s32Fd = s32Fd;
    }
    return s32Fd;
}

MI_S32 MI_VENC_CloseFd(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_VENC_SetRoiCfg(MI_VENC_CHN VeChn, MI_VENC_RoiCfg_t *pstVencRoiCfg)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetRoiCfg_t stSetRoiCfg;

    if (pstVencRoiCfg == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetRoiCfg, 0, sizeof(MI_VENC_SetRoiCfg_t));
    stSetRoiCfg.VeChn = VeChn;
    stSetRoiCfg.stVencRoiCfg = *pstVencRoiCfg;
    s32Ret = MI_SYSCALL(MI_VENC_SET_ROI_CFG, &stSetRoiCfg);
    return s32Ret;
}

MI_S32 MI_VENC_GetRoiCfg(MI_VENC_CHN VeChn, MI_U32 u32Index, MI_VENC_RoiCfg_t *pstVencRoiCfg)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetRoiCfg_t stGetRoiCfg;

    if (pstVencRoiCfg == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetRoiCfg, 0, sizeof(MI_VENC_GetRoiCfg_t));
    stGetRoiCfg.VeChn = VeChn;
    stGetRoiCfg.u32Index = u32Index;
    s32Ret = MI_SYSCALL(MI_VENC_GET_ROI_CFG, &stGetRoiCfg);
    if (s32Ret == MI_SUCCESS)
    {
        *pstVencRoiCfg = stGetRoiCfg.stVencRoiCfg;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetRoiBgFrameRate(MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetRoiBgFrameRate_t stSetRoiBgFrameRate;

    if (pstRoiBgFrmRate == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetRoiBgFrameRate, 0, sizeof(MI_VENC_SetRoiBgFrameRate_t));
    stSetRoiBgFrameRate.VeChn = VeChn;
    stSetRoiBgFrameRate.pstRoiBgFrmRate = *pstRoiBgFrmRate;
    s32Ret = MI_SYSCALL(MI_VENC_SET_ROI_BG_FRAME_RATE, &stSetRoiBgFrameRate);
    return s32Ret;
}

MI_S32 MI_VENC_GetRoiBgFrameRate(MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetRoiBgFrameRate_t stGetRoiBgFrameRate;

    if (pstRoiBgFrmRate == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetRoiBgFrameRate, 0, sizeof(MI_VENC_GetRoiBgFrameRate_t));
    stGetRoiBgFrameRate.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_ROI_BG_FRAME_RATE, &stGetRoiBgFrameRate);
    if (s32Ret == MI_SUCCESS)
    {
        *pstRoiBgFrmRate = stGetRoiBgFrameRate.stRoiBgFrmRate;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetH264SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetH264SliceSplit_t stSetH264SliceSplit;

    if (pstSliceSplit == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetH264SliceSplit, 0, sizeof(MI_VENC_SetH264SliceSplit_t));
    stSetH264SliceSplit.VeChn = VeChn;
    stSetH264SliceSplit.stSliceSplit = *pstSliceSplit;
    s32Ret = MI_SYSCALL(MI_VENC_SET_H264_SLICE_SPLIT, &stSetH264SliceSplit);
    return s32Ret;
}

MI_S32 MI_VENC_GetH264SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetH264SliceSplit_t stGetH264SliceSplit;

    if (pstSliceSplit == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetH264SliceSplit, 0, sizeof(MI_VENC_GetH264SliceSplit_t));
    stGetH264SliceSplit.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H264_SLICE_SPLIT, &stGetH264SliceSplit);
    if (s32Ret == MI_SUCCESS)
    {
        *pstSliceSplit = stGetH264SliceSplit.stSliceSplit;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetH264InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetH264InterPred_t stSetH264InterPred;

    if (pstH264InterPred == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetH264InterPred, 0, sizeof(MI_VENC_SetH264InterPred_t));
    stSetH264InterPred.VeChn = VeChn;
    stSetH264InterPred.stH264InterPred = *pstH264InterPred;
    s32Ret = MI_SYSCALL(MI_VENC_SET_H264_INTER_PRED, &stSetH264InterPred);
    return s32Ret;
}

MI_S32 MI_VENC_GetH264InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetH264InterPred_t stGetH264InterPred;

    if (pstH264InterPred == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetH264InterPred, 0, sizeof(MI_VENC_GetH264InterPred_t));
    stGetH264InterPred.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H264_INTER_PRED, &stGetH264InterPred);
    if (s32Ret == MI_SUCCESS)
    {
        stGetH264InterPred.stH264InterPred = *pstH264InterPred;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetH264IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetH264IntraPred_t stSetH264IntraPred;

    if (pstH264IntraPred == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetH264IntraPred, 0, sizeof(MI_VENC_SetH264IntraPred_t));
    stSetH264IntraPred.VeChn = VeChn;
    stSetH264IntraPred.stH264IntraPred = *pstH264IntraPred;
    s32Ret = MI_SYSCALL(MI_VENC_SET_H264_INTRA_PRED, &stSetH264IntraPred);
    return s32Ret;
}

MI_S32 MI_VENC_GetH264IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetH264IntraPred_t stGetH264IntraPred;

    if (pstH264IntraPred == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetH264IntraPred, 0, sizeof(MI_VENC_GetH264IntraPred_t));
    stGetH264IntraPred.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H264_INTRA_PRED, &stGetH264IntraPred);
    if (s32Ret == MI_SUCCESS)
    {
        *pstH264IntraPred = stGetH264IntraPred.stH264IntraPred;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetH264Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetH264Trans_t stSetH264Trans;

    if (pstH264Trans == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (pstH264Trans->u32InterTransMode != 0 || pstH264Trans->u32IntraTransMode != 0)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    memset(&stSetH264Trans, 0, sizeof(MI_VENC_SetH264Trans_t));
    stSetH264Trans.VeChn = VeChn;
    stSetH264Trans.stH264Trans = *pstH264Trans;
    s32Ret = MI_SYSCALL(MI_VENC_SET_H264_TRANS, &stSetH264Trans);
    return s32Ret;
}

MI_S32 MI_VENC_GetH264Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetH264Trans_t stGetH264Trans;

    if (pstH264Trans == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetH264Trans, 0, sizeof(MI_VENC_GetH264Trans_t));
    stGetH264Trans.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H264_TRANS, &stGetH264Trans);
    if (s32Ret == MI_SUCCESS)
    {
        *pstH264Trans = stGetH264Trans.stH264Trans;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetH264Entropy(MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetH264Entropy_t stSetH264Entropy;

    if (pstH264EntropyEnc == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetH264Entropy, 0, sizeof(MI_VENC_SetH264Entropy_t));
    stSetH264Entropy.VeChn = VeChn;
    stSetH264Entropy.stH264EntropyEnc = *pstH264EntropyEnc;
    s32Ret = MI_SYSCALL(MI_VENC_SET_H264_ENTROPY, &stSetH264Entropy);
    return s32Ret;
}

MI_S32 MI_VENC_GetH264Entropy(MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetH264Entropy_t stGetH264Entropy;

    if (pstH264EntropyEnc == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetH264Entropy, 0, sizeof(MI_VENC_GetH264Entropy_t));
    stGetH264Entropy.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H264_ENTROPY, &stGetH264Entropy);
    if (s32Ret == MI_SUCCESS)
    {
        *pstH264EntropyEnc = stGetH264Entropy.stH264EntropyEnc;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetH264Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetH264Dblk_t stSetH264Dblk;

    if (pstH264Dblk == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetH264Dblk, 0, sizeof(MI_VENC_SetH264Dblk_t));
    stSetH264Dblk.VeChn = VeChn;
    stSetH264Dblk.stH264Dblk = *pstH264Dblk;
    s32Ret = MI_SYSCALL(MI_VENC_SET_H264_DBLK, &stSetH264Dblk);
    return s32Ret;
}

MI_S32 MI_VENC_GetH264Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetH264Dblk_t stGetH264Dblk;

    if (pstH264Dblk == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetH264Dblk, 0, sizeof(MI_VENC_GetH264Dblk_t));
    stGetH264Dblk.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H264_DBLK, &stGetH264Dblk);
    if (s32Ret == MI_SUCCESS)
    {
        *pstH264Dblk = stGetH264Dblk.stH264Dblk;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetH264Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetH264Vui_t stSetH264Vui;

    if (pstH264Vui == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetH264Vui, 0, sizeof(MI_VENC_SetH264Vui_t));
    stSetH264Vui.VeChn = VeChn;
    stSetH264Vui.stH264Vui = *pstH264Vui;
    s32Ret = MI_SYSCALL(MI_VENC_SET_H264_VUI, &stSetH264Vui);
    return s32Ret;
}

MI_S32 MI_VENC_GetH264Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetH264Vui_t stGetH264Vui;

    if (pstH264Vui == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetH264Vui, 0, sizeof(MI_VENC_GetH264Vui_t));
    stGetH264Vui.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H264_VUI, &stGetH264Vui);
    if (s32Ret == MI_SUCCESS)
    {
        *pstH264Vui = stGetH264Vui.stH264Vui;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetH265SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetH265SliceSplit_t stSetH265SliceSplit;

    if (pstSliceSplit == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetH265SliceSplit, 0, sizeof(MI_VENC_SetH265SliceSplit_t));
    stSetH265SliceSplit.VeChn = VeChn;
    stSetH265SliceSplit.stSliceSplit = *pstSliceSplit;
    s32Ret = MI_SYSCALL(MI_VENC_SET_H265_SLICE_SPLIT, &stSetH265SliceSplit);
    return s32Ret;
}

MI_S32 MI_VENC_GetH265SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetH265SliceSplit_t stGetH265SliceSplit;

    if (pstSliceSplit == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetH265SliceSplit, 0, sizeof(MI_VENC_GetH265SliceSplit_t));
    stGetH265SliceSplit.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H265_SLICE_SPLIT, &stGetH265SliceSplit);
    if (s32Ret == MI_SUCCESS)
    {
        *pstSliceSplit = stGetH265SliceSplit.stSliceSplit;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetH265InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetH265InterPred_t stSetH265InterPred;

    if (pstH265InterPred == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetH265InterPred, 0, sizeof(MI_VENC_SetH265InterPred_t));
    stSetH265InterPred.VeChn = VeChn;
    stSetH265InterPred.stH265InterPred = *pstH265InterPred;
    s32Ret = MI_SYSCALL(MI_VENC_SET_H265_INTER_PRED, &stSetH265InterPred);
    return s32Ret;
}

MI_S32 MI_VENC_GetH265InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetH265InterPred_t stGetH265InterPred;

    if (pstH265InterPred == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetH265InterPred, 0, sizeof(MI_VENC_GetH265InterPred_t));
    stGetH265InterPred.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H265_INTER_PRED, &stGetH265InterPred);
    if (s32Ret == MI_SUCCESS)
    {
        stGetH265InterPred.stH265InterPred = *pstH265InterPred;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetH265IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetH265IntraPred_t stSetH265IntraPred;

    if (pstH265IntraPred == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetH265IntraPred, 0, sizeof(MI_VENC_SetH265IntraPred_t));
    stSetH265IntraPred.VeChn = VeChn;
    stSetH265IntraPred.stH265IntraPred = *pstH265IntraPred;
    s32Ret = MI_SYSCALL(MI_VENC_SET_H265_INTRA_PRED, &stSetH265IntraPred);
    return s32Ret;
}

MI_S32 MI_VENC_GetH265IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetH265IntraPred_t stGetH265IntraPred;

    if (pstH265IntraPred == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetH265IntraPred, 0, sizeof(MI_VENC_GetH265IntraPred_t));
    stGetH265IntraPred.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H265_INTRA_PRED, &stGetH265IntraPred);
    if (s32Ret == MI_SUCCESS)
    {
        *pstH265IntraPred = stGetH265IntraPred.stH265IntraPred;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetH265Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetH265Trans_t stSetH265Trans;

    if (pstH265Trans == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (pstH265Trans->u32InterTransMode != 0 || pstH265Trans->u32IntraTransMode != 0)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    memset(&stSetH265Trans, 0, sizeof(MI_VENC_SetH265Trans_t));
    stSetH265Trans.VeChn = VeChn;
    stSetH265Trans.stH265Trans = *pstH265Trans;
    s32Ret = MI_SYSCALL(MI_VENC_SET_H265_TRANS, &stSetH265Trans);
    return s32Ret;
}

MI_S32 MI_VENC_GetH265Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetH265Trans_t stGetH265Trans;

    if (pstH265Trans == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetH265Trans, 0, sizeof(MI_VENC_GetH265Trans_t));
    stGetH265Trans.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H265_TRANS, &stGetH265Trans);
    if (s32Ret == MI_SUCCESS)
    {
        *pstH265Trans = stGetH265Trans.stH265Trans;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetH265Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetH265Dblk_t stSetH265Dblk;

    if (pstH265Dblk == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetH265Dblk, 0, sizeof(MI_VENC_SetH265Dblk_t));
    stSetH265Dblk.VeChn = VeChn;
    stSetH265Dblk.stH265Dblk = *pstH265Dblk;
    s32Ret = MI_SYSCALL(MI_VENC_SET_H265_DBLK, &stSetH265Dblk);
    return s32Ret;
}

MI_S32 MI_VENC_GetH265Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetH265Dblk_t stGetH265Dblk;

    if (pstH265Dblk == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetH265Dblk, 0, sizeof(MI_VENC_GetH265Dblk_t));
    stGetH265Dblk.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H265_DBLK, &stGetH265Dblk);
    if (s32Ret == MI_SUCCESS)
    {
        *pstH265Dblk = stGetH265Dblk.stH265Dblk;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetH265Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetH265Vui_t stSetH265Vui;

    if (pstH265Vui == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetH265Vui, 0, sizeof(MI_VENC_SetH265Vui_t));
    stSetH265Vui.VeChn = VeChn;
    stSetH265Vui.stH265Vui = *pstH265Vui;
    s32Ret = MI_SYSCALL(MI_VENC_SET_H265_VUI, &stSetH265Vui);
    return s32Ret;
}

MI_S32 MI_VENC_GetH265Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetH265Vui_t stGetH265Vui;

    if (pstH265Vui == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetH265Vui, 0, sizeof(MI_VENC_GetH265Vui_t));
    stGetH265Vui.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H265_VUI, &stGetH265Vui);
    if (s32Ret == MI_SUCCESS)
    {
        *pstH265Vui = stGetH265Vui.stH265Vui;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetJpegParam(MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetJpegParam_t stSetJpegParam;

    if (pstJpegParam == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetJpegParam, 0, sizeof(MI_VENC_SetJpegParam_t));
    stSetJpegParam.VeChn = VeChn;
    stSetJpegParam.stParamJpeg = *pstJpegParam;
    s32Ret = MI_SYSCALL(MI_VENC_SET_JPEG_PARAM, &stSetJpegParam);
    return s32Ret;
}

MI_S32 MI_VENC_GetJpegParam(MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetJpegParam_t stGetJpegParam;

    if (pstJpegParam == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetJpegParam, 0, sizeof(MI_VENC_GetJpegParam_t));
    stGetJpegParam.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_JPEG_PARAM, &stGetJpegParam);
    if (s32Ret == MI_SUCCESS)
    {
        *pstJpegParam = stGetJpegParam.stParamJpeg;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetRcParam(MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetRcParam_t stSetRcParam;

    if (pstRcParam == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetRcParam, 0, sizeof(MI_VENC_SetRcParam_t));
    stSetRcParam.VeChn = VeChn;
    stSetRcParam.stRcParam = *pstRcParam;
    s32Ret = MI_SYSCALL(MI_VENC_SET_RC_PARAM, &stSetRcParam);
    return s32Ret;
}

MI_S32 MI_VENC_GetRcParam(MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetRcParam_t stGetRcParam;

    if (pstRcParam == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetRcParam, 0, sizeof(MI_VENC_GetRcParam_t));
    stGetRcParam.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_RC_PARAM, &stGetRcParam);
    if (s32Ret == MI_SUCCESS)
    {
        *pstRcParam = stGetRcParam.stRcParam;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetRefParam(MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetRefParam_t stSetRefParam;

    if (pstRefParam == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetRefParam, 0, sizeof(MI_VENC_SetRefParam_t));
    stSetRefParam.VeChn = VeChn;
    stSetRefParam.stRefParam = *pstRefParam;
    s32Ret = MI_SYSCALL(MI_VENC_SET_REF_PARAM, &stSetRefParam);
    return s32Ret;
}

MI_S32 MI_VENC_GetRefParam(MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetRefParam_t stGetRefParam;

    if (pstRefParam == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetRefParam, 0, sizeof(MI_VENC_GetRefParam_t));
    stGetRefParam.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_REF_PARAM, &stGetRefParam);
    if (s32Ret == MI_SUCCESS)
    {
        *pstRefParam = stGetRefParam.stRefParam;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetCrop(MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetCrop_t stSetCrop;

    if (pstCropCfg == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetCrop, 0, sizeof(MI_VENC_SetCrop_t));
    stSetCrop.VeChn = VeChn;
    stSetCrop.stCropCfg = *pstCropCfg;
    s32Ret = MI_SYSCALL(MI_VENC_SET_CROP, &stSetCrop);
    return s32Ret;
}

MI_S32 MI_VENC_GetCrop(MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetCrop_t stGetCrop;

    if (pstCropCfg == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetCrop, 0, sizeof(MI_VENC_GetCrop_t));
    stGetCrop.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_CROP, &stGetCrop);
    if (s32Ret == MI_SUCCESS)
    {
        *pstCropCfg = stGetCrop.stCropCfg;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetFrameLostStrategy(MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetFrameLostStrategy_t stSetFrameLostStrategy;

    if (pstFrmLostParam == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetFrameLostStrategy, 0, sizeof(MI_VENC_SetFrameLostStrategy_t));
    stSetFrameLostStrategy.VeChn = VeChn;
    stSetFrameLostStrategy.stFrmLostParam = *pstFrmLostParam;
    s32Ret = MI_SYSCALL(MI_VENC_SET_FRAME_LOST_STRATEGY, &stSetFrameLostStrategy);
    return s32Ret;
}

MI_S32 MI_VENC_GetFrameLostStrategy(MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetFrameLostStrategy_t stGetFrameLostStrategy;

    if (pstFrmLostParam == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetFrameLostStrategy, 0, sizeof(MI_VENC_GetFrameLostStrategy_t));
    stGetFrameLostStrategy.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_FRAME_LOST_STRATEGY, &stGetFrameLostStrategy);
    if (s32Ret == MI_SUCCESS)
    {
        *pstFrmLostParam = stGetFrameLostStrategy.stFrmLostParam;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetSuperFrameCfg(MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetSuperFrameCfg_t stSetSuperFrameCfg;

    if (pstSuperFrmParam == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetSuperFrameCfg, 0, sizeof(MI_VENC_SetSuperFrameCfg_t));
    stSetSuperFrameCfg.VeChn = VeChn;
    stSetSuperFrameCfg.stSuperFrmParam = *pstSuperFrmParam;
    s32Ret = MI_SYSCALL(MI_VENC_SET_SUPER_FRAME_CFG, &stSetSuperFrameCfg);
    return s32Ret;
}

MI_S32 MI_VENC_GetSuperFrameCfg(MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetSuperFrameCfg_t stGetSuperFrameCfg;

    if (pstSuperFrmParam == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetSuperFrameCfg, 0, sizeof(MI_VENC_GetSuperFrameCfg_t));
    stGetSuperFrameCfg.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_SUPER_FRAME_CFG, &stGetSuperFrameCfg);
    if (s32Ret == MI_SUCCESS)
    {
        *pstSuperFrmParam = stGetSuperFrameCfg.stSuperFrmParam;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetRcPriority(MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetRcPriority_t stSetRcPriority;

    if (peRcPriority == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetRcPriority, 0, sizeof(MI_VENC_SetRcPriority_t));
    stSetRcPriority.VeChn = VeChn;
    stSetRcPriority.eRcPriority = *peRcPriority;
    s32Ret = MI_SYSCALL(MI_VENC_SET_RC_PRIORITY, &stSetRcPriority);
    return s32Ret;
}

MI_S32 MI_VENC_GetRcPriority(MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetRcPriority_t stGetRcPriority;

    if (peRcPriority == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetRcPriority, 0, sizeof(MI_VENC_GetRcPriority_t));
    stGetRcPriority.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_RC_PRIORITY, &stGetRcPriority);
    if (s32Ret == MI_SUCCESS)
    {
        *peRcPriority = stGetRcPriority.eRcPriority;
    }
    return s32Ret;
}

MI_S32 MI_VENC_SetInputSourceConfig(MI_VENC_CHN VeChn, MI_VENC_InputSourceConfig_t *pstInputSourceConfig)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetInputSourceConfig_t stSetInputSourceConfig;

    if (pstInputSourceConfig == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetInputSourceConfig, 0, sizeof(MI_VENC_SetInputSourceConfig_t));
    stSetInputSourceConfig.VeChn = VeChn;
    stSetInputSourceConfig.stInputSourceConfig.eInputSrcBufferMode = pstInputSourceConfig->eInputSrcBufferMode;
    s32Ret = MI_SYSCALL(MI_VENC_SET_INPUT_SOURCE_CONFIG, &stSetInputSourceConfig);
    return s32Ret;
}

MI_S32 MI_VENC_AllocCustomMap(MI_VENC_CHN VeChn, MI_PHY *pPhyAddr, void **ppCpuAddr)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_U32 u32CustMapIndex = 0;
    MI_VENC_CustomMaps_t stCustomMaps;
    MI_PHY phyAddr = 0;
    void *virAddr = NULL;

    if (VeChn < 0 || VeChn > 15)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    if (CamOsMutexLock(&_astUsrChnInfo[VeChn].stCustomMapMutex) != 0)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    if (pPhyAddr == NULL || ppCpuAddr == NULL)
    {
        DBG_ERR(1951, "input parameter NULL \n");
        CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stCustomMapMutex);
        return MI_ERR_VENC_NULL_PTR;
    }
    if (_astCustomMap[VeChn].phyAddr[0] == 0)
    {
        if (pPhyAddr == NULL)
        {
            return MI_ERR_VENC_NULL_PTR;
        }
        memset(&stCustomMaps, 0, sizeof(MI_VENC_CustomMaps_t));
        stCustomMaps.VeChn = VeChn;
        s32Ret = MI_SYSCALL(MI_VENC_ALLOC_CUSTOM_MAP, &stCustomMaps);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stCustomMapMutex);
            return s32Ret;
        }
        _astCustomMap[VeChn].u32MaxCustMapSize = stCustomMaps.u32MaxSize;
        for (u32CustMapIndex = 0; u32CustMapIndex <= 1; u32CustMapIndex++)
        {
            phyAddr = stCustomMaps.phyAddr[u32CustMapIndex];
            s32Ret = MI_SYS_Mmap(phyAddr, _astCustomMap[VeChn].u32MaxCustMapSize, &virAddr, 0);
            if (s32Ret == MI_SUCCESS)
            {
                _astCustomMap[VeChn].phyAddr[u32CustMapIndex] = phyAddr;
                _astCustomMap[VeChn].virAddr[u32CustMapIndex] = virAddr;
                _astCustomMap[VeChn].bAvailable[u32CustMapIndex] = 1;
                DBG_INFO(1977, "phyAddr %llu virAddr : %p bAvailable %d \n", _astCustomMap[VeChn].phyAddr[u32CustMapIndex], _astCustomMap[VeChn].virAddr[u32CustMapIndex], _astCustomMap[VeChn].bAvailable[u32CustMapIndex]);
            }
            else
            {
                DBG_ERR(1984, "Mmap addr error:%x\n", s32Ret);
                if (u32CustMapIndex != 0)
                {
                    MI_SYS_Munmap(_astCustomMap[VeChn].virAddr[0], _astCustomMap[VeChn].u32MaxCustMapSize);
                    _astCustomMap[VeChn].phyAddr[0] = 0;
                    _astCustomMap[VeChn].virAddr[0] = NULL;
                    _astCustomMap[VeChn].bAvailable[0] = 0;
                }
                CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stCustomMapMutex);
                return s32Ret;
            }
        }
    }
    if (_astCustomMap[VeChn].bAvailable[0] == 1)
    {
        *pPhyAddr = _astCustomMap[VeChn].phyAddr[0];
        *ppCpuAddr = _astCustomMap[VeChn].virAddr[0];
        s32Ret = 0;
    }
    else if (_astCustomMap[VeChn].bAvailable[1] == 1)
    {
        *pPhyAddr = _astCustomMap[VeChn].phyAddr[1];
        *ppCpuAddr = _astCustomMap[VeChn].virAddr[1];
        s32Ret = 0;
    }
    else
    {
        DBG_ERR(2007, "MI_ERR_VENC_BUF_FULL \n");
        s32Ret = MI_ERR_VENC_BUF_FULL;
    }
    CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stCustomMapMutex);
    return s32Ret;
}

MI_S32 MI_VENC_ApplyCustomMap(MI_VENC_CHN VeChn, MI_PHY PhyAddr)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_CustomMap_t stApplyMap;

    if (VeChn < 0 || VeChn > 15)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    memset(&stApplyMap, 0, sizeof(MI_VENC_CustomMap_t));
    stApplyMap.VeChn = VeChn;
    stApplyMap.phyAddr = PhyAddr;
    s32Ret = MI_SYSCALL(MI_VENC_APPLY_CUSTOM_MAP, &stApplyMap);
    if (CamOsMutexLock(&_astUsrChnInfo[VeChn].stCustomMapMutex) != 0)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    if (s32Ret == MI_SUCCESS)
    {
        if (PhyAddr == _astCustomMap[VeChn].phyAddr[0])
        {
            _astCustomMap[VeChn].bAvailable[1] = 1;
            _astCustomMap[VeChn].bAvailable[0] = 0;
        }
        else if (PhyAddr == _astCustomMap[VeChn].phyAddr[1])
        {
            _astCustomMap[VeChn].bAvailable[0] = 1;
            _astCustomMap[VeChn].bAvailable[1] = 0;
        }
        else
        {
            CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stCustomMapMutex);
            return MI_ERR_VENC_BADADDR;
        }
    }
    CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stCustomMapMutex);
    return s32Ret;
}

MI_S32 MI_VENC_GetLastHistoStaticInfo(MI_VENC_CHN VeChn, MI_VENC_FrameHistoStaticInfo_t **ppFrmHistoStaticInfo)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetLastHistoStaticInfo_t stGetLastHistoStaticInfo;

    if (ppFrmHistoStaticInfo == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (VeChn < 0 || VeChn > 15)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    *ppFrmHistoStaticInfo = &_astFrameHistoStaticInfo[VeChn];
    memset(&stGetLastHistoStaticInfo, 0, sizeof(MI_VENC_GetLastHistoStaticInfo_t));
    stGetLastHistoStaticInfo.VeChn = VeChn;
    if (_astCustomMap[VeChn].bEnabelHistoStaticInfo == 0)
    {
        DBG_ERR(2078, "MI_VENC_GetLastHistoStaticInfo not config \n");
        return MI_ERR_VENC_NOT_CONFIG;
    }
    s32Ret = MI_SYSCALL(MI_VENC_GET_LAST_HISTO_STATIC_INFO, &stGetLastHistoStaticInfo);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMutexLock(&_astUsrChnInfo[VeChn].stFrameHistoMutex);
        memset(&_astFrameHistoStaticInfo[VeChn], 0, sizeof(MI_VENC_FrameHistoStaticInfo_t));
        memcpy(&_astFrameHistoStaticInfo[VeChn], &stGetLastHistoStaticInfo.stFrameHistoStaticInfo, sizeof(MI_VENC_FrameHistoStaticInfo_t));
        CamOsMutexUnlock(&_astUsrChnInfo[VeChn].stFrameHistoMutex);
    }
    return s32Ret;
}

MI_S32 MI_VENC_ReleaseHistoStaticInfo(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_VENC_SetAdvCustRcAttr(MI_VENC_CHN VeChn, MI_VENC_AdvCustRcAttr_t *pstAdvCustRcAttr)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetAdvCustRcAttr_t stSetAdvCustRcAttr;

    if (pstAdvCustRcAttr == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (VeChn < 0 || VeChn > 15)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    memset(&stSetAdvCustRcAttr, 0, sizeof(MI_VENC_SetAdvCustRcAttr_t));
    stSetAdvCustRcAttr.VeChn = VeChn;
    memcpy(&stSetAdvCustRcAttr.stAdvCustRcAttr, pstAdvCustRcAttr, sizeof(MI_VENC_AdvCustRcAttr_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_ADV_CUST_RC_ATTR, &stSetAdvCustRcAttr);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    _astCustomMap[VeChn].bEnabelHistoStaticInfo = stSetAdvCustRcAttr.stAdvCustRcAttr.bEnabelHistoStaticInfo;
    return s32Ret;
}

MI_S32 MI_VENC_SetSmartDetInfo(MI_VENC_CHN VeChn, MI_VENC_SmartDetInfo_t *pstSmartDetInfo)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetSmartDetInfo_t stSetSmartDetInfo;

    if (pstSmartDetInfo == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetSmartDetInfo, 0, sizeof(MI_VENC_SetSmartDetInfo_t));
    stSetSmartDetInfo.VeChn = VeChn;
    stSetSmartDetInfo.stSmartDetInfo = *pstSmartDetInfo;
    s32Ret = MI_SYSCALL(MI_VENC_SET_SMART_DET_INFO, &stSetSmartDetInfo);
    return s32Ret;
}

MI_S32 MI_VENC_SetIntraRefresh(MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_SetIntraRefresh_t stSetIntraRefresh;

    if (pstIntraRefresh == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stSetIntraRefresh, 0, sizeof(MI_VENC_SetIntraRefresh_t));
    stSetIntraRefresh.VeChn = VeChn;
    stSetIntraRefresh.stIntraRefresh = *pstIntraRefresh;
    s32Ret = MI_SYSCALL(MI_VENC_SET_INTRA_REFRESH, &stSetIntraRefresh);
    return s32Ret;
}

MI_S32 MI_VENC_GetIntraRefresh(MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_VENC_GetIntraRefresh_t stGetIntraRefresh;

    if (pstIntraRefresh == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    memset(&stGetIntraRefresh, 0, sizeof(MI_VENC_GetIntraRefresh_t));
    stGetIntraRefresh.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_INTRA_REFRESH, &stGetIntraRefresh);
    if (s32Ret == MI_SUCCESS)
    {
        *pstIntraRefresh = stGetIntraRefresh.stIntraRefresh;
    }
    return s32Ret;
}

MI_S32 MI_VENC_InitDev(MI_VENC_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;

    if (pstInitParam == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    s32Ret = _MI_WRAPPER_DEVICE_Open();
    if (s32Ret < 0)
    {
        return 31;
    }
    s32Ret = MI_SYSCALL(MI_VENC_INIT_DEV, pstInitParam);
    return s32Ret;
}

MI_S32 MI_VENC_DeInitDev(void)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;

    s32Ret = MI_SYSCALL_VOID(MI_VENC_DE_INIT_DEV);
    s32Ret = MI_SYSCALL_CLOSE();
    int i = 0;
    for (i = 0; i <= 15; i++)
    {
        memset(&_astUsrChnInfo[i].stRingPoolInfo, 0, sizeof(_MI_VENC_RingPoolInfo_t));
    }
    return s32Ret;
}
