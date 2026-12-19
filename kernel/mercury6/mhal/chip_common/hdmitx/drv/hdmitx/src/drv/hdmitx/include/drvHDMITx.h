#ifndef _CHIP_COMMON_HDMITX_DRV_HDMITX_SRC_DRV_HDMITX_INCLUDE_DRVHDMITX_H_
#define _CHIP_COMMON_HDMITX_DRV_HDMITX_SRC_DRV_HDMITX_INCLUDE_DRVHDMITX_H_

#include "../../../../../../../../include/common/mhal_common.h"
#include "halHDMITx.h"

typedef enum
{
    E_HDMITX_DVI = 0,
    E_HDMITX_DVI_HDCP = 1,
    E_HDMITX_HDMI = 2,
    E_HDMITX_HDMI_HDCP = 3,
} MsHDMITX_OUTPUT_MODE;

typedef enum
{
    E_HDMITX_FSM_PENDING = 0,
    E_HDMITX_FSM_VALIDATE_EDID = 1,
    E_HDMITX_FSM_PRE_TRANSMIT = 2,
    E_HDMITX_FSM_TRANSMIT = 3,
    E_HDMITX_FSM_DONE = 4,
} MDrvHDMITX_FSM_STATE;

typedef enum
{
    E_NORMAL_OUTPUT = 0,
    E_HDCP_ENCRYPTION = 1,
    E_BLUE_SCREEN = 2,
} MDrvHDMITX_UNHDCPRX_CONTROL;

typedef enum
{
    E_CHECK_NOT_READY = 0,
    E_CHECK_REVOKED = 1,
    E_CHECK_NOT_REVOKED = 2,
} MDrvHDMITX_REVOCATION_STATE;

typedef enum
{
    E_RXFail_NORMAL_OUTPUT = 0,
    E_RXFail_HDCP_ENCRYPTION = 1,
    E_RXFail_BLUE_SCREEN = 2,
} MDrvHDMITX_HDCPRXFail_CONTROL;

typedef enum
{
    E_HDMITX_HDCP_RESET = 1,
    E_HDMITX_HDCP_WAITING_ACTIVE_RX = 2,
    E_HDMITX_HDCP_CHECK_REPEATER_READY = 3,
    E_HDMITX_HDCP_CHECK_R0 = 4,
    E_HDMITX_HDCP_AUTH_DONE = 5,
    E_HDMITX_HDCP_AUTH_FAIL = 6,
    E_HDMITX_HDCP_RX_IS_NOT_VALID = 0,
    E_HDMITX_HDCP_RX_IS_VALID = 16,
    E_HDMITX_HDCP_RX_KEY_FAIL = 32,
    E_HDMITX_HDCP_TX_KEY_FAIL = 48,
    E_HDMITX_HDCP_RX_KEY_REVOKED = 15,
    E_HDMITX_HDCP_REPEATER_TIMEOUT = 64,
    E_HDMITX_HDCP_REPEATER_READY = 80,
    E_HDMITX_HDCP_REPEATER_NOT_READY = 96,
    E_HDMITX_HDCP_REPEATER_VALID = 112,
    E_HDMITX_HDCP_REPEATER_SHA1_FAIL = 128,
    E_HDMITX_HDCP_REPEATER_SHA1_PASS = 144,
    E_HDMITX_HDCP_SYNC_RI_FAIL = 192,
    E_HDMITX_HDCP_SYNC_RI_PASS = 208,
} MsHDMITX_HDCP_AUTH_STATUS;

typedef enum
{
    HDCP14Tx_MainState_A0 = 0,
    HDCP14Tx_MainState_A1andA2 = 1,
    HDCP14Tx_MainState_A3 = 3,
    HDCP14Tx_MainState_A4 = 4,
    HDCP14Tx_MainState_A5 = 5,
    HDCP14Tx_MainState_A6 = 6,
    HDCP14Tx_MainState_A7 = 7,
    HDCP14Tx_MainState_A8 = 8,
    HDCP14Tx_MainState_A9 = 9,
} enHDCP14Tx_MainStates;

typedef enum
{
    HDCP14Tx_SubFSM_IDLE = 0,
    HDCP14Tx_SubFSM_ExchangeKSV = 1,
    HDCP14Tx_SubFSM_VerifyBksv = 2,
    HDCP14Tx_SubFSM_Computation = 3,
    HDCP14Tx_SubFSM_CheckR0 = 4,
    HDCP14Tx_SubFSM_AuthDone = 5,
    HDCP14Tx_SubFSM_PollingRdyBit = 6,
    HDCP14Tx_SubFSM_AuthWithRepeater = 7,
    HDCP14Tx_SubFSM_CheckRi = 8,
    HDCP14Tx_SubFSM_AuthFail = 9,
} enHDCP14Tx_SubStates;

typedef struct
{
    MS_BOOL hdcp_Rx_valid;
    enHDCP14Tx_MainStates hdcp14tx_MainState;
    enHDCP14Tx_SubStates hdcp14tx_SubState;
    enHDCP14Tx_SubStates hdcp14tx_PreSubState;
    MS_BOOL hdmitx_HdcpUseInternalKey_flag;
    MS_BOOL hdmitx_HdcpStartAuth_flag;
    MS_BOOL hdmitx_HdcpAuthDone_flag;
    MS_BOOL hdmitx_HdcpCheckRepeater_flag;
    MsHDMITX_HDCP_AUTH_STATUS hdmitx_HDCPAuth_Status;
    MDrvHDMITX_UNHDCPRX_CONTROL hdmitx_unHDCPRx_Control;
    MDrvHDMITX_HDCPRXFail_CONTROL hdmitx_HDCPRxFail_Control;
    MS_U8 hdcp_srmlist[5116];
    MS_U8 hdcp_revocationlist[5068];
    MS_BOOL revocationlist_ready;
    MS_U8 revocation_size;
    MDrvHDMITX_REVOCATION_STATE revocation_state;
    MS_U8 HDCP_AKSV[5];
    MS_U8 HDCP_BKSV[5];
    MS_U8 ucBStatus[2];
    MS_BOOL HDCP_74_check;
    MS_U32 u32AlignDummy;
} __attribute__((packed)) MDrvHdcpTx_PARAMETER_LIST;

enum enCEA_DATABLK_TAG_CODE
{
    CEATag_Reserved_0 = 0,
    CEATag_AudioBlk = 1,
    CEATag_VideoBlk = 2,
    CEATag_VendorSpecific = 3,
    CEATag_SpeakerAlloc = 4,
    CEATag_VESA_DTCBlk = 5,
    CEATag_Reserved_1 = 6,
    CEATag_UseExtTag = 7,
};

enum enCEA_DATABLK_EXT_TAG_CODE
{
    CEAExtTag_VideoCap_DB = 0,
    CEAExtTag_VSVideo_DB = 1,
    CEAExtTag_VESADisplayDev_DB = 2,
    CEAExtTag_VESAVideoTimingBlk = 3,
    CEAExtTag_ReservedHDMIVideoDB = 4,
    CEAExtTag_ColorimetryDB = 5,
    CEAExtTag_HDRStaticMetaDB = 6,
    CEAExtTag_YCbCr420VideoDB = 14,
    CEAExtTag_YCbCr420CapMapDB = 15,
    CEAExtTag_ReservedCEAMiscAudio = 16,
    CEAExtTag_VSAudioDB = 17,
    CEAExtTag_ReservedHDMIAudioDB = 18,
    CEAExtTag_InfoFrameDB = 32,
};

typedef struct
{
    MsHDMITX_AVI_VIC VideoTiming;
    MsHDMITX_EDID_3D_STRUCTURE_ALL Video3DInfo;
    MS_U32 u32AlignDummy;
} stHDMITX_RXEDID_VIDEO_INFO;

typedef struct
{
    MS_U8 EdidBlk0[128];
    MS_U8 EdidBlk1[128];
    MS_U8 ManufacturerID[3];
    MS_U8 CEADataBlkLen[8];
    MS_U8 PhyAddr[2];
    MS_BOOL SupportHdmi;
    MS_U8 HF_VSDBVerInfo;
    MS_U8 MaxTmdsCharRate;
    MS_BOOL SupportIndependView;
    MS_BOOL SupportDualView;
    MS_BOOL Support3DOsdDisparity;
    MS_BOOL SupportLTEScramble;
    MS_BOOL SupportSCDC;
    MS_BOOL SupportRR;
    MS_U8 YUV420DeepColorInfo;
    MS_BOOL AudSupportAI;
    MS_BOOL b3DPresent;
    MS_U8 b3dMultiPresent;
    MS_U8 Hdmi3DLen;
    MS_BOOL Support2D_50Hz;
    MS_BOOL Support2D_60Hz;
    MS_BOOL Support3D_50Hz;
    MS_BOOL Support3D_60Hz;
    MsHDMITX_VIDEO_COLORDEPTH_VAL ColorDepthInfo;
    MS_U8 AudioDataBlk[32];
    MS_U8 VideoDataBlk[32];
    MS_U8 VendorDataBlk[32];
    MS_U8 SpeakerAllocDataBlk[32];
    MS_U8 VESA_DTCDataBlk[32];
    MS_U8 HdmiVICList[7];
    MS_U8 HdmiVICLen;
    stHDMITX_RXEDID_VIDEO_INFO SupVidTiming[32];
    MS_U8 HDMI_VSDB[32];
    MS_U8 HDMI_VSDB_Len;
    MS_U8 HF_VSDB[32];
    MS_U8 HF_VSDB_Len;
    MS_BOOL Support420ColorFmt;
    MS_U8 YCbCr420VidDataBlk[32];
    MS_U8 YCbCr420CapMapDataBlk[32];
    MS_U8 ExtColorimetry;
    MS_BOOL bSupportHDR;
    MS_U8 HDRStaticDataBlk[32];
    MS_U8 VideoCapDataBlk;
    MS_U8 VSVideoBlk[32];
    MS_U32 u32AlignDummy;
} __attribute__((packed)) stHDMITX_RxEDID_Info;

typedef struct
{
    MS_BOOL bHDMITxTaskIdCreated;
    MS_BOOL bHDMITxEventIdCreated;
    MS_BOOL bCheckRxTimerIdCreated;
    MS_BOOL hdmitx_hdcp_flag;
    MS_BOOL hdmitx_enable_flag;
    MS_BOOL hdmitx_tmds_flag;
    MS_BOOL hdmitx_video_flag;
    MS_BOOL hdmitx_audio_flag;
    MS_BOOL hdmitx_csc_flag;
    MS_BOOL hdmitx_RB_swap_flag;
    MS_BOOL hdmitx_force_mode;
    MS_BOOL hdmitx_force_output_color;
    MS_BOOL hdmitx_AFD_override_mode;
    MS_BOOL hdmitx_edid_ready;
    MS_BOOL hdmitx_avmute_flag;
    MS_BOOL hdmitx_CECEnable_flag;
    MDrvHDMITX_FSM_STATE hdmitx_fsm_state;
    MDrvHDMITX_FSM_STATE hdmitx_fsm_prestate;
    MsHDMITX_RX_STATUS hdmitx_preRX_status;
    MsHDMITX_OUTPUT_MODE output_mode;
    MsHDMITX_OUTPUT_MODE force_output_mode;
    MsHDMITX_COLORIMETRY colorimetry;
    MsHDMITX_EXT_COLORIMETRY ext_colorimetry;
    MsHDMITX_YCC_QUANT_RANGE enYCCQuantRange;
    MSHDMITX_RGB_QUANT_RANGE enRGBQuantRange;
    MsHDMITX_VIDEO_COLORDEPTH_VAL output_colordepth_val;
    MsHDMITX_VIDEO_TIMING output_video_timing;
    MsHDMITX_VIDEO_TIMING output_video_prevtiming;
    MsHDMITX_VIDEO_COLOR_FORMAT input_color;
    MsHDMITX_VIDEO_COLOR_FORMAT output_color;
    MsHDMITX_YCC_QUANT_RANGE input_range;
    MsHDMITX_YCC_QUANT_RANGE output_range;
    MsHDMITX_VIDEO_COLOR_FORMAT force_output_color;
    MsHDMITX_VIDEO_ASPECT_RATIO output_aspect_ratio;
    MsHDMITX_VIDEO_SCAN_INFO output_scan_info;
    MsHDMITX_VIDEO_AFD_RATIO output_afd_ratio;
    MS_U8 output_activeformat_present;
    MsHDMITX_AUDIO_FREQUENCY output_audio_frequncy;
    MsHDMITX_AUDIO_CHANNEL_COUNT output_audio_channel;
    MsHDMITX_AUDIO_CODING_TYPE output_audio_type;
    MsHDMITX_ANALOG_TUNING analog_setting;
    MS_U8 ubSSCEn;
    MS_VIRT u32PMRIUBaseAddress;
    MS_U32 u32AlignDummy0;
    MS_PHY u32PMBankSize;
    MS_VIRT u32CoproRIUBase;
    MS_U32 u32AlignDummy1;
    MS_BOOL hdmitx_bypass_flag;
    stHDMITX_RxEDID_Info RxEdidInfo;
} __attribute__((packed)) MDrvHDMITX_PARAMETER_LIST;

typedef struct
{
    MS_BOOL bIsInitialized;
    MS_BOOL bIsRunning;
} MS_HDMI_TX_Status;

typedef struct
{
    MS_U8 Reserved;
} MS_HDMI_TX_INFO;

typedef struct
{
    MS_U8 tm_txcurrent;
    MS_U8 tm_pren2;
    MS_U8 tm_precon;
    MS_U8 tm_pren;
    MS_U8 tm_tenpre;
    MS_U8 tm_ten;
} drvHDMITX_ANALOG_TUNING;

typedef struct
{
    MS_U8 u8DrvCurTap1Ch0;
    MS_U8 u8DrvCurTap1Ch1;
    MS_U8 u8DrvCurTap1Ch2;
    MS_U8 u8DrvCurTap1Ch3;
    MS_U8 u8DrvCurTap2Ch0;
    MS_U8 u8DrvCurTap2Ch1;
    MS_U8 u8DrvCurTap2Ch2;
    MS_U8 u8DrvCurTap2Ch3;
    MS_U8 u8DrvCurPdRtermCh;
    MS_U8 u8DrvCurPdLdoPreDrvCh;
    MS_U8 u8DrvCurPdLdoMuxCh;
} drvHDMITX_ANALOG_DRC_CUR_CONFIG;

typedef enum
{
    E_HDMITX_TIMING_ERR_NONE = 0,
    E_HDMITX_TIMING_ERR_CFG_ERR = 1,
    E_HDMITX_TIMING_ERR_EDID_ERR = 2,
    E_HDMITX_TIMING_ERR_COLOR_FMT = 4,
    E_HDMITX_TIMING_ERR_COLOR_DEPTH = 8,
    E_HDMITX_TIMING_ERR_TIMING = 16,
    E_HDMITX_TIMING_ERR_HW_LIMIT = 32,
    E_HDMITX_TIMING_ERR_SW_LIMIT = 64,
    E_HDMITX_TIMING_ERR_SINK_LIMIT = 128,
    E_HDMITX_TIMING_ERR_MAX = 0xFFFFFFFF,
} MsHDMITX_TIMING_ERROR;

typedef enum
{
    E_HDMITX_POWER_MODE_SUSPEND = 1,
    E_HDMITX_POWER_MODE_RESUME = 2,
    E_HDMITX_POWER_MODE_MECHANICAL = 3,
    E_HDMITX_POWER_MODE_SOFT_OFF = 4,
} MsHDMITX_POWER_MODE;

extern void *pu32HDMITXInst;

MS_U32 MDrv_HDMITx_Get_Semaphore(void *pInstance);

MS_U32 MDrv_HDMITx_Release_Semaphore(void *pInstance);

MS_BOOL MDrv_HDMITx_HDCP2AccessX74(MS_U8 u8PortIdx, MS_U8 u8OffsetAddr, MS_U8 u8OpCode, MS_U8 *pu8RdBuf, MS_U8 *pu8WRBuff, MS_U16 u16RdLen, MS_U16 u16WRLen);

void MDrv_HDMITx_HDCP2TxInit(MS_U8 u8PortIdx, MS_BOOL bEnable);

void MDrv_HDMITx_HDCP2TxEnableEncryptEnable(MS_U8 u8PortIdx, MS_BOOL bEnable);

void MDrv_HDMITx_HDCP2TxFillCipherKey(MS_U8 u8PortIdx, MS_U8 *pu8Riv, MS_U8 *pu8KsXORLC128);

void MDrv_HDCPTx_SetAksv2R0Interval(MS_U32 u32Interval);

void MDrv_HDCPTx_SetUnHDCPRxCtrl(void *pInstance, MDrvHDMITX_UNHDCPRX_CONTROL enUnHDCPCtrl);

void MDrv_HDCPTx_SetHDCPRxFailCtrl(void *pInstance, MDrvHDMITX_UNHDCPRX_CONTROL enUnHDCPCtrl);

MS_BOOL MDrv_HDCPTx_GetAuthDoneFlag(void *pInstance);

void MDrv_HDCPTx_GetHdcpKey(void *pInstance, MS_BOOL useinternalkey, MS_U8 *data);

MS_BOOL MDrv_HDCPTx_GetBksv(void *pInstance, MS_U8 *pucData);

MS_BOOL MDrv_HDCPTx_GetAksv(void *pInstance, MS_U8 *pucData);

void MDrv_HDCPTx_GetRevocationKeyList(void *pInstance, MS_U8 *data, MS_U16 size);

enHDCP14Tx_SubStates MDrv_HDCPTx_GetPreState(void *pInstance);

MS_BOOL MDrv_HDCPTx_GetRxValid(void *pInstance);

MS_BOOL MDrv_HDCPTx_GetKSVList(MS_U8 *pu8Bstatus, MS_U8 *pu8KSVList, MS_U16 u16BufLen, MS_U16 *pu16KSVLength);

MS_BOOL MDrv_HDCPTx_CheckAuthFailFlag(void *pInstance);

MDrvHDMITX_REVOCATION_STATE MDrv_HDCPTx_RevocationKey_Check(void *pInstance);

MS_BOOL MDrv_HDCPTx_IsSRMSignatureValid(MS_U8 *data, MS_U32 size);

void MDrv_HDCPTx_StartAuth(void *pInstance, MS_BOOL bFlag);

MS_BOOL MDrv_HDMITx_EdidChecking(void *pInstance);

MS_BOOL MDrv_HDMITx_GetHdcpEnFlag(void *pInstance);

MS_BOOL MDrv_HDMITx_GetRxStatus(void);

MsHDMITX_RX_STATUS MDrv_HDMITx_GetFullRxStatus(void *pInstance);

MsHDMITX_VIDEO_COLORDEPTH_VAL MDrv_HDMITx_GetRxDCInfoFromEDID(void *pInstance);

MS_BOOL MDrv_HDMITx_GetEdidRdyFlag(void *pInstance);

void MDrv_HDMITx_GetRxVideoFormatFromEDID(void *pInstance, MS_U8 *pu8Buffer, MS_U8 u8BufSize);

void MDrv_HDMITx_GetDataBlockLengthFromEDID(void *pInstance, MS_U8 *pu8Length, MS_U8 u8TagCode);

void MDrv_HDMITx_GetRxAudioFormatFromEDID(void *pInstance, MS_U8 *pu8Buffer, MS_U8 u8BufSize);

MS_BOOL MDrv_HDMITx_EdidGetHDMISupportFlag(void *pInstance);

void MDrv_HDMITx_GetRxIDManufacturerName(void *pInstance, MS_U8 *pu8Buffer);

void MDrv_HDMITx_GetEDIDData(void *pInstance, MS_U8 *pu8Buffer, MS_BOOL BlockIdx);

void MDrv_HDMITx_GetRx3DStructureFromEDID(void *pInstance, MsHDMITX_VIDEO_TIMING timing, MsHDMITX_EDID_3D_STRUCTURE_ALL *p3DStructure);

MS_U32 MDrv_HDMITx_GetAudioCTS(void);

MS_BOOL MDrv_HDMITx_GetAVMUTEStatus(void *pInstance);

MDrvHDMITX_FSM_STATE MDrv_HDMITx_GetFSMState(void *pInstance);

MS_BOOL MDrv_HDMITx_GetInfo(MS_HDMI_TX_INFO *pInfo);

MS_BOOL MDrv_HDMITx_GetStatus(MS_HDMI_TX_Status *pStatus);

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

void MDrv_HDMITx_SetTMDSOnOff(void *pInstance, MS_BOOL state);

MsHDMITx_TMDS_STATUS MDrv_HDMITx_GetTMDSStatus(void *pInstance);

void MDrv_HDMITx_SetHDMITxMode(void *pInstance, MsHDMITX_OUTPUT_MODE mode);

void MDrv_HDMITx_SetDeepColorMode(void *pInstance, MsHDMITX_VIDEO_COLORDEPTH_VAL enDeepColorMode);

void MDrv_HDMITx_SetRBChannelSwap(void *pInstance, MS_BOOL state);

void MDrv_HDMITx_SetVideoOnOff(void *pInstance, MS_BOOL state);

void MDrv_HDMITx_SetColorFormat(void *pInstance, MsHDMITX_VIDEO_COLOR_FORMAT enInColor, MsHDMITX_VIDEO_COLOR_FORMAT enOutColor);

MS_BOOL MDrv_HDMITx_ColorandRange_Transform(void *pInstance, MsHDMITX_VIDEO_COLOR_FORMAT incolor, MsHDMITX_VIDEO_COLOR_FORMAT outcolor, MsHDMITX_YCC_QUANT_RANGE inange, MsHDMITX_YCC_QUANT_RANGE outrange);

void MDrv_HDMITx_SetAVMUTE(void *pInstance, MS_BOOL bflag);

void MDrv_HDMITx_Set_VS_InfoFrame(void *pInstance, MsHDMITX_VIDEO_VS_FORMAT enVSFmt, MsHDMITX_VIDEO_4k2k_VIC enVid4K2KVic, MsHDMITX_VIDEO_3D_STRUCTURE enVid3DStruct);

void MDrv_HDMITx_SetVideoOutputMode(void *pInstance, MsHDMITX_VIDEO_TIMING enVidTiming);

void MDrv_HDMITx_SetVideoOutputAsepctRatio(void *pInstance, MsHDMITX_VIDEO_ASPECT_RATIO enOutputAR);

void MDrv_HDMITx_SetVideoOutputOverscan_AFD(void *pInstance, MS_U8 ucA0, MS_BOOL bAFDOverwrite, MsHDMITX_VIDEO_SCAN_INFO enScanInfo, MsHDMITX_VIDEO_AFD_RATIO enAFDRatio);

void MDrv_HDMITx_SetAudioOnOff(void *pInstance, MS_BOOL state);

void MDrv_HDMITx_SetAudioFrequency(void *pInstance, MsHDMITX_AUDIO_FREQUENCY enAudFreq);

void MDrv_HDMITx_SetAudioChCnt(void *pInstance, MsHDMITX_AUDIO_CHANNEL_COUNT enChCnt);

void MDrv_HDMITx_SetAudioFmt(void *pInstance, MsHDMITX_AUDIO_CODING_TYPE enAudFmt);

void MDrv_HDMITx_SetAudioSourceFormat(MsHDMITX_AUDIO_SOURCE_FORMAT fmt);

void MDrv_HDMITx_SetHDCPOnOff(void *pInstance, MS_BOOL state);

MS_BOOL MDrv_HDMITx_SetDbgLevel(MS_U16 u16DbgSwitch);

void MDrv_HDMITx_SetHPDGpioPin(MS_U8 u8pin);

void MDrv_HDMITx_SetCECOnOff(void *pInstance, MS_BOOL bflag);

void MDrv_HDMITx_SetAVIInfoExtColorimetry(void *pInstance, MsHDMITX_EXT_COLORIMETRY enExtColorimetry, MsHDMITX_YCC_QUANT_RANGE enYccQuantRange);

MS_U8 MDrv_HDMITx_SetAVIInfoColorimetry(void *pInstance, MsHDMITX_COLORIMETRY enColorimetry);

MS_BOOL MDrv_HDMITx_GetCECStatus(void *pInstance);

void MDrv_HDMITx_Power_OnOff(MS_BOOL bEnable);

void MDrv_HDMITx_TurnOnOff(void *pInstance, MS_BOOL state);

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

MS_BOOL MDrv_HDMITx_IsSupportDVIMode(void);

MS_BOOL MDrv_HDMITx_IsSupportHDCP(void);

MS_U32 MDrv_HDMITx_SetPowerState(void *pInstance, MsHDMITX_POWER_MODE u16PowerState);

void MDrv_HDMITx_DisableTMDSCtrl(MS_BOOL bFlag);

void MDrv_HDMITx_DisableAvMuteCtrl(MS_BOOL bFlag);

void MDrv_HDMITx_Exhibit(void *pInstance);

MS_BOOL MDrv_HDMITxHDCPTx_Init(void *pInstance);

MS_BOOL MDrv_HDMITx_Hdcp1xCompareRi(void);

MS_BOOL MDrv_HDMITx_SSC_Enable(void *pInstance, MS_U8 ubSSCEn);

MsHDMITX_TIMING_ERROR MDrv_HDMITx_CheckLegalTiming(void *pInstance, MsHDMITX_OUTPUT_MODE eOutputMode, MsHDMITX_VIDEO_TIMING idx, MsHDMITX_VIDEO_COLOR_FORMAT incolor_fmt, MsHDMITX_VIDEO_COLOR_FORMAT outcolor_fmt, MsHDMITX_VIDEO_COLORDEPTH_VAL color_depth);

MsHDMITX_VIDEO_COLOR_FORMAT MDrv_HDMITx_GetAVIInfo_ColorFmt(void *pInstance);

MsHDMITX_VIDEO_COLORDEPTH_VAL MDrv_HDMITx_GetGC_ColorDepth(void *pInstance);

MsHDMITX_EDID_QUANT_RANGE MDrv_HDMITx_CheckEDIDQuantizationRange(void *pInstance, MsHDMITX_VIDEO_TIMING idx, MsHDMITX_VIDEO_COLOR_FORMAT outcolor_fmt);

MS_BOOL MDrv_HDMITx_SetClk(void *pInstance, MS_BOOL *pbEn, MS_U32 *pu32ClkRate, MS_U32 u32Size);

MS_BOOL MDrv_HDMITx_GetClk(void *pInstance, MS_BOOL *pbEn, MS_U32 *pu32ClkRate, MS_U32 u32Size);

#endif
