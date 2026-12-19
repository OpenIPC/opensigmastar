#include "../../../../../../../include/common/mhal_common.h"
#include "include/halHDMITx.h"
#include "include/halHDCPTx.h"
#include "include/drvHDMITx.h"
#include "cam_os_wrapper.h"
#include "../../../inc/linux/drv_hdmitx_os_header.h"
#include "../../../pub/apiHDMITx.h"
#include "../../api/hdmitx/HDMITX_private.h"
#include "../../../inc/drv_hdmitx_os.h"
#include "../../../../../hal/mercury6/hdmitx/include/halHDMIUtilTx.h"

#undef inline
#define inline inline __attribute__((unused)) notrace

#define HDMITX_DBG              0x01U
#define HDMITX_DBG_HDCP         0x02U
#define HDMITX_DBG_UTILTX       0x04U
#define HDMITX_DBG_EDID         0x08U
#define HDMITX_DBG_HAL          0x10U
#define HDMITX_DBG_OS           0x20U

#ifndef TRUE
#define TRUE                    1
#endif
#ifndef FALSE
#define FALSE                   0
#endif

#define HDMITX_EDID_BLK_SIZE            128U
#define HDMITX_CEA_DAT_BLK_TYPE_NUM     8U

#define INTERFACED

#define ENABLE                  1
#define DISABLE                 0

#define BIT0                    0x0001U
#define BIT1                    0x0002U
#define BIT2                    0x0004U
#define BIT3                    0x0008U
#define BIT5                    0x0020U
#define BIT6                    0x0040U
#define BIT12                   0x1000U

#define MSOS_WAIT_FOREVER       0xffffff00U

#define UTOPIA_STATUS_SUCCESS   0x00000000U
#define UTOPIA_STATUS_FAIL      0x00000001U

#define PRINT_NONE              "[m"
#define PRINT_YELLOW            "[1;33m"

#define printf(fmt, args...)    CamOsPrintf(fmt, ##args)

#define HDMITX_SPRINTF_STRCAT(str, _fmt, _args...)      do                                                  {                                                       char tmpstr[1024];                                  sprintf(tmpstr, _fmt, ##_args);                     strcat((char *)str, tmpstr);                    } while (0)

#define _HDMITX_DECLARE_VARIABE()                        HDMITX_INSTANCE_PRIVATE *psHDMITXInstPri = NULL;     HDMITX_RESOURCE_PRIVATE *psHDMITXResPri  = NULL;

#define _HDMITX_GET_VARIABLE_WITHOUT_DECLARE()                                      psHDMITXInstPri = (HDMITX_INSTANCE_PRIVATE *)pInstance;                         psHDMITXResPri  = (HDMITX_RESOURCE_PRIVATE *)psHDMITXInstPri->psResPri;

#define _HDMITX_GET_VARIABLE()                                                            HDMITX_INSTANCE_PRIVATE *psHDMITXInstPri = NULL;                                      HDMITX_RESOURCE_PRIVATE *psHDMITXResPri  = NULL;                                      psHDMITXInstPri = (HDMITX_INSTANCE_PRIVATE *)pInstance;                               psHDMITXResPri  = (HDMITX_RESOURCE_PRIVATE *)psHDMITXInstPri->psResPri;

#define _HDMITX_SEMAPHORE_ENTRY(pInst)                   if (MDrv_HDMITx_Get_Semaphore(pInst) != 1)           {                                                    }

#define _HDMITX_SEMAPHORE_RETURN(pInst) MDrv_HDMITx_Release_Semaphore(pInst);

typedef enum
{
    E_HDMITX_EVENT_RUN     = 0x00000001U,
    E_HDMITX_EVENT_IRQ     = 0x00000002U,
    E_HDMITX_EVENT_RXTIMER = 0x00000004U,
    E_HDMITX_EVENT_CECRX   = 0x00000008U,
    E_HdcpTX_EVENT_RUN     = 0x00000010U,
    E_HdcpTX_EVENT_IRQ     = 0x00000020U,
    E_HdcpTX_EVENT_RITIMER = 0x00000040U,
    E_HDMITX_EVENT_HPD_ISR = 0x00000080U,
} MDrvHDMITXEvent;

void *pu32HDMITXInst;

MS_BOOL MDrv_EEPROM_Read(MS_U32 u32Addr, MS_U8 *pu8Buf, MS_U32 u32Size);
MS_U32 MDrv_HDMITx_Get_Semaphore(void *pInstance);
inline MS_U32 MDrv_HDMITx_Release_Semaphore(void *pInstance);
void _MDrv_HDCPTx_StopRiTimer(void);
inline void ____HdcpTx_Relative_Func____(void);
MS_BOOL MDrv_HDMITx_HDCP2AccessX74(MS_U8 u8PortIdx, MS_U8 u8OffsetAddr, MS_U8 u8OpCode, MS_U8 *pu8RdBuf, MS_U8 *pu8WRBuff, MS_U16 u16RdLen, MS_U16 u16WRLen);
void MDrv_HDMITx_HDCP2TxInit(MS_U8 u8PortIdx, MS_BOOL bEnable);
void MDrv_HDMITx_HDCP2TxEnableEncryptEnable(MS_U8 u8PortIdx, MS_BOOL bEnable);
void MDrv_HDMITx_HDCP2TxFillCipherKey(MS_U8 u8PortIdx, MS_U8 *pu8Riv, MS_U8 *pu8KsXORLC128);
MsHDMITX_HDCP_AUTH_STATUS _MDrv_HDCPTx_CheckRepeater(void);
MsHDMITX_HDCP_AUTH_STATUS _MDrv_HDCPTX_AuthCheckRi(void);
static void _MDrv_HDMITX_HDCP_Ri_TimerCallback(MS_U32 stTimer, MS_U32 u32Data);
void MDrv_HDCPTx_SetAksv2R0Interval(MS_U32 u32Interval);
MsHDMITX_HDCP_AUTH_STATUS _MDrv_HDCPTx_AuthWaitingActiveRx(void);
MsHDMITX_HDCP_AUTH_STATUS _MDrv_HDCPTx_AuthCheckRepeaterReady(void);
MS_U32 _MDrv_HDCP_GetTimeDiff(MS_U32 dwPreTime, MS_U32 dwPostTime);
MS_BOOL _MDrv_HDCPTx_HdcpSyncSetting(void *pInstance, MsHDMITX_OUTPUT_MODE tmds_mode);
void MDrv_HDCPTx_InitVariable(void *pInstance);
inline void MDrv_HDCPTx_SetAuthStartFlag(void *pInstance, MS_BOOL bFlag);
inline void MDrv_HDCPTx_SetAuthDoneFlag(void *pInstance, MS_BOOL bFlag);
inline void MDrv_HDCPTx_SetRxValid(void *pInstance, MS_BOOL bIsRxValid);
inline void MDrv_HDCPTx_SetFSMState(void *pInstance, enHDCP14Tx_MainStates enMainState, enHDCP14Tx_SubStates enSubState);
void MDrv_HDCPTx_SetUnHDCPRxCtrl(void *pInstance, MDrvHDMITX_UNHDCPRX_CONTROL enUnHDCPCtrl);
void MDrv_HDCPTx_SetHDCPRxFailCtrl(void *pInstance, MDrvHDMITX_UNHDCPRX_CONTROL enUnHDCPCtrl);
inline MS_BOOL MDrv_HDCPTx_GetAuthStartFlag(void *pInstance);
MS_BOOL MDrv_HDCPTx_GetAuthDoneFlag(void *pInstance);
void MDrv_HDCPTx_GetHdcpKey(void *pInstance, MS_BOOL useinternalkey, MS_U8 *data);
MS_BOOL MDrv_HDCPTx_GetBksv(void *pInstance, MS_U8 *pucData);
MS_BOOL MDrv_HDCPTx_GetAksv(void *pInstance, MS_U8 *pucData);
void MDrv_HDCPTx_GetRevocationKeyList(void *pInstance, MS_U8 *data, MS_U16 size);
enHDCP14Tx_SubStates MDrv_HDCPTx_GetPreState(void *pInstance);
inline MS_BOOL MDrv_HDCPTx_GetRxValid(void *pInstance);
inline MDrvHDMITX_UNHDCPRX_CONTROL MDrv_HDCPTx_GetUnHdcpControl(void *pInstance);
MS_BOOL MDrv_HDCPTx_GetKSVList(MS_U8 *pu8Bstatus, MS_U8 *pu8KSVList, MS_U16 u16BufLen, MS_U16 *pu16KSVLength);
MS_BOOL MDrv_HDCPTx_CheckAuthFailFlag(void *pInstance);
MDrvHDMITX_REVOCATION_STATE MDrv_HDCPTx_RevocationKey_Check(void *pInstance);
MS_BOOL MDrv_HDCPTx_CheckRevokedKey(void *pInstance);
MS_BOOL MDrv_HDCPTx_IsSRMSignatureValid(MS_U8 *data, MS_U32 size);
inline void MDrv_HDCPTx_StartAuth(void *pInstance, MS_BOOL bFlag);
void HDCPTx_Handler(void *pInstance, MS_U32 u32State);
inline MS_BOOL MDrv_HDCPTx_Init(void *pInstance);
void ____HDMITx_Relative_Func____(void);
static inline void _MDrv_HDMITX_CheckRx_TimerCallback(MS_U32 stTimer, MS_U32 u32Data);
void _MDrv_HDMITX_InitEdidField(void *pInstance);
static MsHDMITX_AVI_VIC _MDrv_HDMIRx_MapVideoTimingToVIC(MsHDMITX_VIDEO_TIMING timing);
inline MsHDMITX_VIDEO_FORMAT _MDrv_HDMIRx_VideoFormat(MsHDMITX_VIDEO_TIMING idx);
void _MDrv_HDMITx_ParseDeepColorInfo(void *pInstance, MS_U8 u8DataByte);
MS_BOOL _MDrv_HDMITx_ParseHdmiVSDB(void *pInstance, MS_U8 *pu8BlkData, MS_U8 u8BlkLen, MS_U8 u8SupTimingNum);
MS_BOOL _MDrv_HDMITx_ParseHFVSDB(void *pInstance, MS_U8 *pu8BlkData, MS_U8 u8BlkLen, MS_U8 u8SupTimingNum);
MS_BOOL _MDrv_HDMITx_ParseCEAExtEdid(void *pInstance, MS_U8 *pu8BlkData);
MS_BOOL MDrv_HDMITx_EdidChecking(void *pInstance);
void MDrv_HDMITx_InitVariable(void *pInstance);
inline void MDrv_HDMITx_SendPacket(MsHDMITX_PACKET_TYPE packet_type, MsHDMITX_PACKET_PROCESS packet_process);
inline MS_BOOL MDrv_HDMITx_GetTmdsEnFlag(void *pInstance);
inline MS_BOOL MDrv_HDMITx_GetHdcpEnFlag(void *pInstance);
inline MsHDMITX_OUTPUT_MODE MDrv_HDMITx_GetOutputMode(void *pInstance);
MS_BOOL MDrv_HDMITx_GetRxStatus(void);
MsHDMITX_RX_STATUS MDrv_HDMITx_GetFullRxStatus(void *pInstance);
MsHDMITX_VIDEO_COLORDEPTH_VAL MDrv_HDMITx_GetDeepColorMode(void *pInstance);
inline MsHDMITX_VIDEO_TIMING MDrv_HDMITx_GetOutputTiming(void *pInstance);
inline MsHDMITX_VIDEO_COLOR_FORMAT MDrv_HDMITx_GetColorFormat(void *pInstance);
MsHDMITX_VIDEO_COLORDEPTH_VAL MDrv_HDMITx_GetRxDCInfoFromEDID(void *pInstance);
inline MS_BOOL MDrv_HDMITx_GetEdidRdyFlag(void *pInstance);
void MDrv_HDMITx_GetRxVideoFormatFromEDID(void *pInstance, MS_U8 *pu8Buffer, MS_U8 u8BufSize);
void MDrv_HDMITx_GetDataBlockLengthFromEDID(void *pInstance, MS_U8 *pu8Length, MS_U8 u8TagCode);
void MDrv_HDMITx_GetRxAudioFormatFromEDID(void *pInstance, MS_U8 *pu8Buffer, MS_U8 u8BufSize);
inline MS_BOOL MDrv_HDMITx_EdidGetHDMISupportFlag(void *pInstance);
void MDrv_HDMITx_GetRxIDManufacturerName(void *pInstance, MS_U8 *pu8Buffer);
void MDrv_HDMITx_GetEDIDData(void *pInstance, MS_U8 *pu8Buffer, MS_BOOL BlockIdx);
void MDrv_HDMITx_GetRx3DStructureFromEDID(void *pInstance, MsHDMITX_VIDEO_TIMING timing, MsHDMITX_EDID_3D_STRUCTURE_ALL *p3DStructure);
MS_U32 MDrv_HDMITx_GetAudioCTS(void);
inline MS_BOOL MDrv_HDMITx_GetAVMUTEStatus(void *pInstance);
MS_BOOL MDrv_HDMITx_GetInfo(MS_HDMI_TX_INFO *pInfo);
MS_BOOL MDrv_HDMITx_GetStatus(MS_HDMI_TX_Status *pStatus);
inline MDrvHDMITX_FSM_STATE MDrv_HDMITx_GetFSMState(void *pInstance);
void MDrv_HDMITx_GetEDIDPhyAdr(void *pInstance, MS_U8 *pucData);
MS_BOOL MDrv_HDMITx_GetVICListFromEDID(void *pInstance, MS_U8 *pu8Buffer, MS_U8 u8BufSize);
MS_BOOL MDrv_HDMITx_GetColorFormatFromEDID(void *pInstance, MsHDMITX_VIDEO_TIMING timing, MsHDMITX_EDID_COLOR_FORMAT *pColorFmt);
void MDrv_HDMITx_GetAudioDataBlock(void *pInstance, MS_U8 *pu8Data, MS_U32 u32DataLen, MS_U32 *pu32RealLen);
void MDrv_HDMITx_GetVideoDataBlock(void *pInstance, MS_U8 *pu8Data, MS_U32 u32DataLen, MS_U32 *pu32RealLen);
void MDrv_HDMITx_GetVSDB(void *pInstance, MS_U8 *pu8Data, MS_U32 u32DataLen, MS_U32 *pu32RealLen);
void MDrv_HDMITx_GetHFVSDB(void *pInstance, MS_U8 *pu8Data, MS_U32 u32DataLen, MS_U32 *pu32RealLen);
void MDrv_HDMITx_GetColorimetryDataBlock(void *pInstance, MS_U8 *pu8Data, MS_U32 u32DataLen, MS_U32 *pu32RealLen);
void MDrv_HDMITx_GetHDRStaticMetaDataBlock(void *pInstance, MS_U8 *pu8Data, MS_U32 u32DataLen, MS_U32 *pu32RealLen);
void MDrv_HDMITx_Get420VideoDataBlock(void *pInstance, MS_U8 *pu8Data, MS_U32 u32DataLen, MS_U32 *pu32RealLen);
void MDrv_HDMITx_Get420CapabilityMapDataBlock(void *pInstance, MS_U8 *pu8Data, MS_U32 u32DataLen, MS_U32 *pu32RealLen);
void MDrv_HDMITx_GetVSVideoDataBlock(void *pInstance, MS_U8 *pu8Data, MS_U32 u32DataLen, MS_U32 *pu32RealLen);
void MDrv_HDMITx_SetGCPParameter(void *pInstance);
void MDrv_HDMITx_SetAVIInfoPktPara(void *pInstance);
void MDrv_HDMITx_SetAudInfoPktPara(void *pInstance);
void MDrv_HDMITx_SetTMDSOnOff(void *pInstance, MS_BOOL state);
MsHDMITx_TMDS_STATUS MDrv_HDMITx_GetTMDSStatus(void *pInstance);
void MDrv_HDMITx_SetHDMITxMode(void *pInstance, MsHDMITX_OUTPUT_MODE mode);
void MDrv_HDMITx_SetDeepColorMode(void *pInstance, MsHDMITX_VIDEO_COLORDEPTH_VAL enDeepColorMode);
void MDrv_HDMITx_SetRBChannelSwap(void *pInstance, MS_BOOL state);
void MDrv_HDMITx_SetVideoOnOff(void *pInstance, MS_BOOL state);
void MDrv_HDMITx_SetColorFormat(void *pInstance, MsHDMITX_VIDEO_COLOR_FORMAT enInColor, MsHDMITX_VIDEO_COLOR_FORMAT enOutColor);
MS_BOOL MDrv_HDMITx_ColorandRange_Transform(void *pInstance, MsHDMITX_VIDEO_COLOR_FORMAT incolor, MsHDMITX_VIDEO_COLOR_FORMAT outcolor, MsHDMITX_YCC_QUANT_RANGE inange, MsHDMITX_YCC_QUANT_RANGE outrange);
inline void MDrv_HDMITx_SetAVMUTE(void *pInstance, MS_BOOL bflag);
void MDrv_HDMITx_Set_VS_InfoFrame(void *pInstance, MsHDMITX_VIDEO_VS_FORMAT enVSFmt, MsHDMITX_VIDEO_4k2k_VIC enVid4K2KVic, MsHDMITX_VIDEO_3D_STRUCTURE enVid3DStruct);
void MDrv_HDMITx_SetVideoOutputMode(void *pInstance, MsHDMITX_VIDEO_TIMING enVidTiming);
void MDrv_HDMITx_SetVideoOutputAsepctRatio(void *pInstance, MsHDMITX_VIDEO_ASPECT_RATIO enOutputAR);
void MDrv_HDMITx_SetVideoOutputOverscan_AFD(void *pInstance, MS_U8 ucA0, MS_BOOL bAFDOverwrite, MsHDMITX_VIDEO_SCAN_INFO enScanInfo, MsHDMITX_VIDEO_AFD_RATIO enAFDRatio);
inline void MDrv_HDMITx_SetAudioOnOff(void *pInstance, MS_BOOL state);
void MDrv_HDMITx_SetAudioFrequency(void *pInstance, MsHDMITX_AUDIO_FREQUENCY enAudFreq);
void MDrv_HDMITx_SetAudioChCnt(void *pInstance, MsHDMITX_AUDIO_CHANNEL_COUNT enChCnt);
void MDrv_HDMITx_SetAudioFmt(void *pInstance, MsHDMITX_AUDIO_CODING_TYPE enAudFmt);
void MDrv_HDMITx_SetAudioSourceFormat(MsHDMITX_AUDIO_SOURCE_FORMAT fmt);
void MDrv_HDMITx_SetHDCPOnOff(void *pInstance, MS_BOOL state);
inline void MDrv_HDMITx_SetHDCPFlag(void *pInstance, MS_BOOL bEnableHdcp);
inline void MDrv_HDMITx_SetFSMState(void *pInstance, MDrvHDMITX_FSM_STATE enState);
MS_BOOL MDrv_HDMITx_SetDbgLevel(MS_U16 u16DbgSwitch);
void MDrv_HDMITx_SetHPDGpioPin(MS_U8 u8pin);
void MDrv_HDMITx_SetCECOnOff(void *pInstance, MS_BOOL bflag);
void MDrv_HDMITx_SetAVIInfoExtColorimetry(void *pInstance, MsHDMITX_EXT_COLORIMETRY enExtColorimetry, MsHDMITX_YCC_QUANT_RANGE enYccQuantRange);
MS_U8 MDrv_HDMITx_SetAVIInfoColorimetry(void *pInstance, MsHDMITX_COLORIMETRY enColorimetry);
MS_BOOL MDrv_HDMITx_GetCECStatus(void *pInstance);
inline void MDrv_HDMITx_Power_OnOff(MS_BOOL bEnable);
inline void MDrv_HDMITx_TurnOnOff(void *pInstance, MS_BOOL state);
void MDrv_HDMITx_EnablePacketGen(MS_BOOL bflag);
void MDrv_HDMITx_PKT_User_Define_Clear(void);
void MDrv_HDMITx_PKT_User_Define(MsHDMITX_PACKET_TYPE packet_type, MS_BOOL def_flag, MsHDMITX_PACKET_PROCESS def_process, MS_U8 def_fcnt);
MS_BOOL MDrv_HDMITx_PKT_Content_Define(MsHDMITX_PACKET_TYPE packet_type, MS_U8 *data, MS_U8 length);
void MDrv_HDMITx_MuteAudioFIFO(MS_BOOL bflag);
void MDrv_HDMITx_AnalogTuning(void *pInstance, drvHDMITX_ANALOG_TUNING *pInfo);
void MDrv_HDMITx_AnalogDrvCur(void *pInstance, drvHDMITX_ANALOG_DRC_CUR_CONFIG *pDrvCurCfg);
void MDrv_HDMITx_ForceHDMIOutputMode(void *pInstance, MS_BOOL bflag, MsHDMITX_OUTPUT_MODE output_mode);
MS_BOOL MDrv_HDMITx_ForceHDMIOutputColorFormat(void *pInstance, MS_BOOL bflag, MsHDMITX_VIDEO_COLOR_FORMAT output_color);
void MDrv_HDMITx_DisableRegWrite(MS_BOOL bFlag);
MS_BOOL MDrv_HDMITx_RxBypass_Mode(void *pInstance, MsHDMITX_INPUT_FREQ freq, MS_BOOL bflag);
MS_BOOL MDrv_HDMITx_Disable_RxBypass(void *pInstance);
void MDrv_HDMITx_PLLOnOff(void);
MS_BOOL MDrv_HDMITx_IsSupportDVIMode(void);
MS_BOOL MDrv_HDMITx_IsSupportHDCP(void);
void MDrv_HDMITx_DisableTMDSCtrl(MS_BOOL bFlag);
void MDrv_HDMITx_DisableAvMuteCtrl(MS_BOOL bFlag);
int _HPD_Isr(int eIntNum, void *pstDevParam);
void MDrv_HDMITx_Exhibit(void *pInstance);
MS_BOOL MDrv_HDMITx_CheckOver3G(void *pInstance);
void HDMITx_Handler(void *pInstance, MS_U32 u32State);
static void _HDMITx_Task(void *pInstance);
void MDrv_HDMITx_InitSeq(void *pInstance);
MS_BOOL MDrv_HDMITx_Init(void *pInstance);
MS_BOOL MDrv_HDMITxHDCPTx_Init(void *pInstance);
MS_U32 MDrv_HDMITx_SetPowerState(void *pInstance, MsHDMITX_POWER_MODE u16PowerState);
MS_BOOL MDrv_HDMITx_Hdcp1xCompareRi(void);
MS_BOOL MDrv_HDMITx_SSC_Enable(void *pInstance, MS_U8 ubSSCEn);
MsHDMITX_TIMING_ERROR MDrv_HDMITx_CheckLegalTiming(void *pInstance, MsHDMITX_OUTPUT_MODE eOutputMode, MsHDMITX_VIDEO_TIMING idx, MsHDMITX_VIDEO_COLOR_FORMAT incolor_fmt, MsHDMITX_VIDEO_COLOR_FORMAT outcolor_fmt, MsHDMITX_VIDEO_COLORDEPTH_VAL color_depth);
MsHDMITX_TIMING_ERROR MDrv_HDMITx_CheckEDIDTiming(void *pInstance, MsHDMITX_AVI_VIC eVIC, MS_U32 uiPxlClk, MsHDMITX_VIDEO_COLOR_FORMAT incolor_fmt, MsHDMITX_VIDEO_COLOR_FORMAT outcolor_fmt, MsHDMITX_VIDEO_COLORDEPTH_VAL color_depth);
MsHDMITX_TIMING_ERROR MDrv_HDMITx_CheckEDIDColorFormat(void *pInstance, MsHDMITX_VIDEO_TIMING idx, MsHDMITX_AVI_VIC eVIC, MsHDMITX_VIDEO_COLOR_FORMAT incolor_fmt, MsHDMITX_VIDEO_COLOR_FORMAT outcolor_fmt, MsHDMITX_VIDEO_COLORDEPTH_VAL color_depth);
MsHDMITX_TIMING_ERROR MDrv_HDMITx_CheckEDIDColorDepth(void *pInstance, MsHDMITX_VIDEO_COLOR_FORMAT outcolor_fmt, MsHDMITX_VIDEO_COLORDEPTH_VAL color_depth);
MsHDMITX_VIDEO_COLOR_FORMAT MDrv_HDMITx_GetAVIInfo_ColorFmt(void *pInstance);
MsHDMITX_VIDEO_COLORDEPTH_VAL MDrv_HDMITx_GetGC_ColorDepth(void *pInstance);
MsHDMITX_EDID_QUANT_RANGE MDrv_HDMITx_CheckEDIDQuantizationRange(void *pInstance, MsHDMITX_VIDEO_TIMING idx, MsHDMITX_VIDEO_COLOR_FORMAT outcolor_fmt);
MS_U32 MDrv_HDMITx_GetClkNum(void *pInstance);
MS_BOOL MDrv_HDMITx_GetDefaultClkRate(void *pInstance, MS_U32 *pu32ClkRate, MS_U32 u32Size);
MS_BOOL MDrv_HDMITx_GetDefaultClkOnOff(void *pInstance, MS_BOOL bEn, MS_BOOL *pbClkOnOff, MS_U32 u32Size);
MS_BOOL MDrv_HDMITx_GetDefaultClkMuxAttr(void *pInstance, MS_BOOL *pbClkMuxAttr, MS_U32 u32Size);
MS_BOOL MDrv_HDMITx_SetClk(void *pInstance, MS_BOOL *pbEn, MS_U32 *pu32ClkRate, MS_U32 u32Size);
MS_BOOL MDrv_HDMITx_GetClk(void *pInstance, MS_BOOL *pbEn, MS_U32 *pu32ClkRate, MS_U32 u32Size);
#define HDMITX_TASK_STACK_SIZE          4096UL

#define HDMITX_MUTEX_TIMEOUT            2000UL
#define HDMITX_MONITOR_DELAY            50UL

#define HDCPTX_MONITOR_DELAY            10UL

#define USE_INTERNAL_HDCP_KEY           1UL
#define USE_AUTO_GEN_AN                 1UL
#define CheckRx_Timer                   100UL

#define HDCP_1ST_RiCheck_Timer          100UL
#define HDCP_RiCheck_Timer              500UL

#define HDCP_DDC_SAMPLE_PERIOD          125UL

#define HDCP14TX_R0_WDT                     100UL
#define HDCP14TX_BSTATUS_TIMEOUT_CNT    9000UL
#define HDCP14TX_REP_RDY_BIT_WDT        5000UL

static MsHDMITX_RX_STATUS gbCurRxStatus = E_HDMITX_DVIClock_L_HPD_L;

MsHDMITX_INTERRUPT_TYPE gHDMITXIRQ = E_HDMITX_IRQ_12|E_HDMITX_IRQ_10;
MS_U8 gRepeaterFailTime = 0;
MS_U32 gRepeaterStartTime = 0;
MS_U16 gHDCPCheckRiTimer = HDCP_RiCheck_Timer;
MS_BOOL g_bDisableRegWrite = FALSE;
MS_BOOL g_bDisableTMDSCtrl = FALSE;
MS_BOOL g_bDisableAvMuteCtrl = FALSE;

MS_BOOL g_bDisableVSInfo = TRUE;

MS_BOOL g_bHDMITxTask = TRUE;
MS_BOOL g_bHdcpTxTask = TRUE;
MS_BOOL g_bHpdIrqEn   = FALSE;

static MS_U32 gdwPreTime = 0;
static MS_U32 gdwCurTime = 0;

MsHDMITX_RX_STATUS                 _hdmitx_preRX_status = E_HDMITX_DVIClock_L_HPD_L;

MS_S32 s32HDMITx_Sem = -1;
DrvHdmitxOsSemConfig_t tHDMITX_Sem;

MS_U8 g_u8Bstatus[2] = {0x00};
MS_U8 g_u8KSVList[635] = {0x00};
MS_BOOL g_bValidKSVList = FALSE;
static MS_U8 g_u8SupTimingNum = 0;

const MS_U8 VSDB_HDMI_IEEE_ID[3] =
{
    0x03, 0x0C, 0x00
};

const MS_U8 HFVSDB_HDMI_IEEE_ID[3] =
{
    0xD8, 0x5D, 0xC4
};

static void                           *_pHDMITxTaskStack;
static MS_S32                          _s32HDMITxTaskId = -1;
static DrvHdmitxOsTaskConfig_t         _tHDMITxTask;
static MS_S32                          _s32HDMITxEventId;
static MS_U8                           _u8HDMITx_StackBuffer[HDMITX_TASK_STACK_SIZE];

static DrvHdmitxOsTimerConfig_t     _tCheckRxTimerCfg;
static DrvHdmitxOsTimerConfig_t     _tHDCPRiTimerCfg;
static MS_S32                       _s32CheckRxTimerId = -1;
static MS_S32                       _s32HDCPRiTimerId = -1;

static MS_U32                       _u32Aksv2RoInterval = 150;

MS_U8 HDMITX_EdidHeaderTbl[] =
{
    0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00,
};

MS_U8 HDMITX_IEEEHdmiIdTbl[] =
{
    0x03, 0x0C, 0x00,
};

static MS_HDMI_TX_INFO _info =
    {

    };
static MS_HDMI_TX_Status _hdmitx_status = {.bIsInitialized = FALSE, .bIsRunning = FALSE,};

static MS_U16 _u16DbgHDMITXSwitch = 0;

MS_BOOL bCheckEDID = TRUE;

#define DBG_HDMITX(_f)                do{ if(_u16DbgHDMITXSwitch & HDMITX_DBG){ (_f);} } while(0)
#define DBG_HDCP(_f)                  do{ if(_u16DbgHDMITXSwitch & HDMITX_DBG_HDCP){ (_f);} } while(0)

#define EDID_DEBUG_CHECK()            (_u16DbgHDMITXSwitch & HDMITX_DBG_EDID)

MS_BOOL MDrv_EEPROM_Read(MS_U32 u32Addr, MS_U8 *pu8Buf, MS_U32 u32Size)
{
    return TRUE;
}

MS_U32 MDrv_HDMITx_Get_Semaphore(void *pInstance)
{
    if(s32HDMITx_Sem == -1)
    {
        if(DrvHdmitxOsCreateSemaphore(&tHDMITX_Sem, 1))
        {
            s32HDMITx_Sem = tHDMITX_Sem.s32Id;
        }

        if(s32HDMITx_Sem < 0)
        {
            return 0;
        }
    }

    DrvHdmitxOsObtainSemaphore(&tHDMITX_Sem);
    return 1;
}

MS_U32 MDrv_HDMITx_Release_Semaphore(void *pInstance)
{
    DrvHdmitxOsReleaseSemaphore(&tHDMITX_Sem);
    return 1;
}

void _MDrv_HDCPTx_StopRiTimer(void)
{
    if(_s32HDCPRiTimerId > 0)
    {
        DrvHdmitxOsStopTimer(&_tHDCPRiTimerCfg);
    }
}

void ____HdcpTx_Relative_Func____(void){}

MS_BOOL MDrv_HDMITx_HDCP2AccessX74(MS_U8 u8PortIdx, MS_U8 u8OffsetAddr, MS_U8 u8OpCode, MS_U8 *pu8RdBuf, MS_U8 *pu8WRBuff, MS_U16 u16RdLen, MS_U16 u16WRLen)
{
    MS_BOOL bRet = FALSE;

    switch (u8OffsetAddr)
    {
        case 0x50:
            bRet = MHal_HDMITx_Rx74ReadByte(u8OffsetAddr, pu8RdBuf);
        break;

        case 0x60:
            bRet = MHal_HDMITx_Rx74WriteBytes(u8OffsetAddr, u16WRLen, pu8WRBuff);
        break;

        case 0x70:
            bRet = MHal_HDMITx_Rx74ReadBytes(u8OffsetAddr, (u16RdLen > 0x02) ? 0x02 : u16RdLen, pu8RdBuf);
        break;

        case 0x80:
            bRet = MHal_HDMITx_Rx74ReadBytes(u8OffsetAddr, u16RdLen, pu8RdBuf);
        break;

        case 0xC0:
            if (u8OpCode == 0x01)
                bRet = MHal_HDMITx_Rx74ReadBytes(u8OffsetAddr, u16RdLen, pu8RdBuf);
            else
                bRet = MHal_HDMITx_Rx74WriteBytes(u8OffsetAddr, u16WRLen, pu8WRBuff);
        break;

        default:
            if (u8OpCode == E_HDCP2_OPCODE_READ)
            {
                bRet = MHal_HDMITx_Rx74ReadBytes(u8OffsetAddr, u16RdLen, pu8RdBuf);
            }
            else
            {
                bRet = MHal_HDMITx_Rx74WriteBytes(u8OffsetAddr, u16WRLen, pu8WRBuff);
            }
            break;
    }

    return bRet;
}

void MDrv_HDMITx_HDCP2TxInit(MS_U8 u8PortIdx, MS_BOOL bEnable)
{
    MHal_HDMITx_HDCP2TxInit(bEnable);
}

void MDrv_HDMITx_HDCP2TxEnableEncryptEnable(MS_U8 u8PortIdx, MS_BOOL bEnable)
{
    MHal_HDMITx_HDCP2TxEnableEncryptEnable(bEnable);
}

void MDrv_HDMITx_HDCP2TxFillCipherKey(MS_U8 u8PortIdx, MS_U8 *pu8Riv, MS_U8 *pu8KsXORLC128)
{
    MHal_HDMITx_HDCP2TxFillCipherKey(pu8Riv, pu8KsXORLC128);
}

MsHDMITX_HDCP_AUTH_STATUS _MDrv_HDCPTx_CheckRepeater(void)
{
    MS_U16 i, j;
    MS_U8 count;
    MS_U8 testbyte[635], bstatus[2];
    SHA1_DATA   test_dig;
    MS_U8 check_error = 0;
    MS_U16 reg_value;
    MS_U8 tempV[20];
    MS_U32 u32DDCDelay = 0;

    MHal_HDMITx_HdcpSha1Init(&test_dig);

    DBG_HDCP(printf("Repeater is ready!!!\r\n"));

    if(MHal_HDMITx_Rx74ReadBytes(0x41, 2, bstatus) == FALSE)
    {
        DBG_HDCP(printf("HDCP check repeater failed because I2C\r\n"));
        return E_HDMITX_HDCP_REPEATER_SHA1_FAIL;
    }

    memcpy(g_u8Bstatus, bstatus, sizeof(bstatus));

    if((bstatus[0] & 0x80) || (bstatus[1] & 0x08))
    {
        return E_HDMITX_HDCP_REPEATER_SHA1_FAIL;
    }
    count = bstatus[0];

    if(count)
    {
        if (count > 16)
        {

            u32DDCDelay = MHal_HDMITx_GetDDCDelayCount();
            MHal_HDMITx_AdjustDDCFreq(100);
        }

        if(MHal_HDMITx_Rx74ReadBytes(0x43, 5*count, (MS_U8 *)testbyte) == FALSE)
        {
            DBG_HDCP(printf("HDCP check repeater failed because I2C\r\n"));
            return E_HDMITX_HDCP_REPEATER_SHA1_FAIL;
        }

        if (count > 16)
        {

            MHal_HDMITx_SetDDCDelayCount(u32DDCDelay);
        }

        memcpy(g_u8KSVList, testbyte, 5*count);
        g_bValidKSVList = TRUE;
    }
    DBG_HDCP(printf("KSV List:(=%d) ", count));
    if(count)
    {
        for (j = 0; j < 5*count; j++)
            DBG_HDCP(printf("0x%x, ", testbyte[j]));
        DBG_HDCP(printf("\r\n"));
        MHal_HDMITx_HdcpSha1AddData(&test_dig, testbyte, 5*count);
    }

    if(MHal_HDMITx_Rx74ReadBytes(0x41, 2, (MS_U8 *) testbyte) == FALSE)
    {
        DBG_HDCP(printf("HDCP check repeater failed because I2C\r\n"));
        return E_HDMITX_HDCP_REPEATER_SHA1_FAIL;
    }
    MHal_HDMITx_HdcpSha1AddData(&test_dig, testbyte, 2);

    for (i = 0; i < 4; i++)
    {
        reg_value = MHal_HDMITX_GetM02Bytes(i);
        testbyte[2*i] = (MS_U8)(reg_value & 0x00FF);
        testbyte[2*i+1] = (MS_U8)((reg_value & 0xFF00) >> 8);

    }

    MHal_HDMITx_HdcpSha1AddData(&test_dig, testbyte, 8);
    MHal_HDMITx_HdcpSha1FinalDigest(&test_dig, testbyte);

    DBG_HDCP(printf("SHA1 encode result(V)=: "));
    for (i = 0; i < 20; i++)
        DBG_HDCP(printf("0x%x, ", testbyte[i]));
    DBG_HDCP(printf("\r\n"));

    DBG_HDCP(printf("V'=: "));

    if( MHal_HDMITx_Rx74ReadBytes(0x20, 20, tempV) == FALSE)
    {
        DBG_HDCP(printf("HDCP check repeater failed because I2C\r\n"));
        return E_HDMITX_HDCP_REPEATER_SHA1_FAIL;
    }

    for (i = 0; i < 20; i++)
    {
        DBG_HDCP(printf("0x%x, ", tempV[i]));
        if (tempV[i] != testbyte[i])
            check_error = 1;
    }

    DBG_HDCP(printf("\r\n"));

    return ((check_error == 0) ? E_HDMITX_HDCP_REPEATER_SHA1_PASS: E_HDMITX_HDCP_REPEATER_SHA1_FAIL);
}

MsHDMITX_HDCP_AUTH_STATUS _MDrv_HDCPTX_AuthCheckRi(void)
{
    MS_U16 ptx_ri = 0, prx_ri = 0;

    if (MHal_HDMITx_HdcpCheckRi(&ptx_ri, &prx_ri) == TRUE)
    {

        return E_HDMITX_HDCP_SYNC_RI_PASS;
    }
    else
    {
        DBG_HDCP(printf("Tx_Ri=%x, Rx_Ri=%x\n", ptx_ri, prx_ri));
        return E_HDMITX_HDCP_SYNC_RI_FAIL;
    }
}

static void _MDrv_HDMITX_HDCP_Ri_TimerCallback(MS_U32 stTimer, MS_U32 u32Data)
{
    DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HdcpTX_EVENT_RITIMER);
}

void MDrv_HDCPTx_SetAksv2R0Interval(MS_U32 u32Interval)
{
    _u32Aksv2RoInterval = u32Interval;
}

MsHDMITX_HDCP_AUTH_STATUS _MDrv_HDCPTx_AuthWaitingActiveRx(void)
{
    MHal_HDMITx_HdcpInit();
    if (!MHal_HDMITx_HdcpRxActive())
    {
        return E_HDMITX_HDCP_RX_IS_NOT_VALID;
    }

    return E_HDMITX_HDCP_RX_IS_VALID;
}

MsHDMITX_HDCP_AUTH_STATUS _MDrv_HDCPTx_AuthCheckRepeaterReady(void)
{
    MS_U8 regval;

    if(MHal_HDMITx_Rx74ReadByte(0x40, &regval) == TRUE)
    {
        if(regval & BIT5)
            return  E_HDMITX_HDCP_REPEATER_READY;
    }
    return E_HDMITX_HDCP_REPEATER_NOT_READY;
}

MS_U32 _MDrv_HDCP_GetTimeDiff(MS_U32 dwPreTime, MS_U32 dwPostTime)
{
    if (dwPreTime > dwPostTime)
    {
        return (dwPreTime + (~dwPostTime));
    }
    else
    {
        return (dwPostTime - dwPreTime);
    }
}

MS_BOOL _MDrv_HDCPTx_HdcpSyncSetting(void* pInstance, MsHDMITX_OUTPUT_MODE tmds_mode)
{
    MS_U8 temp, regval = 0;
    MS_U8 tx_mode = 0;
    MS_BOOL tmp = 0;
    _HDMITX_GET_VARIABLE();

    if(MHal_HDMITx_Rx74ReadByte(0x40, &temp) == FALSE)
        return FALSE;

    if (tmds_mode & BIT1)
    {
        tx_mode |= BIT2;

        if (temp & BIT1)
        {
            tx_mode |= BIT3;
            tmp = MHal_HDMITx_Rx74WriteByte(0x15, 0x02);
            tmp = MHal_HDMITx_Rx74ReadByte(0x15, &regval);
            DBG_HDCP(printf("HDMI Advanced Cipher!!! %d \r\n", regval));
        }
    }
    else
    {
        if(temp & BIT1)
        {
            tx_mode  |= BIT2;
            tx_mode  |= BIT3;
            tmp = MHal_HDMITx_Rx74WriteByte(0x15,0x02);
            DBG_HDCP(printf("Tx select EESS and enable Advance Cipher!!\r\n"));
        }
    }

    psHDMITXResPri->stHdcpTxInfo.hdmitx_HdcpCheckRepeater_flag = FALSE;
    if (temp & BIT6)
    {
        tx_mode |= BIT1;
        psHDMITXResPri->stHdcpTxInfo.hdmitx_HdcpCheckRepeater_flag = TRUE;
        DBG_HDCP(printf("Rx is a Repeater!!!\r\n"));
    }
    MHal_HDMITX_SetHDCPConfig(tx_mode);
    tmp = TRUE;
    return tmp;
}

void MDrv_HDCPTx_InitVariable(void *pInstance)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHdcpTxInfo.hdcp_Rx_valid = FALSE;

    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A0;
    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_IDLE;
    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_PreSubState = HDCP14Tx_SubFSM_IDLE;

    psHDMITXResPri->stHdcpTxInfo.hdmitx_HdcpUseInternalKey_flag = TRUE;
    psHDMITXResPri->stHdcpTxInfo.hdmitx_HdcpStartAuth_flag = FALSE;
    psHDMITXResPri->stHdcpTxInfo.hdmitx_HdcpAuthDone_flag = FALSE;
    psHDMITXResPri->stHdcpTxInfo.hdmitx_HdcpCheckRepeater_flag = FALSE;

    psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPAuth_Status = E_HDMITX_HDCP_RESET;
    psHDMITXResPri->stHdcpTxInfo.hdmitx_unHDCPRx_Control = E_NORMAL_OUTPUT;
    psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPRxFail_Control = E_RXFail_NORMAL_OUTPUT;

    psHDMITXResPri->stHdcpTxInfo.revocationlist_ready = FALSE;
    psHDMITXResPri->stHdcpTxInfo.revocation_size = 0;
    psHDMITXResPri->stHdcpTxInfo.revocation_state = E_CHECK_NOT_READY;
    psHDMITXResPri->stHdcpTxInfo.HDCP_74_check = FALSE;

    MHal_HDMITx_HdcpDebugEnable(_u16DbgHDMITXSwitch & HDMITX_DBG_HDCP ? TRUE : FALSE);

    if (psHDMITXResPri->stHdcpTxInfo.hdmitx_HdcpUseInternalKey_flag == TRUE)
    {
        MHal_HDMITx_HdcpKeyInit(USE_INTERNAL_HDCP_KEY);
    }

    memset(g_u8Bstatus, 0x00, sizeof(g_u8Bstatus));
    memset(g_u8KSVList, 0x00, sizeof(g_u8KSVList));
    g_bValidKSVList = FALSE;

}

void MDrv_HDCPTx_SetAuthStartFlag(void* pInstance, MS_BOOL bFlag)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHdcpTxInfo.hdmitx_HdcpStartAuth_flag = bFlag;
}

void MDrv_HDCPTx_SetAuthDoneFlag(void* pInstance, MS_BOOL bFlag)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHdcpTxInfo.hdmitx_HdcpAuthDone_flag = bFlag;
}

void MDrv_HDCPTx_SetRxValid(void* pInstance, MS_BOOL bIsRxValid)
{
    _HDMITX_GET_VARIABLE();
    psHDMITXResPri->stHdcpTxInfo.hdcp_Rx_valid = bIsRxValid;
}

void MDrv_HDCPTx_SetFSMState(void* pInstance, enHDCP14Tx_MainStates enMainState, enHDCP14Tx_SubStates enSubState)
{
    _HDMITX_GET_VARIABLE();
    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = enMainState;
    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = enSubState;
}

void MDrv_HDCPTx_SetUnHDCPRxCtrl(void* pInstance, MDrvHDMITX_UNHDCPRX_CONTROL enUnHDCPCtrl)
{
    _HDMITX_GET_VARIABLE();
    psHDMITXResPri->stHdcpTxInfo.hdmitx_unHDCPRx_Control = enUnHDCPCtrl;
}

void MDrv_HDCPTx_SetHDCPRxFailCtrl(void* pInstance, MDrvHDMITX_UNHDCPRX_CONTROL enUnHDCPCtrl)
{
    _HDMITX_GET_VARIABLE();
    psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPRxFail_Control = enUnHDCPCtrl;
}

MS_BOOL MDrv_HDCPTx_GetAuthStartFlag(void* pInstance)
{
    _HDMITX_GET_VARIABLE();
    return psHDMITXResPri->stHdcpTxInfo.hdmitx_HdcpStartAuth_flag;
}

MS_BOOL MDrv_HDCPTx_GetAuthDoneFlag(void* pInstance)
{
    extern MS_BOOL MDrv_HDMITx_GetHdcpEnFlag(void*);
    extern MDrvHDMITX_FSM_STATE MDrv_HDMITx_GetFSMState(void*);

    _HDMITX_GET_VARIABLE();

    if (MDrv_HDMITx_GetHdcpEnFlag(pInstance) == TRUE)
        return psHDMITXResPri->stHdcpTxInfo.hdmitx_HdcpAuthDone_flag;
    else
        return (E_HDMITX_FSM_DONE == MDrv_HDMITx_GetFSMState(pInstance))? TRUE : FALSE;
}

void MDrv_HDCPTx_GetHdcpKey(void* pInstance, MS_BOOL useinternalkey, MS_U8 *data)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHdcpTxInfo.hdmitx_HdcpUseInternalKey_flag = useinternalkey;
    MHal_HDMITx_GetHdcpKey(useinternalkey, data);
}

MS_BOOL MDrv_HDCPTx_GetBksv(void* pInstance, MS_U8 *pucData)
{
    _HDMITX_GET_VARIABLE();

    memcpy(pucData, &psHDMITXResPri->stHdcpTxInfo.HDCP_BKSV, 5*sizeof(MS_U8));

    return psHDMITXResPri->stHdcpTxInfo.HDCP_74_check;
}

MS_BOOL MDrv_HDCPTx_GetAksv(void* pInstance, MS_U8 *pucData)
{
    _HDMITX_GET_VARIABLE();

    memcpy(pucData, &psHDMITXResPri->stHdcpTxInfo.HDCP_AKSV, 5*sizeof(MS_U8));

    return psHDMITXResPri->stHdcpTxInfo.HDCP_74_check;
}

void MDrv_HDCPTx_GetRevocationKeyList(void* pInstance, MS_U8 *data, MS_U16 size)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHdcpTxInfo.revocation_size= size;
    memcpy(&psHDMITXResPri->stHdcpTxInfo.hdcp_revocationlist[0], data, 5*size);
}

enHDCP14Tx_SubStates MDrv_HDCPTx_GetPreState(void* pInstance)
{
    _HDMITX_GET_VARIABLE();

    return psHDMITXResPri->stHdcpTxInfo.hdcp14tx_PreSubState;
}

MS_BOOL MDrv_HDCPTx_GetRxValid(void* pInstance)
{
    _HDMITX_GET_VARIABLE();

    return psHDMITXResPri->stHdcpTxInfo.hdcp_Rx_valid;
}

MDrvHDMITX_UNHDCPRX_CONTROL MDrv_HDCPTx_GetUnHdcpControl(void* pInstance)
{
    _HDMITX_GET_VARIABLE();

    return psHDMITXResPri->stHdcpTxInfo.hdmitx_unHDCPRx_Control;
}

MS_BOOL MDrv_HDCPTx_GetKSVList(MS_U8 *pu8Bstatus, MS_U8* pu8KSVList, MS_U16 u16BufLen, MS_U16 *pu16KSVLength)
{
    if (g_bValidKSVList == TRUE)
    {
        if ((pu8Bstatus != NULL) && (pu8KSVList != NULL) && (pu16KSVLength != NULL))
        {
            MS_U16 u16TmpLen = 0x00;

            u16TmpLen = (u16BufLen > g_u8Bstatus[0]) ? g_u8Bstatus[0] : u16BufLen;
            memcpy(pu8Bstatus, g_u8Bstatus, sizeof(g_u8Bstatus));
            memcpy(pu8KSVList, g_u8KSVList, u16TmpLen);
            *pu16KSVLength = g_u8Bstatus[0];
        }
    }

    return g_bValidKSVList;
}

MS_BOOL MDrv_HDCPTx_CheckAuthFailFlag(void* pInstance)
{
    _HDMITX_GET_VARIABLE();
    if (psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState == HDCP14Tx_SubFSM_AuthFail)
        return TRUE;
    else
        return FALSE;
}

MDrvHDMITX_REVOCATION_STATE MDrv_HDCPTx_RevocationKey_Check(void* pInstance)
{
    MDrvHDMITX_REVOCATION_STATE stRet;

    _HDMITX_DECLARE_VARIABE();
    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    _HDMITX_GET_VARIABLE_WITHOUT_DECLARE();

    stRet = psHDMITXResPri->stHdcpTxInfo.revocation_state;

    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return stRet;
}

MS_BOOL MDrv_HDCPTx_CheckRevokedKey(void* pInstance)
{

    MS_U16 i;
    MS_U8 j, u8bksv[5];

    MS_U8 u8Revokedksv[5] = {0x23, 0xDE, 0x5C, 0x43, 0x93};

    _HDMITX_GET_VARIABLE();

    if (!MHal_HDMITx_HDCP_Get_BKSV(&u8bksv[0]))
    {
        psHDMITXResPri->stHdcpTxInfo.revocation_state = E_CHECK_NOT_READY;
        return FALSE;
    }

    if (!psHDMITXResPri->stHdcpTxInfo.revocationlist_ready)
    {

        for(i=0;i<5;i++)
        {
            if(u8bksv[i] != u8Revokedksv[i])
            {
                psHDMITXResPri->stHdcpTxInfo.revocation_state = E_CHECK_NOT_REVOKED;
                return FALSE;
            }
        }
        DBG_HDCP(printf("MDrv_HDMITx_HDCP_CheckRevokedKey: Revoked Rx key!!\n"));
        psHDMITXResPri->stHdcpTxInfo.revocation_state = E_CHECK_REVOKED;
        return TRUE;
    }
    else
    {

        if (psHDMITXResPri->stHdcpTxInfo.revocation_size == 0)
        {
            psHDMITXResPri->stHdcpTxInfo.revocation_state = E_CHECK_NOT_REVOKED;
            return FALSE;
        }
        else
        {
            for(i=0 ; i<psHDMITXResPri->stHdcpTxInfo.revocation_size ; i++)
            {
                for(j=0 ; j<5 ; j++)
                {
                    if(psHDMITXResPri->stHdcpTxInfo.hdcp_revocationlist[5*i+j] != u8bksv[j])
                    break;
                }
                if(j==5)
                {
                    psHDMITXResPri->stHdcpTxInfo.revocation_state = E_CHECK_REVOKED;
                    return TRUE;
                }
            }
        }
    }

    psHDMITXResPri->stHdcpTxInfo.revocation_state = E_CHECK_NOT_REVOKED;
    return FALSE;
}

MS_BOOL MDrv_HDCPTx_IsSRMSignatureValid(MS_U8 *data, MS_U32 size)
{

    return TRUE;
}

void MDrv_HDCPTx_StartAuth(void* pInstance, MS_BOOL bFlag)
{
    extern void MDrv_HDMITx_SetFSMState(void*, MDrvHDMITX_FSM_STATE);

    _HDMITX_GET_VARIABLE();

    MDrv_HDMITx_SetHDCPFlag(pInstance, bFlag);

    if (bFlag)
    {
        MDrv_HDCPTx_SetAuthStartFlag(pInstance, TRUE);
        MDrv_HDCPTx_SetAuthDoneFlag(pInstance, FALSE);
        psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPAuth_Status = E_HDMITX_HDCP_RESET;

        MDrv_HDCPTx_SetFSMState(pInstance, HDCP14Tx_MainState_A0, HDCP14Tx_SubFSM_IDLE);

        DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HdcpTX_EVENT_RUN);
    }
    else
    {
        MDrv_HDCPTx_SetAuthStartFlag(pInstance, FALSE);
        MDrv_HDCPTx_SetAuthDoneFlag(pInstance, FALSE);
        psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPAuth_Status = E_HDMITX_HDCP_RESET;

        if (MDrv_HDMITx_GetEdidRdyFlag(pInstance) == TRUE)
            MDrv_HDMITx_SetFSMState(pInstance, E_HDMITX_FSM_TRANSMIT);
        else
            MDrv_HDMITx_SetFSMState(pInstance, E_HDMITX_FSM_VALIDATE_EDID);

        DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HDMITX_EVENT_RUN);

        _MDrv_HDCPTx_StopRiTimer();
    }
}

void HDCPTx_Handler(void* pInstance, MS_U32 u32State)
{
    static MS_BOOL bPolling = FALSE;
    static MS_BOOL bCheckDone = FALSE;

    extern MS_BOOL MDrv_HDMITx_GetTmdsEnFlag(void* );
    extern MS_BOOL MDrv_HDMITx_GetHdcpEnFlag(void* );
    extern MS_BOOL MDrv_HDMITx_GetAVMUTEStatus(void* );
    extern void MDrv_HDMITx_SetAVMUTE(void* , MS_BOOL);

    _HDMITX_GET_VARIABLE();

    if(gbCurRxStatus != E_HDMITX_DVIClock_H_HPD_H || MDrv_HDMITx_GetTmdsEnFlag(pInstance) == FALSE)
        return;

    if (MDrv_HDCPTx_GetRxValid(pInstance) == FALSE)
    {
        MHal_HDMITx_HdcpSetEncrypt(DISABLE);
        MDrv_HDCPTx_SetFSMState(pInstance, HDCP14Tx_MainState_A0, HDCP14Tx_SubFSM_IDLE);

        bPolling = FALSE;
        bCheckDone = FALSE;

        if (psHDMITXResPri->stHdcpTxInfo.hdmitx_unHDCPRx_Control == E_HDCP_ENCRYPTION)
        {
            MHal_HDMITx_HdcpSetEncrypt(ENABLE);
        }
        else if (psHDMITXResPri->stHdcpTxInfo.hdmitx_unHDCPRx_Control == E_BLUE_SCREEN)
        {
            _MDrv_HDCPTx_StopRiTimer();

            MDrv_HDMITx_SetVideoOnOff(pInstance, FALSE);
            MDrv_HDMITx_SetAudioOnOff(pInstance, FALSE);
        }
        else
        {
            _MDrv_HDCPTx_StopRiTimer();
            MHal_HDMITx_HdcpSetEncrypt(DISABLE);
            MDrv_HDMITx_SetVideoOnOff(pInstance, TRUE);
            MDrv_HDMITx_SetAudioOnOff(pInstance, TRUE);
        }

    }

    if (MDrv_HDMITx_GetTmdsEnFlag(pInstance) == TRUE)
    {
        if (MDrv_HDMITx_GetHdcpEnFlag(pInstance) == TRUE)
        {
            switch (psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState)
            {
                case HDCP14Tx_MainState_A0:
                    switch (psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState)
                    {
                        case HDCP14Tx_SubFSM_AuthFail:
                        {
                            if (psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPRxFail_Control == E_RXFail_HDCP_ENCRYPTION)
                            {
                                MHal_HDMITx_HdcpSetEncrypt(ENABLE);
                            }
                            else if (psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPRxFail_Control == E_RXFail_BLUE_SCREEN)
                            {
                                _MDrv_HDCPTx_StopRiTimer();

                                MDrv_HDMITx_SetVideoOnOff(pInstance, FALSE);
                                MDrv_HDMITx_SetAudioOnOff(pInstance, FALSE);
                            }
                            else
                            {
                                _MDrv_HDCPTx_StopRiTimer();
                                MHal_HDMITx_HdcpSetEncrypt(DISABLE);
                                MDrv_HDMITx_SetVideoOnOff(pInstance, TRUE);
                                MDrv_HDMITx_SetAudioOnOff(pInstance, TRUE);
                            }

                            if (MDrv_HDMITx_GetHdcpEnFlag(pInstance) == TRUE)
                            {
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A0;
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_IDLE;
                            }

                            psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A0;
                            psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_IDLE;
                            psHDMITXResPri->stHdcpTxInfo.hdcp14tx_PreSubState = HDCP14Tx_SubFSM_AuthFail;
                        }
                        break;

                        case HDCP14Tx_SubFSM_IDLE:
                            {
                                MS_U16 wBstatus = 0;

                                memset(g_u8Bstatus, 0x00, sizeof(g_u8Bstatus));
                                memset(g_u8KSVList, 0x00, sizeof(g_u8KSVList));
                                g_bValidKSVList = FALSE;

                                if (MDrv_HDMITx_GetOutputMode(pInstance) & 0x02)
                                {
                                    if ((bCheckDone == FALSE) && (_MDrv_HDCP_GetTimeDiff(gdwPreTime, gdwCurTime) < HDCP14TX_BSTATUS_TIMEOUT_CNT))
                                    {
                                        if (bPolling == FALSE)
                                            gdwPreTime = DrvHdmitxOsGetSystemTime();

                                        bPolling = TRUE;
                                        gdwCurTime = DrvHdmitxOsGetSystemTime();

                                        if (MHal_HDMITx_HDCP_Get_BStatus(&wBstatus) == TRUE)
                                        {
                                            psHDMITXResPri->stHdcpTxInfo.ucBStatus[1] = (MS_U8)((wBstatus & 0xFF00)>>8);
                                            psHDMITXResPri->stHdcpTxInfo.ucBStatus[0] = (MS_U8)(wBstatus & 0x00FF);

                                            if (wBstatus & BIT12)
                                            {
                                                bPolling = FALSE;
                                                bCheckDone = TRUE;

                                            }
                                            else
                                            {
                                                bPolling = TRUE;
                                                bCheckDone = FALSE;
                                                DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HdcpTX_EVENT_RUN);
                                                return;
                                            }
                                        }
                                    }
                                }

                                gRepeaterFailTime = 0;
                                gRepeaterStartTime = DrvHdmitxOsGetSystemTime();

                                psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPAuth_Status = E_HDMITX_HDCP_WAITING_ACTIVE_RX;

                                MHal_HDMITx_HdcpSetEncrypt(DISABLE);

                                psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPAuth_Status = _MDrv_HDCPTx_AuthWaitingActiveRx();

                                if (psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPAuth_Status == E_HDMITX_HDCP_RX_IS_NOT_VALID)
                                {
                                    MDrv_HDCPTx_SetRxValid(pInstance, FALSE);

                                    if (psHDMITXResPri->stHdcpTxInfo.hdmitx_unHDCPRx_Control == E_HDCP_ENCRYPTION)
                                    {
                                        MHal_HDMITx_HdcpSetEncrypt(ENABLE);
                                    }
                                    else if (psHDMITXResPri->stHdcpTxInfo.hdmitx_unHDCPRx_Control == E_BLUE_SCREEN)
                                    {
                                        _MDrv_HDCPTx_StopRiTimer();

                                        MDrv_HDMITx_SetVideoOnOff(pInstance, FALSE);
                                        MDrv_HDMITx_SetAudioOnOff(pInstance, FALSE);
                                    }
                                    else
                                    {
                                        _MDrv_HDCPTx_StopRiTimer();
                                        MHal_HDMITx_HdcpSetEncrypt(DISABLE);
                                        MDrv_HDMITx_SetVideoOnOff(pInstance, TRUE);
                                        MDrv_HDMITx_SetAudioOnOff(pInstance, TRUE);
                                    }

                                    if (MDrv_HDMITx_GetHdcpEnFlag(pInstance) == TRUE)
                                    {
                                        psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A0;
                                        psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_IDLE;
                                    }

                                    MDrv_HDCPTx_SetAuthDoneFlag(pInstance, FALSE);
                                }
                                else
                                {
                                    MDrv_HDCPTx_SetRxValid(pInstance, TRUE);

                                    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A0;
                                    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_ExchangeKSV;
                                    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_PreSubState = HDCP14Tx_SubFSM_IDLE;
                                    gdwPreTime = DrvHdmitxOsGetSystemTime();

                                }
                            }
                        break;
                        case HDCP14Tx_SubFSM_ExchangeKSV:
                            {

                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_PreSubState = HDCP14Tx_SubFSM_ExchangeKSV;

                                if (MHal_HDMITx_HdcpWriteAn(USE_AUTO_GEN_AN) == TRUE)
                                {
                                    DrvHdmitxOsMsDelay(HDCP_DDC_SAMPLE_PERIOD);

                                    if (MHal_HDMITx_HdcpWriteAksv() == TRUE)
                                    {
                                        gdwPreTime = DrvHdmitxOsGetSystemTime();
                                        psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A1andA2;
                                        psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_VerifyBksv;
                                    }
                                    else
                                    {
                                        psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPAuth_Status = E_HDMITX_HDCP_TX_KEY_FAIL;
                                        psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A0;
                                        psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_AuthFail;
                                        DBG_HDCP(printf("%s::MHal_HDMITx_HdcpWriteAksv fail!! \n", __FUNCTION__));
                                    }
                                }
                                else
                                {
                                    psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPAuth_Status = E_HDMITX_HDCP_TX_KEY_FAIL;

                                    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A0;
                                    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_AuthFail;
                                    DBG_HDCP(printf("%s::Exchange KSV fail!! \n", __FUNCTION__));
                                }
                            }
                        break;

                        default:
                            DBG_HDCP(printf("[HDCP14TX]%s::Invalid State!\n", __FUNCTION__));
                        break;
                    }

                    DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HdcpTX_EVENT_RUN);
                break;

                case HDCP14Tx_MainState_A1andA2:
                    switch (psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState)
                    {
                        case HDCP14Tx_SubFSM_IDLE:
                        break;

                        case HDCP14Tx_SubFSM_VerifyBksv:

                            psHDMITXResPri->stHdcpTxInfo.hdcp14tx_PreSubState = HDCP14Tx_SubFSM_VerifyBksv;

                            if(_MDrv_HDCPTx_HdcpSyncSetting(pInstance, MDrv_HDMITx_GetOutputMode(pInstance)) == FALSE)
                            {
                                DBG_HDCP(printf("%s::I2C Read BCaps ERROR!\n", __FUNCTION__));

                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A0;
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_AuthFail;
                                psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPAuth_Status = E_HDMITX_HDCP_TX_KEY_FAIL;
                                psHDMITXResPri->stHdcpTxInfo.HDCP_74_check = FALSE;

                                break;
                            }
                            else
                            {
                                if (MHal_HDMITx_HdcpCheckBksvLn() == TRUE)
                                {
                                    MHal_HDMITx_GET74(0x00, psHDMITXResPri->stHdcpTxInfo.HDCP_BKSV);
                                    MHal_HDMITx_GET74(0x10, psHDMITXResPri->stHdcpTxInfo.HDCP_AKSV);
                                    psHDMITXResPri->stHdcpTxInfo.HDCP_74_check = TRUE;
                                    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A3;
                                    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_IDLE;
                                }
                                else
                                {
                                    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A0;
                                    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_AuthFail;
                                    psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPAuth_Status = E_HDMITX_HDCP_TX_KEY_FAIL;
                                    psHDMITXResPri->stHdcpTxInfo.HDCP_74_check = FALSE;
                                }
                            }
                        break;

                        default:
                            DBG_HDCP(printf("%s::Invalid State!\n", __FUNCTION__));
                        break;
                    }
                    DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HdcpTX_EVENT_RUN);
                break;

                case HDCP14Tx_MainState_A3:
                    switch (psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState)
                    {
                        case HDCP14Tx_SubFSM_IDLE:

                            if (MDrv_HDCPTx_CheckRevokedKey(pInstance) == TRUE)
                            {
                                DBG_HDCP(printf("%s::Revoke BKSV !!\n", __FUNCTION__));
                                psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPAuth_Status = E_HDMITX_HDCP_RX_KEY_REVOKED;
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A0;
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_AuthFail;
                                MDrv_HDCPTx_SetRxValid(pInstance, FALSE);
                                break;
                            }
                            else
                            {
                                MHal_HDMITx_HdcpStartCipher();
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A3;
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_CheckR0;

                            }
                        break;

                        case HDCP14Tx_SubFSM_CheckR0:

                            gdwCurTime = DrvHdmitxOsGetSystemTime();
                            if (_MDrv_HDCP_GetTimeDiff(gdwPreTime, gdwCurTime) < HDCP14TX_R0_WDT)
                            {

                                break;
                            }
                            gdwPreTime = gdwCurTime;

                            {
                                if (_MDrv_HDCPTX_AuthCheckRi() == E_HDMITX_HDCP_SYNC_RI_PASS)
                                {
                                    if (psHDMITXResPri->stHdcpTxInfo.hdmitx_HdcpCheckRepeater_flag == TRUE)
                                    {
                                        psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A6;
                                        psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_IDLE;
                                        psHDMITXResPri->stHdcpTxInfo.hdcp14tx_PreSubState = HDCP14Tx_SubFSM_CheckR0;
                                    }
                                    else
                                    {
                                        psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A4;
                                        psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_IDLE;
                                        psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPAuth_Status = E_HDMITX_HDCP_SYNC_RI_PASS;
                                        psHDMITXResPri->stHdcpTxInfo.hdcp14tx_PreSubState = HDCP14Tx_SubFSM_CheckR0;
                                    }
                                }
                                else
                                {
                                    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A0;
                                    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_AuthFail;
                                    psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPAuth_Status = E_HDMITX_HDCP_SYNC_RI_FAIL;
                                    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_PreSubState = HDCP14Tx_SubFSM_CheckR0;
                                }
                            }

                        break;

                        default:
                            psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A0;
                            psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_AuthFail;
                            DBG_HDCP(printf("%s::Invalid State!\n", __FUNCTION__));
                        break;
                    }
                    DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HdcpTX_EVENT_RUN);
                break;

                case HDCP14Tx_MainState_A4:
                    switch (psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState)
                    {
                        case HDCP14Tx_SubFSM_IDLE:
                            psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A4;
                            psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_AuthDone;
                            DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HdcpTX_EVENT_RUN);
                        break;

                        case HDCP14Tx_SubFSM_AuthDone:
                            MDrv_HDMITx_SetVideoOnOff(pInstance, TRUE);
                            MDrv_HDMITx_SetAudioOnOff(pInstance, TRUE);

                            if (MDrv_HDMITx_GetAVMUTEStatus(pInstance) == TRUE)
                            {
                                MDrv_HDMITx_SetAVMUTE(pInstance, FALSE);
                            }

                            MHal_HDMITx_HdcpAuthPass();
                            MDrv_HDCPTx_SetAuthDoneFlag(pInstance, TRUE);
                            psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A4;
                            psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_CheckRi;
                            psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPAuth_Status = E_HDMITX_HDCP_AUTH_DONE;
                            psHDMITXResPri->stHdcpTxInfo.hdcp14tx_PreSubState = HDCP14Tx_SubFSM_AuthDone;

                            if (_s32HDCPRiTimerId > 0)
                            {
                                DrvHdmitxOsDeleteTimer(&_tHDCPRiTimerCfg);
                                _s32HDCPRiTimerId = -1;
                            }

                            _tHDCPRiTimerCfg.s32Id = -1;
                            _tHDCPRiTimerCfg.u32TimerOut = gHDCPCheckRiTimer;
                            _tHDCPRiTimerCfg.pfnFunc = _MDrv_HDMITX_HDCP_Ri_TimerCallback;

                            if(DrvHdmitxOsCreateTimer(&_tHDCPRiTimerCfg))
                            {
                                _s32HDCPRiTimerId = _tHDCPRiTimerCfg.s32Id;

                            }
                            else
                            {
                                _s32HDCPRiTimerId = -1;
                            }

                        break;

                        case HDCP14Tx_SubFSM_CheckRi:

                            if (u32State & E_HdcpTX_EVENT_RITIMER)
                            {
                                if (_MDrv_HDCPTX_AuthCheckRi() == E_HDMITX_HDCP_SYNC_RI_FAIL)
                                {
                                    DBG_HDCP(printf("%s::Check Ri failed! %d\n", __FUNCTION__, (unsigned int)gdwCurTime));

                                    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A0;
                                    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_AuthFail;
                                    MHal_HDMITx_HdcpSetEncrypt(DISABLE);
                                    psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPAuth_Status = E_HDMITX_HDCP_SYNC_RI_FAIL;
                                    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_PreSubState = HDCP14Tx_SubFSM_CheckRi;
                                    DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HdcpTX_EVENT_RUN);
                                }

                            }
                        break;

                        default:
                        break;
                    }
                break;

                case HDCP14Tx_MainState_A5:
                break;

                case HDCP14Tx_MainState_A6:
                    switch (psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState)
                    {
                        case HDCP14Tx_SubFSM_IDLE:

                            if (psHDMITXResPri->stHdcpTxInfo.hdmitx_HdcpCheckRepeater_flag == TRUE)
                            {
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A8;
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_IDLE;
                            }
                            else
                            {
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A4;
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_IDLE;
                            }
                        break;
                        default:
                            DBG_HDCP(printf("%s::Invalid State!\n", __FUNCTION__));
                        break;
                    }
                    DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HdcpTX_EVENT_RUN);
                break;

                case HDCP14Tx_MainState_A7:
                    DBG_HDCP(printf("%s::Invalid State!\n", __FUNCTION__));
                break;

                case HDCP14Tx_MainState_A8:
                    switch (psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState)
                    {
                        case HDCP14Tx_SubFSM_IDLE:

                            gdwPreTime = DrvHdmitxOsGetSystemTime();
                            psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A8;
                            psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_PollingRdyBit;
                        break;

                        case HDCP14Tx_SubFSM_PollingRdyBit:

                            gdwCurTime = DrvHdmitxOsGetSystemTime();
                            if (_MDrv_HDCP_GetTimeDiff(gdwPreTime, gdwCurTime) < HDCP14TX_REP_RDY_BIT_WDT)
                            {
                                if (_MDrv_HDCPTx_AuthCheckRepeaterReady() == E_HDMITX_HDCP_REPEATER_NOT_READY)
                                {

                                    break;
                                }
                                else
                                {

                                    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A9;
                                    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_AuthWithRepeater;
                                    psHDMITXResPri->stHdcpTxInfo.hdcp14tx_PreSubState = HDCP14Tx_SubFSM_PollingRdyBit;
                                }
                            }
                            else
                            {
                                DBG_HDCP(printf("%s::Polling Repeater Ready Bit Timeout !!\n", __FUNCTION__));
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A0;
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_AuthFail;
                                psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPAuth_Status = E_HDMITX_HDCP_REPEATER_TIMEOUT;
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_PreSubState = HDCP14Tx_SubFSM_PollingRdyBit;
                            }
                        break;

                        default:
                            DBG_HDCP(printf("%s::Invalid State!\n", __FUNCTION__));
                        break;
                    }
                    DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HdcpTX_EVENT_RUN);
                break;

                case HDCP14Tx_MainState_A9:
                    switch (psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState)
                    {
                        case HDCP14Tx_SubFSM_IDLE:
                            psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A9;
                            psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_AuthWithRepeater;
                        break;

                        case HDCP14Tx_SubFSM_AuthWithRepeater:
                            if (_MDrv_HDCPTx_CheckRepeater() == E_HDMITX_HDCP_REPEATER_SHA1_PASS)
                            {
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A4;
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_IDLE;
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_PreSubState = HDCP14Tx_SubFSM_AuthWithRepeater;
                            }
                            else
                            {
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A0;
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_AuthFail;
                                psHDMITXResPri->stHdcpTxInfo.hdcp14tx_PreSubState = HDCP14Tx_SubFSM_AuthWithRepeater;
                            }
                        break;

                        default:
                            DBG_HDCP(printf("%s::Invalid State!\n", __FUNCTION__));
                        break;
                    }
                    DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HdcpTX_EVENT_RUN);
                break;

                default:
                break;
            }

        }
        else
        {
            MDrv_HDCPTx_SetAuthDoneFlag(pInstance, FALSE);
            psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPAuth_Status = E_HDMITX_HDCP_AUTH_FAIL;
        }
    }
    else
    {
        MDrv_HDCPTx_SetAuthDoneFlag(pInstance, FALSE);
        psHDMITXResPri->stHdcpTxInfo.hdcp14tx_MainState = HDCP14Tx_MainState_A0;
        psHDMITXResPri->stHdcpTxInfo.hdcp14tx_SubState = HDCP14Tx_SubFSM_IDLE;
        psHDMITXResPri->stHdcpTxInfo.hdmitx_HDCPAuth_Status = E_HDMITX_HDCP_RX_IS_NOT_VALID;
        psHDMITXResPri->stHdcpTxInfo.revocation_state = E_CHECK_NOT_READY;
        psHDMITXResPri->stHdcpTxInfo.HDCP_74_check = FALSE;
    }
}

MS_BOOL MDrv_HDCPTx_Init(void *pInstance)
{

    MDrv_HDCPTx_InitVariable(pInstance);

    return TRUE;
}

void ____HDMITx_Relative_Func____(void){}

static void _MDrv_HDMITX_CheckRx_TimerCallback(MS_U32 stTimer, MS_U32 u32Data)
{

    gbCurRxStatus = MHal_HDMITx_GetRXStatus();

    if(g_bHpdIrqEn)
    {
        if(gbCurRxStatus == E_HDMITX_DVIClock_L_HPD_L || gbCurRxStatus == E_HDMITX_DVIClock_H_HPD_L)
        {
            DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HDMITX_EVENT_RXTIMER);
        }
    }
    else
    {
        DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HDMITX_EVENT_RXTIMER);
    }
}

void _MDrv_HDMITX_InitEdidField(void* pInstance)
{
    _HDMITX_GET_VARIABLE();

    memset(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.EdidBlk0, 0x00, HDMITX_EDID_BLK_SIZE*sizeof(MS_U8));
    memset(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.EdidBlk1, 0x00, HDMITX_EDID_BLK_SIZE*sizeof(MS_U8));
    memset(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.ManufacturerID, 0x00, 3*sizeof(MS_U8));
    memset(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.CEADataBlkLen, 0x00, HDMITX_CEA_DAT_BLK_TYPE_NUM*sizeof(MS_U8));
    memset(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.PhyAddr, 0x00, 2*sizeof(MS_U8));
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportHdmi = FALSE;

    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HF_VSDBVerInfo = 0x00;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.MaxTmdsCharRate = 0x00;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportIndependView = FALSE;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportDualView = FALSE;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.Support3DOsdDisparity = FALSE;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportLTEScramble = FALSE;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportSCDC = FALSE;

    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YUV420DeepColorInfo = 0x00;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.AudSupportAI = FALSE;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.b3DPresent = FALSE;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.Support2D_50Hz = FALSE;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.Support2D_60Hz = FALSE;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.Support3D_50Hz = FALSE;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.Support3D_60Hz = FALSE;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.ColorDepthInfo = E_HDMITX_VIDEO_CD_NoID;

    memset(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.AudioDataBlk, 0x00, 32*sizeof(MS_U8));
    memset(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk, 0x00, 32*sizeof(MS_U8));
    memset(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VendorDataBlk, 0x00, 32*sizeof(MS_U8));
    memset(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SpeakerAllocDataBlk, 0x00, 32*sizeof(MS_U8));
    memset(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VESA_DTCDataBlk, 0x00, 32*sizeof(MS_U8));
    memset(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HdmiVICList, 0x00, 7*sizeof(MS_U8));
    memset(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming, 0x00, 32*sizeof(stHDMITX_RXEDID_VIDEO_INFO));

    memset(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HDMI_VSDB, 0x00, 32*sizeof(MS_U8));
    memset(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HF_VSDB, 0x00, 32*sizeof(MS_U8));
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HDMI_VSDB_Len = 0x00;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HF_VSDB_Len = 0x00;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.b3dMultiPresent = 0x00;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.Hdmi3DLen = 0x00;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HdmiVICLen = 0x00;

    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.Support420ColorFmt = FALSE;
    memset(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YCbCr420VidDataBlk, 0x00, 32*sizeof(MS_U8));
    memset(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YCbCr420CapMapDataBlk, 0x00, 32*sizeof(MS_U8));

    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.ExtColorimetry = 0x00;

    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.bSupportHDR = FALSE;
    memset(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HDRStaticDataBlk, 0x00, 32*sizeof(MS_U8));

    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoCapDataBlk = 0x00;
}

static MsHDMITX_AVI_VIC _MDrv_HDMIRx_MapVideoTimingToVIC(MsHDMITX_VIDEO_TIMING timing)
{

    switch(timing)
    {
        case E_HDMITX_RES_640x480p:
            return E_HDMITX_VIC_640x480p_60_4_3;

        case E_HDMITX_RES_720x480i:
            return E_HDMITX_VIC_720x480i_60_16_9;

        case E_HDMITX_RES_720x576i:
            return E_HDMITX_VIC_720x576i_50_16_9;

        case E_HDMITX_RES_720x480p:
            return E_HDMITX_VIC_720x480p_60_16_9;

        case E_HDMITX_RES_720x576p:
            return E_HDMITX_VIC_720x576p_50_16_9;

        case E_HDMITX_RES_1280x720p_50Hz:
            return E_HDMITX_VIC_1280x720p_50_16_9;

        case E_HDMITX_RES_1280x720p_60Hz:
            return E_HDMITX_VIC_1280x720p_60_16_9;

        case E_HDMITX_RES_1920x1080i_50Hz:
            return E_HDMITX_VIC_1920x1080i_50_16_9;

        case E_HDMITX_RES_1920x1080i_60Hz:
            return E_HDMITX_VIC_1920x1080i_60_16_9;

        case E_HDMITX_RES_1920x1080p_24Hz:
            return E_HDMITX_VIC_1920x1080p_24_16_9;

        case E_HDMITX_RES_1920x1080p_25Hz:
            return E_HDMITX_VIC_1920x1080p_25_16_9;

        case E_HDMITX_RES_1920x1080p_30Hz:
            return E_HDMITX_VIC_1920x1080p_30_16_9;

        case E_HDMITX_RES_1920x1080p_50Hz:
            return E_HDMITX_VIC_1920x1080p_50_16_9;

        case E_HDMITX_RES_1920x1080p_60Hz:
            return E_HDMITX_VIC_1920x1080p_60_16_9;

        case E_HDMITX_RES_1920x2205p_24Hz:
            return E_HDMITX_VIC_1920x1080p_24_16_9;

        case E_HDMITX_RES_1280x1470p_50Hz:
            return E_HDMITX_VIC_1280x720p_50_16_9;

        case E_HDMITX_RES_1280x1470p_60Hz:
            return E_HDMITX_VIC_1280x720p_60_16_9;

        case E_HDMITX_RES_3840x2160p_24Hz:
            return E_HDMITX_VIC_3840x2160p_24_16_9;

        case E_HDMITX_RES_3840x2160p_25Hz:
            return E_HDMITX_VIC_3840x2160p_25_16_9;

        case E_HDMITX_RES_3840x2160p_30Hz:
            return E_HDMITX_VIC_3840x2160p_30_16_9;

        case E_HDMITX_RES_3840x2160p_50Hz:
            return E_HDMITX_VIC_3840x2160p_50_16_9;

        case E_HDMITX_RES_3840x2160p_60Hz:
            return E_HDMITX_VIC_3840x2160p_60_16_9;

        case E_HDMITX_RES_4096x2160p_24Hz:
            return E_HDMITX_VIC_4096x2160p_24_256_135;

        case E_HDMITX_RES_4096x2160p_25Hz:
            return E_HDMITX_VIC_4096x2160p_25_256_135;

        case E_HDMITX_RES_4096x2160p_30Hz:
            return E_HDMITX_VIC_4096x2160p_30_256_135;

        case E_HDMITX_RES_4096x2160p_50Hz:
            return E_HDMITX_VIC_4096x2160p_50_256_135;

        case E_HDMITX_RES_4096x2160p_60Hz:
            return E_HDMITX_VIC_4096x2160p_60_256_135;

        case E_HDMITX_RES_1280x720p_24Hz:
            return E_HDMITX_VIC_1280x720p_24_16_9;

        case E_HDMITX_RES_1280x720p_25Hz:
            return E_HDMITX_VIC_1280x720p_25_16_9;

        case E_HDMITX_RES_1280x720p_30Hz:
            return E_HDMITX_VIC_1280x720p_30_16_9;

        default:
            printf("[HDMITx]: Error video timing: %d\n", timing);
            return E_HDMITX_VIC_NOT_AVAILABLE;
    }
}

MsHDMITX_VIDEO_FORMAT _MDrv_HDMIRx_VideoFormat(MsHDMITX_VIDEO_TIMING idx)
{
    MsHDMITX_VIDEO_FORMAT eFmt = E_HDMITX_VIDEO_FORMAT_CE;

    if((_MDrv_HDMIRx_MapVideoTimingToVIC(idx) == E_HDMITX_VIC_640x480p_60_4_3)||
        (_MDrv_HDMIRx_MapVideoTimingToVIC(idx) == E_HDMITX_VIC_NOT_AVAILABLE))
    {
        eFmt = E_HDMITX_VIDEO_FORMAT_IT;
    }

    return eFmt;
}

void _MDrv_HDMITx_ParseDeepColorInfo(void* pInstance, MS_U8 u8DataByte)
{

    _HDMITX_GET_VARIABLE();

    if ( u8DataByte & 0x40 )
    {
        psHDMITXResPri->stHDMITxInfo.RxEdidInfo.ColorDepthInfo = E_HDMITX_VIDEO_CD_48Bits;

            printf("%s::Support Color Depth 48-bit\r\n", __FUNCTION__);

    }
    else if ( u8DataByte & 0x20 )
    {
        psHDMITXResPri->stHDMITxInfo.RxEdidInfo.ColorDepthInfo = E_HDMITX_VIDEO_CD_36Bits;

            printf("%s::Support Color Depth 36-bit\r\n", __FUNCTION__);

    }
    else if ( u8DataByte & 0x10 )
    {
        psHDMITXResPri->stHDMITxInfo.RxEdidInfo.ColorDepthInfo = E_HDMITX_VIDEO_CD_30Bits;

            printf("%s::Support Color Depth 30-bit\r\n", __FUNCTION__);

    }
    else
        psHDMITXResPri->stHDMITxInfo.RxEdidInfo.ColorDepthInfo = E_HDMITX_VIDEO_CD_24Bits;

}

MS_BOOL _MDrv_HDMITx_ParseHdmiVSDB(void* pInstance, MS_U8* pu8BlkData, MS_U8 u8BlkLen, MS_U8 u8SupTimingNum)
{

    MS_U8 i = 0;

    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.PhyAddr[0] = *(pu8BlkData + 3);
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.PhyAddr[1] = *(pu8BlkData + 4);

        DBG_HDMITX(printf("Physcal Address = [%d, %d, %d, %d]\r\n", (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.PhyAddr[0] & 0xF0) >> 4, \
                psHDMITXResPri->stHDMITxInfo.RxEdidInfo.PhyAddr[0] & 0x0F, (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.PhyAddr[1] & 0xF0) >> 4, \
                psHDMITXResPri->stHDMITxInfo.RxEdidInfo.PhyAddr[1] & 0x0F));

    if (u8BlkLen > 5)
    {
        psHDMITXResPri->stHDMITxInfo.RxEdidInfo.AudSupportAI = (*(pu8BlkData + 5) & 0x80)? TRUE : FALSE;

            DBG_HDMITX(printf("%s::Support AI = %d !\n", __FUNCTION__, psHDMITXResPri->stHDMITxInfo.RxEdidInfo.AudSupportAI));

        _MDrv_HDMITx_ParseDeepColorInfo(pInstance, *(pu8BlkData + 5));

        if (u8BlkLen > 7)
        {
            if ( *(pu8BlkData + 7) & 0x20 )
            {
                MS_U8 u8IdxOffset = 0;

                if ((*(pu8BlkData + 7) & 0xC0) == 0xC0)
                    u8IdxOffset = 4;
                else if ((*(pu8BlkData + 7) & 0xC0) == 0x40)
                    u8IdxOffset = 2;
                else
                    u8IdxOffset = 0;

                if( (*(pu8BlkData + 6)) > psHDMITXResPri->stHDMITxInfo.RxEdidInfo.MaxTmdsCharRate)
                {
                    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.MaxTmdsCharRate = *(pu8BlkData + 6);
                }

                if (u8BlkLen > (u8IdxOffset + 9))
                {
                    if ( (*(pu8BlkData + u8IdxOffset + 8) & 0x80) || ( ((*(pu8BlkData + u8IdxOffset + 9) & 0xE0) >> 5) > 0 ))
                    {
                        MS_U8 u8_3dMultiPresent = 0;
                        MS_U8 u8_Hdmi3DLen = 0;
                        MS_U8 u8_HdmiVICLen = 0;
                        MS_U16 u16_3dStructAll = 0;
                        MS_U16 u16_3dMask = 0;

                        psHDMITXResPri->stHDMITxInfo.RxEdidInfo.b3DPresent = (*(pu8BlkData + u8IdxOffset + 8) & 0x80) ? TRUE : FALSE;
                        u8_3dMultiPresent = (*(pu8BlkData + u8IdxOffset + 8) & 0x60) >> 5;
                        u8_Hdmi3DLen = (*(pu8BlkData + u8IdxOffset + 9) & 0x1F);
                        u8_HdmiVICLen = (*(pu8BlkData + u8IdxOffset + 9) & 0xE0) >> 5;
                        psHDMITXResPri->stHDMITxInfo.RxEdidInfo.b3dMultiPresent = u8_3dMultiPresent;
                        psHDMITXResPri->stHDMITxInfo.RxEdidInfo.Hdmi3DLen = u8_Hdmi3DLen;
                        psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HdmiVICLen = u8_HdmiVICLen;

                        if(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.Support2D_60Hz && psHDMITXResPri->stHDMITxInfo.RxEdidInfo.b3DPresent)
                            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.Support3D_60Hz = TRUE;

                        if(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.Support2D_50Hz && psHDMITXResPri->stHDMITxInfo.RxEdidInfo.b3DPresent)
                            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.Support3D_50Hz = TRUE;

                        DBG_HDMITX(printf("%s::3dmulti_present=%x, 3DLen=%d, VicLen=%d !\n",
                                __FUNCTION__, u8_3dMultiPresent, u8_Hdmi3DLen, u8_HdmiVICLen));

                        if ( u8_HdmiVICLen > 0 )
                        {
                            if ( u8BlkLen > (u8IdxOffset + 9 + u8_HdmiVICLen))
                            {
                                for ( i = 0; i < u8_HdmiVICLen; i++ )
                                    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HdmiVICList[i] = *(pu8BlkData + u8IdxOffset + 10 + i);

                                DBG_HDMITX(printf("%s::HDMI VIC list\r\n",__FUNCTION__));
                                for ( i = 0; i < u8_HdmiVICLen; i++ )
                                    DBG_HDMITX(printf("0x%02X ", psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HdmiVICList[i]));
                                DBG_HDMITX(printf("\n"));

                                u8IdxOffset += u8_HdmiVICLen;
                            }
                        }

                            DBG_HDMITX(printf("3D_MultiPresent = 0x%02X\r\n", u8_3dMultiPresent));

                        if (u8_3dMultiPresent == 0x01)
                        {

                            if (u8BlkLen > (u8IdxOffset + 11))
                            {
                                u16_3dStructAll = (*(pu8BlkData + u8IdxOffset + 10) << 8) |    (*(pu8BlkData + u8IdxOffset + 11));
                                for ( i = 0; i < ((u8SupTimingNum > 16) ? 16 : u8SupTimingNum); i++ )
                                {
                                    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[i].Video3DInfo = u16_3dStructAll;

                                        DBG_HDMITX(printf("SupVidTiming[%02d].Video3DInfo = 0x%02X\r\n", i, u16_3dStructAll));

                                }
                                u8_Hdmi3DLen = (u8_Hdmi3DLen > 2) ? (u8_Hdmi3DLen - 2) : 0;
                            }

                        }
                        else if (u8_3dMultiPresent == 0x02)
                        {

                            if (u8BlkLen > (u8IdxOffset + 13))
                            {
                                u16_3dStructAll = (*(pu8BlkData + u8IdxOffset + 10) << 8) |    (*(pu8BlkData + u8IdxOffset + 11));
                                u16_3dMask = (*(pu8BlkData + u8IdxOffset + 12) << 8) | (*(pu8BlkData + u8IdxOffset + 13));

                                for ( i = 0; i < ((u8SupTimingNum > 16) ? 16 : u8SupTimingNum); i++ )
                                {
                                    if ((u16_3dMask >> i) & 0x01)
                                        psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[i].Video3DInfo = u16_3dStructAll;
                                    else
                                        psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[i].Video3DInfo = 0;

                                    DBG_HDMITX(printf("SupVidTiming[%02d].Video3DInfo = 0x%02X\r\n", i, u16_3dStructAll));

                                }
                                u8_Hdmi3DLen = (u8_Hdmi3DLen > 4) ? (u8_Hdmi3DLen - 4) : 0;
                            }
                        }

                        if (u8_Hdmi3DLen > 1)
                        {
                            if (u8BlkLen > (u8IdxOffset + 11))
                            {
                                MS_U8 u8VicOrder = 0;
                                MS_U8 u83DStruct = 0;

                                for ( i = 0; i < u8_Hdmi3DLen; i++ )
                                {
                                    if (u8_3dMultiPresent == 0x01)
                                    {
                                        u8VicOrder = (*(pu8BlkData + u8IdxOffset + 12 + i) & 0xF0) >> 4;
                                        u83DStruct = (*(pu8BlkData + u8IdxOffset + 12 + i) & 0x0F);
                                    }
                                    else if (u8_3dMultiPresent == 0x02)
                                    {
                                        u8VicOrder = (*(pu8BlkData + u8IdxOffset + 14 + i) & 0xF0) >> 4;
                                        u83DStruct = (*(pu8BlkData + u8IdxOffset + 14 + i) & 0x0F);
                                    }
                                    else
                                    {
                                        u8VicOrder = (*(pu8BlkData + u8IdxOffset + 10 + i) & 0xF0) >> 4;
                                        u83DStruct = (*(pu8BlkData + u8IdxOffset + 10 + i) & 0x0F);
                                    }

                                    switch (u83DStruct)
                                    {
                                        case 0:
                                            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[u8VicOrder].Video3DInfo |= E_HDMITX_EDID_3D_FramePacking;
                                        break;

                                        case 1:
                                            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[u8VicOrder].Video3DInfo |= E_HDMITX_EDID_3D_FieldAlternative;
                                        break;

                                        case 2:
                                            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[u8VicOrder].Video3DInfo |= E_HDMITX_EDID_3D_LineAlternative;
                                        break;

                                        case 3:
                                            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[u8VicOrder].Video3DInfo |= E_HDMITX_EDID_3D_SidebySide_FULL;
                                        break;

                                        case 4:
                                            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[u8VicOrder].Video3DInfo |= E_HDMITX_EDID_3D_L_Dep;
                                        break;

                                        case 5:
                                            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[u8VicOrder].Video3DInfo |= E_HDMITX_EDID_3D_L_Dep_Graphic_Dep;
                                        break;

                                        case 6:
                                            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[u8VicOrder].Video3DInfo |= E_HDMITX_EDID_3D_TopandBottom;
                                        break;

                                        case 7:
                                        break;

                                        case 8:
                                            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[u8VicOrder].Video3DInfo |= E_HDMITX_EDID_3D_SidebySide_Half_horizontal;
                                            i++;
                                        break;

                                        default:
                                            i++;
                                        break;
                                    }
                                }
                            }
                        }

                    }
                }
            }
        }
    }

    return TRUE;

}

MS_BOOL _MDrv_HDMITx_ParseHFVSDB(void* pInstance, MS_U8* pu8BlkData, MS_U8 u8BlkLen, MS_U8 u8SupTimingNum)
{

    MS_U8 i = 0;
    _HDMITX_GET_VARIABLE();

    for ( i = 0; i < sizeof(HFVSDB_HDMI_IEEE_ID); i++ )
    {
        if ( *(pu8BlkData + i) != HFVSDB_HDMI_IEEE_ID[i] )
            return FALSE;
    }

        printf("%s::IEEE HDMI Identifier PASS!\n", __FUNCTION__);

    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HF_VSDBVerInfo = *(pu8BlkData + 3);

    if( (*(pu8BlkData + 4)) > psHDMITXResPri->stHDMITxInfo.RxEdidInfo.MaxTmdsCharRate)
    {
        psHDMITXResPri->stHDMITxInfo.RxEdidInfo.MaxTmdsCharRate = *(pu8BlkData + 4);
    }

    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportSCDC = (*(pu8BlkData + 5) & 0x80) ? TRUE : FALSE;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportRR = (*(pu8BlkData + 5) & 0x40) ? TRUE : FALSE;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportLTEScramble = (*(pu8BlkData + 5) & 0x08) ? TRUE : FALSE;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportIndependView = (*(pu8BlkData + 5) & 0x04) ? TRUE : FALSE;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportDualView = (*(pu8BlkData + 5) & 0x02) ? TRUE : FALSE;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.Support3DOsdDisparity = (*(pu8BlkData + 5) & 0x01) ? TRUE : FALSE;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YUV420DeepColorInfo = (*(pu8BlkData + 6) & 0x07);

        printf("[HF-VSDB] Version = %d\r\n", psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HF_VSDBVerInfo);
        printf("[HF-VSDB] Max_TMDS_Character_Rate = %d Mhz\r\n", psHDMITXResPri->stHDMITxInfo.RxEdidInfo.MaxTmdsCharRate*5);
        printf("[HF-VSDB] SCDC_Present = %d\r\n", psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportSCDC);
        printf("[HF-VSDB] RR_Capable = %d\r\n", psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportRR);
        printf("[HF-VSDB] LTF_340Mcsc_Scramble = %d\r\n", psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportLTEScramble);
        printf("[HF-VSDB] Independent_View = %d\r\n", psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportIndependView);
        printf("[HF-VSDB] Dual_View = %d\r\n", psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportDualView);
        printf("[HF-VSDB] 3D_OSD_Disparity = %d\r\n", psHDMITXResPri->stHDMITxInfo.RxEdidInfo.Support3DOsdDisparity);
        printf("[HF-VSDB] DC_420_Info = %d\r\n", psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YUV420DeepColorInfo);

    return TRUE;
}

MS_BOOL _MDrv_HDMITx_ParseCEAExtEdid(void* pInstance, MS_U8* pu8BlkData)
{

    MS_U8 u8DescOffset = 0;
    MS_U8 u8CurIdx = 0;
    MS_U8 i = 0;
    MS_U8 u8BlkLen = 0;
    MS_U8 u8BlkTagCode = 0;

    _HDMITX_GET_VARIABLE();

    if ((*(pu8BlkData) == 0x02) && (*(pu8BlkData + 1) < 0x04))
    {
        u8DescOffset = *(pu8BlkData + 2);

        if ((u8DescOffset < 0x05) || (u8DescOffset == 0xFF))
            return FALSE;

        u8CurIdx = 0x04;

        while (u8CurIdx < u8DescOffset)
        {
            u8BlkTagCode = (*(pu8BlkData + u8CurIdx) & 0xE0) >> 5;
            u8BlkLen = *(pu8BlkData + u8CurIdx) & 0x1F;

            switch (u8BlkTagCode)
            {
                case CEATag_AudioBlk:
                {

                    DBG_HDMITX(printf("%s::Short Audio Block:%d \n", __FUNCTION__, u8BlkLen));

                    u8CurIdx++;

                    for ( i = 0; i < u8BlkLen; i++ )
                        psHDMITXResPri->stHDMITxInfo.RxEdidInfo.AudioDataBlk[i] = *(pu8BlkData + u8CurIdx + i);

                    u8CurIdx += u8BlkLen;
                    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.CEADataBlkLen[u8BlkTagCode] = u8BlkLen;
                }
                break;

                case CEATag_VideoBlk:
                {
                    MS_U8 ucOffset = 0;

                    DBG_HDMITX(printf("%s::Short Video Block: %d\r\n", __FUNCTION__, u8BlkLen));

                    u8CurIdx++;
                    ucOffset = g_u8SupTimingNum;
                    for ( i = 0; i < u8BlkLen; i++ )
                    {
                        psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk[ucOffset + i] = *(pu8BlkData + u8CurIdx + i);
                        psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[g_u8SupTimingNum].VideoTiming = psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk[ucOffset + i] & 0x7F;

                        if ((psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[g_u8SupTimingNum].VideoTiming <= E_HDMITX_VIC_1920x1080p_60_16_9) |
                            (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[g_u8SupTimingNum].VideoTiming == E_HDMITX_VIC_2880x480p_60_4_3) |
                            (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[g_u8SupTimingNum].VideoTiming == E_HDMITX_VIC_2880x480p_60_16_9))
                            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.Support2D_60Hz = TRUE;
                        else if ((psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[g_u8SupTimingNum].VideoTiming <= E_HDMITX_VIC_1920x1080p_50_16_9) |
                            (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[g_u8SupTimingNum].VideoTiming == E_HDMITX_VIC_2880x576p_50_4_3) |
                            (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[g_u8SupTimingNum].VideoTiming == E_HDMITX_VIC_2880x576p_50_16_9)|
                            (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[g_u8SupTimingNum].VideoTiming == E_HDMITX_VIC_1920x1080i_50_16_9_1250_total))
                            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.Support2D_50Hz = TRUE;

                        g_u8SupTimingNum++;
                    }

                    u8CurIdx += u8BlkLen;
                    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.CEADataBlkLen[u8BlkTagCode] = u8BlkLen;
                }
                break;
                case CEATag_VendorSpecific:
                {
                    MS_BOOL bIsVSDB = TRUE;

                    DBG_HDMITX(printf("%s::VSDB\r\n", __FUNCTION__));

                    u8CurIdx++;

                    for ( i = 0; i < sizeof(VSDB_HDMI_IEEE_ID); i++ )
                    {
                        if ( *(pu8BlkData + u8CurIdx + i) != VSDB_HDMI_IEEE_ID[i] )
                        {
                            bIsVSDB = FALSE;
                            break;
                        }
                    }

                    if (bIsVSDB == FALSE)
                    {

                        if (_MDrv_HDMITx_ParseHFVSDB(pInstance, pu8BlkData + u8CurIdx, u8BlkLen, g_u8SupTimingNum))
                        {
                            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HF_VSDB_Len = u8BlkLen;
                            memcpy(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HF_VSDB, pu8BlkData + u8CurIdx, u8BlkLen);
                            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportHdmi = TRUE;
                            DBG_HDMITX(printf("HF-VSDB Presented!!\n"));
                        }
                        else
                        {
                            printf("HF-VSDB Parsing Failed!!\n");
                        }
                    }
                    else
                    {
                        psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportHdmi = TRUE;

                        if (_MDrv_HDMITx_ParseHdmiVSDB(pInstance, pu8BlkData + u8CurIdx, u8BlkLen, g_u8SupTimingNum))
                        {
                            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HDMI_VSDB_Len = u8BlkLen;
                            memcpy(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HDMI_VSDB, pu8BlkData + u8CurIdx, u8BlkLen);

                            psHDMITXResPri->stHDMITxInfo.output_mode |= (MS_U8)BIT1;

                            switch (*(pu8BlkData + 3) & 0x30)
                            {
                                case 0x00:
                                    if (psHDMITXResPri->stHDMITxInfo.input_color == E_HDMITX_VIDEO_COLOR_YUV444 ||
                                        psHDMITXResPri->stHDMITxInfo.input_color == E_HDMITX_VIDEO_COLOR_RGB444)
                                    {
                                        psHDMITXResPri->stHDMITxInfo.output_color = E_HDMITX_VIDEO_COLOR_RGB444;

                                        DBG_HDMITX(printf("%s::Not Support YCbCr!!\n", __FUNCTION__));

                                    }
                                break;

                                case 0x20:
                                case 0x30:
                                    if (psHDMITXResPri->stHDMITxInfo.input_color == E_HDMITX_VIDEO_COLOR_YUV444 ||
                                        psHDMITXResPri->stHDMITxInfo.input_color == E_HDMITX_VIDEO_COLOR_RGB444)
                                    {
                                        psHDMITXResPri->stHDMITxInfo.output_color = E_HDMITX_VIDEO_COLOR_YUV444;

                                        DBG_HDMITX(printf("%s::Output YUV444!!\n", __FUNCTION__));
                                    }

                                break;

                                case 0x10:
                                    if (psHDMITXResPri->stHDMITxInfo.input_color == E_HDMITX_VIDEO_COLOR_YUV444)
                                    {
                                        psHDMITXResPri->stHDMITxInfo.output_color = E_HDMITX_VIDEO_COLOR_YUV422;

                                        DBG_HDMITX(printf("%s::Output YUV422!!\n",__FUNCTION__));

                                    }
                                break;

                                default:
                                break;
                            }
                        }
                    }
                    u8CurIdx += u8BlkLen;
                    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.CEADataBlkLen[u8BlkTagCode] = u8BlkLen;
                }
                break;

                case CEATag_UseExtTag:
                {
                    MS_U8 ucExtTagCode = 0x00;

                    ucExtTagCode = *(pu8BlkData + (++u8CurIdx));
                    u8CurIdx++;
                    DBG_HDMITX(printf("%s::Extend Tag Code = 0x%02X, block Len = 0x%X\r\n", __FUNCTION__, ucExtTagCode, u8BlkLen));

                    switch (ucExtTagCode)
                    {
                        case CEAExtTag_VideoCap_DB:
                            DBG_HDMITX(printf("Video Capability Data Block::\n"));

                            if (u8BlkLen != 0x02)
                            {
                                printf("Invalid Length of Video Capability Data Block\r\n");
                                return FALSE;
                            }
                            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoCapDataBlk = *(pu8BlkData + u8CurIdx);
                            u8CurIdx++;

                            DBG_HDMITX(printf("\r\n"));
                        break;

                        case CEAExtTag_YCbCr420VideoDB:
                            DBG_HDMITX(printf("YCbCr420 Video Data Block::\n"));
                            for ( i = 0; i < (u8BlkLen - 1); i++ )
                            {
                                psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YCbCr420VidDataBlk[i] = *(pu8BlkData + u8CurIdx);
                                u8CurIdx++;
                                DBG_HDMITX(printf("0x%02X, ", psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YCbCr420VidDataBlk[i]));
                            }
                            DBG_HDMITX(printf("\r\n"));
                        break;

                        case CEAExtTag_YCbCr420CapMapDB:
                            DBG_HDMITX(printf("YCbCr420 Capability Map Data Block::\n"));
                            for ( i = 0; i < (u8BlkLen - 1); i++ )
                            {
                                psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YCbCr420CapMapDataBlk[i] = *(pu8BlkData + u8CurIdx);
                                u8CurIdx++;
                                DBG_HDMITX(printf("0x%02X, ", psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YCbCr420CapMapDataBlk[i]));
                            }
                            DBG_HDMITX(printf("\r\n"));
                        break;

                        case CEAExtTag_ColorimetryDB:
                            DBG_HDMITX(printf("Colorimetry Data Block::\n"));

                            if (u8BlkLen != 0x03)
                            {
                                DBG_HDMITX(printf("Invalid Length of Colorimetry Data Block\r\n"));
                                return FALSE;
                            }
                            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.ExtColorimetry = *(pu8BlkData + u8CurIdx);
                            u8CurIdx+=2;

                        break;

                        case CEAExtTag_HDRStaticMetaDB:
                            DBG_HDMITX(printf("HDR Static Metadata Data Block::\n"));

                            for ( i = 0; i < (u8BlkLen - 1); i++ )
                            {
                                psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HDRStaticDataBlk[i] = *(pu8BlkData + u8CurIdx);
                                u8CurIdx++;
                                DBG_HDMITX(printf("0x%02X, ", psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HDRStaticDataBlk[i]));
                                if ((i+1)%16 == 0)
                                    DBG_HDMITX(printf("\r\n"));
                            }
                            DBG_HDMITX(printf("\r\n"));

                            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.bSupportHDR = TRUE;
                        break;

                        case CEAExtTag_VSVideo_DB:
                            DBG_HDMITX(printf("Vendor Specific Video Data Block::\n"));

                            for ( i = 0; i < (u8BlkLen - 1); i++ )
                            {
                                psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VSVideoBlk[i] = *(pu8BlkData + u8CurIdx);
                                u8CurIdx++;
                                DBG_HDMITX(printf("0x%02X, ", psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VSVideoBlk[i]));
                                if ((i+1)%16 == 0)
                                    DBG_HDMITX(printf("\r\n"));
                            }
                            DBG_HDMITX(printf("\r\n"));
                        break;

                        default:
                            DBG_HDMITX(printf("drv_HDMITx_ParseCEAExtEdid()::Extend Tag Code Unsupport!!\n"));
                            u8CurIdx += (u8BlkLen - 1);
                        break;
                    }
                    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.CEADataBlkLen[u8BlkTagCode] = u8BlkLen;
                }
                break;

                case CEATag_SpeakerAlloc:
                case CEATag_VESA_DTCBlk:
                case CEATag_Reserved_1:
                default:
                    u8CurIdx += (u8BlkLen + 1);
                    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.CEADataBlkLen[u8BlkTagCode] = u8BlkLen;
                break;
            }
        }
    }

    return TRUE;
}

MS_BOOL MDrv_HDMITx_EdidChecking(void* pInstance)
{
    MS_U8 i = 0;
    MS_U8 u8EDIDRetryCnt = 3;
    MS_U8 u8ExtBlkNum = 0;
    MS_U8 u8ValidBlkNum = 0;
    MS_U8 blkData[HDMITX_EDID_BLK_SIZE] = {0x00};
    const MS_U8 EDID_HEADER_TAG[8] =
    {
        0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00
    };
    _HDMITX_GET_VARIABLE();

    if (!bCheckEDID)
        return TRUE;

    g_u8SupTimingNum = 0;
    _MDrv_HDMITX_InitEdidField(pInstance);

    psHDMITXResPri->stHDMITxInfo.output_mode &= (~(MS_U8)BIT1);
    psHDMITXResPri->stHDMITxInfo.output_color = E_HDMITX_VIDEO_COLOR_RGB444;

    while (MHal_HDMITx_EdidReadBlock(0x00, blkData) == FALSE)
    {
        u8EDIDRetryCnt--;

        if (u8EDIDRetryCnt == 0)
        {

            memset(blkData, 0x00, HDMITX_EDID_BLK_SIZE);

            DBG_HDMITX(printf("[HDMITx] %s %d, Check EDID fail!!\n", __FUNCTION__, 2836));
            break;
        }

        DrvHdmitxOsMsDelay(100);
    }
    if (u8EDIDRetryCnt == 0)
    {

    }

    if (EDID_DEBUG_CHECK())
    {
        MS_U8 *pu8Str = NULL;

        pu8Str = DrvHdmitxOsMemAlloc(512*8);

        if(pu8Str)
        {
            DBG_HDMITX(printf("%s %d::block 0 ==>\n", __FUNCTION__, 2855));
            for ( i = 0; i < HDMITX_EDID_BLK_SIZE; i++ )
            {
                HDMITX_SPRINTF_STRCAT(pu8Str, "0x%02X, ", blkData[i]);

                if ( ((i+1)%16) == 0 )
                {
                    HDMITX_SPRINTF_STRCAT(pu8Str, "\n");
                }
            }
            DBG_HDMITX(printf("%s\n", pu8Str));
            DrvHdmitxOsMemRelease(pu8Str);
        }
    }

    for ( i = 0; i < sizeof(EDID_HEADER_TAG); i++ )
    {
        if (blkData[i] != EDID_HEADER_TAG[i])
        {
            (printf("%s::invalid EDID header!!\n", __FUNCTION__));
            return FALSE;
        }
    }

    memcpy(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.EdidBlk0, blkData, HDMITX_EDID_BLK_SIZE*sizeof(MS_U8));

    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.ManufacturerID[0] = (blkData[8] & 0x7C) >> 2;
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.ManufacturerID[1] = ((blkData[8] & 0x03) << 3) | ((blkData[9] & 0xE0) >> 5);
    psHDMITXResPri->stHDMITxInfo.RxEdidInfo.ManufacturerID[2] = blkData[9] & 0x1F;

    u8ExtBlkNum = blkData[0x7E];

    if (EDID_DEBUG_CHECK())
    {
        DBG_HDMITX(printf("%s::Extension Block Number = %d\r\n", __FUNCTION__, u8ExtBlkNum));

        if (u8ExtBlkNum > 4)
        {
            DBG_HDMITX(printf("%s::Number of Extension Block > 4!!\n", __FUNCTION__));
        }

    }

    u8ValidBlkNum = (u8ExtBlkNum >= 4) ? 4 : u8ExtBlkNum;
    for ( i = 1; i <= u8ValidBlkNum; i++)
    {
        u8EDIDRetryCnt = 3;
        while (MHal_HDMITx_EdidReadBlock(i, blkData) == FALSE)
        {
            u8EDIDRetryCnt--;

            if ((u8EDIDRetryCnt == 0) || (u8EDIDRetryCnt > 3))
            {

                memset(blkData, 0x00, HDMITX_EDID_BLK_SIZE);

                DBG_HDMITX(printf("[HDMITx]%s %d, Check EDID fail--2!!\n", __FUNCTION__, 2921));
                break;
            }
            DrvHdmitxOsMsDelay(100);
        }

        if (u8EDIDRetryCnt != 0)
        {

            if (EDID_DEBUG_CHECK())
            {
                MS_U8 j = 0;
                MS_U8 *pu8Str;

                DBG_HDMITX(printf("%s::Block #%d\r\n", __FUNCTION__, i));

                pu8Str = DrvHdmitxOsMemAlloc(512*8);
                if(pu8Str)
                {
                    for ( j = 0; j < HDMITX_EDID_BLK_SIZE; j++ )
                    {
                        HDMITX_SPRINTF_STRCAT(pu8Str, "0x%02X, ", blkData[j]);
                        if ( (j+1) % 16 == 0 )
                        {
                            HDMITX_SPRINTF_STRCAT(pu8Str, "\n");
                        }
                    }
                    DBG_HDMITX(printf("%s\n", pu8Str));
                    DrvHdmitxOsMemRelease(pu8Str);
                }
            }

            if ( i == 1 )
            {
                memcpy(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.EdidBlk1, &blkData, 128);
            }

            if ( !_MDrv_HDMITx_ParseCEAExtEdid(pInstance, blkData) )
            {
                continue;
            }
        }
        else
        {
            DBG_HDMITX(printf("%s::Access EDID fail @ Block 0x%02X!!\n", __FUNCTION__, i));

            if (! psHDMITXResPri->stHDMITxInfo.hdmitx_force_mode)
            {

            }
            else
            {
                continue;
            }
        }
    }

    if (psHDMITXResPri->stHDMITxInfo.hdmitx_force_mode)
    {
        psHDMITXResPri->stHDMITxInfo.output_mode = psHDMITXResPri->stHDMITxInfo.force_output_mode;
        if((psHDMITXResPri->stHDMITxInfo.force_output_mode == E_HDMITX_DVI) || (psHDMITXResPri->stHDMITxInfo.force_output_mode == E_HDMITX_DVI_HDCP))
        {
            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.AudSupportAI = FALSE;
            psHDMITXResPri->stHDMITxInfo.output_color = E_HDMITX_VIDEO_COLOR_RGB444;
        }
    }

    if((psHDMITXResPri->stHDMITxInfo.output_mode == E_HDMITX_HDMI || psHDMITXResPri->stHDMITxInfo.output_mode == E_HDMITX_HDMI_HDCP) && (psHDMITXResPri->stHDMITxInfo.hdmitx_force_output_color))
    {
        psHDMITXResPri->stHDMITxInfo.output_color = psHDMITXResPri->stHDMITxInfo.force_output_color;
    }

    psHDMITXResPri->stHDMITxInfo.hdmitx_edid_ready = TRUE;
    bCheckEDID = FALSE;

    Mhal_HDMITx_SetSCDCCapability(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportSCDC);

    return TRUE;

}

void MDrv_HDMITx_InitVariable(void* pInstance)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHDMITxInfo.bHDMITxTaskIdCreated = FALSE;
    psHDMITXResPri->stHDMITxInfo.bHDMITxEventIdCreated = FALSE;
    psHDMITXResPri->stHDMITxInfo.bCheckRxTimerIdCreated = FALSE;

    psHDMITXResPri->stHDMITxInfo.hdmitx_enable_flag = FALSE;
    psHDMITXResPri->stHDMITxInfo.hdmitx_tmds_flag = TRUE;
    psHDMITXResPri->stHDMITxInfo.hdmitx_video_flag = TRUE;
    psHDMITXResPri->stHDMITxInfo.hdmitx_audio_flag = TRUE;
    psHDMITXResPri->stHDMITxInfo.hdmitx_hdcp_flag = FALSE;
    psHDMITXResPri->stHDMITxInfo.hdmitx_csc_flag = FALSE;

    psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_state = E_HDMITX_FSM_PENDING;
    psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_prestate = E_HDMITX_FSM_PENDING;
    psHDMITXResPri->stHDMITxInfo.hdmitx_preRX_status = E_HDMITX_DVIClock_L_HPD_L;
    _hdmitx_preRX_status = psHDMITXResPri->stHDMITxInfo.hdmitx_preRX_status;
    psHDMITXResPri->stHDMITxInfo.hdmitx_RB_swap_flag = FALSE;
    psHDMITXResPri->stHDMITxInfo.hdmitx_force_mode = FALSE;
    psHDMITXResPri->stHDMITxInfo.hdmitx_force_output_color = FALSE;
    psHDMITXResPri->stHDMITxInfo.hdmitx_AFD_override_mode = FALSE;
    psHDMITXResPri->stHDMITxInfo.hdmitx_edid_ready = FALSE;
    psHDMITXResPri->stHDMITxInfo.hdmitx_avmute_flag = FALSE;
    psHDMITXResPri->stHDMITxInfo.hdmitx_CECEnable_flag = TRUE;

    psHDMITXResPri->stHDMITxInfo.output_mode = E_HDMITX_DVI;
    psHDMITXResPri->stHDMITxInfo.force_output_mode = E_HDMITX_HDMI;
    psHDMITXResPri->stHDMITxInfo.ext_colorimetry = E_HDMITX_EXT_COLORIMETRY_XVYCC601;
    psHDMITXResPri->stHDMITxInfo.colorimetry = E_HDMITX_COLORIMETRY_MAX;
    psHDMITXResPri->stHDMITxInfo.enYCCQuantRange = E_HDMITX_YCC_QUANT_LIMIT;
    psHDMITXResPri->stHDMITxInfo.enRGBQuantRange = E_HDMITX_RGB_QUANT_DEFAULT;
    psHDMITXResPri->stHDMITxInfo.output_colordepth_val = E_HDMITX_VIDEO_CD_NoID;
    psHDMITXResPri->stHDMITxInfo.output_video_prevtiming = E_HDMITX_RES_MAX;
    psHDMITXResPri->stHDMITxInfo.output_video_timing = E_HDMITX_RES_720x480p;
    psHDMITXResPri->stHDMITxInfo.force_output_color = E_HDMITX_VIDEO_COLOR_RGB444;
    psHDMITXResPri->stHDMITxInfo.input_color = E_HDMITX_VIDEO_COLOR_RGB444;
    psHDMITXResPri->stHDMITxInfo.output_color = E_HDMITX_VIDEO_COLOR_RGB444;
    psHDMITXResPri->stHDMITxInfo.input_range = E_HDMITX_YCC_QUANT_LIMIT;
    psHDMITXResPri->stHDMITxInfo.output_range = E_HDMITX_YCC_QUANT_LIMIT;
    psHDMITXResPri->stHDMITxInfo.output_aspect_ratio = E_HDMITX_VIDEO_AR_4_3;
    psHDMITXResPri->stHDMITxInfo.output_scan_info = E_HDMITX_VIDEO_SI_NoData;
    psHDMITXResPri->stHDMITxInfo.output_afd_ratio = E_HDMITX_VIDEO_AFD_SameAsPictureAR;
    psHDMITXResPri->stHDMITxInfo.output_activeformat_present = 1;
    psHDMITXResPri->stHDMITxInfo.output_audio_frequncy = E_HDMITX_AUDIO_48K;
    psHDMITXResPri->stHDMITxInfo.hdmitx_bypass_flag = FALSE;

    psHDMITXResPri->stHDMITxInfo.output_audio_channel = E_HDMITX_AUDIO_CH_2;

    psHDMITXResPri->stHDMITxInfo.output_audio_type = E_HDMITX_AUDIO_PCM;

    memset(&psHDMITXResPri->stHDMITxInfo.analog_setting, 0, sizeof(psHDMITXResPri->stHDMITxInfo.analog_setting));

    _MDrv_HDMITX_InitEdidField(pInstance);

    MHal_HDMITx_AdjustDDCFreq(100);
}

void MDrv_HDMITx_SendPacket(MsHDMITX_PACKET_TYPE packet_type, MsHDMITX_PACKET_PROCESS packet_process)
{
    MHal_HDMITx_SendPacket(packet_type, packet_process);
}

MS_BOOL MDrv_HDMITx_GetTmdsEnFlag(void* pInstance)
{
    _HDMITX_GET_VARIABLE();
    return psHDMITXResPri->stHDMITxInfo.hdmitx_tmds_flag;
}

MS_BOOL MDrv_HDMITx_GetHdcpEnFlag(void* pInstance)
{
    _HDMITX_GET_VARIABLE();
    return psHDMITXResPri->stHDMITxInfo.hdmitx_hdcp_flag;
}

MsHDMITX_OUTPUT_MODE MDrv_HDMITx_GetOutputMode(void* pInstance)
{
    _HDMITX_GET_VARIABLE();

    return psHDMITXResPri->stHDMITxInfo.output_mode;
}

MS_BOOL MDrv_HDMITx_GetRxStatus(void)
{
    if (MHal_HDMITx_GetRXStatus() == E_HDMITX_DVIClock_H_HPD_H)
        return TRUE;
    else
        return FALSE;

}

MsHDMITX_RX_STATUS MDrv_HDMITx_GetFullRxStatus(void* pInstance)
{
    MsHDMITX_RX_STATUS enRxStatus = E_HDMITX_DVIClock_L_HPD_L;

    enRxStatus = MHal_HDMITx_GetRXStatus();
    return enRxStatus;
}

MsHDMITX_VIDEO_COLORDEPTH_VAL MDrv_HDMITx_GetDeepColorMode(void* pInstance)
{
    _HDMITX_GET_VARIABLE();
    return psHDMITXResPri->stHDMITxInfo.output_colordepth_val;
}

MsHDMITX_VIDEO_TIMING MDrv_HDMITx_GetOutputTiming(void* pInstance)
{
    _HDMITX_GET_VARIABLE();

    return psHDMITXResPri->stHDMITxInfo.output_video_timing;
}

MsHDMITX_VIDEO_COLOR_FORMAT MDrv_HDMITx_GetColorFormat(void* pInstance)
{
    _HDMITX_GET_VARIABLE();

    return psHDMITXResPri->stHDMITxInfo.output_color;
}

MsHDMITX_VIDEO_COLORDEPTH_VAL MDrv_HDMITx_GetRxDCInfoFromEDID(void* pInstance)
{
    _HDMITX_GET_VARIABLE();
    return psHDMITXResPri->stHDMITxInfo.RxEdidInfo.ColorDepthInfo;
}

MS_BOOL MDrv_HDMITx_GetEdidRdyFlag(void* pInstance)
{
    _HDMITX_GET_VARIABLE();
    return psHDMITXResPri->stHDMITxInfo.hdmitx_edid_ready;
}

void MDrv_HDMITx_GetRxVideoFormatFromEDID(void* pInstance, MS_U8 *pu8Buffer, MS_U8 u8BufSize)
{
    _HDMITX_GET_VARIABLE();
    memcpy(pu8Buffer, psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk, (u8BufSize > 32) ? 32*sizeof(MS_U8) : u8BufSize*sizeof(MS_U8));
}

void MDrv_HDMITx_GetDataBlockLengthFromEDID(void* pInstance, MS_U8 *pu8Length, MS_U8 u8TagCode)
{
    _HDMITX_GET_VARIABLE();
    *pu8Length = (u8TagCode < HDMITX_CEA_DAT_BLK_TYPE_NUM) ? psHDMITXResPri->stHDMITxInfo.RxEdidInfo.CEADataBlkLen[u8TagCode] : 0x00;
}

void MDrv_HDMITx_GetRxAudioFormatFromEDID(void* pInstance, MS_U8 *pu8Buffer, MS_U8 u8BufSize)
{
    _HDMITX_GET_VARIABLE();
    if (pu8Buffer != NULL)
        memcpy(pu8Buffer, psHDMITXResPri->stHDMITxInfo.RxEdidInfo.AudioDataBlk, (u8BufSize > 32) ? 32 : u8BufSize);
}

MS_BOOL MDrv_HDMITx_EdidGetHDMISupportFlag(void* pInstance)
{
    _HDMITX_GET_VARIABLE();
    return psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportHdmi;
}

void MDrv_HDMITx_GetRxIDManufacturerName(void* pInstance, MS_U8 *pu8Buffer)
{
    _HDMITX_GET_VARIABLE();
    memcpy(pu8Buffer, psHDMITXResPri->stHDMITxInfo.RxEdidInfo.ManufacturerID, sizeof(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.ManufacturerID));
}

void MDrv_HDMITx_GetEDIDData(void* pInstance, MS_U8 *pu8Buffer, MS_BOOL BlockIdx)
{
    _HDMITX_GET_VARIABLE();
    if (BlockIdx)
    {
        memcpy(pu8Buffer, psHDMITXResPri->stHDMITxInfo.RxEdidInfo.EdidBlk1, 128*sizeof(MS_U8));
    }
    else
    {
        memcpy(pu8Buffer, psHDMITXResPri->stHDMITxInfo.RxEdidInfo.EdidBlk0, 128*sizeof(MS_U8));
    }
}

void MDrv_HDMITx_GetRx3DStructureFromEDID(void* pInstance, MsHDMITX_VIDEO_TIMING timing, MsHDMITX_EDID_3D_STRUCTURE_ALL *p3DStructure)
{
    MS_U8 i;
    MsHDMITX_AVI_VIC vic = E_HDMITX_VIC_NOT_AVAILABLE;
    _HDMITX_GET_VARIABLE();

    *p3DStructure = 0;

    vic = _MDrv_HDMIRx_MapVideoTimingToVIC(timing);

    if (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.Support3D_50Hz)
    {
        switch(vic)
        {
            case E_HDMITX_VIC_1920x1080p_24_16_9:
                *p3DStructure |= E_HDMITX_EDID_3D_FramePacking;
                *p3DStructure |= E_HDMITX_EDID_3D_TopandBottom;
                break;
            case E_HDMITX_VIC_1280x720p_50_16_9:
                *p3DStructure |= E_HDMITX_EDID_3D_FramePacking;
                *p3DStructure |= E_HDMITX_EDID_3D_TopandBottom;
                break;
            case E_HDMITX_VIC_1920x1080i_50_16_9:
            case E_HDMITX_VIC_1920x1080i_50_16_9_1250_total:
                *p3DStructure |= E_HDMITX_EDID_3D_SidebySide_Half_horizontal;
                break;
            default:
                break;
        }

    }

    if (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.Support3D_60Hz)
    {
        switch(vic)
        {
            case E_HDMITX_VIC_1920x1080p_24_16_9:
                *p3DStructure |= E_HDMITX_EDID_3D_FramePacking;
                *p3DStructure |= E_HDMITX_EDID_3D_TopandBottom;
                break;
            case E_HDMITX_VIC_1280x720p_60_16_9:
                *p3DStructure |= E_HDMITX_EDID_3D_FramePacking;
                *p3DStructure |= E_HDMITX_EDID_3D_TopandBottom;
                break;
            case E_HDMITX_VIC_1920x1080i_60_16_9:
                *p3DStructure |= E_HDMITX_EDID_3D_SidebySide_Half_horizontal;
                break;
            default:
                break;
        }
    }

    for (i=0;i < 32;i++)
    {
        if (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[i].VideoTiming == vic)
        {
            *p3DStructure |= psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupVidTiming[i].Video3DInfo;
        }
    }
}

MS_U32 MDrv_HDMITx_GetAudioCTS(void)
{
    return MHal_HDMITx_GetAudioCTS();
}

MS_BOOL MDrv_HDMITx_GetAVMUTEStatus(void* pInstance)
{
    _HDMITX_GET_VARIABLE();
    return psHDMITXResPri->stHDMITxInfo.hdmitx_avmute_flag;
}

MS_BOOL  MDrv_HDMITx_GetInfo(MS_HDMI_TX_INFO *pInfo)
{
    if (!pInfo)
    {
        return FALSE;
    }

    memcpy((void*)pInfo, (void*)&_info, sizeof(MS_HDMI_TX_INFO));
    return TRUE;
}

MS_BOOL  MDrv_HDMITx_GetStatus(MS_HDMI_TX_Status *pStatus)
{
    if (!pStatus)
    {
        return FALSE;
    }

    memcpy((void*)pStatus, (void*)&_hdmitx_status, sizeof(MS_HDMI_TX_Status ));
    return TRUE;
}

MDrvHDMITX_FSM_STATE MDrv_HDMITx_GetFSMState(void* pInstance)
{
    _HDMITX_GET_VARIABLE();
    return psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_state;
}

void MDrv_HDMITx_GetEDIDPhyAdr(void* pInstance, MS_U8* pucData)
{
    _HDMITX_GET_VARIABLE();
    memcpy(pucData, psHDMITXResPri->stHDMITxInfo.RxEdidInfo.PhyAddr, 0x02);
}

MS_BOOL MDrv_HDMITx_GetVICListFromEDID(void* pInstance, MS_U8 *pu8Buffer, MS_U8 u8BufSize)
{
    _HDMITX_GET_VARIABLE();
    memcpy(pu8Buffer, psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HdmiVICList, (u8BufSize > 7) ? 7 : u8BufSize);

    return TRUE;
}

MS_BOOL MDrv_HDMITx_GetColorFormatFromEDID(void* pInstance, MsHDMITX_VIDEO_TIMING timing, MsHDMITX_EDID_COLOR_FORMAT *pColorFmt)
{
    MS_U8 i = 0;
    MsHDMITX_AVI_VIC enVICCode = (0x01 << E_HDMITX_VIC_NOT_AVAILABLE);
    _HDMITX_GET_VARIABLE();

    enVICCode = _MDrv_HDMIRx_MapVideoTimingToVIC(timing);

    if ((psHDMITXResPri->stHDMITxInfo.RxEdidInfo.EdidBlk1[0] == 0x02) && (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.EdidBlk1[1] <= 0x04))
    {

        if( enVICCode != E_HDMITX_VIC_NOT_AVAILABLE)
        {
            for ( i = 0; i < 32; i++ )
            {
                if (enVICCode == psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YCbCr420VidDataBlk[i])
                {
                    *pColorFmt = (0x01 << E_HDMITX_VIDEO_COLOR_YUV420);
                    return TRUE;
                }
            }
        }

        switch (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.EdidBlk1[0x03] & 0x30)
        {
            case 0x00:
                *pColorFmt |= (0x01 << E_HDMITX_VIDEO_COLOR_RGB444);
            break;

            case 0x10:
                *pColorFmt |= (0x01 << E_HDMITX_VIDEO_COLOR_RGB444);
                *pColorFmt |= (0x01 << E_HDMITX_VIDEO_COLOR_YUV422);
            break;

            case 0x20:
                *pColorFmt |= (0x01 << E_HDMITX_VIDEO_COLOR_RGB444);
                *pColorFmt |= (0x01 << E_HDMITX_VIDEO_COLOR_YUV444);
            break;

            case 0x30:
                *pColorFmt |= (0x01 << E_HDMITX_VIDEO_COLOR_RGB444);
                *pColorFmt |= (0x01 << E_HDMITX_VIDEO_COLOR_YUV444);
                *pColorFmt |= (0x01 << E_HDMITX_VIDEO_COLOR_YUV422);
            break;

            default:
                *pColorFmt |= (0x01 << E_HDMITX_VIDEO_COLOR_RGB444);
            break;
        }

        for ( i = 0; i < sizeof(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk); i++ )
        {
            if (enVICCode != E_HDMITX_VIC_NOT_AVAILABLE && enVICCode == psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk[i])
            {
                if (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YCbCr420CapMapDataBlk[i >> 3] & (0x01 << (i % 8)))
                {
                    *pColorFmt |= (0x01 << E_HDMITX_VIDEO_COLOR_YUV420);
                }
            }
        }
    }
    else
    {
        *pColorFmt |= (0x01 << E_HDMITX_VIDEO_COLOR_RGB444);
    }
    return TRUE;
}

void MDrv_HDMITx_GetAudioDataBlock(void* pInstance, MS_U8* pu8Data, MS_U32 u32DataLen, MS_U32* pu32RealLen)
{
    _HDMITX_GET_VARIABLE();

    if (pu8Data != NULL)
    {
        memcpy(pu8Data, psHDMITXResPri->stHDMITxInfo.RxEdidInfo.AudioDataBlk, (u32DataLen > 32) ? 32 : u32DataLen);
        *pu32RealLen = (u32DataLen > 32) ? 32 : u32DataLen;
    }
}

void MDrv_HDMITx_GetVideoDataBlock(void* pInstance, MS_U8* pu8Data, MS_U32 u32DataLen, MS_U32* pu32RealLen)
{
    _HDMITX_GET_VARIABLE();

    if (pu8Data != NULL)
    {
        memcpy(pu8Data, psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk, (u32DataLen > 32) ? 32 : u32DataLen);
        *pu32RealLen = (u32DataLen > 32) ? 32 : u32DataLen;
    }
}

void MDrv_HDMITx_GetVSDB(void* pInstance, MS_U8* pu8Data, MS_U32 u32DataLen, MS_U32* pu32RealLen)
{
    _HDMITX_GET_VARIABLE();

    if (pu8Data != NULL)
    {
        *pu32RealLen = (u32DataLen > psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HDMI_VSDB_Len) ? psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HDMI_VSDB_Len : u32DataLen;
        memcpy(pu8Data, psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HDMI_VSDB, *pu32RealLen);
    }
}

void MDrv_HDMITx_GetHFVSDB(void* pInstance, MS_U8* pu8Data, MS_U32 u32DataLen, MS_U32* pu32RealLen)
{
    _HDMITX_GET_VARIABLE();

    if (pu8Data != NULL)
    {
        *pu32RealLen = (u32DataLen > psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HF_VSDB_Len) ? psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HF_VSDB_Len : u32DataLen;
        memcpy(pu8Data, psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HF_VSDB, *pu32RealLen);
    }
}

void MDrv_HDMITx_GetColorimetryDataBlock(void* pInstance, MS_U8* pu8Data, MS_U32 u32DataLen, MS_U32* pu32RealLen)
{
    _HDMITX_GET_VARIABLE();

    if (pu8Data != NULL)
    {
        *pu8Data = psHDMITXResPri->stHDMITxInfo.RxEdidInfo.ExtColorimetry;
        *pu32RealLen = 0x01;
    }
}

void MDrv_HDMITx_GetHDRStaticMetaDataBlock(void* pInstance, MS_U8* pu8Data, MS_U32 u32DataLen, MS_U32* pu32RealLen)
{
    _HDMITX_GET_VARIABLE();

    if (pu8Data != NULL)
    {
        memcpy(pu8Data, psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HDRStaticDataBlk, (u32DataLen > 32) ? 32 : u32DataLen);
        *pu32RealLen = (u32DataLen > 32) ? 32 : u32DataLen;
    }
}

void MDrv_HDMITx_Get420VideoDataBlock(void* pInstance, MS_U8* pu8Data, MS_U32 u32DataLen, MS_U32* pu32RealLen)
{
    _HDMITX_GET_VARIABLE();

    if (pu8Data != NULL)
    {
        memcpy(pu8Data, psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YCbCr420VidDataBlk, (u32DataLen > 32) ? 32 : u32DataLen);
        *pu32RealLen = (u32DataLen > 32) ? 32 : u32DataLen;
    }
}

void MDrv_HDMITx_Get420CapabilityMapDataBlock(void* pInstance, MS_U8* pu8Data, MS_U32 u32DataLen, MS_U32* pu32RealLen)
{
    _HDMITX_GET_VARIABLE();

    if (pu8Data != NULL)
    {
        memcpy(pu8Data, psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YCbCr420CapMapDataBlk, (u32DataLen > 32) ? 32 : u32DataLen);
        *pu32RealLen = (u32DataLen > 32) ? 32 : u32DataLen;
    }
}

void MDrv_HDMITx_GetVSVideoDataBlock(void* pInstance, MS_U8* pu8Data, MS_U32 u32DataLen, MS_U32* pu32RealLen)
{
    _HDMITX_GET_VARIABLE();

    if (pu8Data != NULL)
    {
        memcpy(pu8Data, psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VSVideoBlk, (u32DataLen > 32) ? 32 : u32DataLen);
        *pu32RealLen = (u32DataLen > 32) ? 32 : u32DataLen;
    }
}

void MDrv_HDMITx_SetGCPParameter(void* pInstance)
{
    stGC_PktPara stGCPktPara;

    _HDMITX_GET_VARIABLE();

    stGCPktPara.enAVMute = (psHDMITXResPri->stHDMITxInfo.hdmitx_avmute_flag == TRUE) ? E_HDMITX_GCP_SET_AVMUTE : E_HDMITX_GCP_CLEAR_AVMUTE;
    stGCPktPara.enColorDepInfo = psHDMITXResPri->stHDMITxInfo.output_colordepth_val;
    MHal_HDMITx_SetGCPParameter(stGCPktPara);
}

void MDrv_HDMITx_SetAVIInfoPktPara(void* pInstance)
{
    stAVIInfo_PktPara stAVIInfoPara;

    _HDMITX_GET_VARIABLE();

    stAVIInfoPara.enableAFDoverWrite = psHDMITXResPri->stHDMITxInfo.hdmitx_AFD_override_mode;
    stAVIInfoPara.A0Value = psHDMITXResPri->stHDMITxInfo.output_activeformat_present;
    stAVIInfoPara.enColorimetry = psHDMITXResPri->stHDMITxInfo.colorimetry;
    stAVIInfoPara.enExtColorimetry = psHDMITXResPri->stHDMITxInfo.ext_colorimetry;
    stAVIInfoPara.enYCCQuantRange = psHDMITXResPri->stHDMITxInfo.enYCCQuantRange;
    stAVIInfoPara.enRGBQuantRange = psHDMITXResPri->stHDMITxInfo.enRGBQuantRange;
    stAVIInfoPara.enVidTiming = psHDMITXResPri->stHDMITxInfo.output_video_timing;
    stAVIInfoPara.enAFDRatio = psHDMITXResPri->stHDMITxInfo.output_afd_ratio;
    stAVIInfoPara.enScanInfo = psHDMITXResPri->stHDMITxInfo.output_scan_info;
    stAVIInfoPara.enAspectRatio =  psHDMITXResPri->stHDMITxInfo.output_aspect_ratio;

    if(psHDMITXResPri->stHDMITxInfo.hdmitx_video_flag)
    {
        stAVIInfoPara.enColorFmt = psHDMITXResPri->stHDMITxInfo.output_color;
    }
    else
    {
        if(!MHal_HDMITx_CSC_Support_R2Y(pInstance))
        {
            stAVIInfoPara.enColorFmt = E_HDMITX_VIDEO_COLOR_RGB444;
        }
        else
        {
            stAVIInfoPara.enColorFmt = psHDMITXResPri->stHDMITxInfo.output_color;
        }
    }

    MHal_HDMITx_SetAVIInfoParameter(stAVIInfoPara);
}

void MDrv_HDMITx_SetAudInfoPktPara(void* pInstance)
{
    stAUDInfo_PktPara stAudInfoPara;

    _HDMITX_GET_VARIABLE();

    stAudInfoPara.enAudChCnt = psHDMITXResPri->stHDMITxInfo.output_audio_channel;
    stAudInfoPara.enAudFreq = psHDMITXResPri->stHDMITxInfo.output_audio_frequncy;
    stAudInfoPara.enAudType = psHDMITXResPri->stHDMITxInfo.output_audio_type;
    MHal_HDMITx_SetAudioInfoParameter(stAudInfoPara);

}

void MDrv_HDMITx_SetTMDSOnOff(void* pInstance, MS_BOOL state)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHDMITxInfo.hdmitx_tmds_flag = state;

    if (!g_bDisableTMDSCtrl)
    {
        MHal_HDMITx_SetTMDSOnOff(psHDMITXResPri->stHDMITxInfo.hdmitx_RB_swap_flag, psHDMITXResPri->stHDMITxInfo.hdmitx_tmds_flag);
    }
}

MsHDMITx_TMDS_STATUS MDrv_HDMITx_GetTMDSStatus(void* pInstance)
{
    MsHDMITx_TMDS_STATUS enTMDSStatus = E_HDMITX_TMDS_OFF;
    enTMDSStatus = MHal_HDMITx_GetTMDSStatus();
    return enTMDSStatus;
}

void MDrv_HDMITx_SetHDMITxMode(void* pInstance, MsHDMITX_OUTPUT_MODE mode)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHDMITxInfo.output_mode = mode;

    if (psHDMITXResPri->stHDMITxInfo.output_mode & 0x01)
    {
        MDrv_HDMITx_SetHDCPFlag(pInstance, TRUE);
    }
    else
    {
        MDrv_HDMITx_SetHDCPFlag(pInstance, FALSE);
    }

    if ( MHal_HDMITx_IsSupportDVIMode() == FALSE)
    {

        psHDMITXResPri->stHDMITxInfo.output_mode = (psHDMITXResPri->stHDMITxInfo.output_mode | BIT1);
    }

    if (psHDMITXResPri->stHDMITxInfo.hdmitx_force_mode)
    {
        psHDMITXResPri->stHDMITxInfo.output_mode = psHDMITXResPri->stHDMITxInfo.force_output_mode;
        if((psHDMITXResPri->stHDMITxInfo.force_output_mode == E_HDMITX_DVI) || (psHDMITXResPri->stHDMITxInfo.force_output_mode == E_HDMITX_DVI_HDCP))
        {
            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.AudSupportAI = FALSE;
            psHDMITXResPri->stHDMITxInfo.output_color = E_HDMITX_VIDEO_COLOR_RGB444;
        }
    }

    if (psHDMITXResPri->stHDMITxInfo.output_mode & BIT1)
    {
        psHDMITXResPri->stHDMITxInfo.hdmitx_audio_flag = TRUE;
        MHal_HDMITx_SetHDMImode(TRUE, psHDMITXResPri->stHDMITxInfo.output_colordepth_val);
        MDrv_HDMITx_SendPacket(E_HDMITX_GC_PACKET, E_HDMITX_CYCLIC_PACKET);

        if (g_bDisableVSInfo == TRUE)
        {
            MDrv_HDMITx_SendPacket(E_HDMITX_VS_INFOFRAME, E_HDMITX_STOP_PACKET);
        }
        MDrv_HDMITx_SendPacket(E_HDMITX_SPD_INFOFRAME, E_HDMITX_CYCLIC_PACKET);
        DBG_HDMITX(printf("MDrv_HDMITx_SetHDMITxMode: HDMI mode = %d \n", psHDMITXResPri->stHDMITxInfo.output_mode));
    }
    else
    {
        psHDMITXResPri->stHDMITxInfo.hdmitx_audio_flag = FALSE;
        MHal_HDMITx_SetHDMImode(FALSE, psHDMITXResPri->stHDMITxInfo.output_colordepth_val);
        DBG_HDMITX(printf("MDrv_HDMITx_SetHDMITxMode: DVI mode = %d \n", psHDMITXResPri->stHDMITxInfo.output_mode));
    }
}

void MDrv_HDMITx_SetDeepColorMode(void* pInstance, MsHDMITX_VIDEO_COLORDEPTH_VAL enDeepColorMode)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHDMITxInfo.output_colordepth_val = enDeepColorMode;
    MDrv_HDMITx_SetGCPParameter(pInstance);
}

void MDrv_HDMITx_SetRBChannelSwap(void* pInstance, MS_BOOL state)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHDMITxInfo.hdmitx_RB_swap_flag = state;
}

void MDrv_HDMITx_SetVideoOnOff(void* pInstance, MS_BOOL state)
{
    _HDMITX_GET_VARIABLE();
    psHDMITXResPri->stHDMITxInfo.hdmitx_video_flag = state;

    MDrv_HDMITx_ColorandRange_Transform(pInstance, psHDMITXResPri->stHDMITxInfo.input_color, psHDMITXResPri->stHDMITxInfo.output_color, psHDMITXResPri->stHDMITxInfo.input_range, psHDMITXResPri->stHDMITxInfo.output_range);

    if (psHDMITXResPri->stHDMITxInfo.output_video_timing >= E_HDMITX_RES_1280x720p_50Hz)
        MHal_HDMITx_SetVideoOnOff(psHDMITXResPri->stHDMITxInfo.hdmitx_video_flag, psHDMITXResPri->stHDMITxInfo.hdmitx_csc_flag, TRUE);
    else
        MHal_HDMITx_SetVideoOnOff(psHDMITXResPri->stHDMITxInfo.hdmitx_video_flag, psHDMITXResPri->stHDMITxInfo.hdmitx_csc_flag, FALSE);
}

void MDrv_HDMITx_SetColorFormat(void* pInstance, MsHDMITX_VIDEO_COLOR_FORMAT enInColor, MsHDMITX_VIDEO_COLOR_FORMAT enOutColor)
{

        _HDMITX_GET_VARIABLE();
        DBG_HDMITX(printf("B InColor = %x, OutColor = %x\r\n", enInColor, enOutColor));
        MDrv_HDMITx_ColorandRange_Transform(pInstance, enInColor, enOutColor, psHDMITXResPri->stHDMITxInfo.input_range, psHDMITXResPri->stHDMITxInfo.output_range);

}

MS_BOOL MDrv_HDMITx_ColorandRange_Transform(void* pInstance, MsHDMITX_VIDEO_COLOR_FORMAT incolor, MsHDMITX_VIDEO_COLOR_FORMAT outcolor, MsHDMITX_YCC_QUANT_RANGE inange, MsHDMITX_YCC_QUANT_RANGE outrange)
{
    MS_BOOL bRet = FALSE;
    _HDMITX_DECLARE_VARIABE()

    _HDMITX_GET_VARIABLE_WITHOUT_DECLARE();
    psHDMITXResPri->stHDMITxInfo.input_color = incolor;
    psHDMITXResPri->stHDMITxInfo.output_color = outcolor;
    psHDMITXResPri->stHDMITxInfo.input_range = inange;
    psHDMITXResPri->stHDMITxInfo.output_range = outrange;
    psHDMITXResPri->stHDMITxInfo.enYCCQuantRange = outrange;
    MDrv_HDMITx_SetAVIInfoPktPara(pInstance);

    if (psHDMITXResPri->stHDMITxInfo.hdmitx_video_flag == FALSE)
    {
        if(!MHal_HDMITx_CSC_Support_R2Y(pInstance))
        {
            incolor = E_HDMITX_VIDEO_COLOR_RGB444;
            outcolor = E_HDMITX_VIDEO_COLOR_RGB444;
        }
        else
        {
            incolor = E_HDMITX_VIDEO_COLOR_RGB444;
        }
    }

    if( (incolor == E_HDMITX_VIDEO_COLOR_RGB444) && (outcolor != E_HDMITX_VIDEO_COLOR_RGB444) )
    {

        if(!MHal_HDMITx_CSC_Support_R2Y(pInstance))
        {
            printf("Can not support for R2Y\r\n");
            return FALSE;
        }
    }

    if(!MDrv_HDMITx_EdidGetHDMISupportFlag(pInstance) && (!psHDMITXResPri->stHDMITxInfo.hdmitx_force_output_color))
    {
        if(outcolor != E_HDMITX_VIDEO_COLOR_RGB444)
        {
            DBG_HDMITX(printf("DVI mode needs RGB only\r\n"));
            return FALSE;
        }
    }

    if (psHDMITXResPri->stHDMITxInfo.hdmitx_video_flag == FALSE)
    {
        bRet = MHal_HDMITx_ColorandRange_Transform(incolor, outcolor, psHDMITXResPri->stHDMITxInfo.input_range, psHDMITXResPri->stHDMITxInfo.output_range);
    }
    else
    {
        bRet = MHal_HDMITx_ColorandRange_Transform(psHDMITXResPri->stHDMITxInfo.input_color, psHDMITXResPri->stHDMITxInfo.output_color, psHDMITXResPri->stHDMITxInfo.input_range, psHDMITXResPri->stHDMITxInfo.output_range);
    }

    if(inange != outrange)
    {
        psHDMITXResPri->stHDMITxInfo.hdmitx_csc_flag = TRUE;
    }
    else if(outcolor != incolor)
    {
        if(MHal_HDMITx_CSC_Support_R2Y(pInstance))
        {
            if(outcolor == E_HDMITX_VIDEO_COLOR_RGB444)
                psHDMITXResPri->stHDMITxInfo.hdmitx_csc_flag = TRUE;
            else if(incolor != E_HDMITX_VIDEO_COLOR_RGB444)
                psHDMITXResPri->stHDMITxInfo.hdmitx_csc_flag = FALSE;
            else
                psHDMITXResPri->stHDMITxInfo.hdmitx_csc_flag = TRUE;
        }
        else
        {
            if(outcolor == E_HDMITX_VIDEO_COLOR_RGB444)
                psHDMITXResPri->stHDMITxInfo.hdmitx_csc_flag = TRUE;
            else if(incolor != E_HDMITX_VIDEO_COLOR_RGB444)
                psHDMITXResPri->stHDMITxInfo.hdmitx_csc_flag = FALSE;
            else
                psHDMITXResPri->stHDMITxInfo.hdmitx_csc_flag = FALSE;

        }
    }
    else
    {
        psHDMITXResPri->stHDMITxInfo.hdmitx_csc_flag = FALSE;
    }

    MDrv_HDMITx_SendPacket(E_HDMITX_AVI_INFOFRAME, E_HDMITX_CYCLIC_PACKET);

    return bRet;
}

void MDrv_HDMITx_SetAVMUTE(void* pInstance, MS_BOOL bflag)
{
    _HDMITX_GET_VARIABLE();

    if(!g_bDisableAvMuteCtrl)
    {
        psHDMITXResPri->stHDMITxInfo.hdmitx_avmute_flag = bflag;
        MDrv_HDMITx_SetGCPParameter(pInstance);

        if (bflag)
        {

            MDrv_HDMITx_SendPacket(E_HDMITX_GC_PACKET, E_HDMITX_CYCLIC_PACKET);
            DBG_HDMITX(printf("\nMDrv_HDMITx_SetAVMUTE \n"));
        }
        else
        {
            MDrv_HDMITx_SendPacket(E_HDMITX_GC_PACKET, E_HDMITX_CYCLIC_PACKET);
            DBG_HDMITX(printf("\nMDrv_HDMITx_ClearAVMUTE \n"));
        }
    }
}

void MDrv_HDMITx_Set_VS_InfoFrame(void* pInstance, MsHDMITX_VIDEO_VS_FORMAT enVSFmt, MsHDMITX_VIDEO_4k2k_VIC enVid4K2KVic, MsHDMITX_VIDEO_3D_STRUCTURE enVid3DStruct)
{
    stVSInfo_PktPara stVSPara;

    _HDMITX_GET_VARIABLE();

    stVSPara.enVSFmt = enVSFmt;
    stVSPara.en4k2kVIC = enVid4K2KVic;
    stVSPara.en3DStruct = enVid3DStruct;

    MHal_HDMITx_SetVSInfoParameter(stVSPara);
    MDrv_HDMITx_SendPacket(E_HDMITX_VS_INFOFRAME, E_HDMITX_CYCLIC_PACKET);

    MDrv_HDMITx_SetAVMUTE(pInstance, TRUE);
    MHal_HDMITx_SetTMDSOnOff(psHDMITXResPri->stHDMITxInfo.hdmitx_RB_swap_flag, FALSE);

    DrvHdmitxOsMsDelay(20);

    MHal_HDMITx_SetTMDSOnOff(psHDMITXResPri->stHDMITxInfo.hdmitx_RB_swap_flag, TRUE);
    MDrv_HDMITx_SetAVMUTE(pInstance, FALSE);
}

void MDrv_HDMITx_SetVideoOutputMode(void* pInstance, MsHDMITX_VIDEO_TIMING enVidTiming)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHDMITxInfo.output_video_timing = enVidTiming;
    MDrv_HDMITx_SetAVIInfoPktPara(pInstance);

    if (psHDMITXResPri->stHDMITxInfo.output_video_timing >= E_HDMITX_RES_MAX)
    {
        printf("[%s][%d] Unsupport HDMI mode 0x%08x\n", __FUNCTION__, 4393, psHDMITXResPri->stHDMITxInfo.output_video_timing);
        return;
    }

    if( (psHDMITXResPri->stHDMITxInfo.output_video_timing == E_HDMITX_RES_1920x1080p_24Hz) || (psHDMITXResPri->stHDMITxInfo.output_video_timing == E_HDMITX_RES_1920x1080p_25Hz) || (psHDMITXResPri->stHDMITxInfo.output_video_timing == E_HDMITX_RES_1920x2205p_24Hz)
      ||(psHDMITXResPri->stHDMITxInfo.output_video_timing == E_HDMITX_RES_3840x2160p_24Hz) || (psHDMITXResPri->stHDMITxInfo.output_video_timing == E_HDMITX_RES_3840x2160p_25Hz) || (psHDMITXResPri->stHDMITxInfo.output_video_timing == E_HDMITX_RES_4096x2160p_24Hz))
        gHDCPCheckRiTimer = 5400;

    else if ((psHDMITXResPri->stHDMITxInfo.output_video_timing == E_HDMITX_RES_1920x1080p_30Hz)||(psHDMITXResPri->stHDMITxInfo.output_video_timing == E_HDMITX_RES_3840x2160p_30Hz))
        gHDCPCheckRiTimer = 4300;

    else
        gHDCPCheckRiTimer = HDCP_RiCheck_Timer;

    MHal_HDMITx_SetVideoOutputMode(psHDMITXResPri->stHDMITxInfo.output_video_timing, psHDMITXResPri->stHDMITxInfo.hdmitx_csc_flag, psHDMITXResPri->stHDMITxInfo.output_colordepth_val, &psHDMITXResPri->stHDMITxInfo.analog_setting, psHDMITXResPri->stHDMITxInfo.ubSSCEn);
    MDrv_HDMITx_SendPacket(E_HDMITX_AVI_INFOFRAME, E_HDMITX_CYCLIC_PACKET);
}

void MDrv_HDMITx_SetVideoOutputAsepctRatio(void* pInstance, MsHDMITX_VIDEO_ASPECT_RATIO enOutputAR)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHDMITxInfo.output_aspect_ratio = enOutputAR;
    MDrv_HDMITx_SetAVIInfoPktPara(pInstance);
    MDrv_HDMITx_SendPacket(E_HDMITX_AVI_INFOFRAME, E_HDMITX_CYCLIC_PACKET);
    if (enOutputAR == E_HDMITX_VIDEO_AR_21_9)
        MDrv_HDMITx_SendPacket(E_HDMITX_VS_INFOFRAME, E_HDMITX_STOP_PACKET);
}

void MDrv_HDMITx_SetVideoOutputOverscan_AFD(void* pInstance, MS_U8 ucA0, MS_BOOL bAFDOverwrite, MsHDMITX_VIDEO_SCAN_INFO enScanInfo, MsHDMITX_VIDEO_AFD_RATIO enAFDRatio)
{
    _HDMITX_GET_VARIABLE();
    psHDMITXResPri->stHDMITxInfo.output_activeformat_present = ucA0;
    psHDMITXResPri->stHDMITxInfo.hdmitx_AFD_override_mode = bAFDOverwrite;
    psHDMITXResPri->stHDMITxInfo.output_scan_info = enScanInfo;
    psHDMITXResPri->stHDMITxInfo.output_afd_ratio = enAFDRatio;

    MDrv_HDMITx_SetAVIInfoPktPara(pInstance);
    MDrv_HDMITx_SendPacket(E_HDMITX_AVI_INFOFRAME, E_HDMITX_CYCLIC_PACKET);
}

void MDrv_HDMITx_SetAudioOnOff(void* pInstance, MS_BOOL state)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHDMITxInfo.hdmitx_audio_flag = state;

    MDrv_HDMITx_SetAudInfoPktPara(pInstance);

    if(psHDMITXResPri->stHDMITxInfo.hdmitx_audio_flag)
    {
        MHal_HDMITx_SetAudioOnOff(TRUE);
        MDrv_HDMITx_SendPacket(E_HDMITX_ACR_PACKET, E_HDMITX_CYCLIC_PACKET);
        MDrv_HDMITx_SendPacket(E_HDMITX_AS_PACKET, E_HDMITX_CYCLIC_PACKET);
        MDrv_HDMITx_SendPacket(E_HDMITX_AUDIO_INFOFRAME, E_HDMITX_CYCLIC_PACKET);
        MDrv_HDMITx_SendPacket(E_HDMITX_ACP_PACKET, E_HDMITX_STOP_PACKET);
        MDrv_HDMITx_SendPacket(E_HDMITX_ISRC1_PACKET, E_HDMITX_STOP_PACKET);
        MDrv_HDMITx_SendPacket(E_HDMITX_ISRC2_PACKET, E_HDMITX_STOP_PACKET);
    }

    else
    {
        MHal_HDMITx_SetAudioOnOff(FALSE);
        MDrv_HDMITx_SendPacket(E_HDMITX_ACR_PACKET, E_HDMITX_STOP_PACKET);
        MDrv_HDMITx_SendPacket(E_HDMITX_AS_PACKET, E_HDMITX_STOP_PACKET);
        MDrv_HDMITx_SendPacket(E_HDMITX_AUDIO_INFOFRAME, E_HDMITX_STOP_PACKET);
        MDrv_HDMITx_SendPacket(E_HDMITX_ACP_PACKET, E_HDMITX_STOP_PACKET);
        MDrv_HDMITx_SendPacket(E_HDMITX_ISRC1_PACKET, E_HDMITX_STOP_PACKET);
        MDrv_HDMITx_SendPacket(E_HDMITX_ISRC2_PACKET, E_HDMITX_STOP_PACKET);
    }
}

void MDrv_HDMITx_SetAudioFrequency(void* pInstance, MsHDMITX_AUDIO_FREQUENCY enAudFreq)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHDMITxInfo.output_audio_frequncy = enAudFreq;
    MDrv_HDMITx_SetAudInfoPktPara(pInstance);

    if (psHDMITXResPri->stHDMITxInfo.hdmitx_audio_flag)
    {
        MHal_HDMITx_SetAudioFrequency(psHDMITXResPri->stHDMITxInfo.output_audio_frequncy, psHDMITXResPri->stHDMITxInfo.output_audio_channel, psHDMITXResPri->stHDMITxInfo.output_audio_type, psHDMITXResPri->stHDMITxInfo.output_video_timing);
        MDrv_HDMITx_SendPacket(E_HDMITX_ACR_PACKET, E_HDMITX_CYCLIC_PACKET);
        MDrv_HDMITx_SendPacket(E_HDMITX_AUDIO_INFOFRAME, E_HDMITX_CYCLIC_PACKET);
    }
}

void MDrv_HDMITx_SetAudioChCnt(void* pInstance, MsHDMITX_AUDIO_CHANNEL_COUNT enChCnt)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHDMITxInfo.output_audio_channel = enChCnt;
    MDrv_HDMITx_SetAudInfoPktPara(pInstance);
}

void MDrv_HDMITx_SetAudioFmt(void* pInstance, MsHDMITX_AUDIO_CODING_TYPE enAudFmt)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHDMITxInfo.output_audio_type = enAudFmt;
    MDrv_HDMITx_SetAudInfoPktPara(pInstance);
}

void MDrv_HDMITx_SetAudioSourceFormat(MsHDMITX_AUDIO_SOURCE_FORMAT fmt)
{
    MHal_HDMITx_SetAudioSourceFormat(fmt);
}

void MDrv_HDMITx_SetHDCPOnOff(void* pInstance, MS_BOOL state)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHDMITxInfo.hdmitx_hdcp_flag = state;
    MHal_HDMITx_SetHDCPOnOff(state, ((psHDMITXResPri->stHDMITxInfo.output_mode & BIT1) ? TRUE:FALSE));
}

void MDrv_HDMITx_SetHDCPFlag(void* pInstance, MS_BOOL bEnableHdcp)
{
    _HDMITX_GET_VARIABLE();
    psHDMITXResPri->stHDMITxInfo.hdmitx_hdcp_flag = bEnableHdcp;
}

void MDrv_HDMITx_SetFSMState(void* pInstance, MDrvHDMITX_FSM_STATE enState)
{
    _HDMITX_GET_VARIABLE();
    psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_state = enState;
}

MS_BOOL  MDrv_HDMITx_SetDbgLevel(MS_U16 u16DbgSwitch)
{
    _u16DbgHDMITXSwitch = u16DbgSwitch;
    MHal_HDMITx_HdcpDebugEnable(_u16DbgHDMITXSwitch & HDMITX_DBG_HDCP ? TRUE : FALSE);
    MHal_HDMITx_UtilDebugEnable(_u16DbgHDMITXSwitch & HDMITX_DBG_UTILTX ? TRUE : FALSE);
    MHal_HDMITx_DebugEnable(_u16DbgHDMITXSwitch & HDMITX_DBG_HAL ? TRUE : FALSE);
    DrvHdmitxOsSetDebugEnable(_u16DbgHDMITXSwitch & HDMITX_DBG_OS ? TRUE : FALSE);

    return TRUE;
}

void MDrv_HDMITx_SetHPDGpioPin(MS_U8 u8pin)
{
    MHal_HDMITx_SetHPDGpioPin(u8pin);
}

void MDrv_HDMITx_SetCECOnOff(void* pInstance, MS_BOOL bflag)
{
    _HDMITX_GET_VARIABLE();
    psHDMITXResPri->stHDMITxInfo.hdmitx_CECEnable_flag = bflag;
}

void MDrv_HDMITx_SetAVIInfoExtColorimetry(void* pInstance, MsHDMITX_EXT_COLORIMETRY enExtColorimetry, MsHDMITX_YCC_QUANT_RANGE enYccQuantRange)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHDMITxInfo.ext_colorimetry = enExtColorimetry;
    psHDMITXResPri->stHDMITxInfo.colorimetry = E_HDMITX_COLORIMETRY_EXTEND;
    psHDMITXResPri->stHDMITxInfo.enYCCQuantRange = enYccQuantRange;
    MDrv_HDMITx_SetAVIInfoPktPara(pInstance);
}

MS_U8 MDrv_HDMITx_SetAVIInfoColorimetry(void* pInstance, MsHDMITX_COLORIMETRY enColorimetry)
{
    MS_U8 ubRet = TRUE;
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHDMITxInfo.colorimetry = enColorimetry;
    MDrv_HDMITx_SetAVIInfoPktPara(pInstance);

    if(psHDMITXResPri->stHDMITxInfo.output_color == E_HDMITX_VIDEO_COLOR_RGB444 )
    {
        if(psHDMITXResPri->stHDMITxInfo.colorimetry != E_HDMITX_COLORIMETRY_NO_DATA && psHDMITXResPri->stHDMITxInfo.colorimetry != E_HDMITX_COLORIMETRY_MAX)
        {

        }
    }

    return ubRet;
}

MS_BOOL MDrv_HDMITx_GetCECStatus(void* pInstance)
{
    MS_BOOL bRet;

    _HDMITX_DECLARE_VARIABE();
    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    _HDMITX_GET_VARIABLE_WITHOUT_DECLARE();
    bRet = psHDMITXResPri->stHDMITxInfo.hdmitx_CECEnable_flag;

    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return bRet;
}

void MDrv_HDMITx_Power_OnOff(MS_BOOL bEnable)
{
    MHal_HDMITx_Power_OnOff(bEnable);
}

void MDrv_HDMITx_TurnOnOff(void *pInstance, MS_BOOL state)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHDMITxInfo.hdmitx_enable_flag = state;
    psHDMITXResPri->stHDMITxInfo.hdmitx_tmds_flag = state;

    if (psHDMITXResPri->stHDMITxInfo.hdmitx_enable_flag)
    {
        MDrv_HDCPTx_SetAuthStartFlag(pInstance, FALSE);
        MDrv_HDCPTx_SetAuthDoneFlag(pInstance, FALSE);

        MHal_HDMITx_VideoInit();
        MHal_HDMITx_AudioInit();

    }
    else
    {
        MDrv_HDCPTx_SetAuthStartFlag(pInstance, FALSE);
        MDrv_HDCPTx_SetAuthDoneFlag(pInstance, FALSE);

        MDrv_HDMITx_SetTMDSOnOff(pInstance, psHDMITXResPri->stHDMITxInfo.hdmitx_tmds_flag);

         psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_prestate = E_HDMITX_FSM_PENDING;
         psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_state = E_HDMITX_FSM_PENDING;
         psHDMITXResPri->stHDMITxInfo.hdmitx_preRX_status = E_HDMITX_DVIClock_L_HPD_L;
         _hdmitx_preRX_status = psHDMITXResPri->stHDMITxInfo.hdmitx_preRX_status;

        if(_s32CheckRxTimerId > 0)
        {
            DrvHdmitxOsStopTimer(&_tCheckRxTimerCfg);
        }
    }
}

void MDrv_HDMITx_EnablePacketGen(MS_BOOL bflag)
{
    MHal_HDMITx_EnablePacketGen(bflag);
}

void MDrv_HDMITx_PKT_User_Define_Clear(void)
{
    MHal_HDMITx_PKT_User_Define_Clear();
}

void MDrv_HDMITx_PKT_User_Define(MsHDMITX_PACKET_TYPE packet_type, MS_BOOL def_flag,
                                 MsHDMITX_PACKET_PROCESS def_process, MS_U8 def_fcnt)
{
    MHal_HDMITx_PKT_User_Define(packet_type, def_flag, def_process, def_fcnt);

    if ((packet_type == E_HDMITX_VS_INFOFRAME) )
    {
        if(def_process == E_HDMITX_CYCLIC_PACKET)
        {
            g_bDisableVSInfo = FALSE;
        }
        else
        {
           g_bDisableVSInfo = TRUE;
        }
    }

    if(_hdmitx_status.bIsInitialized)
    {
        MDrv_HDMITx_SendPacket(packet_type, def_process);
    }
}

MS_BOOL MDrv_HDMITx_PKT_Content_Define(MsHDMITX_PACKET_TYPE packet_type, MS_U8* data, MS_U8 length)
{
    return MHal_HDMITx_PKT_Content_Define(packet_type, data, length);
}

void MDrv_HDMITx_MuteAudioFIFO(MS_BOOL bflag)
{
    MHal_HDMITx_MuteAudioFIFO(bflag);
}

void MDrv_HDMITx_AnalogTuning(void* pInstance, drvHDMITX_ANALOG_TUNING *pInfo)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHDMITxInfo.analog_setting.tm_txcurrent  = pInfo->tm_txcurrent;
    psHDMITXResPri->stHDMITxInfo.analog_setting.tm_pren2      = pInfo->tm_pren2;
    psHDMITXResPri->stHDMITxInfo.analog_setting.tm_precon     = pInfo->tm_precon;
    psHDMITXResPri->stHDMITxInfo.analog_setting.tm_pren       = pInfo->tm_pren;
    psHDMITXResPri->stHDMITxInfo.analog_setting.tm_tenpre     = pInfo->tm_tenpre;
    psHDMITXResPri->stHDMITxInfo.analog_setting.tm_ten        = pInfo->tm_ten;
}

void MDrv_HDMITx_AnalogDrvCur(void *pInstance, drvHDMITX_ANALOG_DRC_CUR_CONFIG *pDrvCurCfg)
{
    _HDMITX_GET_VARIABLE();

    DBG_HDMITX(printf("AnalogDrvCur: Tap1(0x%02x, 0x%02x, 0x%02x, 0x%02x) Tap1(0x%02x, 0x%02x, 0x%02x, 0x%02x), Pd(0x%02x, 0x%02x, 0x%02x)\n",
        pDrvCurCfg->u8DrvCurTap1Ch0, pDrvCurCfg->u8DrvCurTap1Ch1, pDrvCurCfg->u8DrvCurTap1Ch2, pDrvCurCfg->u8DrvCurTap1Ch3,
        pDrvCurCfg->u8DrvCurTap2Ch0, pDrvCurCfg->u8DrvCurTap2Ch1, pDrvCurCfg->u8DrvCurTap2Ch2, pDrvCurCfg->u8DrvCurTap2Ch3,
        pDrvCurCfg->u8DrvCurPdRtermCh, pDrvCurCfg->u8DrvCurPdLdoPreDrvCh, pDrvCurCfg->u8DrvCurPdLdoMuxCh));

    psHDMITXResPri->stHDMITxInfo.analog_setting.u8DrvCurTap1Ch0 = pDrvCurCfg->u8DrvCurTap1Ch0;
    psHDMITXResPri->stHDMITxInfo.analog_setting.u8DrvCurTap1Ch1 = pDrvCurCfg->u8DrvCurTap1Ch1;
    psHDMITXResPri->stHDMITxInfo.analog_setting.u8DrvCurTap1Ch2 = pDrvCurCfg->u8DrvCurTap1Ch2;
    psHDMITXResPri->stHDMITxInfo.analog_setting.u8DrvCurTap1Ch3 = pDrvCurCfg->u8DrvCurTap1Ch3;
    psHDMITXResPri->stHDMITxInfo.analog_setting.u8DrvCurTap2Ch0 = pDrvCurCfg->u8DrvCurTap2Ch0;
    psHDMITXResPri->stHDMITxInfo.analog_setting.u8DrvCurTap2Ch1 = pDrvCurCfg->u8DrvCurTap2Ch1;
    psHDMITXResPri->stHDMITxInfo.analog_setting.u8DrvCurTap2Ch2 = pDrvCurCfg->u8DrvCurTap2Ch2;
    psHDMITXResPri->stHDMITxInfo.analog_setting.u8DrvCurTap2Ch3 = pDrvCurCfg->u8DrvCurTap2Ch3;

    psHDMITXResPri->stHDMITxInfo.analog_setting.u8DrvCurPdRtermCh = pDrvCurCfg->u8DrvCurPdRtermCh;
    psHDMITXResPri->stHDMITxInfo.analog_setting.u8DrvCurPdLdoPreDrvCh = pDrvCurCfg->u8DrvCurPdLdoPreDrvCh;
    psHDMITXResPri->stHDMITxInfo.analog_setting.u8DrvCurPdLdoMuxCh = pDrvCurCfg->u8DrvCurPdLdoMuxCh;

    MHal_HDMITx_SetAnalogDrvCur(&psHDMITXResPri->stHDMITxInfo.analog_setting);
}

void MDrv_HDMITx_ForceHDMIOutputMode(void* pInstance, MS_BOOL bflag, MsHDMITX_OUTPUT_MODE output_mode)
{
    _HDMITX_GET_VARIABLE();

    psHDMITXResPri->stHDMITxInfo.hdmitx_force_mode = bflag;
    if(bflag)
    {
        psHDMITXResPri->stHDMITxInfo.force_output_mode = output_mode;
        psHDMITXResPri->stHDMITxInfo.output_mode = psHDMITXResPri->stHDMITxInfo.force_output_mode;
        if((psHDMITXResPri->stHDMITxInfo.force_output_mode == E_HDMITX_DVI) || (psHDMITXResPri->stHDMITxInfo.force_output_mode == E_HDMITX_DVI_HDCP))
        {

            psHDMITXResPri->stHDMITxInfo.RxEdidInfo.AudSupportAI = FALSE;
            psHDMITXResPri->stHDMITxInfo.output_color = E_HDMITX_VIDEO_COLOR_RGB444;
            MDrv_HDMITx_SetAVIInfoPktPara(pInstance);
        }
    }
}

MS_BOOL MDrv_HDMITx_ForceHDMIOutputColorFormat(void* pInstance, MS_BOOL bflag, MsHDMITX_VIDEO_COLOR_FORMAT output_color)
{
    _HDMITX_DECLARE_VARIABE();
    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    _HDMITX_GET_VARIABLE_WITHOUT_DECLARE();

    if (bflag)
    {
        if((output_color != E_HDMITX_VIDEO_COLOR_RGB444) && (psHDMITXResPri->stHDMITxInfo.output_mode == E_HDMITX_DVI || psHDMITXResPri->stHDMITxInfo.output_mode == E_HDMITX_DVI_HDCP))
        {
            printf("Set force output color format failed!\n");
            _HDMITX_SEMAPHORE_RETURN(pInstance);
            return FALSE;
        }

        psHDMITXResPri->stHDMITxInfo.hdmitx_force_output_color = 1;
        psHDMITXResPri->stHDMITxInfo.force_output_color = output_color;
        psHDMITXResPri->stHDMITxInfo.output_color = psHDMITXResPri->stHDMITxInfo.force_output_color;

        if( (psHDMITXResPri->stHDMITxInfo.input_color != psHDMITXResPri->stHDMITxInfo.output_color) && (psHDMITXResPri->stHDMITxInfo.output_color == E_HDMITX_VIDEO_COLOR_RGB444) )
            psHDMITXResPri->stHDMITxInfo.hdmitx_csc_flag = TRUE;
        else
            psHDMITXResPri->stHDMITxInfo.hdmitx_csc_flag = FALSE;

        MDrv_HDMITx_SetAVIInfoPktPara(pInstance);
    }
    else
    {
        psHDMITXResPri->stHDMITxInfo.hdmitx_force_output_color = 0;
    }

    _HDMITX_SEMAPHORE_RETURN(pInstance);
    return TRUE;
}

void MDrv_HDMITx_DisableRegWrite(MS_BOOL bFlag)
{
    g_bDisableRegWrite = bFlag;
}

MS_BOOL MDrv_HDMITx_RxBypass_Mode(void* pInstance, MsHDMITX_INPUT_FREQ freq, MS_BOOL bflag)
{
    MS_BOOL bRet = FALSE;

    _HDMITX_DECLARE_VARIABE();
    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    _HDMITX_GET_VARIABLE_WITHOUT_DECLARE();

    if(psHDMITXResPri->stHDMITxInfo.hdmitx_bypass_flag == bflag)
    {
        bRet = FALSE;
    }
    else
    {
        MDrv_HDCPTx_SetAuthStartFlag(pInstance, FALSE);
        MDrv_HDCPTx_SetAuthDoneFlag(pInstance, FALSE);

        psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_prestate = E_HDMITX_FSM_PENDING;
        psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_state = E_HDMITX_FSM_PENDING;
        psHDMITXResPri->stHDMITxInfo.hdmitx_bypass_flag = bflag;
        if(!bflag)
        {
            psHDMITXResPri->stHDMITxInfo.hdmitx_preRX_status = E_HDMITX_DVIClock_L_HPD_L;
            _hdmitx_preRX_status = psHDMITXResPri->stHDMITxInfo.hdmitx_preRX_status;
        }

        if (_s32CheckRxTimerId > 0)
        {
            DrvHdmitxOsStopTimer(&_tCheckRxTimerCfg);
        }

        _MDrv_HDCPTx_StopRiTimer();

        bRet = MHal_HDMITx_RxBypass_Mode(freq, bflag);
    }
    _HDMITX_SEMAPHORE_RETURN(pInstance);
    return bRet;

}

MS_BOOL MDrv_HDMITx_Disable_RxBypass(void* pInstance)
{
    _HDMITX_GET_VARIABLE();

    MHal_HDMITx_VideoInit();
    MHal_HDMITx_AudioInit();

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    psHDMITXResPri->stHDMITxInfo.hdmitx_bypass_flag = FALSE;

    MDrv_HDMITx_Exhibit(pInstance);

    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return MHal_HDMITx_Disable_RxBypass();
}

void MDrv_HDMITx_PLLOnOff(void)
{

}

MS_BOOL MDrv_HDMITx_IsSupportDVIMode(void)
{
    return MHal_HDMITx_IsSupportDVIMode();
}

MS_BOOL MDrv_HDMITx_IsSupportHDCP(void)
{
    return MHal_HDMITx_IsSupportHDCP();
}

void MDrv_HDMITx_DisableTMDSCtrl(MS_BOOL bFlag)
{
    g_bDisableTMDSCtrl = bFlag;
}

void MDrv_HDMITx_DisableAvMuteCtrl(MS_BOOL bFlag)
{
    g_bDisableAvMuteCtrl = bFlag;
}

int _HPD_Isr(int eIntNum, void* pstDevParam)
{

    DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HDMITX_EVENT_HPD_ISR);

    return 1;
}

void MDrv_HDMITx_Exhibit(void* pInstance)
{
    _HDMITX_GET_VARIABLE();

    if (psHDMITXResPri->stHDMITxInfo.output_mode & BIT0)
        psHDMITXResPri->stHDMITxInfo.hdmitx_hdcp_flag = TRUE;
    else
        psHDMITXResPri->stHDMITxInfo.hdmitx_hdcp_flag = FALSE;

    if (((MDrv_HDMITx_GetColorFormat(pInstance) != E_HDMITX_VIDEO_COLOR_YUV420) && (MDrv_HDMITx_GetColorFormat(pInstance) != E_HDMITX_VIDEO_COLOR_YUV422)) &&
        ((MDrv_HDMITx_GetOutputTiming(pInstance) == E_HDMITX_RES_1920x2205p_24Hz) ||
        (MDrv_HDMITx_GetOutputTiming(pInstance) == E_HDMITX_RES_1280x1470p_50Hz) ||
        (MDrv_HDMITx_GetOutputTiming(pInstance) == E_HDMITX_RES_1280x1470p_60Hz) ||
        (MDrv_HDMITx_GetOutputTiming(pInstance) == E_HDMITX_RES_3840x2160p_50Hz) ||
        (MDrv_HDMITx_GetOutputTiming(pInstance) == E_HDMITX_RES_3840x2160p_60Hz) ||
        (MDrv_HDMITx_GetOutputTiming(pInstance) == E_HDMITX_RES_4096x2160p_50Hz) ||
        (MDrv_HDMITx_GetOutputTiming(pInstance) == E_HDMITX_RES_4096x2160p_60Hz)))
    {
        psHDMITXResPri->stHDMITxInfo.output_colordepth_val = E_HDMITX_VIDEO_CD_24Bits;
    }

    MDrv_HDMITx_SetDeepColorMode(pInstance, psHDMITXResPri->stHDMITxInfo.output_colordepth_val);
    MDrv_HDMITx_SetColorFormat(pInstance, psHDMITXResPri->stHDMITxInfo.input_color, psHDMITXResPri->stHDMITxInfo.output_color);
    MDrv_HDMITx_SetHDMITxMode(pInstance, psHDMITXResPri->stHDMITxInfo.output_mode);
    MDrv_HDMITx_SetVideoOutputMode(pInstance, psHDMITXResPri->stHDMITxInfo.output_video_timing);

    MDrv_HDMITx_SetAudioFrequency(pInstance, psHDMITXResPri->stHDMITxInfo.output_audio_frequncy);

    if (MDrv_HDCPTx_GetAuthDoneFlag(pInstance) == FALSE)
    {
         if( (!MDrv_HDMITx_GetEdidRdyFlag(pInstance)) || (psHDMITXResPri->stHDMITxInfo.hdmitx_preRX_status != E_HDMITX_DVIClock_H_HPD_H))
        {
            MDrv_HDMITx_SetFSMState(pInstance, E_HDMITX_FSM_VALIDATE_EDID);
            MDrv_HDCPTx_SetRxValid(pInstance, FALSE);
        }
        _MDrv_HDCPTx_StopRiTimer();

        psHDMITXResPri->stHDMITxInfo.output_video_prevtiming = psHDMITXResPri->stHDMITxInfo.output_video_timing;

        if (psHDMITXResPri->stHDMITxInfo.hdmitx_hdcp_flag)
        {
            MDrv_HDCPTx_StartAuth(pInstance, TRUE);
        }

            if(_s32CheckRxTimerId < 0)
            {
                if(g_bHpdIrqEn)
                {
                    DrvHdmitxOsGpioIrq(DrvHdmitxOsGetHpdGpinPin(), (InterruptCb)_HPD_Isr, 1);
                }

                _tCheckRxTimerCfg.s32Id = -1;
                _tCheckRxTimerCfg.u32TimerOut = CheckRx_Timer;
                _tCheckRxTimerCfg.pfnFunc = _MDrv_HDMITX_CheckRx_TimerCallback;
                if(DrvHdmitxOsCreateTimer(&_tCheckRxTimerCfg))
                {
                    _s32CheckRxTimerId = _tCheckRxTimerCfg.s32Id;
                }

                psHDMITXResPri->stHDMITxInfo.bCheckRxTimerIdCreated = TRUE;

                if(_s32CheckRxTimerId < 0)
                {
                    DBG_HDMITX(printf("MDrv_HDMITX_Init: Create Check Rx timer fail!\n"));
                    psHDMITXResPri->stHDMITxInfo.bCheckRxTimerIdCreated = FALSE;
                }

                DBG_HDMITX(printf("MDrv_HDMITx_Exhibit: Create Check Rx timer success!\n"));
            }
            else
            {
                DrvHdmitxOsStopTimer(&_tCheckRxTimerCfg);
                DrvHdmitxOsStartTimer(&_tCheckRxTimerCfg);

                if(g_bHpdIrqEn)
                {
                    DrvHdmitxOsGpioIrq(DrvHdmitxOsGetHpdGpinPin(), (InterruptCb)_HPD_Isr, 0);
                    DrvHdmitxOsGpioIrq(DrvHdmitxOsGetHpdGpinPin(), (InterruptCb)_HPD_Isr, 1);

                    if(psHDMITXResPri->stHDMITxInfo.hdmitx_enable_flag)
                    {

                        DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HDMITX_EVENT_HPD_ISR);
                    }
                }
            }

    }

    else if (psHDMITXResPri->stHDMITxInfo.hdmitx_hdcp_flag)
    {

        _MDrv_HDCPTx_StopRiTimer();
        MDrv_HDCPTx_StartAuth(pInstance, TRUE);
        psHDMITXResPri->stHDMITxInfo.output_video_prevtiming = psHDMITXResPri->stHDMITxInfo.output_video_timing;

        DBG_HDMITX(printf("MDrv_HDMITx_Exhibit: HDCP reauthentication!!\n"));
    }
    else
    {
        MDrv_HDCPTx_StartAuth(pInstance, FALSE);
        _MDrv_HDCPTx_StopRiTimer();

        MHal_HDMITx_HdcpSetEncrypt(DISABLE);
        DBG_HDMITX(printf("MDrv_HDMITx_Exhibit: Turn off HDCP!!\n"));
    }

    if (MDrv_HDCPTx_GetAuthDoneFlag(pInstance) == TRUE)
    {
        MDrv_HDMITx_SetVideoOnOff(pInstance, psHDMITXResPri->stHDMITxInfo.hdmitx_video_flag);
        MDrv_HDMITx_SetAudioOnOff(pInstance, psHDMITXResPri->stHDMITxInfo.hdmitx_audio_flag);
    }

    if( ((MDrv_HDCPTx_GetAuthDoneFlag(pInstance) == TRUE)||(MDrv_HDMITx_GetFSMState(pInstance) == E_HDMITX_FSM_DONE)) && (!psHDMITXResPri->stHDMITxInfo.hdmitx_hdcp_flag) )
    {
        if (psHDMITXResPri->stHDMITxInfo.hdmitx_avmute_flag)
        {
            MDrv_HDMITx_SetAVMUTE(pInstance, FALSE);
            psHDMITXResPri->stHDMITxInfo.hdmitx_avmute_flag = FALSE;
        }
    }
}

MS_BOOL MDrv_HDMITx_CheckOver3G(void* pInstance)
{
    _HDMITX_GET_VARIABLE();

    if ((psHDMITXResPri->stHDMITxInfo.output_color != E_HDMITX_VIDEO_COLOR_YUV420) &&
        (
            (psHDMITXResPri->stHDMITxInfo.output_video_timing == E_HDMITX_RES_3840x2160p_50Hz) ||
            (psHDMITXResPri->stHDMITxInfo.output_video_timing == E_HDMITX_RES_3840x2160p_60Hz) ||
            (psHDMITXResPri->stHDMITxInfo.output_video_timing == E_HDMITX_RES_4096x2160p_50Hz) ||
            (psHDMITXResPri->stHDMITxInfo.output_video_timing == E_HDMITX_RES_4096x2160p_60Hz) ||
            (
                (
                    (psHDMITXResPri->stHDMITxInfo.output_colordepth_val != E_HDMITX_VIDEO_CD_24Bits) && \
                    (psHDMITXResPri->stHDMITxInfo.output_colordepth_val != E_HDMITX_VIDEO_CD_NoID)
                ) &&
                (
                    (psHDMITXResPri->stHDMITxInfo.output_video_timing == E_HDMITX_RES_3840x2160p_24Hz) || \
                    (psHDMITXResPri->stHDMITxInfo.output_video_timing == E_HDMITX_RES_3840x2160p_25Hz) || \
                    (psHDMITXResPri->stHDMITxInfo.output_video_timing == E_HDMITX_RES_3840x2160p_30Hz) || \
                    (psHDMITXResPri->stHDMITxInfo.output_video_timing == E_HDMITX_RES_4096x2160p_24Hz) || \
                    (psHDMITXResPri->stHDMITxInfo.output_video_timing == E_HDMITX_RES_4096x2160p_25Hz) || \
                    (psHDMITXResPri->stHDMITxInfo.output_video_timing == E_HDMITX_RES_4096x2160p_30Hz)
                )
            )
         )
        )
        return TRUE;
    else
        return FALSE;
}

void HDMITx_Handler(void* pInstance, MS_U32 u32State)
{
    static MS_U32 u32HpdOnTime, u32TransmitTime, u32ValidateEdidTime;
    static MS_U32 bHpdRestart = 0;
    MS_U32 u32IRQStatus;

    _HDMITX_GET_VARIABLE();

    if(psHDMITXResPri->stHDMITxInfo.hdmitx_bypass_flag)
    {

        return;
    }

    if (u32State & (E_HDMITX_EVENT_RXTIMER|E_HDMITX_EVENT_HPD_ISR))
    {
        MsHDMITX_RX_STATUS enCurRxStatus;

        if(u32State & E_HDMITX_EVENT_HPD_ISR)
        {
            enCurRxStatus = MHal_HDMITx_GetRXStatus();
            gbCurRxStatus = enCurRxStatus;
        }
        else
        {
            enCurRxStatus = gbCurRxStatus;
        }

        if (psHDMITXResPri->stHDMITxInfo.hdmitx_preRX_status != enCurRxStatus)
        {
            DBG_HDMITX(printf("E_HDMITX_FSM_CHECK_HPD:: pre= %d, cur = %d\n", psHDMITXResPri->stHDMITxInfo.hdmitx_preRX_status, enCurRxStatus));

            MDrv_HDCPTx_SetRxValid(pInstance, FALSE);
            _MDrv_HDCPTx_StopRiTimer();
            MHal_HDMITx_HdcpSetEncrypt(DISABLE);

            if ((enCurRxStatus == E_HDMITX_DVIClock_H_HPD_H) || (enCurRxStatus == E_HDMITX_DVIClock_L_HPD_H))
            {
                bHpdRestart = 1;
                u32HpdOnTime = DrvHdmitxOsGetSystemTime();

                bCheckEDID = TRUE;
                psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_state = E_HDMITX_FSM_VALIDATE_EDID;
                psHDMITXResPri->stHDMITxInfo.hdmitx_edid_ready = FALSE;

                if(enCurRxStatus == E_HDMITX_DVIClock_H_HPD_H)
                {
                    psHDMITXResPri->stHDMITxInfo.hdmitx_tmds_flag = TRUE;
                }

                DBG_HDMITX(printf(PRINT_YELLOW "%s %d, TMDS=%x\n" PRINT_NONE, __FUNCTION__, 5341, MHal_HDMITx_Read(0x112600, 0x16)));
                MDrv_HDMITx_SetTMDSOnOff(pInstance, TRUE);
                DBG_HDMITX(printf(PRINT_YELLOW "%s %d, TMDS=%x\n" PRINT_NONE, __FUNCTION__, 5343, MHal_HDMITx_Read(0x112600, 0x16)));

            }
            else
            {
                bCheckEDID = FALSE;
                psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_state = E_HDMITX_FSM_PENDING;

                psHDMITXResPri->stHDMITxInfo.hdmitx_edid_ready = FALSE;

                MHal_HDMITx_HdcpSetEncrypt(DISABLE);
                MDrv_HDCPTx_SetAuthDoneFlag(pInstance, FALSE);
                MDrv_HDCPTx_SetAuthStartFlag(pInstance, FALSE);
                MDrv_HDMITx_SetTMDSOnOff(pInstance, FALSE);
            }

            psHDMITXResPri->stHDMITxInfo.hdmitx_preRX_status = enCurRxStatus;
            _hdmitx_preRX_status = psHDMITXResPri->stHDMITxInfo.hdmitx_preRX_status;

            DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HDMITX_EVENT_RUN);
        }
        else
        {
            if (u32State & E_HDMITX_EVENT_RUN)
                DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HDMITX_EVENT_RUN);
        }
    }
    else if (u32State & E_HDMITX_EVENT_RUN)
    {
        if ((psHDMITXResPri->stHDMITxInfo.hdmitx_preRX_status == E_HDMITX_DVIClock_H_HPD_H) || (psHDMITXResPri->stHDMITxInfo.hdmitx_preRX_status == E_HDMITX_DVIClock_L_HPD_H))
        {
            if (psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_state != psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_prestate)
            {
                DBG_HDMITX(printf("HDMI handler preState:curState = %d : %d\r\n", psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_prestate, psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_state));
            }
            psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_prestate = psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_state;

            switch (psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_state)
            {
                case E_HDMITX_FSM_PENDING:
                    {
                        psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_prestate = E_HDMITX_FSM_PENDING;
                        psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_state = E_HDMITX_FSM_PENDING;
                    }
                break;

                case E_HDMITX_FSM_VALIDATE_EDID:
                    {
                        psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_prestate = E_HDMITX_FSM_VALIDATE_EDID;
                        psHDMITXResPri->stHDMITxInfo.hdmitx_edid_ready = FALSE;

                        MHal_HDMITx_HdcpSetEncrypt(DISABLE);
                        MDrv_HDCPTx_SetFSMState(pInstance, HDCP14Tx_MainState_A0, HDCP14Tx_SubFSM_IDLE);

                        if (MDrv_HDMITx_EdidChecking(pInstance))
                        {
                            DBG_HDMITX(printf("\nMDrv_HDMITX_Process()::EDID OK\n"));
                            Mhal_HDMITx_SetSCDCCapability(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportSCDC);

                            psHDMITXResPri->stHDMITxInfo.hdmitx_edid_ready = TRUE;

                            MDrv_HDMITx_SetVideoOutputMode(pInstance, psHDMITXResPri->stHDMITxInfo.output_video_timing);
                            psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_state = E_HDMITX_FSM_TRANSMIT;

                            if (psHDMITXResPri->stHDMITxInfo.hdmitx_hdcp_flag != TRUE)
                            {
                                MDrv_HDCPTx_SetAuthStartFlag(pInstance, FALSE);
                                MDrv_HDMITx_SetHDCPOnOff(pInstance, FALSE);
                                _MDrv_HDCPTx_StopRiTimer();
                            }
                        }
                        else
                        {
                            Mhal_HDMITx_SetSCDCCapability(FALSE);
                            DBG_HDMITX(printf("\nMDrv_HDMITX_Process()::EDID FAIL!!\n"));
                            MDrv_HDCPTx_SetRxValid(pInstance, FALSE);

                            psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_state = E_HDMITX_FSM_PENDING;
                        }

                        u32ValidateEdidTime = DrvHdmitxOsGetSystemTime();

                        DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HDMITX_EVENT_RUN);
                    }
                break;

                case E_HDMITX_FSM_PRE_TRANSMIT:
                    {
                        psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_prestate = E_HDMITX_FSM_PRE_TRANSMIT;
                    }
                break;

                case E_HDMITX_FSM_TRANSMIT:
                    {
                        psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_prestate = E_HDMITX_FSM_TRANSMIT;

                        MDrv_HDMITx_SetHDMITxMode(pInstance, psHDMITXResPri->stHDMITxInfo.output_mode);
                        MDrv_HDMITx_SetColorFormat(pInstance, psHDMITXResPri->stHDMITxInfo.input_color, psHDMITXResPri->stHDMITxInfo.output_color);

                        MDrv_HDMITx_SetAudioFrequency(pInstance, psHDMITXResPri->stHDMITxInfo.output_audio_frequncy);
                        MDrv_HDCPTx_SetRxValid(pInstance, TRUE);

                        if ((MDrv_HDCPTx_GetUnHdcpControl(pInstance) == E_NORMAL_OUTPUT)
                                ||(psHDMITXResPri->stHDMITxInfo.hdmitx_hdcp_flag == FALSE))
                        {
                            MDrv_HDMITx_SetVideoOnOff(pInstance, TRUE);
                            MDrv_HDMITx_SetAudioOnOff(pInstance, TRUE);
                        }
                        else
                        {
                            MDrv_HDMITx_SetAVMUTE(pInstance, TRUE);

                            MDrv_HDMITx_SetVideoOnOff(pInstance, FALSE);
                            MDrv_HDMITx_SetAudioOnOff(pInstance, FALSE);
                        }

                        if (psHDMITXResPri->stHDMITxInfo.hdmitx_hdcp_flag == FALSE)
                        {
                            if (psHDMITXResPri->stHDMITxInfo.hdmitx_avmute_flag == TRUE)
                            {
                                MDrv_HDMITx_SetAVMUTE(pInstance, FALSE);
                            }
                        }
                        else
                        {
                            MDrv_HDCPTx_SetAuthStartFlag(pInstance, TRUE);
                            if (psHDMITXResPri->stHDMITxInfo.output_mode & BIT0)
                            {
                                DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HdcpTX_EVENT_RUN);
                            }
                        }

                        psHDMITXResPri->stHDMITxInfo.hdmitx_fsm_state = E_HDMITX_FSM_DONE;

                        u32TransmitTime = DrvHdmitxOsGetSystemTime();
                        DrvHdmitxOsSetEvent(_s32HDMITxEventId, E_HDMITX_EVENT_RUN);

                    }
                break;

                case E_HDMITX_FSM_DONE:
                    {

                        if(bHpdRestart)
                        {
                            DBG_HDMITX(printf(PRINT_YELLOW "%s %d, HpdTIme=%d, EdidTime:%d, TransmitTime=%d, DoneTime=%d\n" PRINT_NONE,
                                __FUNCTION__, 5506,
                                u32HpdOnTime,
                                u32ValidateEdidTime - u32HpdOnTime,
                                u32TransmitTime - u32HpdOnTime,
                                DrvHdmitxOsGetSystemTime()-u32HpdOnTime));
                            bHpdRestart =0;
                        }
                    }
                break;

                default:
                break;
            }
        }

    }
    else if (u32State & E_HDMITX_EVENT_IRQ)
    {
        u32IRQStatus = MHal_HDMITx_Int_Status();

        if (u32IRQStatus & E_HDMITX_IRQ_12)
        {
            DBG_HDMITX(printf("MDrv_HDMITX_Process()::E_HDMITX_IRQ_12\n"));

            MHal_HDMITx_Int_Clear(E_HDMITX_IRQ_12);

        }
        else if (u32IRQStatus & E_HDMITX_IRQ_10)
        {
            DBG_HDMITX(printf("MDrv_HDMITX_Process()::E_HDMITX_IRQ_10\n"));

            MHal_HDMITx_Int_Clear(E_HDMITX_IRQ_10);

        }
    }
}

static INTERFACED void* pu32HDMITxTaskInst = NULL;
extern MS_BOOL _HDMITXOpen(void** ppInstance);

static void _HDMITx_Task(void* pInstance)
{
    MS_U32                 u32Events = 0;

    while (g_bHDMITxTask == TRUE)
    {
        if (pu32HDMITxTaskInst == NULL)
        {
            if (_HDMITXOpen(&pu32HDMITxTaskInst)!= TRUE)
            {
                DBG_HDMITX(printf("%s: Get Task Instance FAIL!\n", __FUNCTION__));
                return;
            }
        }
        pInstance = pu32HDMITxTaskInst;

            DrvHdmitxOsWaitEvent(_s32HDMITxEventId, E_HDMITX_EVENT_RUN|E_HDMITX_EVENT_IRQ|E_HDMITX_EVENT_RXTIMER|E_HDMITX_EVENT_HPD_ISR|E_HDMITX_EVENT_CECRX | E_HdcpTX_EVENT_RUN | E_HdcpTX_EVENT_IRQ | E_HdcpTX_EVENT_RITIMER, &u32Events, E_DRV_HDMITX_OS_EVENT_MD_OR_CLEAR, MSOS_WAIT_FOREVER);

            _HDMITX_SEMAPHORE_ENTRY(pInstance);

            HDMITx_Handler(pInstance, u32Events);

            if ( (u32Events & E_HdcpTX_EVENT_RUN) | (u32Events & E_HdcpTX_EVENT_IRQ) | (u32Events & E_HdcpTX_EVENT_RITIMER))
            {
                if (MDrv_HDCPTx_GetAuthStartFlag(pInstance) == TRUE)
                {
                    HDCPTx_Handler(pInstance, u32Events);
                }
            }

        _HDMITX_SEMAPHORE_RETURN(pInstance);
    }
}

void MDrv_HDMITx_InitSeq(void* pInstance)
{

    MHal_HDMITx_InitSeq();
    MDrv_HDMITx_InitVariable(pInstance);
    MHal_HDMITx_Init_PadTop();
}

MS_BOOL MDrv_HDMITx_Init(void *pInstance)
{

    _HDMITX_GET_VARIABLE();

    _hdmitx_status.bIsInitialized = TRUE;
    _hdmitx_status.bIsRunning     = TRUE;

    DBG_HDMITX(printf("%s %d\n", __FUNCTION__, 5672));

    if(!DrvHdmitxOsGetMmioBase(&psHDMITXResPri->stHDMITxInfo.u32PMRIUBaseAddress, &psHDMITXResPri->stHDMITxInfo.u32PMBankSize, E_HDMITX_OS_MMIO_PM ))
    {
        printf("MApi_XC_Init Get PM BASE failure\n");
        return FALSE;
    }

    if( !DrvHdmitxOsGetMmioBase(&psHDMITXResPri->stHDMITxInfo.u32CoproRIUBase, &psHDMITXResPri->stHDMITxInfo.u32PMBankSize, E_HDMITX_OS_MMIO_NONEPM))
    {
        printf("_COPRO_Init: IOMap failure\n");
        return FALSE;
    }
    else
    {
        MHal_HDMITx_SetIOMapBase(psHDMITXResPri->stHDMITxInfo.u32PMRIUBaseAddress, psHDMITXResPri->stHDMITxInfo.u32PMRIUBaseAddress, psHDMITXResPri->stHDMITxInfo.u32CoproRIUBase);
    }

    MDrv_HDMITx_Power_OnOff(TRUE);

    if (psHDMITXResPri->bInit == TRUE)
    {
        DBG_HDMITX(printf("MDrv_HDMITx_Init: bInit already initialized.\n"));
        return TRUE;
    }

    if (psHDMITXResPri->stHDMITxInfo.bHDMITxTaskIdCreated)
    {
        DBG_HDMITX(printf("MDrv_HDMITx_Init: bHDMITxTaskIdCreated already initialized.\n"));
        return TRUE;
    }

    MDrv_HDMITx_InitSeq(pInstance);

    if (psHDMITXResPri->stHDMITxInfo.bHDMITxEventIdCreated == FALSE)
    {
        _s32HDMITxEventId = DrvHdmitxOsCreateEventGroup("HDMITx_Event");
        psHDMITXResPri->stHDMITxInfo.bHDMITxEventIdCreated = TRUE;
    }

    if (_s32HDMITxEventId < 0)
    {

        psHDMITXResPri->stHDMITxInfo.bHDMITxEventIdCreated = FALSE;
        return FALSE;
    }

    _pHDMITxTaskStack = _u8HDMITx_StackBuffer;
    g_bHDMITxTask = TRUE;

    _HDMITX_SEMAPHORE_RETURN(pInstance);

    if(DrvHdmitxOsCreateTask(&_tHDMITxTask,
                             (TaskEntryCb)_HDMITx_Task,
                             NULL,
                             "HDMITx_Task",
                             TRUE))
    {
        _s32HDMITxTaskId = _tHDMITxTask.s32Id;
    }

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    psHDMITXResPri->stHDMITxInfo.bHDMITxTaskIdCreated = TRUE;

    if (_s32HDMITxTaskId < 0)
    {
        printf("create hdmi task failed\r\n");
        DrvHdmitxOsDeleteEventGroup(_s32HDMITxEventId);

        psHDMITXResPri->stHDMITxInfo.bHDMITxTaskIdCreated = FALSE;
        return FALSE;
    }

    if(Mhal_HDMITx_GetSwI2cEn() == FALSE)
    {
        DBG_HDMITX(printf("%s %d, HW I2c\n", __FUNCTION__,5778));
        if(DrvHdmitxOsSetI2cAdapter( DrvHdmitxOsGetI2cId() ) == 0)
        {
            printf("%s %d, I2C Adapter fail\n", __FUNCTION__, 5781);
            return FALSE;
        }
    }
    else
    {
        DBG_HDMITX(printf("%s %d, SW I2c\n", __FUNCTION__,5787));
        DrvHdmitxOsGpioRequestOutput( Mhal_HDMITx_GetSwI2cSdaPin() );
        DrvHdmitxOsGpioRequestOutput( Mhal_HDMITx_GetSwI2cSclPin() );
        DrvHdmitxOsSetGpioValue(Mhal_HDMITx_GetSwI2cSdaPin(), 1);
        DrvHdmitxOsSetGpioValue(Mhal_HDMITx_GetSwI2cSclPin(), 1);
    }

    return TRUE;
}

MS_BOOL MDrv_HDMITxHDCPTx_Init(void* pInstance)
{
    DBG_HDCP(printf("start hdmi, hdcp init\r\n"));
    if (MDrv_HDMITx_Init(pInstance) == TRUE)
    {
        DBG_HDMITX(printf("hdmitx init done\r\n"));

        if (MDrv_HDCPTx_Init(pInstance) == TRUE)
        {
            DBG_HDCP(printf("hdcptx init done\r\n"));
            return TRUE;
        }
        else
        {
            printf("hdcptx init fail\r\n");
            return FALSE;
        }
    }
    else
    {
        printf("hdmitx init fail\r\n");
        return FALSE;
    }
}

MS_U32 MDrv_HDMITx_SetPowerState(void* pInstance, MsHDMITX_POWER_MODE u16PowerState)
{
    static MsHDMITX_POWER_MODE _prev_u16PowerState = E_HDMITX_POWER_MODE_MECHANICAL;
    MS_U32 u32Return = 1;
    static MDrvHDMITX_PARAMETER_LIST preHDMITxInfo;

    _HDMITX_GET_VARIABLE();

    if ((psHDMITXResPri->stHDMITxInfo.bHDMITxTaskIdCreated == FALSE) ||
        (psHDMITXResPri->stHDMITxInfo.bHDMITxEventIdCreated == FALSE) ||
        (psHDMITXResPri->stHDMITxInfo.bCheckRxTimerIdCreated == FALSE))
    {
        printf("[%s,%5d] HDMI TX is not initialized!!\r\n", __FUNCTION__, 5843);
        return u32Return;
    }

    if (u16PowerState == E_HDMITX_POWER_MODE_SUSPEND)
    {
        _prev_u16PowerState = u16PowerState;

           memcpy(&preHDMITxInfo, &psHDMITXResPri->stHDMITxInfo, sizeof(psHDMITXResPri->stHDMITxInfo));

        MDrv_HDMITx_Power_OnOff(FALSE);
        u32Return = 0;
    }
    else if (u16PowerState == E_HDMITX_POWER_MODE_RESUME)
    {

        if (_prev_u16PowerState == E_HDMITX_POWER_MODE_SUSPEND)
        {

            MDrv_HDMITx_Power_OnOff(TRUE);
            MDrv_HDMITx_InitSeq(pInstance);
            MDrv_HDCPTx_InitVariable(pInstance);

            memcpy(&psHDMITXResPri->stHDMITxInfo, &preHDMITxInfo, sizeof(psHDMITXResPri->stHDMITxInfo));

            MDrv_HDCPTx_SetAuthStartFlag(pInstance, FALSE);
            MDrv_HDCPTx_SetAuthDoneFlag(pInstance, FALSE);
            MDrv_HDMITx_TurnOnOff(pInstance, psHDMITXResPri->stHDMITxInfo.hdmitx_enable_flag);
            MDrv_HDMITx_SetColorFormat(pInstance, psHDMITXResPri->stHDMITxInfo.input_color, psHDMITXResPri->stHDMITxInfo.output_color);
            MDrv_HDMITx_SetVideoOnOff(pInstance, psHDMITXResPri->stHDMITxInfo.hdmitx_video_flag);
            MDrv_HDMITx_SetHDMITxMode(pInstance, psHDMITXResPri->stHDMITxInfo.output_mode);
            MDrv_HDMITx_SetVideoOutputMode(pInstance, psHDMITXResPri->stHDMITxInfo.output_video_timing);
            MDrv_HDMITx_SetAudioFrequency(pInstance, psHDMITXResPri->stHDMITxInfo.output_audio_frequncy);
            MDrv_HDMITx_SetAudioOnOff(pInstance, psHDMITXResPri->stHDMITxInfo.hdmitx_audio_flag);
            MDrv_HDMITx_Exhibit(pInstance);

            _prev_u16PowerState = u16PowerState;
            u32Return = 0;
        }
        else
        {
            u32Return = 1;
        }
    }
    else
    {
        u32Return = 1;
    }

    return u32Return;
}

MS_BOOL MDrv_HDMITx_Hdcp1xCompareRi(void)
{
    MS_U16 ptx_ri = 0, prx_ri = 0;

    return MHal_HDMITx_HdcpCheckRi(&ptx_ri, &prx_ri);
}

MS_BOOL MDrv_HDMITx_SSC_Enable(void* pInstance, MS_U8 ubSSCEn)
{

    _HDMITX_GET_VARIABLE();
    psHDMITXResPri->stHDMITxInfo.ubSSCEn = ubSSCEn;

    return psHDMITXResPri->stHDMITxInfo.ubSSCEn;
}

MsHDMITX_TIMING_ERROR MDrv_HDMITx_CheckLegalTiming(void* pInstance, MsHDMITX_OUTPUT_MODE eOutputMode, MsHDMITX_VIDEO_TIMING idx, MsHDMITX_VIDEO_COLOR_FORMAT incolor_fmt, MsHDMITX_VIDEO_COLOR_FORMAT outcolor_fmt, MsHDMITX_VIDEO_COLORDEPTH_VAL color_depth)
{
    MS_U32 uiPxlClk = 0;
    MsHDMITX_AVI_VIC eVIC = E_HDMITX_VIC_NOT_AVAILABLE;
    MsHDMITX_TIMING_ERROR err = E_HDMITX_TIMING_ERR_NONE;

    _HDMITX_GET_VARIABLE();

    if(psHDMITXResPri->stHDMITxInfo.hdmitx_bypass_flag)
    {

        DBG_HDMITX(printf("bypass mode\r\n"));
        err |= E_HDMITX_TIMING_ERR_CFG_ERR;
    }

    if(MHal_HDMITx_GetRXStatus() != E_HDMITX_DVIClock_H_HPD_H)
    {

        DBG_HDMITX(printf("RXstatus Low\r\n"));
        err |= E_HDMITX_TIMING_ERR_CFG_ERR;
    }

    if(bCheckEDID)
    {

        {

            DBG_HDMITX(printf("EDID falied\r\n"));
            err |= E_HDMITX_TIMING_ERR_EDID_ERR;
        }
    }

    if(!psHDMITXResPri->stHDMITxInfo.RxEdidInfo.SupportHdmi)
    {
        if( (eOutputMode == E_HDMITX_HDMI) || (eOutputMode == E_HDMITX_HDMI_HDCP) )
        {
            err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
        }
    }

    uiPxlClk = MHal_HDMITx_GetPixelClk_ByTiming(idx, outcolor_fmt, color_depth);
    eVIC = _MDrv_HDMIRx_MapVideoTimingToVIC(idx);

    err |= MDrv_HDMITx_CheckEDIDTiming(pInstance,eVIC, uiPxlClk, incolor_fmt, outcolor_fmt, color_depth);
    err |= MDrv_HDMITx_CheckEDIDColorFormat(pInstance, idx, eVIC, incolor_fmt, outcolor_fmt, color_depth);
    err |= MDrv_HDMITx_CheckEDIDColorDepth(pInstance, outcolor_fmt, color_depth);

    return err;
}

MsHDMITX_TIMING_ERROR MDrv_HDMITx_CheckEDIDTiming(void* pInstance, MsHDMITX_AVI_VIC eVIC, MS_U32 uiPxlClk, MsHDMITX_VIDEO_COLOR_FORMAT incolor_fmt, MsHDMITX_VIDEO_COLOR_FORMAT outcolor_fmt, MsHDMITX_VIDEO_COLORDEPTH_VAL color_depth)
{
    MS_U8 i = 0;
    MS_U8 ubGot = 0;
    MsHDMITX_TIMING_ERROR err = E_HDMITX_TIMING_ERR_NONE;

    _HDMITX_GET_VARIABLE();

    {

        if(uiPxlClk > MHal_HDMITx_GetMaxPixelClk())
        {
            err |= E_HDMITX_TIMING_ERR_TIMING;
            err |= E_HDMITX_TIMING_ERR_HW_LIMIT;
            DBG_HDMITX(printf("Pixel clock too high\r\n"));
        }

        {

            {
                for(i = 0; i < psHDMITXResPri->stHDMITxInfo.RxEdidInfo.CEADataBlkLen[CEATag_VideoBlk]; i++)
                {
                    if(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk[i] < 128)
                    {
                        if( (eVIC == E_HDMITX_VIC_720x480p_60_16_9 && ((psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk[i] & 0x7F) == E_HDMITX_VIC_720x480p_60_4_3)) ||
                            (eVIC == E_HDMITX_VIC_720x480i_60_16_9 && ((psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk[i] & 0x7F) == E_HDMITX_VIC_720x480i_60_4_3)) ||
                            (eVIC == E_HDMITX_VIC_720x576p_50_16_9 && ((psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk[i] & 0x7F) == E_HDMITX_VIC_720x576p_50_4_3))  ||
                            (eVIC == E_HDMITX_VIC_720x576i_50_16_9 && ((psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk[i] & 0x7F) == E_HDMITX_VIC_720x576i_50_4_3)) )
                        {
                            ubGot = 1;
                            break;
                        }
                        if( (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk[i] & 0x7F) == eVIC)
                        {
                            ubGot = 1;
                            break;
                        }
                    }
                    else if( (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk[i] > 128) && (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk[i] <= 192) )
                    {
                        if( (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk[i] & 0x7F) == eVIC)
                        {
                            ubGot = 1;
                            break;
                        }
                    }
                    else
                    {
                        switch(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk[i])
                        {
                            case 0:
                            case 128:
                            case 254:
                            case 255:
                            break;

                            default:
                            {
                                if( (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk[i] & 0xFF) == eVIC)
                                {
                                    ubGot = 1;
                                    break;
                                }
                            }
                            break;
                        }
                    }
                }

                if(!ubGot)
                {
                    if(outcolor_fmt == E_HDMITX_VIDEO_COLOR_YUV420)
                    {
                        for ( i = 0; i < 32; i++ )
                        {
                            if (eVIC == psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YCbCr420VidDataBlk[i])
                            {
                                ubGot = 1;
                                break;
                            }
                        }
                    }
                }

                if(!ubGot)
                {
                    if(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HdmiVICLen == 0)
                    {
                        err |= E_HDMITX_TIMING_ERR_TIMING;
                        err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                        DBG_HDMITX(printf("No 4K VIC\r\n"));
                    }
                    else
                    {

                        switch(eVIC)
                        {
                            case E_HDMITX_VIC_3840x2160p_24_16_9:
                            case E_HDMITX_VIC_3840x2160p_24_64_27:
                            {
                                for(i = 0; i < psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HdmiVICLen; i++)
                                {
                                    if(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HdmiVICList[i] == 1)
                                    {
                                        ubGot = 1;
                                        break;
                                    }
                                }
                            }
                            break;

                            case E_HDMITX_VIC_3840x2160p_25_16_9:
                            case E_HDMITX_VIC_3840x2160p_25_64_27:
                            {
                                for(i = 0; i < psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HdmiVICLen; i++)
                                {
                                    if(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HdmiVICList[i] == 2)
                                    {
                                        ubGot = 1;
                                        break;
                                    }
                                }
                            }
                            break;

                            case E_HDMITX_VIC_3840x2160p_30_16_9:
                            case E_HDMITX_VIC_3840x2160p_30_64_27:
                            {
                                for(i = 0; i < psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HdmiVICLen; i++)
                                {
                                    if(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HdmiVICList[i] == 3)
                                    {
                                        ubGot = 1;
                                        break;
                                    }
                                }
                            }
                            break;

                            case E_HDMITX_VIC_4096x2160p_24_256_135:
                            {
                                for(i = 0; i < psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HdmiVICLen; i++)
                                {
                                    if(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HdmiVICList[i] == 4)
                                    {
                                        ubGot = 1;
                                        break;
                                    }
                                }
                            }
                            break;

                            default:
                            {
                                ubGot = 0;
                            }
                            break;
                        }

                        if(!ubGot)
                        {
                            err |= E_HDMITX_TIMING_ERR_TIMING;
                            err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                            DBG_HDMITX(printf("Timing not supported\r\n"));
                        }
                    }
                }
            }

            {
                if(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.MaxTmdsCharRate != 0)
                {
                    if(uiPxlClk > psHDMITXResPri->stHDMITxInfo.RxEdidInfo.MaxTmdsCharRate * 5 *1000)
                    {
                        err |= E_HDMITX_TIMING_ERR_TIMING;
                        err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                        DBG_HDMITX(printf("Clock hihger than sink\r\n"));
                    }
                }
            }

            {

            }

            {

            }
        }
    }

    return err;
}

MsHDMITX_TIMING_ERROR MDrv_HDMITx_CheckEDIDColorFormat(void* pInstance, MsHDMITX_VIDEO_TIMING idx, MsHDMITX_AVI_VIC eVIC, MsHDMITX_VIDEO_COLOR_FORMAT incolor_fmt, MsHDMITX_VIDEO_COLOR_FORMAT outcolor_fmt, MsHDMITX_VIDEO_COLORDEPTH_VAL color_depth)
{
    MS_U8 i = 0;
    MS_U8 ub420Supported = 0;
    MsHDMITX_TIMING_ERROR err = E_HDMITX_TIMING_ERR_NONE;

    _HDMITX_GET_VARIABLE();

    {

        if(!MHal_HDMITx_CSC_Support_R2Y(pInstance))
        {
            if( (incolor_fmt == E_HDMITX_VIDEO_COLOR_RGB444) && (outcolor_fmt != E_HDMITX_VIDEO_COLOR_RGB444) )
            {
                err |= E_HDMITX_TIMING_ERR_COLOR_FMT;
                err |= E_HDMITX_TIMING_ERR_HW_LIMIT;
                DBG_HDMITX(printf("HW not supporting R2Y\r\n"));
            }
        }

        if(outcolor_fmt != E_HDMITX_VIDEO_COLOR_YUV420)
        {
            switch (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.EdidBlk1[0x03] & 0x30)
            {
                case 0x00:
                {
                    if(outcolor_fmt != E_HDMITX_VIDEO_COLOR_RGB444)
                    {
                        err |= E_HDMITX_TIMING_ERR_COLOR_FMT;
                        err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                        DBG_HDMITX(printf("Sink RGB only\r\n"));
                    }
                }
                break;

                case 0x10:
                {
                    if(outcolor_fmt == E_HDMITX_VIDEO_COLOR_YUV444)
                    {
                        err |= E_HDMITX_TIMING_ERR_COLOR_FMT;
                        err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                        DBG_HDMITX(printf("Sink 422 only\r\n"));
                    }
                }
                break;

                case 0x20:
                {
                    if(outcolor_fmt == E_HDMITX_VIDEO_COLOR_YUV422)
                    {
                        err |= E_HDMITX_TIMING_ERR_COLOR_FMT;
                        err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                        DBG_HDMITX(printf("Sink 444 only\r\n"));
                    }
                }
                break;

                case 0x30:
                {

                }
                break;

                default:
                {
                }
                break;
            }

            for ( i = 0; i < 32; i++ )
            {
                if (eVIC == psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YCbCr420VidDataBlk[i])
                {
                    if(outcolor_fmt != E_HDMITX_VIDEO_COLOR_YUV420)
                    {
                        err |= E_HDMITX_TIMING_ERR_COLOR_FMT;
                        err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                        DBG_HDMITX(printf("Sink 420 only 1\r\n"));
                    }
                    else
                    {
                        ub420Supported = 1;
                    }

                    break;
                }
            }
        }
        else if(outcolor_fmt == E_HDMITX_VIDEO_COLOR_YUV420)
        {

            for ( i = 0; i < 32; i++ )
            {
                if (eVIC == psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YCbCr420VidDataBlk[i])
                {
                    if(outcolor_fmt != E_HDMITX_VIDEO_COLOR_YUV420)
                    {
                        err |= E_HDMITX_TIMING_ERR_COLOR_FMT;
                        err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                        DBG_HDMITX(printf("Sink 420 only 2\r\n"));
                    }
                    else
                    {
                        ub420Supported = 1;
                    }

                    break;
                }
            }

            if( (outcolor_fmt == E_HDMITX_VIDEO_COLOR_YUV420) && (!ub420Supported) )
            {
                for ( i = 0; i < psHDMITXResPri->stHDMITxInfo.RxEdidInfo.CEADataBlkLen[CEATag_VideoBlk]; i++ )
                {
                    if (eVIC == psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoDataBlk[i])
                    {
                        if (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YCbCr420CapMapDataBlk[i >> 3] & (0x01 << (i % 8)))
                        {
                            ub420Supported = 1;
                        }

                        break;
                    }
                }

                if(!ub420Supported)
                {
                    err |= E_HDMITX_TIMING_ERR_COLOR_FMT;
                    err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                    DBG_HDMITX(printf("420 not supported\r\n"));
                }
            }

            switch(idx)
            {
                case E_HDMITX_RES_3840x2160p_24Hz:
                case E_HDMITX_RES_3840x2160p_25Hz:
                case E_HDMITX_RES_3840x2160p_30Hz:
                case E_HDMITX_RES_3840x2160p_50Hz:
                case E_HDMITX_RES_3840x2160p_60Hz:
                case E_HDMITX_RES_4096x2160p_24Hz:
                case E_HDMITX_RES_4096x2160p_25Hz:
                case E_HDMITX_RES_4096x2160p_30Hz:
                case E_HDMITX_RES_4096x2160p_50Hz:
                case E_HDMITX_RES_4096x2160p_60Hz:

                break;
                default:
                {
                    err |= E_HDMITX_TIMING_ERR_COLOR_FMT;
                    err |= E_HDMITX_TIMING_ERR_SW_LIMIT;
                }
                break;
            }
        }
    }

    return err;
}

MsHDMITX_TIMING_ERROR MDrv_HDMITx_CheckEDIDColorDepth(void* pInstance, MsHDMITX_VIDEO_COLOR_FORMAT outcolor_fmt, MsHDMITX_VIDEO_COLORDEPTH_VAL color_depth)
{
    MS_U8 ubCDSupported = 0;
    MsHDMITX_TIMING_ERROR err = E_HDMITX_TIMING_ERR_NONE;

    _HDMITX_GET_VARIABLE();

    {
        if( (outcolor_fmt == E_HDMITX_VIDEO_COLOR_YUV422) && (color_depth != E_HDMITX_VIDEO_CD_NoID) )
        {
            err |= E_HDMITX_TIMING_ERR_COLOR_DEPTH;
            DBG_HDMITX(printf("422 wrong color depth\r\n"));
        }

        if( (color_depth != E_HDMITX_VIDEO_CD_NoID) && (color_depth != E_HDMITX_VIDEO_CD_24Bits) )
        {
            ubCDSupported = psHDMITXResPri->stHDMITxInfo.RxEdidInfo.HDMI_VSDB[5] & 0x78;

            if(outcolor_fmt == E_HDMITX_VIDEO_COLOR_YUV444)
            {
                if( (ubCDSupported & 0x08) == 0)
                {
                    err |= E_HDMITX_TIMING_ERR_COLOR_DEPTH;
                    err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                    DBG_HDMITX(printf("YUV no color depth\r\n"));
                }

                if(color_depth == E_HDMITX_VIDEO_CD_48Bits)
                {
                    if( (ubCDSupported & 0x40) == 0)
                    {
                        err |= E_HDMITX_TIMING_ERR_COLOR_DEPTH;
                        err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                        DBG_HDMITX(printf("YUV no 16bits\r\n"));
                    }
                }

                if(color_depth == E_HDMITX_VIDEO_CD_36Bits)
                {
                    if( (ubCDSupported & 0x20) == 0)
                    {
                        err |= E_HDMITX_TIMING_ERR_COLOR_DEPTH;
                        err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                        DBG_HDMITX(printf("YUV no 12bits\r\n"));
                    }
                }

                if(color_depth == E_HDMITX_VIDEO_CD_30Bits)
                {
                    if( (ubCDSupported & 0x10) == 0)
                    {
                        err |= E_HDMITX_TIMING_ERR_COLOR_DEPTH;
                        err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                        DBG_HDMITX(printf("YUV no 10bits\r\n"));
                    }
                }
            }
            else if(outcolor_fmt == E_HDMITX_VIDEO_COLOR_RGB444)
            {
                if(color_depth == E_HDMITX_VIDEO_CD_48Bits)
                {
                    if( (ubCDSupported & 0x40) == 0)
                    {
                        err |= E_HDMITX_TIMING_ERR_COLOR_DEPTH;
                        err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                        DBG_HDMITX(printf("RGB no 16bits\r\n"));
                    }
                }

                if(color_depth == E_HDMITX_VIDEO_CD_36Bits)
                {
                    if( (ubCDSupported & 0x20) == 0)
                    {
                        err |= E_HDMITX_TIMING_ERR_COLOR_DEPTH;
                        err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                        DBG_HDMITX(printf("RGB no 12bits\r\n"));
                    }
                }

                if(color_depth == E_HDMITX_VIDEO_CD_30Bits)
                {
                    if( (ubCDSupported & 0x10) == 0)
                    {
                        err |= E_HDMITX_TIMING_ERR_COLOR_DEPTH;
                        err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                        DBG_HDMITX(printf("RGB no 10bits\r\n"));
                    }
                }
            }
            else if(outcolor_fmt == E_HDMITX_VIDEO_COLOR_YUV420)
            {
                if(color_depth == E_HDMITX_VIDEO_CD_48Bits)
                {
                    if( (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YUV420DeepColorInfo & 0x04) == 0)
                    {
                        err |= E_HDMITX_TIMING_ERR_COLOR_DEPTH;
                        err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                        DBG_HDMITX(printf("420 no 16bits\r\n"));
                    }
                }

                if(color_depth == E_HDMITX_VIDEO_CD_36Bits)
                {
                    if( (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YUV420DeepColorInfo & 0x02) == 0)
                    {
                        err |= E_HDMITX_TIMING_ERR_COLOR_DEPTH;
                        err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                        DBG_HDMITX(printf("420 no 12bits\r\n"));
                    }
                }

                if(color_depth == E_HDMITX_VIDEO_CD_30Bits)
                {
                    if( (psHDMITXResPri->stHDMITxInfo.RxEdidInfo.YUV420DeepColorInfo & 0x01) == 0)
                    {
                        err |= E_HDMITX_TIMING_ERR_COLOR_DEPTH;
                        err |= E_HDMITX_TIMING_ERR_SINK_LIMIT;
                        DBG_HDMITX(printf("420 no 10bits\r\n"));
                    }
                }
            }
        }
    }

    return err;
}

MsHDMITX_VIDEO_COLOR_FORMAT MDrv_HDMITx_GetAVIInfo_ColorFmt(void* pInstance)
{
    MsHDMITX_VIDEO_COLOR_FORMAT enOutColorFmt = E_HDMITX_VIDEO_COLOR_RGB444;

    enOutColorFmt = MHal_HDMITx_GetAVIInfo_ColorFmt();
    return enOutColorFmt;
}

MsHDMITX_VIDEO_COLORDEPTH_VAL MDrv_HDMITx_GetGC_ColorDepth(void* pInstance)
{
    MsHDMITX_VIDEO_COLORDEPTH_VAL enOutColorDepth= E_HDMITX_VIDEO_CD_NoID;

    enOutColorDepth = MHal_HDMITx_GetGC_ColorDepth();
    return enOutColorDepth;
}

MsHDMITX_EDID_QUANT_RANGE MDrv_HDMITx_CheckEDIDQuantizationRange(void* pInstance, MsHDMITX_VIDEO_TIMING idx, MsHDMITX_VIDEO_COLOR_FORMAT outcolor_fmt)
{
    MsHDMITX_EDID_QUANT_RANGE eOutRange = E_HDMITX_EDID_QUANT_LIMIT;

    _HDMITX_GET_VARIABLE();

    if(outcolor_fmt == E_HDMITX_VIDEO_COLOR_RGB444)
    {
        if(!(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoCapDataBlk & 0x40))
        {
            if(_MDrv_HDMIRx_VideoFormat(idx) == E_HDMITX_VIDEO_FORMAT_IT)
            {
                eOutRange = E_HDMITX_EDID_QUANT_FULL;
            }
        }
        else
        {
            eOutRange = E_HDMITX_EDID_QUANT_BOTH;
        }
    }
    else
    {
        if(!(psHDMITXResPri->stHDMITxInfo.RxEdidInfo.VideoCapDataBlk & 0x80))
        {
            if(_MDrv_HDMIRx_VideoFormat(idx) == E_HDMITX_VIDEO_FORMAT_IT)
            {
                eOutRange = E_HDMITX_EDID_QUANT_FULL;
            }
        }
        else
        {
            eOutRange = E_HDMITX_EDID_QUANT_BOTH;
        }
    }

    return eOutRange;
}

MS_U32 MDrv_HDMITx_GetClkNum(void* pInstance)
{
    MS_U32 u32ClkNum;
    u32ClkNum = MHal_HDMITX_GetClkNum();

    DBG_HDMITX(printf("%s %d, ClkNum:%d\n", __FUNCTION__, 6557, u32ClkNum));
    return u32ClkNum;
}

MS_BOOL MDrv_HDMITx_GetDefaultClkRate(void* pInstance, MS_U32 *pu32ClkRate, MS_U32 u32Size)
{
    return MHal_HDMITX_GetDefaultClkRate(pu32ClkRate, u32Size);
}

MS_BOOL MDrv_HDMITx_GetDefaultClkOnOff(void* pInstance, MS_BOOL bEn, MS_BOOL *pbClkOnOff, MS_U32 u32Size)
{
    return MHal_HDMITx_GetDefualtClkOnOff(bEn, pbClkOnOff, u32Size);
}

MS_BOOL MDrv_HDMITx_GetDefaultClkMuxAttr(void* pInstance, MS_BOOL *pbClkMuxAttr, MS_U32 u32Size)
{
    return MHal_HDMITx_GetDefaultClkMuxAttr(pbClkMuxAttr, u32Size);
}

MS_BOOL MDrv_HDMITx_SetClk(void* pInstance, MS_BOOL *pbEn, MS_U32 *pu32ClkRate, MS_U32 u32Size)
{
    MS_BOOL bRet;

    if(pbEn && pu32ClkRate && u32Size)
    {
        MS_U32 i;
        bRet = MHal_HDMITx_SetClk(pbEn, pu32ClkRate, u32Size);
        for(i=0; i<u32Size; i++)
        {
            DBG_HDMITX(printf("%s %d, En:%d, ClkRate:%d\n",
                __FUNCTION__, 6586, pbEn[i], pu32ClkRate[i]));
        }
    }
    else
    {
        bRet = FALSE;
    }
    return bRet;
}

MS_BOOL MDrv_HDMITx_GetClk(void* pInstance, MS_BOOL *pbEn, MS_U32 *pu32ClkRate, MS_U32 u32Size)
{
    MS_BOOL bRet = TRUE;

    if(pbEn && pu32ClkRate && u32Size)
    {
        MS_U32 i;

        bRet = MHal_HDMITx_GetClk(pbEn, pu32ClkRate, u32Size);

        for(i=0; i<u32Size; i++)
        {
            DBG_HDMITX(printf("%s %d, En:%d, ClkRate:%d\n",
                __FUNCTION__, 6609, pbEn[i], pu32ClkRate[i]));
        }

    }
    else
    {
        bRet = FALSE;
        printf("%s %d, Param is Null, En:%p, ClkRate:%p, size:%d\n",
            __FUNCTION__, 6617, pbEn, pu32ClkRate, u32Size);
    }
    return bRet;
}

