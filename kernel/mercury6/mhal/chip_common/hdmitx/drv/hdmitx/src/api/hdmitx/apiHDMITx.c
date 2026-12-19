#include "../../../../../../../include/common/mhal_common.h"
#include "cam_os_wrapper.h"
#include "../../../inc/linux/drv_hdmitx_os_header.h"
#include "../../drv/hdmitx/include/halHDMITx.h"
#include "../../drv/hdmitx/include/drvHDMITx.h"
#include "../../../pub/apiHDMITx.h"
#include "HDMITX_private.h"
#include "../../../inc/drv_hdmitx_os.h"

#undef inline
#define inline inline __attribute__((unused)) notrace

#define TRUE  1
#define FALSE 0

typedef enum
{
    HDMITX_CMD_NONE = 0,
    E_HDMITX_COLOR_AND_RANGE_TRANSFORM,
    HDMITX_CMD_COLOR_AND_RANGE_TRANSFORM,
    HDMITX_CMD_SSC_ENABLE,
    E_HDMITX_NDS_SET_ENC_EN,
    HDMITX_CMD_NDS_SET_ENC_EN,
    E_HDMITX_NDS_GET_HDCP_STATUS,
    HDMITX_CMD_NDS_GET_HDCP_STATUS,
    HDMITX_CMD_SET_COLORIMETRY,
    HDMITX_CMD_GET_FULL_RX_STATUS,
    HDMITX_CMD_TIMING_CAPABILITY_CHECK,
    HDMITX_CMD_HDCP1XTX_CHK_RI,
    HDMITX_CMD_GET_PANELSIZE_FROM_EDID,
    HDMITX_CMD_GET_TMDS_STATUS,
    HDMITX_CMD_GET_COLOR_FORMAT,
    HDMITX_CMD_GET_COLOR_DEPTH,
    HDMITX_CMD_CHECK_EDID_QUANTIZATION_RANGE,
    HDMITX_CMD_NUMBER,
} HDMITX_CTRL_ID;

#define _HDMITX_SEMAPHORE_ENTRY(pInst)              \
    if (MDrv_HDMITx_Get_Semaphore(pInst) != 1)      \
    {                                               \
    }

#define _HDMITX_GET_INST_PRIVATE()                   \
    HDMITX_INSTANCE_PRIVATE *psHDMITXInstPri = NULL; \
    psHDMITXInstPri                          = (HDMITX_INSTANCE_PRIVATE *)pInstance;

#define _HDMITX_DECLARE_VARIABE()                    \
    HDMITX_INSTANCE_PRIVATE *psHDMITXInstPri = NULL; \
    HDMITX_RESOURCE_PRIVATE *psHDMITXResPri  = NULL;

#define _HDMITX_GET_VARIABLE_WITHOUT_DECLARE()              \
    psHDMITXInstPri = (HDMITX_INSTANCE_PRIVATE *)pInstance; \
    psHDMITXResPri  = (HDMITX_RESOURCE_PRIVATE *)psHDMITXInstPri->psResPri;

#define _HDMITX_GET_VARIABLE()                                                       \
    HDMITX_INSTANCE_PRIVATE *psHDMITXInstPri = NULL;                                 \
    HDMITX_RESOURCE_PRIVATE *psHDMITXResPri  = NULL;                                 \
    psHDMITXInstPri                          = (HDMITX_INSTANCE_PRIVATE *)pInstance; \
    psHDMITXResPri                           = (HDMITX_RESOURCE_PRIVATE *)psHDMITXInstPri->psResPri;

#define _HDMITX_SEMAPHORE_RETURN(pInst) MDrv_HDMITx_Release_Semaphore(pInst);

#define HDMITX_ENTRY()                            \
    if (!DrvHdmitxOsObtainMutex(&_tHDMITX_Mutex)) \
    {                                             \
    }

#define HDMITX_RETURN() DrvHdmitxOsReleaseMutex(&_tHDMITX_Mutex)

inline MS_BOOL _HDMITXOpen(void **ppInstance);
MS_BOOL _HDMITXClose(void *pInstance);
inline MS_BOOL MApi_HDMITx_Init_U2(void *pInstance);
MS_BOOL MApi_HDMITx_Init(void);
MS_BOOL MApi_HDMITx_Exit_U2(void *pInstance);
MS_BOOL MApi_HDMITx_Exit(void);
void MApi_HDMITx_TurnOnOff_U2(void *pInstance, MS_BOOL state);
void MApi_HDMITx_TurnOnOff(MS_BOOL state);
void MApi_HDMITx_EnablePacketGen_U2(void *pInstance, MS_BOOL bflag);
void MApi_HDMITx_EnablePacketGen(MS_BOOL bflag);
void MApi_HDMITx_SetHDMITxMode_U2(void *pInstance, HDMITX_OUTPUT_MODE mode);
void MApi_HDMITx_SetHDMITxMode(HDMITX_OUTPUT_MODE mode);
void MApi_HDMITx_SetHDMITxMode_CD_U2(void *pInstance, HDMITX_OUTPUT_MODE mode, HDMITX_VIDEO_COLORDEPTH_VAL val);
void MApi_HDMITx_SetHDMITxMode_CD(HDMITX_OUTPUT_MODE mode, HDMITX_VIDEO_COLORDEPTH_VAL val);
void MApi_HDMITx_SetTMDSOnOff_U2(void *pInstance, MS_BOOL state);
void MApi_HDMITx_SetTMDSOnOff(MS_BOOL state);
inline void MApi_HDMITx_DisableTMDSCtrl_U2(void *pInstance, MS_BOOL bFlag);
void MApi_HDMITx_DisableTMDSCtrl(MS_BOOL bFlag);
inline void MApi_HDMITx_DisableAvMuteCtrl_U2(void *pInstance, MS_BOOL bFlag);
void MApi_HDMITx_DisableAvMuteCtrl(MS_BOOL bFlag);
void MApi_HDMITx_SetRBChannelSwap_U2(void *pInstance, MS_BOOL state);
void MApi_HDMITx_SetRBChannelSwap(MS_BOOL state);
void MApi_HDMITx_Exhibit_U2(void *pInstance);
void MApi_HDMITx_Exhibit(void);
inline MS_BOOL MApi_HDMITx_GetRxStatus_U2(void);
MS_BOOL MApi_HDMITx_GetRxStatus(void);
MS_BOOL MApi_HDMITx_GetRxDCInfoFromEDID_U2(void *pInstance, HDMITX_VIDEO_COLORDEPTH_VAL *val);
MS_BOOL MApi_HDMITx_GetRxDCInfoFromEDID(HDMITX_VIDEO_COLORDEPTH_VAL *val);
MS_BOOL MApi_HDMITx_GetRxVideoFormatFromEDID_U2(void *pInstance, MS_U8 *pu8Buffer, MS_U8 u8BufSize);
MS_BOOL MApi_HDMITx_GetRxVideoFormatFromEDID(MS_U8 *pu8Buffer, MS_U8 u8BufSize);
MS_BOOL MApi_HDMITx_GetVICListFromEDID_U2(void *pInstance, MS_U8 *pu8Buffer, MS_U8 u8BufSize);
MS_BOOL MApi_HDMITx_GetVICListFromEDID(MS_U8 *pu8Buffer, MS_U8 u8BufSize);
MS_BOOL MApi_HDMITx_GetDataBlockLengthFromEDID_U2(void *pInstance, MS_U8 *pu8Length, MS_U8 u8TagCode);
MS_BOOL MApi_HDMITx_GetDataBlockLengthFromEDID(MS_U8 *pu8Length, MS_U8 u8TagCode);
MS_BOOL MApi_HDMITx_GetRxAudioFormatFromEDID_U2(void *pInstance, MS_U8 *pu8Buffer, MS_U8 u8BufSize);
MS_BOOL MApi_HDMITx_GetRxAudioFormatFromEDID(MS_U8 *pu8Buffer, MS_U8 u8BufSize);
inline MS_BOOL MApi_HDMITx_EDID_HDMISupport_U2(void *pInstance, MS_BOOL *HDMI_Support);
MS_BOOL MApi_HDMITx_EDID_HDMISupport(MS_BOOL *HDMI_Support);
MS_BOOL MApi_HDMITx_GetRxIDManufacturerName_U2(void *pInstance, MS_U8 *pu8Buffer);
MS_BOOL MApi_HDMITx_GetRxIDManufacturerName(MS_U8 *pu8Buffer);
MS_BOOL MApi_HDMITx_GetEDIDData_U2(void *pInstance, MS_U8 *pu8Buffer, MS_BOOL BlockIdx);
inline MS_BOOL MApi_HDMITx_GetEDIDData(MS_U8 *pu8Buffer, MS_BOOL BlockIdx);
MS_BOOL MApi_HDMITx_GetRx3DStructureFromEDID_U2(void *pInstance, HDMITX_VIDEO_TIMING timing, HDMITX_EDID_3D_STRUCTURE_ALL *p3DStructure);
MS_BOOL MApi_HDMITx_GetRx3DStructureFromEDID(HDMITX_VIDEO_TIMING timing, HDMITX_EDID_3D_STRUCTURE_ALL *p3DStructure);
MS_BOOL MApi_HDMITx_GetColorFormatFromEDID_U2(void *pInstance, HDMITX_VIDEO_TIMING timing, HDMITX_EDID_COLOR_FORMAT *pColorFmt);
MS_BOOL MApi_HDMITx_GetColorFormatFromEDID(HDMITX_VIDEO_TIMING timing, HDMITX_EDID_COLOR_FORMAT *pColorFmt);
inline void MApi_HDMITx_PKT_User_Define_Clear_U2(void *pInstance);
void MApi_HDMITx_PKT_User_Define_Clear(void);
void MApi_HDMITx_PKT_User_Define_U2(void *pInstance, HDMITX_PACKET_TYPE packet_type, MS_BOOL def_flag, HDMITX_PACKET_PROCESS def_process, MS_U8 def_fcnt);
void MApi_HDMITx_PKT_User_Define(HDMITX_PACKET_TYPE packet_type, MS_BOOL def_flag, HDMITX_PACKET_PROCESS def_process, MS_U8 def_fcnt);
MS_BOOL MApi_HDMITx_PKT_Content_Define_U2(void *pInstance, HDMITX_PACKET_TYPE packet_type, MS_U8 *data, MS_U8 length);
MS_BOOL MApi_HDMITx_PKT_Content_Define(HDMITX_PACKET_TYPE packet_type, MS_U8 *data, MS_U8 length);
void MApi_HDMITx_SetVideoOnOff_U2(void *pInstance, MS_BOOL state);
void MApi_HDMITx_SetVideoOnOff(MS_BOOL state);
void MApi_HDMITx_SetColorFormat_U2(void *pInstance, HDMITX_VIDEO_COLOR_FORMAT in_color, HDMITX_VIDEO_COLOR_FORMAT out_color);
void MApi_HDMITx_SetColorFormat(HDMITX_VIDEO_COLOR_FORMAT in_color, HDMITX_VIDEO_COLOR_FORMAT out_color);
void MApi_HDMITx_Set_VS_InfoFrame_U2(void *pInstance, HDMITX_VIDEO_VS_FORMAT vs_format, HDMITX_VIDEO_3D_STRUCTURE vs_3d, HDMITX_VIDEO_4k2k_VIC vs_vic);
void MApi_HDMITx_Set_VS_InfoFrame(HDMITX_VIDEO_VS_FORMAT vs_format, HDMITX_VIDEO_3D_STRUCTURE vs_3d, HDMITX_VIDEO_4k2k_VIC vs_vic);
void MApi_HDMITx_SetVideoOutputTiming_U2(void *pInstance, HDMITX_VIDEO_TIMING mode);
void MApi_HDMITx_SetVideoOutputTiming(HDMITX_VIDEO_TIMING mode);
void MApi_HDMITx_SetVideoOutputAsepctRatio_U2(void *pInstance, HDMITX_VIDEO_ASPECT_RATIO out_ar);
void MApi_HDMITx_SetVideoOutputAsepctRatio(HDMITX_VIDEO_ASPECT_RATIO out_ar);
void MApi_HDMITx_SetVideoOutputOverscan_AFD_U2(void *pInstance, MS_BOOL bflag, HDMITX_VIDEO_SCAN_INFO out_scaninfo, MS_U8 out_afd);
void MApi_HDMITx_SetVideoOutputOverscan_AFD(MS_BOOL bflag, HDMITX_VIDEO_SCAN_INFO out_scaninfo, MS_U8 out_afd);
void MApi_HDMITx_SetAudioOnOff_U2(void *pInstance, MS_BOOL state);
void MApi_HDMITx_SetAudioOnOff(MS_BOOL state);
void MApi_HDMITx_SetAudioFrequency_U2(void *pInstance, HDMITX_AUDIO_FREQUENCY freq);
void MApi_HDMITx_SetAudioFrequency(HDMITX_AUDIO_FREQUENCY freq);
void MApi_HDMITx_SetVideoOutputOverscan_AFD_II_U02(void *pInstance, MS_BOOL bflag, HDMITX_VIDEO_SCAN_INFO out_scaninfo, MS_U8 out_afd, MS_U8 A0);
void MApi_HDMITx_SetVideoOutputOverscan_AFD_II(MS_BOOL bflag, HDMITX_VIDEO_SCAN_INFO out_scaninfo, MS_U8 out_afd, MS_U8 A0);
void MApi_HDMITx_SetAudioConfiguration_U2(void *pInstance, HDMITX_AUDIO_FREQUENCY freq, HDMITX_AUDIO_CHANNEL_COUNT ch, HDMITX_AUDIO_CODING_TYPE type);
void MApi_HDMITx_SetAudioConfiguration(HDMITX_AUDIO_FREQUENCY freq, HDMITX_AUDIO_CHANNEL_COUNT ch, HDMITX_AUDIO_CODING_TYPE type);
void MApi_HDMITx_SetAudioSourceFormat_U2(void *pInstance, HDMITX_AUDIO_SOURCE_FORMAT fmt);
void MApi_HDMITx_SetAudioSourceFormat(HDMITX_AUDIO_SOURCE_FORMAT fmt);
MS_BOOL MApi_HDMITx_SetAVIInfoExtColorimetry_U2(void *pInstance, HDMITX_AVI_EXTENDED_COLORIMETRY enExtColorimetry, HDMITX_AVI_YCC_QUANT_RANGE enYccQuantRange);
MS_BOOL MApi_HDMITx_SetAVIInfoExtColorimetry(HDMITX_AVI_EXTENDED_COLORIMETRY enExtColorimetry, HDMITX_AVI_YCC_QUANT_RANGE enYccQuantRange);
MS_U32 MApi_HDMITx_GetAudioCTS_U2(void *pInstance);
MS_U32 MApi_HDMITx_GetAudioCTS(void);
void MApi_HDMITx_MuteAudioFIFO_U2(void *pInstance, MS_BOOL bflag);
void MApi_HDMITx_MuteAudioFIFO(MS_BOOL bflag);
void MApi_HDMITx_GetHdcpKey_U2(void *pInstance, MS_BOOL useinternalkey, MS_U8 *data);
void MApi_HDMITx_GetHdcpKey(MS_BOOL useinternalkey, MS_U8 *data);
MS_BOOL MApi_HDMITx_GetBksv_U2(void *pInstance, MS_U8 *pdata);
MS_BOOL MApi_HDMITx_GetBksv(MS_U8 *pdata);
MS_BOOL MApi_HDMITx_GetAksv_U2(void *pInstance, MS_U8 *pdata);
MS_BOOL MApi_HDMITx_GetAksv(MS_U8 *pdata);
void MApi_HDMITx_SetHDCPOnOff_U2(void *pInstance, MS_BOOL state);
void MApi_HDMITx_SetHDCPOnOff(MS_BOOL state);
void MApi_HDMITx_SetAVMUTE_U2(void *pInstance, MS_BOOL bflag);
void MApi_HDMITx_SetAVMUTE(MS_BOOL bflag);
MS_BOOL MApi_HDMITx_GetAVMUTEStatus_U2(void *pInstance);
MS_BOOL MApi_HDMITx_GetAVMUTEStatus(void);
HDMITX_FSM_STATUS MApi_HDMITx_GetFsmStatus_U2(void *pInstance);
HDMITX_FSM_STATUS MApi_HDMITx_GetFsmStatus(void);
void MApi_HDMITx_HDCP_RevocationKey_List_U2(void *pInstance, MS_U8 *data, MS_U16 size);
void MApi_HDMITx_HDCP_RevocationKey_List(MS_U8 *data, MS_U16 size);
inline HDMITX_REVOCATION_STATE MApi_HDMITx_HDCP_RevocationKey_Check_U2(void *pInstance);
HDMITX_REVOCATION_STATE MApi_HDMITx_HDCP_RevocationKey_Check(void);
inline MS_BOOL MApi_HDMITx_HDCP_IsSRMSignatureValid_U2(void *pInstance, MS_U8 *data, MS_U32 size);
MS_BOOL MApi_HDMITx_HDCP_IsSRMSignatureValid(MS_U8 *data, MS_U32 size);
HDMITX_HDCP_STATUS MApi_HDMITx_GetHDCPStatus_U2(void *pInstance);
HDMITX_HDCP_STATUS MApi_HDMITx_GetHDCPStatus(void);
void MApi_HDMITx_HDCP_StartAuth_U2(void *pInstance, MS_BOOL bFlag);
void MApi_HDMITx_HDCP_StartAuth(MS_BOOL bFlag);
HDMITX_INT_HDCP_STATUS MApi_HDMITx_GetINTHDCPStatus_U2(void *pInstance);
HDMITX_INT_HDCP_STATUS MApi_HDMITx_GetINTHDCPStatus(void);
HDMITX_INT_HDCP_STATUS MApi_HDMITx_GetHDCP_PreStatus_U2(void *pInstance);
HDMITX_INT_HDCP_STATUS MApi_HDMITx_GetHDCP_PreStatus(void);
void MApi_HDMITx_UnHDCPRxControl_U2(void *pInstance, HDMITX_UNHDCPRX_CONTROL state);
void MApi_HDMITx_UnHDCPRxControl(HDMITX_UNHDCPRX_CONTROL state);
void MApi_HDMITx_HDCPRxFailControl_U2(void *pInstance, HDMITX_HDCPRXFail_CONTROL state);
void MApi_HDMITx_HDCPRxFailControl(HDMITX_HDCPRXFail_CONTROL state);
inline MS_BOOL MApi_HDMITx_GetInfo_U2(void *pInstance, HDMI_TX_INFO *pInfo);
MS_BOOL MApi_HDMITx_GetInfo(HDMI_TX_INFO *pInfo);
MS_BOOL MApi_HDMITx_GetStatus_U2(void *pInstance, HDMI_TX_Status *pStatus);
MS_BOOL MApi_HDMITx_GetStatus(HDMI_TX_Status *pStatus);
MS_BOOL MApi_HDMITx_SetDbgLevel_U2(MS_U16 u16DbgSwitch);
MS_BOOL MApi_HDMITx_SetDbgLevel(MS_U16 u16DbgSwitch);
inline void MApi_HDMITx_SetHPDGpioPin_U2(void *pInstance, MS_U8 u8pin);
void MApi_HDMITx_SetHPDGpioPin(MS_U8 u8pin);
void MApi_HDMITx_AnalogTuning_U2(void *pInstance, HDMITX_ANALOG_TUNING *pInfo);
void MApi_HDMITx_AnalogTuning(HDMITX_ANALOG_TUNING *pInfo);
void MApi_HDMITx_AnalogDrvCur_U2(void *pInstance, HDMITX_ANALOG_DRV_CUR_CONFIG *pDrvCurCfg);
void MApi_HDMITX_SetAnalogDrvCur(HDMITX_ANALOG_DRV_CUR_CONFIG *pDrcCurCfg);
void MApi_HDMITx_ForceHDMIOutputMode_U2(void *pInstance, MS_BOOL bflag, HDMITX_OUTPUT_MODE output_mode);
void MApi_HDMITx_ForceHDMIOutputMode(MS_BOOL bflag, HDMITX_OUTPUT_MODE output_mode);
inline MS_BOOL MApi_HDMITx_ForceHDMIOutputColorFormat_U2(void *pInstance, MS_BOOL bflag, HDMITX_VIDEO_COLOR_FORMAT output_color);
MS_BOOL MApi_HDMITx_ForceHDMIOutputColorFormat(MS_BOOL bflag, HDMITX_VIDEO_COLOR_FORMAT output_color);
inline void MApi_HDMITx_DisableRegWrite_U2(void *pInstance, MS_BOOL bFlag);
void MApi_HDMITx_DisableRegWrite(MS_BOOL bFlag);
void MApi_HDMITx_GetEDIDPhyAdr_U2(void *pInstance, MS_U8 *pdata);
void MApi_HDMITx_GetEDIDPhyAdr(MS_U8 *pdata);
void MApi_HDMITx_SetCECOnOff_U2(void *pInstance, MS_BOOL bflag);
void MApi_HDMITx_SetCECOnOff(MS_BOOL bflag);
inline MS_BOOL MApi_HDMITx_GetCECStatus_U2(void *pInstance);
MS_BOOL MApi_HDMITx_GetCECStatus(void);
MS_BOOL MApi_HDMITx_EdidChecking_U2(void *pInstance);
MS_BOOL MApi_HDMITx_EdidChecking(void);
inline MS_BOOL MApi_HDMITx_RxBypass_Mode_U2(void *pInstance, HDMITX_INPUT_FREQ freq, MS_BOOL bflag);
MS_BOOL MApi_HDMITx_RxBypass_Mode(HDMITX_INPUT_FREQ freq, MS_BOOL bflag);
inline MS_BOOL MApi_HDMITx_Disable_RxBypass_U2(void *pInstance);
MS_BOOL MApi_HDMITx_Disable_RxBypass(void);
inline MS_BOOL MApi_HDMITx_SetAksv2R0Interval_U2(void *pInstance, MS_U32 u32Interval);
MS_BOOL MApi_HDMITx_SetAksv2R0Interval(MS_U32 u32Interval);
MS_BOOL MApi_HDMITx_IsHDCPRxValid_U2(void *pInstance);
MS_BOOL MApi_HDMITx_IsHDCPRxValid(void);
inline MS_BOOL MApi_HDMITx_GetChipCaps_U2(void *pInstance, EN_HDMITX_CAPS eCapType, MS_U32 *pRet, MS_U32 ret_size);
MS_BOOL MApi_HDMITx_GetChipCaps(EN_HDMITX_CAPS eCapType, MS_U32 *pRet, MS_U32 ret_size);
MS_U32 MApi_HDMITx_SetPowerState_U2(void *pInstance, HDMITX_POWER_MODE u16PowerState);
MS_U32 MApi_HDMITx_SetPowerState(HDMITX_POWER_MODE u16PowerState);
MS_BOOL MApi_HDMITx_GetEdidDataBlocks_U2(void *pInstance, HDMITX_CEA_DB_TAG_CODE enTagCode, HDMITX_CEA_EXT_TAG_CODE enExtTagCode, MS_U8 *pu8Data, MS_U32 u32DataLen, MS_U32 *pu32RealLen);
MS_BOOL MApi_HDMITx_GetEdidDataBlocks(HDMITX_CEA_DB_TAG_CODE enTagCode, HDMITX_CEA_EXT_TAG_CODE enExtTagCode, MS_U8 *pu8Data, MS_U32 u32DataLen, MS_U32 *pu32RealLen);
inline MS_BOOL MApi_HDMITx_GetKSVList_U2(void *pInstance, MS_U8 *pu8Bstatus, MS_U8 *pu8KSVList, MS_U16 u16BufLen, MS_U16 *pu16KSVLength);
MS_BOOL MApi_HDMITx_GetKSVList(MS_U8 *pu8Bstatus, MS_U8 *pu8KSVList, MS_U16 u16BufLen, MS_U16 *pu16KSVLength);
MS_BOOL MApi_HDMITx_HDCP2AccessX74_U2(void *pInstance, MS_U8 u8PortIdx, MS_U8 u8OffsetAddr, MS_U8 u8OpCode, MS_U8 *pu8RdBuf, MS_U16 u16RdLen, MS_U8 *pu8WRBuff, MS_U16 u16WrLen);
MS_BOOL MApi_HDMITx_HDCP2AccessX74(MS_U8 u8PortIdx, MS_U8 u8OffsetAddr, MS_U8 u8OpCode, MS_U8 *pu8RdBuf, MS_U16 u16RdLen, MS_U8 *pu8WRBuff, MS_U16 u16WrLen);
void MApi_HDMITx_HDCP2TxInit_U2(void *pInstance, MS_U8 u8PortIdx, MS_BOOL bEnable);
void MApi_HDMITx_HDCP2TxInit(MS_U8 u8PortIdx, MS_BOOL bEnable);
void MApi_HDMITx_HDCP2TxEnableEncrypt_U2(void *pInstance, MS_U8 u8PortIdx, MS_BOOL bEnable);
void MApi_HDMITx_HDCP2TxEnableEncrypt(MS_U8 u8PortIdx, MS_BOOL bEnable);
void MApi_HDMITx_HDCP2TxFillCipherKey_U2(void *pInstance, MS_U8 u8PortIdx, MS_U8 *pu8Riv, MS_U8 *pu8KsXORLC128);
void MApi_HDMITx_HDCP2TxFillCipherKey(MS_U8 u8PortIdx, MS_U8 *pu8Riv, MS_U8 *pu8KsXORLC128);
MS_BOOL MApi_HDMITx_GeneralCtrl_U2(void *pInstance, MS_U32 u32Cmd, MS_U8 *pu8Buf, MS_U32 u32BufSize);
inline MS_BOOL MApi_HDMITx_ColorandRange_Transform_U2(void *pInstance, HDMITX_VIDEO_COLOR_FORMAT incolor, HDMITX_VIDEO_COLOR_FORMAT outcolor, HDMITX_QUANT_RANGE inange, HDMITX_QUANT_RANGE outrange);
MS_BOOL MApi_HDMITx_ColorandRange_Transform(HDMITX_VIDEO_COLOR_FORMAT incolor, HDMITX_VIDEO_COLOR_FORMAT outcolor, HDMITX_QUANT_RANGE inange, HDMITX_QUANT_RANGE outrange);
inline MS_BOOL MApi_HDMITx_SSC_Enable_U2(void *pInstance, MS_U8 ubSSCEn);
MS_BOOL MApi_HDMITx_SSC_Enable(MS_U8 ubSSCEn);
inline MS_U8 MApi_HDMITx_SetAVIInfoColorimetry_U2(void *pInstance, HDMITX_AVI_COLORIMETRY enColorimetry);
MS_U8 MApi_HDMITx_SetAVIInfoColorimetry(HDMITX_AVI_COLORIMETRY enColorimetry);
inline MS_U32 MApi_HDMITx_GetFullRxStatus_U2(void *pInstance);
HDMITX_RX_STATUS MApi_HDMITx_GetFullRxStatus(void);
inline HDMITX_TIMING_ERROR MApi_HDMITx_CheckLegalTiming_U2(void *pInstance, HDMITX_OUTPUT_MODE eOutputMode, HDMITX_VIDEO_TIMING idx, HDMITX_VIDEO_COLOR_FORMAT incolor_fmt, HDMITX_VIDEO_COLOR_FORMAT outcolor_fmt, HDMITX_VIDEO_COLORDEPTH_VAL color_depth);
HDMITX_TIMING_ERROR MApi_HDMITx_CheckLegalTiming(HDMITX_OUTPUT_MODE eOutputMode, HDMITX_VIDEO_TIMING idx, HDMITX_VIDEO_COLOR_FORMAT incolor_fmt, HDMITX_VIDEO_COLOR_FORMAT outcolor_fmt, HDMITX_VIDEO_COLORDEPTH_VAL color_depth);
inline MS_BOOL MApi_HDMITx_Hdcp1xCompareRi_U2(void *pInstance);
inline MS_BOOL MApi_HDMITx_Hdcp1xCompareRi(void);
MS_U32 MApi_HDMITx_GetPanelSize_FromEDID(HDMITX_GET_PANELSIZE_FROM_EDID *pstPanelSize);
inline MS_U32 MApi_HDMITx_GetTMDSStatus_U2(void *pInstance);
MS_U32 MApi_HDMITx_GetTMDSStatus(HDMITX_GET_TMDS_STATUS *pstTMDSStatus);
inline HDMITX_VIDEO_COLOR_FORMAT Mpi_HDMITx_GetAVIInfo_ColorFmt_U2(void *pInstance);
MS_U32 Mpi_HDMITx_GetAVIInfo_ColorFmt(HDMITX_GET_COLOR_FMT *pstColorFmt);
inline HDMITX_VIDEO_COLORDEPTH_VAL MApi_HDMITx_GetGC_ColorDepth_U2(void *pInstance);
MS_U32 MApi_HDMITx_GetGC_ColorDepth(HDMITX_GET_COLOR_DEPTH *pstColorDepth);
inline HDMITX_EDID_QUANT_RANGE MApi_HDMITx_CheckEDIDQuantizationRange_U2(void *pInstance, HDMITX_VIDEO_TIMING idx, HDMITX_VIDEO_COLOR_FORMAT outcolor_fmt);
HDMITX_EDID_QUANT_RANGE MApi_HDMITx_CheckEDIDQuantizationRange(HDMITX_VIDEO_TIMING idx, HDMITX_VIDEO_COLOR_FORMAT outcolor_fmt);
MS_BOOL MApi_HDMITx_GeneralCtrl(MS_U32 u32Cmd, void *pu8Buf, MS_U32 u32BufSize);

static MS_S32                   _s32HDMITX_Mutex = -1;
static DrvHdmitxOsMutexConfig_t _tHDMITX_Mutex;

HDMITX_INSTANCE_PRIVATE gstHdmitxInstPrivate;
HDMITX_RESOURCE_PRIVATE gstHdmitxResourcePirvate;

MS_BOOL gbHDMITxInit = FALSE;

inline MS_BOOL _HDMITXOpen(void **ppInstance)
{
    MS_BOOL bRet = TRUE;

    if(gbHDMITxInit == FALSE)
    {
        gstHdmitxInstPrivate.u32DeviceID = 0;
        gstHdmitxInstPrivate.bUsed = 0;
        memset(&gstHdmitxResourcePirvate, 0, sizeof(HDMITX_RESOURCE_PRIVATE));
        gstHdmitxInstPrivate.psResPri = &gstHdmitxResourcePirvate;
        gbHDMITxInit = TRUE;

        if(DrvHdmitxOsInit() == FALSE)
        {
            return FALSE;
        }
    }

    if(gstHdmitxInstPrivate.bUsed == 0)
    {
        *ppInstance = (void *)&gstHdmitxInstPrivate;
        gstHdmitxInstPrivate.bUsed = 1;
        bRet =  TRUE;
    }
    else
    {
        *ppInstance = (void *)&gstHdmitxInstPrivate;
        bRet =  TRUE;
        CamOsPrintf("%s %d, HDMITx Alrad Open\n", __FUNCTION__, 113);
    }
    return bRet;
}

MS_BOOL _HDMITXClose(void *pInstance)
{
    HDMITX_INSTANCE_PRIVATE *pPriv = (HDMITX_INSTANCE_PRIVATE *)(pInstance);
    MS_BOOL bRet = TRUE;

    if(pPriv)
    {
        pPriv->bUsed = 0;
        bRet= TRUE;
    }
    else
    {
        bRet= FALSE;
    }
    return bRet;
}

inline MS_BOOL MApi_HDMITx_Init_U2(void *pInstance)
{
    MS_BOOL bReturn = 1;
    _HDMITX_DECLARE_VARIABE();

    if (_s32HDMITX_Mutex == -1)
    {
        if(DrvHdmitxOsCreateMutex(&_tHDMITX_Mutex))
        {
            _s32HDMITX_Mutex = _tHDMITX_Mutex.s32Id;
        }

        if (_s32HDMITX_Mutex == -1)
        {
            CamOsPrintf("[HDMITX][%06d] create mutex fail\n", 156);
            return FALSE;
        }
    }

    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    _HDMITX_GET_VARIABLE_WITHOUT_DECLARE();
    HDMITX_ENTRY();

    bReturn = MDrv_HDMITxHDCPTx_Init(pInstance);
    psHDMITXResPri->bInit = bReturn;

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return bReturn;
}

MS_BOOL MApi_HDMITx_Init(void)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_Init_U2(pu32HDMITXInst);
}

MS_BOOL MApi_HDMITx_Exit_U2(void *pInstance)
{
    _HDMITX_DECLARE_VARIABE();

    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    _HDMITX_GET_VARIABLE_WITHOUT_DECLARE();
    HDMITX_ENTRY();

    MDrv_HDMITx_Power_OnOff(FALSE);
    psHDMITXResPri->bInit = FALSE;

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);
    DrvHdmitxOsDestroyMutex(&_tHDMITX_Mutex);
    _s32HDMITX_Mutex = -1;

    return TRUE;
}

MS_BOOL MApi_HDMITx_Exit(void)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_Exit_U2(pu32HDMITXInst);
}

void MApi_HDMITx_TurnOnOff_U2(void *pInstance, MS_BOOL state)
{

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    HDMITX_ENTRY();

    MDrv_HDMITx_TurnOnOff(pInstance, state);

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_TurnOnOff(MS_BOOL state)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }
    MApi_HDMITx_TurnOnOff_U2(pu32HDMITXInst, state);
}

void MApi_HDMITx_EnablePacketGen_U2(void *pInstance, MS_BOOL bflag)
{
    HDMITX_ENTRY();

    MDrv_HDMITx_EnablePacketGen(bflag);

    HDMITX_RETURN();
}

void MApi_HDMITx_EnablePacketGen(MS_BOOL bflag)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_EnablePacketGen_U2(pu32HDMITXInst, bflag);
}

void MApi_HDMITx_SetHDMITxMode_U2(void *pInstance, HDMITX_OUTPUT_MODE mode)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    HDMITX_ENTRY();

    switch (mode)
    {
        case HDMITX_DVI:
            MDrv_HDMITx_SetHDMITxMode(pInstance, E_HDMITX_DVI);
        break;

        case HDMITX_DVI_HDCP:
            MDrv_HDMITx_SetHDMITxMode(pInstance, E_HDMITX_DVI_HDCP);
        break;

        case HDMITX_HDMI:
            MDrv_HDMITx_SetHDMITxMode(pInstance, E_HDMITX_HDMI);
        break;

        case HDMITX_HDMI_HDCP:
            MDrv_HDMITx_SetHDMITxMode(pInstance, E_HDMITX_HDMI_HDCP);
        break;

        default:
            CamOsPrintf("[HDMITx]: Error output mode: %d\n", mode);
        return;
    }

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_SetHDMITxMode(HDMITX_OUTPUT_MODE mode)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_SetHDMITxMode_U2(pu32HDMITXInst, mode);
}

void MApi_HDMITx_SetHDMITxMode_CD_U2(void *pInstance, HDMITX_OUTPUT_MODE mode, HDMITX_VIDEO_COLORDEPTH_VAL val)
{
    MsHDMITX_OUTPUT_MODE enHDMIMode = E_HDMITX_HDMI;
    MsHDMITX_VIDEO_COLORDEPTH_VAL enDeepColorMode = E_HDMITX_VIDEO_CD_NoID;
    MS_BOOL bInvalidArg = FALSE;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    HDMITX_ENTRY();

    switch (mode)
    {
        case HDMITX_DVI:
            enHDMIMode = E_HDMITX_DVI;
        break;

        case HDMITX_DVI_HDCP:
            enHDMIMode = E_HDMITX_DVI_HDCP;
        break;

        case HDMITX_HDMI:
            enHDMIMode = E_HDMITX_HDMI;
        break;

        case HDMITX_HDMI_HDCP:
            enHDMIMode = E_HDMITX_HDMI_HDCP;
        break;

        default:
            CamOsPrintf("[HDMITx]: Error output mode: %d\n", mode);
            bInvalidArg = TRUE;
        break;
    }

    switch (val)
    {
        case HDMITX_VIDEO_CD_NoID:
            enDeepColorMode = E_HDMITX_VIDEO_CD_NoID;
        break;

        case HDMITX_VIDEO_CD_24Bits:
            enDeepColorMode = E_HDMITX_VIDEO_CD_24Bits;
        break;

        case HDMITX_VIDEO_CD_30Bits:
            enDeepColorMode = E_HDMITX_VIDEO_CD_30Bits;
        break;

        case HDMITX_VIDEO_CD_36Bits:
            enDeepColorMode = E_HDMITX_VIDEO_CD_36Bits;
        break;

        case HDMITX_VIDEO_CD_48Bits:
            enDeepColorMode = E_HDMITX_VIDEO_CD_48Bits;
        break;

        default:
            CamOsPrintf("[HDMITx]: Error deep color argument: %d\n", val);
            bInvalidArg = TRUE;
        break;
    }

    if (bInvalidArg == FALSE)
    {
        MDrv_HDMITx_SetDeepColorMode(pInstance, enDeepColorMode);
        MDrv_HDMITx_SetHDMITxMode(pInstance, enHDMIMode);
    }

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);

}

void MApi_HDMITx_SetHDMITxMode_CD(HDMITX_OUTPUT_MODE mode, HDMITX_VIDEO_COLORDEPTH_VAL val)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_SetHDMITxMode_CD_U2(pu32HDMITXInst, mode, val);
}

void MApi_HDMITx_SetTMDSOnOff_U2(void *pInstance, MS_BOOL state)
{

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    HDMITX_ENTRY();

    MDrv_HDMITx_SetTMDSOnOff(pInstance, state);

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_SetTMDSOnOff(MS_BOOL state)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_SetTMDSOnOff_U2(pu32HDMITXInst, state);
}

inline void MApi_HDMITx_DisableTMDSCtrl_U2(void *pInstance, MS_BOOL bFlag)
{
    MDrv_HDMITx_DisableTMDSCtrl(bFlag);
}

void MApi_HDMITx_DisableTMDSCtrl(MS_BOOL bFlag)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_DisableTMDSCtrl_U2(pu32HDMITXInst, bFlag);
}

inline void MApi_HDMITx_DisableAvMuteCtrl_U2(void *pInstance, MS_BOOL bFlag)
{
    MDrv_HDMITx_DisableAvMuteCtrl(bFlag);
}

void MApi_HDMITx_DisableAvMuteCtrl(MS_BOOL bFlag)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_DisableAvMuteCtrl_U2(pu32HDMITXInst, bFlag);
}

void MApi_HDMITx_SetRBChannelSwap_U2(void *pInstance, MS_BOOL state)
{

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    MDrv_HDMITx_SetRBChannelSwap(pInstance, state);

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_SetRBChannelSwap(MS_BOOL state)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_SetRBChannelSwap_U2(pu32HDMITXInst, state);
}

void MApi_HDMITx_Exhibit_U2(void *pInstance)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    HDMITX_ENTRY();

    MDrv_HDMITx_Exhibit(pInstance);

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_Exhibit(void)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_Exhibit_U2(pu32HDMITXInst);
}

inline MS_BOOL MApi_HDMITx_GetRxStatus_U2(void)
{
    MS_BOOL bRet = FALSE;

    bRet = MDrv_HDMITx_GetRxStatus();

    return bRet;
}

MS_BOOL MApi_HDMITx_GetRxStatus(void)
{
    return MApi_HDMITx_GetRxStatus_U2();
}

MS_BOOL MApi_HDMITx_GetRxDCInfoFromEDID_U2(void *pInstance, HDMITX_VIDEO_COLORDEPTH_VAL *val)
{
    MS_BOOL bRet = FALSE;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    if (MDrv_HDMITx_GetEdidRdyFlag(pInstance) == TRUE)
    {
        *val = (HDMITX_VIDEO_COLORDEPTH_VAL)MDrv_HDMITx_GetRxDCInfoFromEDID(pInstance);
        bRet = TRUE;
    }
    else
    {
        *val = (HDMITX_VIDEO_COLORDEPTH_VAL)HDMITX_VIDEO_CD_NoID;
        bRet = FALSE;
    }

    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return bRet;

}

MS_BOOL MApi_HDMITx_GetRxDCInfoFromEDID(HDMITX_VIDEO_COLORDEPTH_VAL *val)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetRxDCInfoFromEDID_U2(pu32HDMITXInst, val);
}

MS_BOOL MApi_HDMITx_GetRxVideoFormatFromEDID_U2(void *pInstance, MS_U8 *pu8Buffer, MS_U8 u8BufSize)
{
    MS_BOOL bRet = FALSE;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    if (MDrv_HDMITx_GetEdidRdyFlag(pInstance) == TRUE)
    {
        MDrv_HDMITx_GetRxVideoFormatFromEDID(pInstance, pu8Buffer, u8BufSize);
        bRet = TRUE;
    }
    else
    {
        memset(pu8Buffer, 0x00, u8BufSize);
        bRet = FALSE;
    }

    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return bRet;
}

MS_BOOL MApi_HDMITx_GetRxVideoFormatFromEDID(MS_U8 *pu8Buffer, MS_U8 u8BufSize)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetRxVideoFormatFromEDID_U2(pu32HDMITXInst, pu8Buffer, u8BufSize);
}

MS_BOOL MApi_HDMITx_GetVICListFromEDID_U2(void *pInstance, MS_U8 *pu8Buffer, MS_U8 u8BufSize)
{
    MS_BOOL bRet = FALSE;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    if (MDrv_HDMITx_GetEdidRdyFlag(pInstance) == TRUE)
    {
        MDrv_HDMITx_GetVICListFromEDID(pInstance, pu8Buffer, u8BufSize);
        bRet = TRUE;
    }
    else
    {
        memset(pu8Buffer, 0x00, u8BufSize);
        bRet = FALSE;
    }
    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return bRet;
}

MS_BOOL MApi_HDMITx_GetVICListFromEDID(MS_U8 *pu8Buffer, MS_U8 u8BufSize)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetVICListFromEDID_U2(pu32HDMITXInst, pu8Buffer, u8BufSize);
}

MS_BOOL MApi_HDMITx_GetDataBlockLengthFromEDID_U2(void *pInstance, MS_U8 *pu8Length, MS_U8 u8TagCode)
{
    MS_BOOL bRet = FALSE;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    if (MDrv_HDMITx_GetEdidRdyFlag(pInstance) == TRUE)
    {
        MDrv_HDMITx_GetDataBlockLengthFromEDID(pInstance, pu8Length, u8TagCode);
        bRet = TRUE;
    }
    else
    {
        *pu8Length = 0x00;
        bRet = FALSE;
    }
    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return bRet;
}

MS_BOOL MApi_HDMITx_GetDataBlockLengthFromEDID(MS_U8 *pu8Length, MS_U8 u8TagCode)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetDataBlockLengthFromEDID_U2(pu32HDMITXInst, pu8Length, u8TagCode);
}

MS_BOOL MApi_HDMITx_GetRxAudioFormatFromEDID_U2(void *pInstance, MS_U8 *pu8Buffer, MS_U8 u8BufSize)
{
    MS_BOOL bRet = FALSE;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    if (MDrv_HDMITx_GetEdidRdyFlag(pInstance) == TRUE)
    {
        MDrv_HDMITx_GetRxAudioFormatFromEDID(pInstance, pu8Buffer, u8BufSize);
        bRet = TRUE;
    }
    else
    {
        memset(pu8Buffer, 0x00, u8BufSize);
        bRet = FALSE;
    }
    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return bRet;
}

MS_BOOL MApi_HDMITx_GetRxAudioFormatFromEDID(MS_U8 *pu8Buffer, MS_U8 u8BufSize)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetRxAudioFormatFromEDID_U2(pu32HDMITXInst, pu8Buffer, u8BufSize);
}

inline MS_BOOL MApi_HDMITx_EDID_HDMISupport_U2(void *pInstance, MS_BOOL *HDMI_Support)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    if (MDrv_HDMITx_GetEdidRdyFlag(pInstance) == TRUE)
    {
        *HDMI_Support = MDrv_HDMITx_EdidGetHDMISupportFlag(pInstance);
        _HDMITX_SEMAPHORE_RETURN(pInstance);
        return TRUE;
    }
    else
    {
        _HDMITX_SEMAPHORE_RETURN(pInstance);
        return FALSE;
    }
}

MS_BOOL MApi_HDMITx_EDID_HDMISupport(MS_BOOL *HDMI_Support)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_EDID_HDMISupport_U2(pu32HDMITXInst, HDMI_Support);
}

MS_BOOL MApi_HDMITx_GetRxIDManufacturerName_U2(void *pInstance, MS_U8 *pu8Buffer)
{
    MS_BOOL bRet = FALSE;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    if (MDrv_HDMITx_GetEdidRdyFlag(pInstance) == TRUE)
    {
        MDrv_HDMITx_GetRxIDManufacturerName(pInstance, pu8Buffer);
        bRet = TRUE;
    }
    else
    {
        memset(pu8Buffer, 0x00, 0x03);
        bRet = FALSE;
    }
    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return bRet;
}

MS_BOOL MApi_HDMITx_GetRxIDManufacturerName(MS_U8 *pu8Buffer)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetRxIDManufacturerName_U2(pu32HDMITXInst, pu8Buffer);
}

MS_BOOL MApi_HDMITx_GetEDIDData_U2(void *pInstance, MS_U8 *pu8Buffer, MS_BOOL BlockIdx)
{
    MS_BOOL bRet = FALSE;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    if (MDrv_HDMITx_GetEdidRdyFlag(pInstance) == TRUE)
    {
        MDrv_HDMITx_GetEDIDData(pInstance, pu8Buffer, BlockIdx);
        bRet = TRUE;
    }
    else
    {
        memset(pu8Buffer, 0x00, 128*sizeof(MS_U8));
        bRet = FALSE;
    }
    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return bRet;
}

inline MS_BOOL MApi_HDMITx_GetEDIDData(MS_U8 *pu8Buffer, MS_BOOL BlockIdx)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetEDIDData_U2(pu32HDMITXInst, pu8Buffer, BlockIdx);
}

MS_BOOL MApi_HDMITx_GetRx3DStructureFromEDID_U2(void *pInstance, HDMITX_VIDEO_TIMING timing, HDMITX_EDID_3D_STRUCTURE_ALL *p3DStructure)
{
    MS_BOOL bRet = FALSE;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    if (MDrv_HDMITx_GetEdidRdyFlag(pInstance) == TRUE)
    {
        MDrv_HDMITx_GetRx3DStructureFromEDID(pInstance, (MsHDMITX_VIDEO_TIMING)timing, (MsHDMITX_EDID_3D_STRUCTURE_ALL *)p3DStructure);
        bRet = TRUE;
    }
    else
    {
        *p3DStructure = 0x00;
        bRet = FALSE;
    }
    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return bRet;
}

MS_BOOL MApi_HDMITx_GetRx3DStructureFromEDID(HDMITX_VIDEO_TIMING timing, HDMITX_EDID_3D_STRUCTURE_ALL *p3DStructure)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetRx3DStructureFromEDID_U2(pu32HDMITXInst, timing, p3DStructure);
}

MS_BOOL MApi_HDMITx_GetColorFormatFromEDID_U2(void *pInstance, HDMITX_VIDEO_TIMING timing, HDMITX_EDID_COLOR_FORMAT *pColorFmt)
{
    MS_BOOL bRet = FALSE;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    if (MDrv_HDMITx_GetEdidRdyFlag(pInstance) == TRUE)
    {
        MDrv_HDMITx_GetColorFormatFromEDID(pInstance, (MsHDMITX_VIDEO_TIMING)timing, (MsHDMITX_EDID_COLOR_FORMAT *)pColorFmt);
        bRet = TRUE;
    }
    else
    {
        *pColorFmt = HDMITX_EDID_Color_RGB_444;
        bRet = FALSE;
    }
    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return bRet;

}

MS_BOOL MApi_HDMITx_GetColorFormatFromEDID(HDMITX_VIDEO_TIMING timing, HDMITX_EDID_COLOR_FORMAT *pColorFmt)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetColorFormatFromEDID_U2(pu32HDMITXInst, timing, pColorFmt);
}

inline void MApi_HDMITx_PKT_User_Define_Clear_U2(void *pInstance)
{
    MDrv_HDMITx_PKT_User_Define_Clear();
}

void MApi_HDMITx_PKT_User_Define_Clear(void)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_PKT_User_Define_Clear_U2(pu32HDMITXInst);
}

void MApi_HDMITx_PKT_User_Define_U2(void *pInstance, HDMITX_PACKET_TYPE packet_type, MS_BOOL def_flag, HDMITX_PACKET_PROCESS def_process, MS_U8 def_fcnt)
{
    HDMITX_ENTRY();
    MDrv_HDMITx_PKT_User_Define((MsHDMITX_PACKET_TYPE)packet_type, def_flag, (MsHDMITX_PACKET_PROCESS)def_process, def_fcnt);
    HDMITX_RETURN();
}

void MApi_HDMITx_PKT_User_Define(HDMITX_PACKET_TYPE packet_type, MS_BOOL def_flag, HDMITX_PACKET_PROCESS def_process, MS_U8 def_fcnt)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_PKT_User_Define_U2(pu32HDMITXInst, packet_type, def_flag, def_process, def_fcnt);
}

MS_BOOL MApi_HDMITx_PKT_Content_Define_U2(void *pInstance, HDMITX_PACKET_TYPE packet_type, MS_U8 *data, MS_U8 length)
{
    MS_BOOL bRet = FALSE;

    HDMITX_ENTRY();
    bRet = MDrv_HDMITx_PKT_Content_Define((MsHDMITX_PACKET_TYPE)packet_type, data, length);
    HDMITX_RETURN();

    return bRet;
}

MS_BOOL MApi_HDMITx_PKT_Content_Define(HDMITX_PACKET_TYPE packet_type, MS_U8 *data, MS_U8 length)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_PKT_Content_Define_U2(pu32HDMITXInst, packet_type, data, length);
}

void MApi_HDMITx_SetVideoOnOff_U2(void *pInstance, MS_BOOL state)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    HDMITX_ENTRY();

    MDrv_HDMITx_SetVideoOnOff(pInstance, state);

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_SetVideoOnOff(MS_BOOL state)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_SetVideoOnOff_U2(pu32HDMITXInst, state);
}

void MApi_HDMITx_SetColorFormat_U2(void *pInstance, HDMITX_VIDEO_COLOR_FORMAT in_color, HDMITX_VIDEO_COLOR_FORMAT out_color)
{
    MS_BOOL bInvalidArg = FALSE;
    MsHDMITX_VIDEO_COLOR_FORMAT enInputColor = E_HDMITX_VIDEO_COLOR_RGB444;
    MsHDMITX_VIDEO_COLOR_FORMAT enOutputColor = E_HDMITX_VIDEO_COLOR_RGB444;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    HDMITX_ENTRY();

    switch (in_color)
    {
        case HDMITX_VIDEO_COLOR_RGB444:
            enInputColor = E_HDMITX_VIDEO_COLOR_RGB444;
        break;

        case HDMITX_VIDEO_COLOR_YUV422:
            enInputColor = E_HDMITX_VIDEO_COLOR_YUV422;
        break;

        case HDMITX_VIDEO_COLOR_YUV444:
            enInputColor = E_HDMITX_VIDEO_COLOR_YUV444;
        break;

        case HDMITX_VIDEO_COLOR_YUV420:
            enInputColor = E_HDMITX_VIDEO_COLOR_YUV420;
        break;

        default:
            bInvalidArg = TRUE;
            CamOsPrintf("[HDMITx]: Error video color format(in): %d\n", in_color);
        break;
    }

    switch (out_color)
    {
        case HDMITX_VIDEO_COLOR_RGB444:
            enOutputColor = E_HDMITX_VIDEO_COLOR_RGB444;
        break;

        case HDMITX_VIDEO_COLOR_YUV422:
            enOutputColor = E_HDMITX_VIDEO_COLOR_YUV422;
        break;

        case HDMITX_VIDEO_COLOR_YUV444:
            enOutputColor = E_HDMITX_VIDEO_COLOR_YUV444;
        break;

        case HDMITX_VIDEO_COLOR_YUV420:
            enOutputColor = E_HDMITX_VIDEO_COLOR_YUV420;
        break;

        default:
            bInvalidArg = TRUE;
            CamOsPrintf("[HDMITx]: Error video color format(out): %d\n", out_color);
        break;
    }

    if (bInvalidArg == FALSE)
        MDrv_HDMITx_SetColorFormat(pInstance, enInputColor, enOutputColor);

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_SetColorFormat(HDMITX_VIDEO_COLOR_FORMAT in_color, HDMITX_VIDEO_COLOR_FORMAT out_color)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_SetColorFormat_U2(pu32HDMITXInst, in_color, out_color);
}

void MApi_HDMITx_Set_VS_InfoFrame_U2(void *pInstance, HDMITX_VIDEO_VS_FORMAT vs_format, HDMITX_VIDEO_3D_STRUCTURE vs_3d, HDMITX_VIDEO_4k2k_VIC vs_vic)
{
    MsHDMITX_VIDEO_VS_FORMAT enVSFmt = E_HDMITX_VIDEO_VS_No_Addition;
    MsHDMITX_VIDEO_4k2k_VIC enVid4K2KVic = E_HDMITx_VIDEO_4k2k_Reserved;
    MsHDMITX_VIDEO_3D_STRUCTURE enVid3DStruct = E_HDMITx_VIDEO_3D_Not_in_Use;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    HDMITX_ENTRY();

    switch (vs_format)
    {
        case HDMITX_VIDEO_VS_4k_2k:
            {
                enVSFmt = E_HDMITX_VIDEO_VS_4k_2k;

    			switch (vs_vic)
    		    {
                    case HDMITX_VIDEO_4k2k_30Hz:
                        enVid4K2KVic = E_HDMITX_VIDEO_4k2k_30Hz;
                    break;

                    case HDMITX_VIDEO_4k2k_25Hz:
                        enVid4K2KVic = E_HDMITX_VIDEO_4k2k_25Hz;
                    break;

                    case HDMITX_VIDEO_4k2k_24Hz:
                        enVid4K2KVic = E_HDMITX_VIDEO_4k2k_24Hz;
                    break;

                    case HDMITx_VIDEO_4k2k_24Hz_SMPTE:
                        enVid4K2KVic = E_HDMITx_VIDEO_4k2k_24Hz_SMPTE;
                    break;

                    case HDMITx_VIDEO_4k2k_Reserved:
                        enVid4K2KVic = E_HDMITX_VIDEO_4k2k_30Hz;
                    break;

                    default:
                        enVid4K2KVic = E_HDMITx_VIDEO_4k2k_Reserved;
                    break;
    		    }
            }
            break;

        case HDMITX_VIDEO_VS_3D:
            enVSFmt = E_HDMITX_VIDEO_VS_3D;
			switch (vs_3d)
	        {
		        case HDMITX_VIDEO_3D_FramePacking:
			        enVid3DStruct = E_HDMITX_VIDEO_3D_FramePacking;
				break;

                case HDMITX_VIDEO_3D_FieldAlternative:
                    enVid3DStruct = E_HDMITX_VIDEO_3D_FieldAlternative;
				break;

                case HDMITX_VIDEO_3D_LineAlternative:
                    enVid3DStruct = E_HDMITX_VIDEO_3D_LineAlternative;
				break;

                case HDMITX_VIDEO_3D_SidebySide_FULL:
				    enVid3DStruct = E_HDMITX_VIDEO_3D_SidebySide_FULL;
				break;

                case HDMITX_VIDEO_3D_L_Dep:
				    enVid3DStruct = E_HDMITX_VIDEO_3D_L_Dep;
				break;

                case HDMITX_VIDEO_3D_L_Dep_Graphic_Dep:
                    enVid3DStruct = E_HDMITX_VIDEO_3D_L_Dep_Graphic_Dep;
				break;

                case HDMITX_VIDEO_3D_TopandBottom:
				    enVid3DStruct = E_HDMITX_VIDEO_3D_TopandBottom;
				break;

                case HDMITX_VIDEO_3D_SidebySide_Half:
				    enVid3DStruct = E_HDMITX_VIDEO_3D_SidebySide_Half;
				break;

                default:
				    enVid3DStruct = E_HDMITx_VIDEO_3D_Not_in_Use;
				break;
		    }
            break;

            default:
                enVSFmt = E_HDMITX_VIDEO_VS_No_Addition;
            break;
    }

	MDrv_HDMITx_Set_VS_InfoFrame(pInstance, enVSFmt, enVid4K2KVic, enVid3DStruct);

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_Set_VS_InfoFrame(HDMITX_VIDEO_VS_FORMAT vs_format, HDMITX_VIDEO_3D_STRUCTURE vs_3d, HDMITX_VIDEO_4k2k_VIC vs_vic)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_Set_VS_InfoFrame_U2(pu32HDMITXInst, vs_format, vs_3d, vs_vic);
}

void MApi_HDMITx_SetVideoOutputTiming_U2(void *pInstance, HDMITX_VIDEO_TIMING mode)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    HDMITX_ENTRY();

    switch (mode)
    {
        case HDMITX_RES_640x480p:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_640x480p);
        break;

        case HDMITX_RES_720x480i:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_720x480i);
        break;

        case HDMITX_RES_720x576i:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_720x576i);
        break;

        case HDMITX_RES_720x480p:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_720x480p);
        break;

        case HDMITX_RES_720x576p:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_720x576p);
        break;

        case HDMITX_RES_1280x720p_50Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1280x720p_50Hz);
        break;

        case HDMITX_RES_1280x720p_60Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1280x720p_60Hz);
        break;

        case HDMITX_RES_1920x1080i_50Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1920x1080i_50Hz);
        break;

        case HDMITX_RES_1920x1080i_60Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1920x1080i_60Hz);
        break;

        case HDMITX_RES_1920x1080p_24Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1920x1080p_24Hz);
        break;

        case HDMITX_RES_1920x1080p_25Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1920x1080p_25Hz);
        break;

        case HDMITX_RES_1920x1080p_30Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1920x1080p_30Hz);
        break;

        case HDMITX_RES_1920x1080p_50Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1920x1080p_50Hz);
        break;

        case HDMITX_RES_1920x1080p_60Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1920x1080p_60Hz);
        break;

        case HDMITX_RES_1920x2205p_24Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1920x2205p_24Hz);
        break;

        case HDMITX_RES_1280X1470p_50Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1280x1470p_50Hz);
        break;

        case HDMITX_RES_1280X1470p_60Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1280x1470p_60Hz);
        break;

        case HDMITX_RES_3840x2160p_24Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_3840x2160p_24Hz);
        break;

        case HDMITX_RES_3840x2160p_25Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_3840x2160p_25Hz);
        break;

        case HDMITX_RES_3840x2160p_30Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_3840x2160p_30Hz);
        break;

        case HDMITX_RES_3840x2160p_50Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_3840x2160p_50Hz);
        break;

        case HDMITX_RES_3840x2160p_60Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_3840x2160p_60Hz);
        break;

        case HDMITX_RES_4096x2160p_24Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_4096x2160p_24Hz);
        break;

        case HDMITX_RES_4096x2160p_25Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_4096x2160p_25Hz);
        break;

        case HDMITX_RES_4096x2160p_30Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_4096x2160p_30Hz);
        break;

        case HDMITX_RES_4096x2160p_50Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_4096x2160p_50Hz);
        break;

        case HDMITX_RES_4096x2160p_60Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_4096x2160p_60Hz);
        break;

        case HDMITX_RES_1600x1200p_60Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1600x1200p_60Hz);
        break;

        case HDMITX_RES_1440x900p_60Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1440x900p_60Hz);
        break;

        case HDMITX_RES_1280x1024p_60Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1280x1024p_60Hz);
        break;

        case HDMITX_RES_1024x768p_60Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1024x768p_60Hz);
        break;

        case HDMITX_RES_1280x720p_24Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1280x720p_24Hz);
        break;

        case HDMITX_RES_1280x720p_25Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1280x720p_25Hz);
        break;

        case HDMITX_RES_1280x720p_30Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1280x720p_30Hz);
        break;

        case HDMITX_RES_1366x768p_60Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1366x768p_60Hz);
        break;

        case HDMITX_RES_1280x800p_60Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1280x800p_60Hz);
        break;

        case HDMITX_RES_1680x1050p_60Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1680x1050p_60Hz);
        break;

        case HDMITX_RES_2560x1440p_30Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_2560x1440p_30Hz);
        break;

        case HDMITX_RES_1920x1200p_60Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1920x1200p_60Hz);
        break;

        case HDMITX_RES_1920x1080p_5994Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1920x1080p_5994Hz);
        break;

        case HDMITX_RES_1920x1080p_2997Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1920x1080p_2997Hz);
        break;

        case HDMITX_RES_1280x720p_5994Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1280x720p_5994Hz);
        break;

        case HDMITX_RES_1280x720p_2997Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1280x720p_2997Hz);
        break;

        case HDMITX_RES_2560x1440p_50Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_2560x1440p_50Hz);
        break;

        case HDMITX_RES_2560x1440p_60Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_2560x1440p_60Hz);
        break;

        case HDMITX_RES_3840x2160p_2997Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_3840x2160p_2997Hz);
        break;

        case HDMITX_RES_1920x1080p_2398Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_1920x1080p_2398Hz);
        break;

        case HDMITX_RES_800x600p_60Hz:
            MDrv_HDMITx_SetVideoOutputMode(pInstance, E_HDMITX_RES_800x600p_60Hz);
        break;

        default:
            CamOsPrintf("[HDMITx]: Error video timing: %d\n", mode);
        break;
    }

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_SetVideoOutputTiming(HDMITX_VIDEO_TIMING mode)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_SetVideoOutputTiming_U2(pu32HDMITXInst, mode);
}

void MApi_HDMITx_SetVideoOutputAsepctRatio_U2(void *pInstance, HDMITX_VIDEO_ASPECT_RATIO out_ar)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    HDMITX_ENTRY();

    switch (out_ar)
    {
        case HDMITX_VIDEO_AR_Reserved:
            MDrv_HDMITx_SetVideoOutputAsepctRatio(pInstance, E_HDMITX_VIDEO_AR_Reserved);
        break;

        case HDMITX_VIDEO_AR_4_3:
            MDrv_HDMITx_SetVideoOutputAsepctRatio(pInstance, E_HDMITX_VIDEO_AR_4_3);
        break;

        case HDMITX_VIDEO_AR_16_9:
            MDrv_HDMITx_SetVideoOutputAsepctRatio(pInstance, E_HDMITX_VIDEO_AR_16_9);
        break;

        case HDMITX_VIDEO_AR_21_9:
            MDrv_HDMITx_SetVideoOutputAsepctRatio(pInstance, E_HDMITX_VIDEO_AR_21_9);
        break;

        default:
            CamOsPrintf("[HDMITx]: Error aspect ratio: %d\n", out_ar);
        break;
    }

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_SetVideoOutputAsepctRatio(HDMITX_VIDEO_ASPECT_RATIO out_ar)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_SetVideoOutputAsepctRatio_U2(pu32HDMITXInst, out_ar);
}

void MApi_HDMITx_SetVideoOutputOverscan_AFD_U2(void *pInstance, MS_BOOL bflag, HDMITX_VIDEO_SCAN_INFO out_scaninfo, MS_U8 out_afd)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    HDMITX_ENTRY();

    switch (out_scaninfo)
    {
        case HDMITX_VIDEO_SI_NoData:
            MDrv_HDMITx_SetVideoOutputOverscan_AFD(pInstance, 0x00, bflag, E_HDMITX_VIDEO_SI_NoData, (MsHDMITX_VIDEO_AFD_RATIO)out_afd);
        break;

        case HDMITX_VIDEO_SI_Overscanned:
            MDrv_HDMITx_SetVideoOutputOverscan_AFD(pInstance, 0x00, bflag, E_HDMITX_VIDEO_SI_Overscanned, (MsHDMITX_VIDEO_AFD_RATIO)out_afd);
        break;

        case HDMITX_VIDEO_SI_Underscanned:
            MDrv_HDMITx_SetVideoOutputOverscan_AFD(pInstance, 0x00, bflag, E_HDMITX_VIDEO_SI_Underscanned, (MsHDMITX_VIDEO_AFD_RATIO)out_afd);
        break;

        case HDMITX_VIDEO_SI_Reserved:
            MDrv_HDMITx_SetVideoOutputOverscan_AFD(pInstance, 0x00, bflag, E_HDMITX_VIDEO_SI_Reserved, (MsHDMITX_VIDEO_AFD_RATIO)out_afd);
        break;

        default:
            CamOsPrintf("[HDMITx]: Error scan information: %d\n", out_scaninfo);
        break;
    }

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_SetVideoOutputOverscan_AFD(MS_BOOL bflag, HDMITX_VIDEO_SCAN_INFO out_scaninfo, MS_U8 out_afd)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_SetVideoOutputOverscan_AFD_U2(pu32HDMITXInst, bflag, out_scaninfo, out_afd);
}

void MApi_HDMITx_SetAudioOnOff_U2(void *pInstance, MS_BOOL state)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    HDMITX_ENTRY();

    MDrv_HDMITx_SetAudioOnOff(pInstance, state);

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_SetAudioOnOff(MS_BOOL state)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_SetAudioOnOff_U2(pu32HDMITXInst, state);
}

void MApi_HDMITx_SetAudioFrequency_U2(void *pInstance, HDMITX_AUDIO_FREQUENCY freq)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    HDMITX_ENTRY();

    switch (freq)
    {
        case HDMITX_AUDIO_FREQ_NO_SIG:
            MDrv_HDMITx_SetAudioFrequency(pInstance, E_HDMITX_AUDIO_FREQ_NO_SIG);
        break;

        case HDMITX_AUDIO_32K:
            MDrv_HDMITx_SetAudioFrequency(pInstance, E_HDMITX_AUDIO_32K);
        break;

        case HDMITX_AUDIO_44K:
            MDrv_HDMITx_SetAudioFrequency(pInstance, E_HDMITX_AUDIO_44K);
        break;

        case HDMITX_AUDIO_48K:
            MDrv_HDMITx_SetAudioFrequency(pInstance, E_HDMITX_AUDIO_48K);
        break;

        case HDMITX_AUDIO_88K:
            MDrv_HDMITx_SetAudioFrequency(pInstance, E_HDMITX_AUDIO_88K);
        break;

        case HDMITX_AUDIO_96K:
            MDrv_HDMITx_SetAudioFrequency(pInstance, E_HDMITX_AUDIO_96K);
        break;

        case HDMITX_AUDIO_176K:
            MDrv_HDMITx_SetAudioFrequency(pInstance, E_HDMITX_AUDIO_176K);
        break;

        case HDMITX_AUDIO_192K:
            MDrv_HDMITx_SetAudioFrequency(pInstance, E_HDMITX_AUDIO_192K);
        break;

        default:
            CamOsPrintf("[HDMITx]: Error audio frequency: %d\n", freq);
        break;
    }

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);

}

void MApi_HDMITx_SetAudioFrequency(HDMITX_AUDIO_FREQUENCY freq)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_SetAudioFrequency_U2(pu32HDMITXInst, freq);
}

void MApi_HDMITx_SetVideoOutputOverscan_AFD_II_U02(void *pInstance, MS_BOOL bflag, HDMITX_VIDEO_SCAN_INFO out_scaninfo, MS_U8 out_afd, MS_U8 A0)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    HDMITX_ENTRY();

    switch (out_scaninfo)
    {
        case HDMITX_VIDEO_SI_NoData:
            MDrv_HDMITx_SetVideoOutputOverscan_AFD(pInstance, A0, bflag, E_HDMITX_VIDEO_SI_NoData, (MsHDMITX_VIDEO_AFD_RATIO)out_afd);
        break;

        case HDMITX_VIDEO_SI_Overscanned:
            MDrv_HDMITx_SetVideoOutputOverscan_AFD(pInstance, A0, bflag, E_HDMITX_VIDEO_SI_Overscanned, (MsHDMITX_VIDEO_AFD_RATIO)out_afd);
        break;

        case HDMITX_VIDEO_SI_Underscanned:
            MDrv_HDMITx_SetVideoOutputOverscan_AFD(pInstance, A0, bflag, E_HDMITX_VIDEO_SI_Underscanned, (MsHDMITX_VIDEO_AFD_RATIO)out_afd);
        break;

        case HDMITX_VIDEO_SI_Reserved:
            MDrv_HDMITx_SetVideoOutputOverscan_AFD(pInstance, A0, bflag, E_HDMITX_VIDEO_SI_Reserved, (MsHDMITX_VIDEO_AFD_RATIO)out_afd);
        break;

        default:
            CamOsPrintf("[HDMITx]: Error scan information: %d\n", out_scaninfo);
        break;
    }

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);

}

void MApi_HDMITx_SetVideoOutputOverscan_AFD_II(MS_BOOL bflag, HDMITX_VIDEO_SCAN_INFO out_scaninfo, MS_U8 out_afd, MS_U8 A0)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_SetVideoOutputOverscan_AFD_II_U02(pu32HDMITXInst, bflag, out_scaninfo, out_afd, A0);
}

void MApi_HDMITx_SetAudioConfiguration_U2(void *pInstance, HDMITX_AUDIO_FREQUENCY freq, HDMITX_AUDIO_CHANNEL_COUNT ch, HDMITX_AUDIO_CODING_TYPE type)
{
    MsHDMITX_AUDIO_FREQUENCY enAudFreq = E_HDMITX_AUDIO_FREQ_NO_SIG;
    MsHDMITX_AUDIO_CHANNEL_COUNT enChCnt = E_HDMITX_AUDIO_CH_2;
    MsHDMITX_AUDIO_CODING_TYPE enAudFmt = E_HDMITX_AUDIO_PCM;
    MS_BOOL bInvalidArg = FALSE;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    HDMITX_ENTRY();

    switch (freq)
    {
        case HDMITX_AUDIO_FREQ_NO_SIG:
            enAudFreq = E_HDMITX_AUDIO_FREQ_NO_SIG;
        break;

        case HDMITX_AUDIO_32K:
            enAudFreq = E_HDMITX_AUDIO_32K;
        break;

        case HDMITX_AUDIO_44K:
            enAudFreq = E_HDMITX_AUDIO_44K;
        break;

        case HDMITX_AUDIO_48K:
            enAudFreq = E_HDMITX_AUDIO_48K;
        break;

        case HDMITX_AUDIO_88K:
            enAudFreq = E_HDMITX_AUDIO_88K;
        break;

        case HDMITX_AUDIO_96K:
            enAudFreq = E_HDMITX_AUDIO_96K;
        break;

        case HDMITX_AUDIO_176K:
            enAudFreq = E_HDMITX_AUDIO_176K;
        break;

        case HDMITX_AUDIO_192K:
            enAudFreq = E_HDMITX_AUDIO_192K;
        break;

        default:
            CamOsPrintf("[HDMITx]: Error audio frequency: %d\n", freq);
            bInvalidArg = TRUE;
        break;
    }

    switch (ch)
    {
        case HDMITX_AUDIO_CH_2:
            enChCnt = E_HDMITX_AUDIO_CH_2;
        break;

        case HDMITX_AUDIO_CH_8:
            enChCnt = E_HDMITX_AUDIO_CH_8;
        break;

        default:
            CamOsPrintf("[HDMITx]: Error audio channel: %d\n", ch);
            bInvalidArg = TRUE;
        break;
    }

    switch (type)
    {
        case HDMITX_AUDIO_PCM:
            enAudFmt = E_HDMITX_AUDIO_PCM;
        break;

        case HDMITX_AUDIO_NONPCM:
            enAudFmt = E_HDMITX_AUDIO_NONPCM;
        break;

        default:
            CamOsPrintf("[HDMITx]: Error audio type: %d\n", type);
            bInvalidArg = TRUE;
        break;
    }

    if (bInvalidArg == FALSE)
    {
        MDrv_HDMITx_SetAudioChCnt(pInstance, enChCnt);
        MDrv_HDMITx_SetAudioFmt(pInstance, enAudFmt);
        MDrv_HDMITx_SetAudioFrequency(pInstance, enAudFreq);
    }

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_SetAudioConfiguration(HDMITX_AUDIO_FREQUENCY freq, HDMITX_AUDIO_CHANNEL_COUNT ch, HDMITX_AUDIO_CODING_TYPE type)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_SetAudioConfiguration_U2(pu32HDMITXInst, freq, ch, type) ;
}

void MApi_HDMITx_SetAudioSourceFormat_U2(void *pInstance, HDMITX_AUDIO_SOURCE_FORMAT fmt)
{
    HDMITX_ENTRY();

    MDrv_HDMITx_SetAudioSourceFormat((MsHDMITX_AUDIO_SOURCE_FORMAT) fmt);

    HDMITX_RETURN();
}

void MApi_HDMITx_SetAudioSourceFormat(HDMITX_AUDIO_SOURCE_FORMAT fmt)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }
    MApi_HDMITx_SetAudioSourceFormat_U2(pu32HDMITXInst, fmt);
}

MS_BOOL MApi_HDMITx_SetAVIInfoExtColorimetry_U2(void *pInstance, HDMITX_AVI_EXTENDED_COLORIMETRY enExtColorimetry, HDMITX_AVI_YCC_QUANT_RANGE enYccQuantRange)
{
    MS_BOOL bRet = FALSE;
    MsHDMITX_EXT_COLORIMETRY extColorimetry = E_HDMITX_EXT_COLORIMETRY_XVYCC601;
    MsHDMITX_YCC_QUANT_RANGE QuantRange = E_HDMITX_YCC_QUANT_LIMIT;
    MS_BOOL bInvalidArg = FALSE;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    HDMITX_ENTRY();

    switch (enExtColorimetry)
    {
        case HDMITX_EXT_COLORIMETRY_XVYCC601:
            extColorimetry = E_HDMITX_EXT_COLORIMETRY_XVYCC601;
        break;

        case HDMITX_EXT_COLORIMETRY_XVYCC709:
            extColorimetry = E_HDMITX_EXT_COLORIMETRY_XVYCC709;
        break;

        case HDMITX_EXT_COLORIMETRY_SYCC601:
            extColorimetry = E_HDMITX_EXT_COLORIMETRY_SYCC601;
        break;

        case HDMITX_EXT_COLORIMETRY_ADOBEYCC601:
            extColorimetry = E_HDMITX_EXT_COLORIMETRY_ADOBEYCC601;
        break;

        case HDMITX_EXT_COLORIMETRY_ADOBERGB:
            extColorimetry = E_HDMITX_EXT_COLORIMETRY_ADOBERGB;
        break;

        case HDMITX_EXT_COLORIMETRY_BT2020CYCC:
            extColorimetry = E_HDMITX_EXT_COLORIMETRY_BT2020CYCC;
        break;

        case HDMITX_EXT_COLORIMETRY_BT2020YCC:
            extColorimetry = E_HDMITX_EXT_COLORIMETRY_BT2020YCC;
        break;

        case HDMITX_EXT_COLORIMETRY_BT2020RGB:
            extColorimetry = E_HDMITX_EXT_COLORIMETRY_BT2020RGB;
        break;

        default:
            bInvalidArg = TRUE;
        break;
    }

    switch(enYccQuantRange)
    {
        case HDMITX_YCC_QUANT_LIMIT:
            QuantRange = E_HDMITX_YCC_QUANT_LIMIT;
        break;

        case HDMITX_YCC_QUANT_FULL:
            QuantRange = E_HDMITX_YCC_QUANT_FULL;
        break;

        case HDMITX_YCC_QUANT_RESERVED:
            QuantRange = E_HDMITX_YCC_QUANT_RESERVED;
        break;

        default:
            bInvalidArg = TRUE;
        break;
    }

    if (bInvalidArg == FALSE)
    {
        MDrv_HDMITx_SetAVIInfoExtColorimetry(pInstance, extColorimetry, QuantRange);
        bRet = TRUE;
    }
    else
    {
        bRet = FALSE;
    }

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return bRet;
}

MS_BOOL MApi_HDMITx_SetAVIInfoExtColorimetry(HDMITX_AVI_EXTENDED_COLORIMETRY enExtColorimetry, HDMITX_AVI_YCC_QUANT_RANGE enYccQuantRange)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_SetAVIInfoExtColorimetry_U2(pu32HDMITXInst, enExtColorimetry, enYccQuantRange);
}

MS_U32 MApi_HDMITx_GetAudioCTS_U2(void *pInstance)
{
    MS_U32 u32Return;

    HDMITX_ENTRY();

    u32Return = MDrv_HDMITx_GetAudioCTS();

    HDMITX_RETURN();

    return u32Return;
}

MS_U32 MApi_HDMITx_GetAudioCTS(void)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetAudioCTS_U2(pu32HDMITXInst);
}

void MApi_HDMITx_MuteAudioFIFO_U2(void *pInstance, MS_BOOL bflag)
{
    HDMITX_ENTRY();

    MDrv_HDMITx_MuteAudioFIFO(bflag);

    HDMITX_RETURN();
}

void MApi_HDMITx_MuteAudioFIFO(MS_BOOL bflag)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_MuteAudioFIFO_U2(pu32HDMITXInst, bflag);
}

void MApi_HDMITx_GetHdcpKey_U2(void *pInstance, MS_BOOL useinternalkey, MS_U8 *data)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    MDrv_HDCPTx_GetHdcpKey(pInstance, useinternalkey, data);

    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_GetHdcpKey(MS_BOOL useinternalkey, MS_U8 *data)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_GetHdcpKey_U2(pu32HDMITXInst, useinternalkey, data);
}

MS_BOOL MApi_HDMITx_GetBksv_U2(void *pInstance, MS_U8 *pdata)
{
    MS_BOOL bRet;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    bRet = MDrv_HDCPTx_GetBksv(pInstance, pdata);

    _HDMITX_SEMAPHORE_RETURN(pInstance);

	return bRet;
}

MS_BOOL MApi_HDMITx_GetBksv(MS_U8 *pdata)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetBksv_U2(pu32HDMITXInst, pdata);
}

MS_BOOL MApi_HDMITx_GetAksv_U2(void *pInstance, MS_U8 *pdata)
{
    MS_BOOL bRet;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    bRet = MDrv_HDCPTx_GetAksv(pInstance, pdata);

    _HDMITX_SEMAPHORE_RETURN(pInstance);

	return bRet;
}

MS_BOOL MApi_HDMITx_GetAksv(MS_U8 *pdata)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetAksv_U2(pu32HDMITXInst, pdata);
}

void MApi_HDMITx_SetHDCPOnOff_U2(void *pInstance, MS_BOOL state)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    MDrv_HDMITx_SetHDCPOnOff(pInstance, state);

    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_SetHDCPOnOff(MS_BOOL state)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_SetHDCPOnOff_U2(pu32HDMITXInst, state);
}

void MApi_HDMITx_SetAVMUTE_U2(void *pInstance, MS_BOOL bflag)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    MDrv_HDMITx_SetAVMUTE(pInstance, bflag);

    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_SetAVMUTE(MS_BOOL bflag)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_SetAVMUTE_U2(pu32HDMITXInst, bflag);
}

MS_BOOL MApi_HDMITx_GetAVMUTEStatus_U2(void *pInstance)
{
    MS_BOOL bRet;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    bRet = MDrv_HDMITx_GetAVMUTEStatus(pInstance);

    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return bRet;
}

MS_BOOL MApi_HDMITx_GetAVMUTEStatus(void)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetAVMUTEStatus_U2(pu32HDMITXInst);
}

HDMITX_FSM_STATUS MApi_HDMITx_GetFsmStatus_U2(void *pInstance)
{
    MDrvHDMITX_FSM_STATE enDrvFsmStatus;
    HDMITX_FSM_STATUS enStatus;

    enDrvFsmStatus = MDrv_HDMITx_GetFSMState(pInstance);
    enStatus = enDrvFsmStatus == E_HDMITX_FSM_PENDING       ? E_HDMITX_FSM_STATUS_PENDING :
               enDrvFsmStatus == E_HDMITX_FSM_VALIDATE_EDID ? E_HDMITX_FSM_STATUS_VALIDATE_EDID :
               enDrvFsmStatus == E_HDMITX_FSM_DONE          ? E_HDMITX_FSM_STATUS_DONE :
                                                              E_HDMITX_FSM_STATUS_TRANSMIT;
    return enStatus;
}

HDMITX_FSM_STATUS MApi_HDMITx_GetFsmStatus(void)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetFsmStatus_U2(pu32HDMITXInst);
}

void MApi_HDMITx_HDCP_RevocationKey_List_U2(void *pInstance, MS_U8 *data, MS_U16 size)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    MDrv_HDCPTx_GetRevocationKeyList(pInstance, data, size);

    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_HDCP_RevocationKey_List(MS_U8 *data, MS_U16 size)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_HDCP_RevocationKey_List_U2(pu32HDMITXInst, data, size);
}

inline HDMITX_REVOCATION_STATE MApi_HDMITx_HDCP_RevocationKey_Check_U2(void *pInstance)
{
    return (HDMITX_REVOCATION_STATE)MDrv_HDCPTx_RevocationKey_Check(pInstance);
}

HDMITX_REVOCATION_STATE MApi_HDMITx_HDCP_RevocationKey_Check(void)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_HDCP_RevocationKey_Check_U2(pu32HDMITXInst);
}

inline MS_BOOL MApi_HDMITx_HDCP_IsSRMSignatureValid_U2(void *pInstance, MS_U8 *data, MS_U32 size)
{
    return MDrv_HDCPTx_IsSRMSignatureValid(data, size);
}

MS_BOOL MApi_HDMITx_HDCP_IsSRMSignatureValid(MS_U8 *data, MS_U32 size)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_HDCP_IsSRMSignatureValid_U2(pu32HDMITXInst, data, size);
}

HDMITX_HDCP_STATUS MApi_HDMITx_GetHDCPStatus_U2(void *pInstance)
{
    HDMITX_HDCP_STATUS RetVal;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    if (MDrv_HDMITx_GetHdcpEnFlag(pInstance) == FALSE)
    {
        RetVal = E_HDCP_DISABLE;
    }
    else
    {
        if (MDrv_HDCPTx_GetAuthDoneFlag(pInstance) == TRUE)
        {
            RetVal = E_HDCP_PASS;
        }
        else
        {
            RetVal = E_HDCP_FAIL;
        }
    }

    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return RetVal;
}

HDMITX_HDCP_STATUS MApi_HDMITx_GetHDCPStatus(void)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return E_HDCP_DISABLE;
        }
    }

    return MApi_HDMITx_GetHDCPStatus_U2(pu32HDMITXInst);
}

void MApi_HDMITx_HDCP_StartAuth_U2(void *pInstance, MS_BOOL bFlag)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    MDrv_HDCPTx_StartAuth(pInstance, bFlag);

    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_HDCP_StartAuth(MS_BOOL bFlag)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    if( MDrv_HDMITx_IsSupportHDCP() == TRUE)
    {
        MApi_HDMITx_HDCP_StartAuth_U2(pu32HDMITXInst, bFlag);
    }
}

HDMITX_INT_HDCP_STATUS MApi_HDMITx_GetINTHDCPStatus_U2(void *pInstance)
{
    HDMITX_INT_HDCP_STATUS ret;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    if (MDrv_HDMITx_GetHdcpEnFlag(pInstance) == FALSE)
    {
        ret = E_HDCP_DISABLE;
    }
    else
    {
        if (MDrv_HDCPTx_GetAuthDoneFlag(pInstance) == TRUE)
        {
            ret = E_HDCP_PASS;
        }
        else if (MDrv_HDCPTx_CheckAuthFailFlag(pInstance) == TRUE)
        {
            ret = E_HDCP_FAIL;
        }
        else
        {
            ret = HDMITX_INT_HDCP_PROCESS;
        }
    }

    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return ret;
}

HDMITX_INT_HDCP_STATUS MApi_HDMITx_GetINTHDCPStatus(void)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return HDMITX_INT_HDCP_DISABLE;
        }
    }

    return MApi_HDMITx_GetINTHDCPStatus_U2(pu32HDMITXInst);
}

HDMITX_INT_HDCP_STATUS MApi_HDMITx_GetHDCP_PreStatus_U2(void *pInstance)
{
    HDMITX_INT_HDCP_STATUS ret;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    if (MDrv_HDCPTx_GetAuthDoneFlag(pInstance) == TRUE)
    {
        ret = HDMITX_INT_HDCP_PASS;
    }
    else if (MDrv_HDCPTx_GetPreState(pInstance) == HDCP14Tx_SubFSM_AuthFail)
    {
        ret = HDMITX_INT_HDCP_FAIL;
    }
    else
    {
        ret = HDMITX_INT_HDCP_PROCESS;
    }

    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return ret;
}

HDMITX_INT_HDCP_STATUS MApi_HDMITx_GetHDCP_PreStatus(void)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return HDMITX_INT_HDCP_DISABLE;
        }
    }

    return MApi_HDMITx_GetHDCP_PreStatus_U2(pu32HDMITXInst);
}

void MApi_HDMITx_UnHDCPRxControl_U2(void *pInstance, HDMITX_UNHDCPRX_CONTROL state)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    if (state == E_UNHDCPRX_HDCP_ENCRYPTION)
    {
        MDrv_HDCPTx_SetUnHDCPRxCtrl(pInstance, E_HDCP_ENCRYPTION);
    }
    else if (state == E_UNHDCPRX_BLUE_SCREEN)
    {
        MDrv_HDCPTx_SetUnHDCPRxCtrl(pInstance, E_BLUE_SCREEN);
    }
    else
    {
        MDrv_HDCPTx_SetUnHDCPRxCtrl(pInstance, E_NORMAL_OUTPUT);
    }

    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_UnHDCPRxControl(HDMITX_UNHDCPRX_CONTROL state)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    return MApi_HDMITx_UnHDCPRxControl_U2(pu32HDMITXInst, state);
}

void MApi_HDMITx_HDCPRxFailControl_U2(void *pInstance, HDMITX_HDCPRXFail_CONTROL state)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    if (state == E_HDCPRXFail_HDCP_ENCRYPTION)
    {
        MDrv_HDCPTx_SetHDCPRxFailCtrl(pInstance, E_HDCP_ENCRYPTION);
    }
    else if (state == E_HDCPRXFail_BLUE_SCREEN)
    {
        MDrv_HDCPTx_SetHDCPRxFailCtrl(pInstance, E_BLUE_SCREEN);
    }
    else
    {
        MDrv_HDCPTx_SetHDCPRxFailCtrl(pInstance, E_NORMAL_OUTPUT);
    }

    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_HDCPRxFailControl(HDMITX_HDCPRXFail_CONTROL state)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_HDCPRxFailControl_U2(pu32HDMITXInst, state);
}

inline MS_BOOL MApi_HDMITx_GetInfo_U2(void *pInstance, HDMI_TX_INFO *pInfo)
{
    MS_HDMI_TX_INFO Info;

    MDrv_HDMITx_GetInfo(&Info);
    pInfo->Reserved = Info.Reserved;

    return TRUE;
}

MS_BOOL MApi_HDMITx_GetInfo(HDMI_TX_INFO *pInfo)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetInfo_U2(pu32HDMITXInst, pInfo);
}

MS_BOOL MApi_HDMITx_GetStatus_U2(void *pInstance, HDMI_TX_Status *pStatus)
{
    MS_HDMI_TX_Status Status;

    MDrv_HDMITx_GetStatus(&Status);

    pStatus->bIsInitialized = Status.bIsInitialized;
    pStatus->bIsRunning = Status.bIsRunning;

    return TRUE;
}

MS_BOOL MApi_HDMITx_GetStatus(HDMI_TX_Status *pStatus)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetStatus_U2(pu32HDMITXInst, pStatus);
}

MS_BOOL MApi_HDMITx_SetDbgLevel_U2(MS_U16 u16DbgSwitch)
{
    MS_BOOL bRet = FALSE;

    HDMITX_ENTRY();

    bRet = MDrv_HDMITx_SetDbgLevel(u16DbgSwitch);

    HDMITX_RETURN();

    return bRet;
}

MS_BOOL MApi_HDMITx_SetDbgLevel(MS_U16 u16DbgSwitch)
{
    return MDrv_HDMITx_SetDbgLevel(u16DbgSwitch);

}

inline void MApi_HDMITx_SetHPDGpioPin_U2(void *pInstance, MS_U8 u8pin)
{
    MDrv_HDMITx_SetHPDGpioPin(u8pin);
}

void MApi_HDMITx_SetHPDGpioPin(MS_U8 u8pin)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_SetHPDGpioPin_U2(pu32HDMITXInst, u8pin);
}

void MApi_HDMITx_AnalogTuning_U2(void *pInstance, HDMITX_ANALOG_TUNING *pInfo)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    MDrv_HDMITx_AnalogTuning(pInstance, (drvHDMITX_ANALOG_TUNING*)pInfo);

    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_AnalogTuning(HDMITX_ANALOG_TUNING *pInfo)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_AnalogTuning_U2(pu32HDMITXInst, pInfo);
}

void MApi_HDMITx_AnalogDrvCur_U2(void *pInstance, HDMITX_ANALOG_DRV_CUR_CONFIG *pDrvCurCfg)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    MDrv_HDMITx_AnalogDrvCur(pInstance, (drvHDMITX_ANALOG_DRC_CUR_CONFIG*)pDrvCurCfg);

    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITX_SetAnalogDrvCur(HDMITX_ANALOG_DRV_CUR_CONFIG *pDrcCurCfg)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_AnalogDrvCur_U2(pu32HDMITXInst, pDrcCurCfg);
}

void MApi_HDMITx_ForceHDMIOutputMode_U2(void *pInstance, MS_BOOL bflag, HDMITX_OUTPUT_MODE output_mode)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    MDrv_HDMITx_ForceHDMIOutputMode(pInstance, bflag, (MsHDMITX_OUTPUT_MODE)output_mode);

    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_ForceHDMIOutputMode(MS_BOOL bflag, HDMITX_OUTPUT_MODE output_mode)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_ForceHDMIOutputMode_U2(pu32HDMITXInst, bflag, output_mode);
}

inline MS_BOOL MApi_HDMITx_ForceHDMIOutputColorFormat_U2(void *pInstance, MS_BOOL bflag, HDMITX_VIDEO_COLOR_FORMAT output_color)
{
    return MDrv_HDMITx_ForceHDMIOutputColorFormat(pInstance, bflag, (MsHDMITX_VIDEO_COLOR_FORMAT)output_color);
}

MS_BOOL MApi_HDMITx_ForceHDMIOutputColorFormat(MS_BOOL bflag, HDMITX_VIDEO_COLOR_FORMAT output_color)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_ForceHDMIOutputColorFormat_U2(pu32HDMITXInst, bflag, output_color);
}

inline void MApi_HDMITx_DisableRegWrite_U2(void *pInstance, MS_BOOL bFlag)
{
    MDrv_HDMITx_DisableRegWrite(bFlag);
}

void MApi_HDMITx_DisableRegWrite(MS_BOOL bFlag)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_DisableRegWrite_U2(pu32HDMITXInst, bFlag);
}

void MApi_HDMITx_GetEDIDPhyAdr_U2(void *pInstance, MS_U8 *pdata)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    MDrv_HDMITx_GetEDIDPhyAdr(pInstance, pdata);

    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_GetEDIDPhyAdr(MS_U8 *pdata)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_GetEDIDPhyAdr_U2(pu32HDMITXInst, pdata);
}

void MApi_HDMITx_SetCECOnOff_U2(void *pInstance, MS_BOOL bflag)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    MDrv_HDMITx_SetCECOnOff(pInstance, bflag);

    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_SetCECOnOff(MS_BOOL bflag)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_SetCECOnOff_U2(pu32HDMITXInst, bflag);
}

inline MS_BOOL MApi_HDMITx_GetCECStatus_U2(void *pInstance)
{
    return MDrv_HDMITx_GetCECStatus(pInstance);
}

MS_BOOL MApi_HDMITx_GetCECStatus(void)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetCECStatus_U2(pu32HDMITXInst);
}

MS_BOOL MApi_HDMITx_EdidChecking_U2(void *pInstance)
{
    MS_BOOL bRet;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    HDMITX_ENTRY();

    if (MDrv_HDMITx_GetRxStatus() == TRUE)
    {
        bRet = MDrv_HDMITx_EdidChecking(pInstance);
    }
    else
        bRet = FALSE;

    HDMITX_RETURN();
    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return bRet;
}

MS_BOOL MApi_HDMITx_EdidChecking(void)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_EdidChecking_U2(pu32HDMITXInst);
}

inline MS_BOOL MApi_HDMITx_RxBypass_Mode_U2(void *pInstance, HDMITX_INPUT_FREQ freq, MS_BOOL bflag)
{
    return MDrv_HDMITx_RxBypass_Mode(pInstance, (MsHDMITX_INPUT_FREQ) freq, bflag);
}

MS_BOOL MApi_HDMITx_RxBypass_Mode(HDMITX_INPUT_FREQ freq, MS_BOOL bflag)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_RxBypass_Mode_U2(pu32HDMITXInst, freq, bflag);
}

inline MS_BOOL MApi_HDMITx_Disable_RxBypass_U2(void *pInstance)
{
    return MDrv_HDMITx_Disable_RxBypass(pInstance);
}

MS_BOOL MApi_HDMITx_Disable_RxBypass(void)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_Disable_RxBypass_U2(pu32HDMITXInst);
}

inline MS_BOOL MApi_HDMITx_SetAksv2R0Interval_U2(void *pInstance, MS_U32 u32Interval)
{
    MDrv_HDCPTx_SetAksv2R0Interval(u32Interval);

    return TRUE;
}

MS_BOOL MApi_HDMITx_SetAksv2R0Interval(MS_U32 u32Interval)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_SetAksv2R0Interval_U2(pu32HDMITXInst, u32Interval);
}

MS_BOOL MApi_HDMITx_IsHDCPRxValid_U2(void *pInstance)
{
    MS_BOOL bRet;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    bRet = MDrv_HDCPTx_GetRxValid(pInstance);

    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return bRet;
}

MS_BOOL MApi_HDMITx_IsHDCPRxValid(void)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_IsHDCPRxValid_U2(pu32HDMITXInst);
}

inline MS_BOOL MApi_HDMITx_GetChipCaps_U2(void *pInstance, EN_HDMITX_CAPS eCapType, MS_U32 *pRet, MS_U32 ret_size)
{

    MS_BOOL bRet = TRUE;
    switch(eCapType)
    {
        case E_HDMITX_CAP_SUPPORT_DVI:
            *pRet = (MS_U32)MDrv_HDMITx_IsSupportDVIMode();
            break;
        default:
            CamOsPrintf("[%s]not support HDMITx capability case: %d\n",__FUNCTION__, eCapType);
            bRet = FALSE;
    }

    return bRet;
}

MS_BOOL MApi_HDMITx_GetChipCaps(EN_HDMITX_CAPS eCapType, MS_U32 *pRet, MS_U32 ret_size)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetChipCaps_U2(pu32HDMITXInst, eCapType, pRet, ret_size);
}

MS_U32 MApi_HDMITx_SetPowerState_U2(void *pInstance, HDMITX_POWER_MODE u16PowerState)
{
    MS_U32 u32RetVal;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

	u32RetVal= MDrv_HDMITx_SetPowerState(pInstance, u16PowerState);

    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return u32RetVal;
}

MS_U32 MApi_HDMITx_SetPowerState(HDMITX_POWER_MODE u16PowerState)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_SetPowerState_U2(pu32HDMITXInst, u16PowerState);
}

MS_BOOL MApi_HDMITx_GetEdidDataBlocks_U2(void *pInstance, HDMITX_CEA_DB_TAG_CODE enTagCode, HDMITX_CEA_EXT_TAG_CODE enExtTagCode, MS_U8 *pu8Data, MS_U32 u32DataLen, MS_U32 *pu32RealLen)
{
    MS_BOOL bRet = FALSE;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    if (MDrv_HDMITx_GetEdidRdyFlag(pInstance) == TRUE)
    {
        bRet = TRUE;

        switch (enTagCode)
        {
            case E_CEA_TAG_CODE_AUDIO:
                MDrv_HDMITx_GetAudioDataBlock(pInstance, pu8Data, u32DataLen, pu32RealLen);
            break;

            case E_CEA_TAG_CODE_VIDEO:
                MDrv_HDMITx_GetVideoDataBlock(pInstance, pu8Data, u32DataLen, pu32RealLen);
            break;

            case E_CEA_TAG_CODE_VSDB:
                MDrv_HDMITx_GetVSDB(pInstance, pu8Data, u32DataLen, pu32RealLen);
            break;

            case E_CEA_TAG_CODE_HFVSDB:
                MDrv_HDMITx_GetHFVSDB(pInstance, pu8Data, u32DataLen, pu32RealLen);
            break;

            case E_CEA_TAG_CODE_SPEAKER_ALLOCAT:

                CamOsPrintf("%s:: block Tag %d NOT support!!\r\n", __FUNCTION__, E_CEA_TAG_CODE_SPEAKER_ALLOCAT);
                bRet = FALSE;
            break;

            case E_CEA_TAG_CODE_VDTC:

                CamOsPrintf("%s:: block Tag %d NOT support!!\r\n", __FUNCTION__, E_CEA_TAG_CODE_VDTC);
                bRet = FALSE;
            break;

            case E_CEA_TAG_CODE_EXT_TAG:
            {
                switch (enExtTagCode)
                {
                    case E_CEA_EXT_TAG_VCDB:

                        CamOsPrintf("%s:: Extended Tag %d NOT support!!\r\n", __FUNCTION__, E_CEA_EXT_TAG_VCDB);
                        bRet = FALSE;
                    break;

                    case E_CEA_EXT_TAG_VSVDB:

                        MDrv_HDMITx_GetVSVideoDataBlock(pInstance, pu8Data, u32DataLen, pu32RealLen);

                    break;

                    case E_CEA_EXT_TAG_VDDDB:

                        CamOsPrintf("%s:: Extended Tag %d NOT support!!\r\n", __FUNCTION__, E_CEA_EXT_TAG_VDDDB);
                        bRet = FALSE;
                    break;

                    case E_CEA_EXT_TAG_VVTBE:

                        CamOsPrintf("%s:: Extended Tag %d NOT support!!\r\n", __FUNCTION__, E_CEA_EXT_TAG_VVTBE);
                        bRet = FALSE;
                    break;

                    case E_CEA_EXT_TAG_CDB:
                        MDrv_HDMITx_GetColorimetryDataBlock(pInstance, pu8Data, u32DataLen, pu32RealLen);
                    break;

                    case E_CEA_EXT_TAG_HSMDB:
                        MDrv_HDMITx_GetHDRStaticMetaDataBlock(pInstance, pu8Data, u32DataLen, pu32RealLen);
                    break;

                    case E_CEA_EXT_TAG_420VDB:
                        MDrv_HDMITx_Get420VideoDataBlock(pInstance, pu8Data, u32DataLen, pu32RealLen);
                    break;

                    case E_CEA_EXT_TAG_420CMDB:
                        MDrv_HDMITx_Get420CapabilityMapDataBlock(pInstance, pu8Data, u32DataLen, pu32RealLen);
                    break;

                    case E_CEA_EXT_TAG_VSADB:

                        CamOsPrintf("%s:: Extended Tag %d NOT support!!\r\n", __FUNCTION__, E_CEA_EXT_TAG_VSADB);
                        bRet = FALSE;
                    break;

                    case E_CEA_EXT_TAG_IFDB:

                        CamOsPrintf("%s:: Extended Tag %d NOT support!!\r\n", __FUNCTION__, E_CEA_EXT_TAG_IFDB);
                        bRet = FALSE;
                    break;

                    default:
                        CamOsPrintf("%s::Invalid Argument!!\r\n", __FUNCTION__);
                        bRet = FALSE;
                    break;

                }
            }
            break;

            default:
                CamOsPrintf("%s::Invalid Argument!!\r\n", __FUNCTION__);
                bRet = FALSE;
            break;
        }
    }
    else
    {
        CamOsPrintf("%s::EDID is NOT valid yet!!\r\n", __FUNCTION__);
        bRet = FALSE;
    }

    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return bRet;
}

MS_BOOL MApi_HDMITx_GetEdidDataBlocks(HDMITX_CEA_DB_TAG_CODE enTagCode, HDMITX_CEA_EXT_TAG_CODE enExtTagCode, MS_U8 *pu8Data, MS_U32 u32DataLen, MS_U32 *pu32RealLen)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetEdidDataBlocks_U2(pu32HDMITXInst, enTagCode, enExtTagCode, pu8Data, u32DataLen, pu32RealLen);
}

inline MS_BOOL MApi_HDMITx_GetKSVList_U2(void *pInstance, MS_U8 *pu8Bstatus, MS_U8 *pu8KSVList, MS_U16 u16BufLen, MS_U16 *pu16KSVLength)
{
    MS_BOOL bRet = FALSE;

    bRet = MDrv_HDCPTx_GetKSVList(pu8Bstatus, pu8KSVList, u16BufLen, pu16KSVLength);

    return bRet;
}

MS_BOOL MApi_HDMITx_GetKSVList(MS_U8 *pu8Bstatus, MS_U8 *pu8KSVList, MS_U16 u16BufLen, MS_U16 *pu16KSVLength)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_GetKSVList_U2(pu32HDMITXInst, pu8Bstatus, pu8KSVList, u16BufLen, pu16KSVLength);
}

MS_BOOL MApi_HDMITx_HDCP2AccessX74_U2(void *pInstance, MS_U8 u8PortIdx, MS_U8 u8OffsetAddr, MS_U8 u8OpCode, MS_U8 *pu8RdBuf, MS_U16 u16RdLen, MS_U8 *pu8WRBuff, MS_U16 u16WrLen)
{
    MS_BOOL bRet = FALSE;

    _HDMITX_SEMAPHORE_ENTRY(pInstance);

    switch (u8OffsetAddr)
    {
        case E_HDCP1_OFFSETADDR_Bksv:
        case E_HDCP1_OFFSETADDR_RiPrime:
        case E_HDCP1_OFFSETADDR_PjPrime:
        case E_HDCP1_OFFSETADDR_VPrime:
        case E_HDCP1_OFFSETADDR_VPrimeH1:
        case E_HDCP1_OFFSETADDR_VPrimeH2:
        case E_HDCP1_OFFSETADDR_VPrimeH3:
        case E_HDCP1_OFFSETADDR_VPrimeH4:
        case E_HDCP1_OFFSETADDR_BCaps:
        case E_HDCP1_OFFSETADDR_BStatus:
        case E_HDCP1_OFFSETADDR_KsvFifo:
        case E_HDCP2_OFFSETADDR_HDCP2Version:
        case E_HDCP2_OFFSETADDR_RxStatus:
        case E_HDCP2_OFFSETADDR_ReadMessage:
        {
            if (u8OpCode == E_HDCP2_OPCODE_READ)
            {
                if (pu8RdBuf != NULL)
                    bRet = MDrv_HDMITx_HDCP2AccessX74(u8PortIdx, u8OffsetAddr, u8OpCode, pu8RdBuf, pu8WRBuff, u16RdLen, u16WrLen);
                else
                    CamOsPrintf("%s:: Read buffer is NULL\r\n", __FUNCTION__);
            }
            else
            {
                CamOsPrintf("%s:: Invalid Opeartion Code\r\n", __FUNCTION__);
            }
        }
        break;

        case E_HDCP1_OFFSETADDR_Aksv:
        case E_HDCP1_OFFSETADDR_Ainfo:
        case E_HDCP1_OFFSETADDR_An:
        case E_HDCP2_OFFSETADDR_WriteMessage:
        {
            if (u8OpCode == E_HDCP2_OPCODE_WRITE)
            {
                if (pu8WRBuff != NULL)
                    bRet = MDrv_HDMITx_HDCP2AccessX74(u8PortIdx, u8OffsetAddr, u8OpCode, pu8RdBuf, pu8WRBuff, u16RdLen, u16WrLen);
                else
                    CamOsPrintf("%s:: Write buffer is NULL\r\n", __FUNCTION__);
            }
            else
            {
                CamOsPrintf("%s:: Invalid Opeartion Code\r\n", __FUNCTION__);
            }
        }
        break;

        case E_HDCP2_OFFSETADDR_DBG:
        {
            if (u8OpCode == E_HDCP2_OPCODE_READ)
            {
                if (pu8RdBuf != NULL)
                    bRet = MDrv_HDMITx_HDCP2AccessX74(u8PortIdx, u8OffsetAddr, u8OpCode, pu8RdBuf, pu8WRBuff, u16RdLen, u16WrLen);
                else
                    CamOsPrintf("%s:: Read buffer is NULL\r\n", __FUNCTION__);
            }
            else
            {
                if (pu8WRBuff != NULL)
                    bRet = MDrv_HDMITx_HDCP2AccessX74(u8PortIdx, u8OffsetAddr, u8OpCode, pu8RdBuf, pu8WRBuff, u16RdLen, u16WrLen);
                else
                    CamOsPrintf("%s:: Write buffer is NULL\r\n", __FUNCTION__);
            }
        }
        break;

        default:
            CamOsPrintf("%s::Invalid HDCP22 x74 Offset Address\r\n", __FUNCTION__);
        break;
    }
    _HDMITX_SEMAPHORE_RETURN(pInstance);

    return bRet;
}

MS_BOOL MApi_HDMITx_HDCP2AccessX74(MS_U8 u8PortIdx, MS_U8 u8OffsetAddr, MS_U8 u8OpCode, MS_U8 *pu8RdBuf, MS_U16 u16RdLen, MS_U8 *pu8WRBuff, MS_U16 u16WrLen)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return FALSE;
        }
    }

    return MApi_HDMITx_HDCP2AccessX74_U2(pu32HDMITXInst, u8PortIdx, u8OffsetAddr, u8OpCode, pu8RdBuf, u16RdLen, pu8WRBuff, u16WrLen);
}

void MApi_HDMITx_HDCP2TxInit_U2(void *pInstance, MS_U8 u8PortIdx, MS_BOOL bEnable)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    MDrv_HDMITx_HDCP2TxInit(u8PortIdx, bEnable);
    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_HDCP2TxInit(MS_U8 u8PortIdx, MS_BOOL bEnable)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_HDCP2TxInit_U2(pu32HDMITXInst, u8PortIdx, bEnable);
}

void MApi_HDMITx_HDCP2TxEnableEncrypt_U2(void *pInstance, MS_U8 u8PortIdx, MS_BOOL bEnable)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    MDrv_HDMITx_HDCP2TxEnableEncryptEnable(u8PortIdx, bEnable);
    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_HDCP2TxEnableEncrypt(MS_U8 u8PortIdx, MS_BOOL bEnable)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_HDCP2TxEnableEncrypt_U2(pu32HDMITXInst, u8PortIdx, bEnable);
}

void MApi_HDMITx_HDCP2TxFillCipherKey_U2(void *pInstance, MS_U8 u8PortIdx, MS_U8 *pu8Riv, MS_U8 *pu8KsXORLC128)
{
    _HDMITX_SEMAPHORE_ENTRY(pInstance);
    MDrv_HDMITx_HDCP2TxFillCipherKey(u8PortIdx, pu8Riv, pu8KsXORLC128);
    _HDMITX_SEMAPHORE_RETURN(pInstance);
}

void MApi_HDMITx_HDCP2TxFillCipherKey(MS_U8 u8PortIdx, MS_U8 *pu8Riv, MS_U8 *pu8KsXORLC128)
{
    if (pu32HDMITXInst == NULL)
    {
        if(_HDMITXOpen(&pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n",__FUNCTION__);
            return;
        }
    }

    MApi_HDMITx_HDCP2TxFillCipherKey_U2(pu32HDMITXInst, u8PortIdx, pu8Riv, pu8KsXORLC128);

}

MS_BOOL MApi_HDMITx_GeneralCtrl_U2(void *pInstance, MS_U32 u32Cmd, MS_U8 *pu8Buf, MS_U32 u32BufSize)
{
    return TRUE;
}

inline MS_BOOL MApi_HDMITx_ColorandRange_Transform_U2(void *pInstance, HDMITX_VIDEO_COLOR_FORMAT incolor, HDMITX_VIDEO_COLOR_FORMAT outcolor, HDMITX_QUANT_RANGE inange, HDMITX_QUANT_RANGE outrange)
{
    MS_BOOL ubRet = 0;
    pInstance = pInstance;

    ubRet = MDrv_HDMITx_ColorandRange_Transform(pInstance, (MsHDMITX_VIDEO_COLOR_FORMAT) incolor,(MsHDMITX_VIDEO_COLOR_FORMAT) outcolor, (MsHDMITX_YCC_QUANT_RANGE) inange, (MsHDMITX_YCC_QUANT_RANGE) outrange);
    return ubRet;
}

MS_BOOL MApi_HDMITx_ColorandRange_Transform(HDMITX_VIDEO_COLOR_FORMAT incolor, HDMITX_VIDEO_COLOR_FORMAT outcolor, HDMITX_QUANT_RANGE inange, HDMITX_QUANT_RANGE outrange)
{
    return MApi_HDMITx_ColorandRange_Transform_U2(pu32HDMITXInst, incolor, outcolor, inange, outrange);
}

inline MS_BOOL MApi_HDMITx_SSC_Enable_U2(void *pInstance, MS_U8 ubSSCEn)
{
    MS_BOOL ubRet = FALSE;

    ubRet = MDrv_HDMITx_SSC_Enable(pInstance, ubSSCEn);
    return ubRet;
}

MS_BOOL MApi_HDMITx_SSC_Enable(MS_U8 ubSSCEn)
{
    return MApi_HDMITx_SSC_Enable_U2(pu32HDMITXInst, ubSSCEn);
}

inline MS_U8 MApi_HDMITx_SetAVIInfoColorimetry_U2(void *pInstance, HDMITX_AVI_COLORIMETRY enColorimetry)
{
    MS_U8 ubRet = FALSE;

    ubRet = MDrv_HDMITx_SetAVIInfoColorimetry(pInstance, (MsHDMITX_COLORIMETRY) enColorimetry);
    return ubRet;
}

MS_U8 MApi_HDMITx_SetAVIInfoColorimetry(HDMITX_AVI_COLORIMETRY enColorimetry)
{
    return MApi_HDMITx_SetAVIInfoColorimetry_U2(pu32HDMITXInst, enColorimetry);
}

inline MS_U32 MApi_HDMITx_GetFullRxStatus_U2(void *pInstance)
{
    MS_U32 enRxStatus = 0;
    enRxStatus = (MS_U32) MDrv_HDMITx_GetFullRxStatus(pInstance);

    return enRxStatus;
}

HDMITX_RX_STATUS MApi_HDMITx_GetFullRxStatus(void)
{
    return MApi_HDMITx_GetFullRxStatus_U2(pu32HDMITXInst);
}

inline HDMITX_TIMING_ERROR MApi_HDMITx_CheckLegalTiming_U2(void *pInstance, HDMITX_OUTPUT_MODE eOutputMode, HDMITX_VIDEO_TIMING idx, HDMITX_VIDEO_COLOR_FORMAT incolor_fmt, HDMITX_VIDEO_COLOR_FORMAT outcolor_fmt, HDMITX_VIDEO_COLORDEPTH_VAL color_depth)
{
    HDMITX_TIMING_ERROR uiLegalStatus = 0;
    uiLegalStatus = (HDMITX_TIMING_ERROR)MDrv_HDMITx_CheckLegalTiming(pInstance, (MsHDMITX_OUTPUT_MODE)eOutputMode, (MsHDMITX_VIDEO_TIMING)idx, (MsHDMITX_VIDEO_COLOR_FORMAT)incolor_fmt, (MsHDMITX_VIDEO_COLOR_FORMAT)outcolor_fmt, (MsHDMITX_VIDEO_COLORDEPTH_VAL)color_depth);

    return uiLegalStatus;
}

HDMITX_TIMING_ERROR MApi_HDMITx_CheckLegalTiming(HDMITX_OUTPUT_MODE eOutputMode, HDMITX_VIDEO_TIMING idx, HDMITX_VIDEO_COLOR_FORMAT incolor_fmt, HDMITX_VIDEO_COLOR_FORMAT outcolor_fmt, HDMITX_VIDEO_COLORDEPTH_VAL color_depth)
{
    return MApi_HDMITx_CheckLegalTiming_U2(pu32HDMITXInst, eOutputMode, idx, incolor_fmt, outcolor_fmt, color_depth);
}

inline MS_BOOL MApi_HDMITx_Hdcp1xCompareRi_U2(void *pInstance)
{
    MS_BOOL bRet = FALSE;
    bRet = MDrv_HDMITx_Hdcp1xCompareRi();
    return bRet;
}

inline MS_BOOL MApi_HDMITx_Hdcp1xCompareRi(void)
{
    return MApi_HDMITx_Hdcp1xCompareRi_U2(pu32HDMITXInst);
}

MS_U32 MApi_HDMITx_GetPanelSize_FromEDID(HDMITX_GET_PANELSIZE_FROM_EDID *pstPanelSize)
{
    MS_U8 ubEDIDData[128] = {0};
    MS_BOOL ubRet = 0;

    ubRet = MApi_HDMITx_GetEDIDData(ubEDIDData, 0);

    if(ubEDIDData[0x15] != 0 && ubEDIDData[0x16]!= 0)
    {
        pstPanelSize->u32PanelWidth = ubEDIDData[0x15];
        pstPanelSize->u32PanelHeight = ubEDIDData[0x16];
    }
    else
    {
        pstPanelSize->u32PanelWidth = 0;
        pstPanelSize->u32PanelHeight = 0;
    }

    return ubRet;
}

inline MS_U32 MApi_HDMITx_GetTMDSStatus_U2(void *pInstance)
{
    MS_U32 u32TMDSStatus = 0;
    u32TMDSStatus = (MS_U32)MDrv_HDMITx_GetTMDSStatus(pInstance);
    return u32TMDSStatus;
}

MS_U32 MApi_HDMITx_GetTMDSStatus(HDMITX_GET_TMDS_STATUS *pstTMDSStatus)
{
    pstTMDSStatus->u32TMDSStatus = MApi_HDMITx_GetTMDSStatus_U2(pu32HDMITXInst);
    return 1;
}

inline HDMITX_VIDEO_COLOR_FORMAT Mpi_HDMITx_GetAVIInfo_ColorFmt_U2(void *pInstance)
{
    HDMITX_VIDEO_COLOR_FORMAT enOutColorFmt = HDMITX_VIDEO_COLOR_RGB444;

    enOutColorFmt = (HDMITX_VIDEO_COLOR_FORMAT)MDrv_HDMITx_GetAVIInfo_ColorFmt(pInstance);
    return enOutColorFmt;
}

MS_U32 Mpi_HDMITx_GetAVIInfo_ColorFmt(HDMITX_GET_COLOR_FMT *pstColorFmt)
{
    pstColorFmt->enColorFmt = Mpi_HDMITx_GetAVIInfo_ColorFmt_U2(pu32HDMITXInst);
    return 1;
}

inline HDMITX_VIDEO_COLORDEPTH_VAL MApi_HDMITx_GetGC_ColorDepth_U2(void *pInstance)
{
    HDMITX_VIDEO_COLORDEPTH_VAL enOutColorDepth= HDMITX_VIDEO_CD_NoID;

    enOutColorDepth = (HDMITX_VIDEO_COLORDEPTH_VAL)MDrv_HDMITx_GetGC_ColorDepth(pInstance);
    return enOutColorDepth;
}

MS_U32 MApi_HDMITx_GetGC_ColorDepth(HDMITX_GET_COLOR_DEPTH *pstColorDepth)
{
    pstColorDepth->enColorDepth = MApi_HDMITx_GetGC_ColorDepth_U2(pu32HDMITXInst);
    return 1;
}

inline HDMITX_EDID_QUANT_RANGE MApi_HDMITx_CheckEDIDQuantizationRange_U2(void *pInstance, HDMITX_VIDEO_TIMING idx, HDMITX_VIDEO_COLOR_FORMAT outcolor_fmt)
{
    HDMITX_EDID_QUANT_RANGE eOutRange = HDMITX_EDID_QUANT_LIMIT;

    eOutRange = (HDMITX_EDID_QUANT_RANGE)MDrv_HDMITx_CheckEDIDQuantizationRange(pInstance, (MsHDMITX_VIDEO_TIMING)idx, (MsHDMITX_VIDEO_COLOR_FORMAT)outcolor_fmt);

    return eOutRange;
}

HDMITX_EDID_QUANT_RANGE MApi_HDMITx_CheckEDIDQuantizationRange(HDMITX_VIDEO_TIMING idx, HDMITX_VIDEO_COLOR_FORMAT outcolor_fmt)
{
    return MApi_HDMITx_CheckEDIDQuantizationRange_U2(pu32HDMITXInst, idx, outcolor_fmt);
}

MS_BOOL MApi_HDMITx_GeneralCtrl(MS_U32 u32Cmd, void *pu8Buf, MS_U32 u32BufSize)
{
    if (pu32HDMITXInst == NULL)
    {
        if (_HDMITXOpen(pu32HDMITXInst) != TRUE)
        {
            CamOsPrintf("%s Open HDMITX failed\n", __FUNCTION__);
            return FALSE;
        }
    }

    switch(u32Cmd)
    {
        case HDMITX_CMD_COLOR_AND_RANGE_TRANSFORM:
        {
            if (u32BufSize == sizeof(HDMITX_COLOR_AND_RANGE_TRANSFORM_PARAMETERS))
            {
                    HDMITX_COLOR_AND_RANGE_TRANSFORM_PARAMETERS *HDMITXArgs = (HDMITX_COLOR_AND_RANGE_TRANSFORM_PARAMETERS*)pu8Buf;
                    HDMITXArgs->result = MApi_HDMITx_ColorandRange_Transform(HDMITXArgs->input_color, HDMITXArgs->output_color, HDMITXArgs->input_range, HDMITXArgs->output_range);
                    return HDMITXArgs->result;
            }
        }
        break;

        case HDMITX_CMD_SSC_ENABLE:
        {
            HDMITX_SSCENABLE *HDMITXArgs = (HDMITX_SSCENABLE*)pu8Buf;
            HDMITXArgs->result = MApi_HDMITx_SSC_Enable(HDMITXArgs->u8SSCEn);
            return HDMITXArgs->result;
        }
        break;

        case HDMITX_CMD_SET_COLORIMETRY:
        {
            if (u32BufSize == sizeof(HDMITX_SET_COLORIMETRY))
            {
                HDMITX_SET_COLORIMETRY *HDMITXArgs = (HDMITX_SET_COLORIMETRY*)pu8Buf;
                HDMITXArgs->u8Return = MApi_HDMITx_SetAVIInfoColorimetry(HDMITXArgs->colorimetry);
                return HDMITXArgs->u8Return;
            }
        }
        break;

        case HDMITX_CMD_GET_FULL_RX_STATUS:
        {
            if (u32BufSize == sizeof(HDMITX_GET_FULL_RX_STATUS))
            {
                HDMITX_GET_FULL_RX_STATUS *HDMITXArgs = (HDMITX_GET_FULL_RX_STATUS*)pu8Buf;
                HDMITXArgs->u32RxStatus = (MS_U32) MApi_HDMITx_GetFullRxStatus();
                return HDMITXArgs->u32RxStatus;
            }
        }
        break;

        case HDMITX_CMD_TIMING_CAPABILITY_CHECK:
        {
            if (u32BufSize == sizeof(HDMITX_CHECK_LEGAL_TIMING))
            {
                HDMITX_CHECK_LEGAL_TIMING *HDMITXArgs = (HDMITX_CHECK_LEGAL_TIMING*)pu8Buf;
                HDMITXArgs->ubRet = MApi_HDMITx_CheckLegalTiming(HDMITXArgs->eOutputMode, HDMITXArgs->eTiming, HDMITXArgs->eInColor, HDMITXArgs->eOutColor, HDMITXArgs->eColorDepth);
                return HDMITXArgs->ubRet;
            }
        }
        break;

        case HDMITX_CMD_HDCP1XTX_CHK_RI:
        {
            return MApi_HDMITx_Hdcp1xCompareRi();
        }
        break;

        case HDMITX_CMD_GET_PANELSIZE_FROM_EDID:
        {
            if (u32BufSize == sizeof(HDMITX_GET_PANELSIZE_FROM_EDID))
            {
                HDMITX_GET_PANELSIZE_FROM_EDID *HDMITXArgs = (HDMITX_GET_PANELSIZE_FROM_EDID*)pu8Buf;
                HDMITXArgs->u32Ret = MApi_HDMITx_GetPanelSize_FromEDID(HDMITXArgs);
                return (MS_BOOL)HDMITXArgs->u32Ret;
            }
        }
        break;

        case HDMITX_CMD_GET_TMDS_STATUS:
        {
            if (u32BufSize == sizeof(HDMITX_GET_TMDS_STATUS))
            {
                HDMITX_GET_TMDS_STATUS *HDMITXArgs = (HDMITX_GET_TMDS_STATUS*)pu8Buf;
                HDMITXArgs->u32Ret = MApi_HDMITx_GetTMDSStatus(HDMITXArgs);
                return (MS_BOOL)HDMITXArgs->u32Ret;
            }
        }
        break;

        case HDMITX_CMD_GET_COLOR_FORMAT:
        {
            if (u32BufSize == sizeof(HDMITX_GET_COLOR_FMT))
            {
                HDMITX_GET_COLOR_FMT *HDMITXArgs = (HDMITX_GET_COLOR_FMT*)pu8Buf;
                HDMITXArgs->u32Ret = Mpi_HDMITx_GetAVIInfo_ColorFmt(HDMITXArgs);
                return (MS_BOOL)HDMITXArgs->u32Ret;
            }
        }
        break;

        case HDMITX_CMD_GET_COLOR_DEPTH:
        {
            if (u32BufSize == sizeof(HDMITX_GET_COLOR_DEPTH))
            {
                HDMITX_GET_COLOR_DEPTH *HDMITXArgs = (HDMITX_GET_COLOR_DEPTH*)pu8Buf;
                HDMITXArgs->u32Ret = MApi_HDMITx_GetGC_ColorDepth(HDMITXArgs);
                return (MS_BOOL)HDMITXArgs->u32Ret;
            }
        }
        break;

        case HDMITX_CMD_CHECK_EDID_QUANTIZATION_RANGE:
        {
            if (u32BufSize == sizeof(HDMITX_CHECK_EDID_QUAN_RANGE))
            {
                HDMITX_CHECK_EDID_QUAN_RANGE *HDMITXArgs = (HDMITX_CHECK_EDID_QUAN_RANGE*)pu8Buf;
                HDMITXArgs->u8Return = MApi_HDMITx_CheckEDIDQuantizationRange(HDMITXArgs->eTiming, HDMITXArgs->eOutColor);

                return TRUE;
            }
        }
        break;

        default:
        {
            CamOsPrintf("MApi_HDMITx_GeneralCtrl with unknow command\r\n");
        }
        break;
    }

    return FALSE;
}
