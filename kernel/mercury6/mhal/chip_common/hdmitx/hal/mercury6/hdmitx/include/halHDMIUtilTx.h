#ifndef _CHIP_COMMON_HDMITX_HAL_MERCURY6_HDMITX_INCLUDE_HALHDMIUTILTX_H_
#define _CHIP_COMMON_HDMITX_HAL_MERCURY6_HDMITX_INCLUDE_HALHDMIUTILTX_H_

#include "../../../../../../include/common/mhal_common.h"

typedef struct
{
    MS_U32 bank;
    MS_U16 address;
    MS_U16 mask;
    MS_U16 value;
} MSTHDMITX_REG_TYPE;

typedef enum
{
    E_SCDC_SINK_VER_IDX = 1,
    E_SCDC_SRC_VER_IDX = 2,
    E_SCDC_UPDATE_0_IDX = 16,
    E_SCDC_UPDATE_1_IDX = 17,
    E_SCDC_TMDS_CONFIG_IDX = 32,
    E_SCDC_SCRAMBLE_STAT_IDX = 33,
    E_SCDC_CONFIG_0_IDX = 48,
    E_SCDC_STATFLAG_0_IDX = 64,
    E_SCDC_STATFLAG_1_IDX = 65,
    E_SCDC_ERR_DET_START_IDX = 80,
    E_SCDC_ERR_DET_CHKSUM_IDX = 86,
    E_SCDC_TEST_CONFIG_0_IDX = 192,
    E_SCDC_MANUFACTURER_OUI_IDX = 208,
    E_SCDC_DEVICE_ID_IDX = 211,
    E_SCDC_MANUFACTURER_SPEC_IDX = 222,
} enMsHDMITX_SCDC_FIELD_OFFSET_LIST;

void MHal_HDMITx_SetIOMapBase(MS_VIRT u32Base, MS_VIRT u32PMBase, MS_VIRT u32CoproBase);

MS_BOOL MHal_HDMITx_Rx74WriteByte(MS_U8 addr, MS_U8 value);

MS_BOOL MHal_HDMITx_Rx74ReadByte(MS_U8 addr, MS_U8 *pBuf);

MS_BOOL MHal_HDMITx_Rx74WriteBytes(MS_U8 addr, MS_U16 len, MS_U8 *buf);

MS_BOOL MHal_HDMITx_Rx74ReadBytes(MS_U8 addr, MS_U16 len, MS_U8 *buf);

MS_BOOL MHal_HDMITx_EdidReadBlock(MS_U8 num, MS_U8 *buf);

MS_U16 MHal_HDMITx_Read(MS_U32 bank, MS_U16 address);

MS_U8 MHal_HDMITx_ReadByte(MS_U32 bank, MS_U16 address);

void MHal_HDMITx_Write(MS_U32 bank, MS_U16 address, MS_U16 reg_data);

void MHal_HDMITx_Mask_Write(MS_U32 bank, MS_U16 address, MS_U16 reg_mask, MS_U16 reg_data);

void MHal_HDMITx_Mask_WriteByte(MS_U32 bank, MS_U16 address, MS_U8 reg_mask, MS_U8 reg_data);

void MHal_HDMITx_UtilDebugEnable(MS_BOOL benable);

MS_U32 MHal_HDMITx_GetDDCDelayCount(void);

void MHal_HDMITx_SetDDCDelayCount(MS_U32 u32Delay);

MS_BOOL MHal_HDMITx_AdjustDDCFreq(MS_U32 u32Speed_K);

MS_BOOL Mhal_HDMITx_GetSwI2cEn(void);

MS_U8 Mhal_HDMITx_GetSwI2cSdaPin(void);

MS_U8 Mhal_HDMITx_GetSwI2cSclPin(void);

#endif
