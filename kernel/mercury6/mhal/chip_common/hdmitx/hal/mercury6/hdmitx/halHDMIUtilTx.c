#include "../../../../../include/common/mhal_common.h"
#include "include/halHDMIUtilTx.h"
#include "../../../drv/hdmitx/inc/drv_hdmitx_os.h"
#include "cam_os_wrapper.h"

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif

#define DBG_HDMIUTIL(_f)            do { if (bDebugUtilFlag & TRUE) { (_f); } } while (0)

#define I2C_ACKNOWLEDGE             0
#define I2C_NON_ACKNOWLEDGE         1
#define I2C_ACCESS_DUMMY_TIME       3

#define I2C_DEVICE_ADR_WRITE(adr)   ((adr) & 0xFE)
#define I2C_DEVICE_ADR_READ(adr)    ((adr) | 0x01)

#define i2cSetSCL(x)                DrvHdmitxOsSetGpioValue(gu8SwI2cSclPin, x)
#define i2cSetSDA(x)                DrvHdmitxOsSetGpioValue(gu8SwI2cSdaPin, x)
#define i2cSDA_PIN_STATUS()         DrvHdmitxOsGetGpioValue(gu8SwI2cSdaPin)

#define HDMITX_EDID_ADDR            0xA0
#define HDMITX_EDID_SEGMENT_ADDR    0x60
#define HDMITX_SCDC_ADDR            0xA8

#define HDMITX_REG(bank, addr)      (*((volatile MS_U16 *)(unsigned long)(_gPM_MapBase + ((bank) << 1) + ((addr) << 2))))
#define HDMITX_REG8(bank, addr)     (*((volatile MS_U8 *)(unsigned long)(_gPM_MapBase + ((bank) << 1) + (((addr) & ~1) << 1) + ((addr) & 1))))

enum _I2cIoTransType
{
    I2C_TRANS_READ = 0,
    I2C_TRANS_WRITE = 1,
};

typedef enum _I2cIoTransType I2cIoTransType;

extern MS_BOOL g_bDisableRegWrite;

void i2c_Delay(void);
void i2cSetSCL_Chk(MS_U8 bSet);
void i2cSetSDA_Chk(MS_U8 bSet);
void i2cSetSDA_Input(void);
MS_BOOL i2c_Start(void);
void i2c_Stop(void);
MS_U8 i2c_ReceiveByte(MS_U16 bAck);
MS_BOOL i2c_SendByte(MS_U8 uc_val);
MS_BOOL i2c_AccessStart(MS_U8 ucSlaveAdr, I2cIoTransType trans_t);
MS_BOOL i2cBurstReadBytes(MS_U8 ucSlaveAdr, MS_U8 ucSubAdr, MS_U8 *pBuf, MS_U16 ucBufLen);
MS_BOOL i2cBurstWriteBytes(MS_U8 ucSlaveAdr, MS_U8 ucSubAdr, MS_U8 *pBuf, MS_U16 ucBufLen);
MS_BOOL i2cReadByte(MS_U8 ucSlaveAdr, MS_U8 ucSubAdr, MS_U8 *pBuf);
MS_BOOL i2cWriteByte(MS_U8 ucSlaveAdr, MS_U8 ucSubAdr, MS_U8 uc_val);
MS_BOOL _MHal_HDMITx_EdidReadBytes(MS_U8 addr, MS_U8 len, MS_U8 *buf);
MS_BOOL _MHal_HDMITx_EdidSetSegment(MS_U8 value);
void MHal_HDMITx_RegsTbl_Write(MSTHDMITX_REG_TYPE *pTable, MS_U8 num);
MS_U16 MHal_HDMITxPM_Read(MS_U32 bank, MS_U16 address);
void MHal_HDMITxPM_Write(MS_U32 bank, MS_U16 address, MS_U16 reg_data);
void MHal_HDMITxPM_Mask_Write(MS_U32 bank, MS_U16 address, MS_U16 reg_mask, MS_U16 reg_data);
MS_BOOL MHal_HDMITx_HDCPKeyReadByte(MS_U32 u32Addr, MS_U8 *pu8Buf, MS_U32 u32Size);
void Mhal_HDMITx_SCDCSetTmdsConfig(MS_BOOL bClkRatio, MS_BOOL bScrambleEn);
MS_BOOL Mhal_HDMITx_SCDCAccessField(enMsHDMITX_SCDC_FIELD_OFFSET_LIST enField, MS_BOOL bReadAction, MS_U8 *pucData, MS_U8 ucLen);

MS_VIRT _gHDMITx_MapBase = 0;
MS_VIRT _gPM_MapBase = 0xFD000000;
MS_VIRT _gCoproBase = 0;

static MS_BOOL bDebugUtilFlag = FALSE;

static MS_U32 u32DDCDelayCount = 1200;

MS_U8 gu8SwI2cSdaPin = 88;
MS_U8 gu8SwI2cSclPin = 87;
MS_BOOL gbSwI2cEn = TRUE;

void i2c_Delay(void)
{
    volatile MS_U32 i = u32DDCDelayCount;

    while (i--)
    {
        __asm__ __volatile__("mov r0, r0");
    }
}

void i2cSetSCL_Chk(MS_U8 bSet)
{
    DrvHdmitxOsSetGpioValue(gu8SwI2cSclPin, bSet);
}

void i2cSetSDA_Chk(MS_U8 bSet)
{
    DrvHdmitxOsSetGpioValue(gu8SwI2cSdaPin, bSet);
}

void i2cSetSDA_Input(void)
{
    DrvHdmitxOsGetGpioValue(gu8SwI2cSdaPin);
}

MS_BOOL i2c_Start(void)
{
    MS_BOOL bStatus = TRUE;
    MS_U32 u32OldIntr;

    u32OldIntr = DrvHdmitxOsDisableAllInterrupts();

    i2cSetSDA_Chk(1);
    i2c_Delay();
    i2cSetSCL_Chk(1);
    i2c_Delay();

    i2cSetSDA(0);
    i2c_Delay();
    i2cSetSCL(0);
    i2c_Delay();

    DrvHdmitxOsRestoreAllInterrupts(u32OldIntr);

    return bStatus;
}

void i2c_Stop(void)
{
    MS_U32 u32OldIntr;

    u32OldIntr = DrvHdmitxOsDisableAllInterrupts();

    i2cSetSCL(0);
    i2c_Delay();
    i2cSetSDA(0);
    i2c_Delay();
    i2cSetSCL_Chk(1);
    i2c_Delay();
    i2cSetSDA_Chk(1);
    i2c_Delay();

    DrvHdmitxOsRestoreAllInterrupts(u32OldIntr);
}

MS_U8 i2c_ReceiveByte(MS_U16 bAck)
{
    MS_U8 ucReceive = 0;
    MS_U8 ucMask = 0x80;
    MS_U32 u32OldIntr;

    u32OldIntr = DrvHdmitxOsDisableAllInterrupts();

    i2cSetSDA_Input();
    i2c_Delay();

    while (ucMask)
    {
        i2cSetSCL_Chk(1);
        i2c_Delay();

        if (i2cSDA_PIN_STATUS() == 1)
        {
            ucReceive |= ucMask;
        }
        i2cSetSCL_Chk(0);
        i2c_Delay();

        ucMask >>= 1;
    }

    if (bAck)
    {
        i2cSetSDA_Chk(I2C_ACKNOWLEDGE);
    }
    else
    {
        i2cSetSDA_Chk(I2C_NON_ACKNOWLEDGE);
    }

    i2c_Delay();
    i2cSetSCL_Chk(1);
    i2c_Delay();
    i2cSetSCL(0);
    i2c_Delay();

    DrvHdmitxOsRestoreAllInterrupts(u32OldIntr);

    return ucReceive;
}

MS_BOOL i2c_SendByte(MS_U8 uc_val)
{
    MS_U8 ucMask = 0x80;
    MS_U8 bAck;
    MS_U32 u32OldIntr;

    u32OldIntr = DrvHdmitxOsDisableAllInterrupts();

    while (ucMask)
    {
        if (uc_val & ucMask)
        {
            if (ucMask == 0x01)
            {
                i2cSetSDA_Input();
            }
            else
            {
                i2cSetSDA_Chk(1);
            }
        }
        else
        {
            i2cSetSDA_Chk(0);
        }

        i2c_Delay();
        i2cSetSCL_Chk(1);
        i2c_Delay();
        i2cSetSCL_Chk(0);
        i2c_Delay();

        ucMask >>= 1;
    }

    i2cSetSDA_Input();
    i2c_Delay();
    i2cSetSCL_Chk(1);
    i2c_Delay();
    bAck = i2cSDA_PIN_STATUS();
    i2cSetSCL(0);
    i2c_Delay();

    DrvHdmitxOsRestoreAllInterrupts(u32OldIntr);

    return bAck;
}

MS_BOOL i2c_AccessStart(MS_U8 ucSlaveAdr, I2cIoTransType trans_t)
{
    MS_U8 ucDummy;

    if (trans_t == I2C_TRANS_READ)
    {
        ucSlaveAdr = I2C_DEVICE_ADR_READ(ucSlaveAdr);
    }
    else
    {
        ucSlaveAdr = I2C_DEVICE_ADR_WRITE(ucSlaveAdr);
    }

    ucDummy = I2C_ACCESS_DUMMY_TIME;
    while (ucDummy--)
    {
        if (i2c_Start() == FALSE)
        {
            continue;
        }

        if (i2c_SendByte(ucSlaveAdr) == I2C_ACKNOWLEDGE)
        {
            return TRUE;
        }

        DBG_HDMIUTIL(CamOsPrintf("i2c_AccessStart()::No ACK\n"));
        i2c_Stop();
        DrvHdmitxOsUsDelay(100);
    }

    return FALSE;
}

MS_BOOL i2cBurstReadBytes(MS_U8 ucSlaveAdr, MS_U8 ucSubAdr, MS_U8 *pBuf, MS_U16 ucBufLen)
{
    MS_U8 ucDummy;
    MS_BOOL result = FALSE;

    if (gbSwI2cEn)
    {
        ucDummy = I2C_ACCESS_DUMMY_TIME;
        while (ucDummy--)
        {
            if (i2c_AccessStart(ucSlaveAdr, I2C_TRANS_WRITE) == FALSE)
            {
                continue;
            }

            if (i2c_SendByte(ucSubAdr) == I2C_NON_ACKNOWLEDGE)
            {
                DBG_HDMIUTIL(CamOsPrintf("i2cBurstReadBytes()::No ACK\n"));
                continue;
            }

            if (i2c_AccessStart(ucSlaveAdr, I2C_TRANS_READ) == FALSE)
            {
                continue;
            }

            while (ucBufLen--)
            {
                *pBuf = i2c_ReceiveByte(ucBufLen);
                pBuf++;
            }

            result = TRUE;
            break;
        }

        i2c_Stop();
    }
    else
    {
        result = DrvHdmitxOsSetI2cReadBytes(ucSlaveAdr, ucSubAdr, pBuf, ucBufLen);
    }

    return result;
}
EXPORT_SYMBOL(i2cBurstReadBytes);

MS_BOOL i2cBurstWriteBytes(MS_U8 ucSlaveAdr, MS_U8 ucSubAdr, MS_U8 *pBuf, MS_U16 ucBufLen)
{
    MS_U8 ucDummy;
    MS_BOOL result = FALSE;

    if (gbSwI2cEn)
    {
        ucDummy = I2C_ACCESS_DUMMY_TIME;
        while (ucDummy--)
        {
            if (i2c_AccessStart(ucSlaveAdr, I2C_TRANS_WRITE) == FALSE)
            {
                continue;
            }

            if (i2c_SendByte(ucSubAdr) == I2C_NON_ACKNOWLEDGE)
            {
                DBG_HDMIUTIL(CamOsPrintf("i2cBurstReadBytes()::No ACK\n"));
                continue;
            }

            while (ucBufLen--)
            {
                i2c_SendByte(*pBuf);
                pBuf++;
            }

            result = TRUE;
            break;
        }

        i2c_Stop();
    }
    else
    {
        result = DrvHdmitxOsSetI2cWriteBytes(ucSlaveAdr, ucSubAdr, pBuf, ucBufLen, TRUE);
    }

    return result;
}

MS_BOOL i2cReadByte(MS_U8 ucSlaveAdr, MS_U8 ucSubAdr, MS_U8 *pBuf)
{
    return i2cBurstReadBytes(ucSlaveAdr, ucSubAdr, pBuf, 1);
}

MS_BOOL i2cWriteByte(MS_U8 ucSlaveAdr, MS_U8 ucSubAdr, MS_U8 uc_val)
{
    return i2cBurstWriteBytes(ucSlaveAdr, ucSubAdr, &uc_val, 1);
}

void MHal_HDMITx_SetIOMapBase(MS_VIRT u32Base, MS_VIRT u32PMBase, MS_VIRT u32CoproBase)
{
    _gHDMITx_MapBase = u32Base;
    _gPM_MapBase = u32PMBase;
    _gCoproBase = u32CoproBase;
}

MS_BOOL MHal_HDMITx_Rx74WriteByte(MS_U8 addr, MS_U8 value)
{
    return TRUE;
}

MS_BOOL MHal_HDMITx_Rx74ReadByte(MS_U8 addr, MS_U8 *pBuf)
{
    return TRUE;
}

MS_BOOL MHal_HDMITx_Rx74WriteBytes(MS_U8 addr, MS_U16 len, MS_U8 *buf)
{
    return TRUE;
}

MS_BOOL MHal_HDMITx_Rx74ReadBytes(MS_U8 addr, MS_U16 len, MS_U8 *buf)
{
    return TRUE;
}

MS_BOOL _MHal_HDMITx_EdidReadBytes(MS_U8 addr, MS_U8 len, MS_U8 *buf)
{
    return i2cBurstReadBytes(HDMITX_EDID_ADDR, addr, buf, len);
}

MS_BOOL _MHal_HDMITx_EdidSetSegment(MS_U8 value)
{
    MS_BOOL bRet = TRUE;

    if (gbSwI2cEn)
    {
        if (i2c_AccessStart(HDMITX_EDID_SEGMENT_ADDR, I2C_TRANS_WRITE) == FALSE)
        {
            bRet = FALSE;
            CamOsPrintf("%s %d, Start Fail\n", __FUNCTION__, 616);
        }

        if (i2c_SendByte(value) == I2C_NON_ACKNOWLEDGE)
        {
            bRet = FALSE;
            CamOsPrintf("%s %d, SendByte Fail\n", __FUNCTION__, 621);
        }
    }
    else
    {
        if (DrvHdmitxOsSetI2cWriteBytes(HDMITX_EDID_SEGMENT_ADDR, value, NULL, 0, FALSE) == FALSE)
        {
            bRet = FALSE;
            CamOsPrintf("%s %d, EdidSetSegment Fail\n", __FUNCTION__, 629);
        }
    }

    return bRet;
}
EXPORT_SYMBOL(_MHal_HDMITx_EdidSetSegment);

MS_BOOL MHal_HDMITx_EdidReadBlock(MS_U8 num, MS_U8 *buf)
{
    MS_U8 start_addr;

    start_addr = (num & 0x01) ? 0x80 : 0x00;

    if (num > 1)
    {
        if (_MHal_HDMITx_EdidSetSegment(num / 2) == FALSE)
        {
            return FALSE;
        }
    }

    if (_MHal_HDMITx_EdidReadBytes(start_addr, 128, buf) == FALSE)
    {
        return FALSE;
    }

    return TRUE;
}

MS_U16 MHal_HDMITx_Read(MS_U32 bank, MS_U16 address)
{
    return HDMITX_REG(bank, address);
}

MS_U8 MHal_HDMITx_ReadByte(MS_U32 bank, MS_U16 address)
{
    return HDMITX_REG8(bank, address);
}

void MHal_HDMITx_Write(MS_U32 bank, MS_U16 address, MS_U16 reg_data)
{
    if (g_bDisableRegWrite == TRUE)
    {
        return;
    }

    HDMITX_REG(bank, address) = reg_data;
}

void MHal_HDMITx_Mask_Write(MS_U32 bank, MS_U16 address, MS_U16 reg_mask, MS_U16 reg_data)
{
    MS_U16 reg_value;

    if (g_bDisableRegWrite == TRUE)
    {
        return;
    }

    reg_value = (HDMITX_REG(bank, address) & (~reg_mask)) | (reg_data & reg_mask);
    HDMITX_REG(bank, address) = reg_value;
}

void MHal_HDMITx_Mask_WriteByte(MS_U32 bank, MS_U16 address, MS_U8 reg_mask, MS_U8 reg_data)
{
    MS_U8 reg_value;

    if (g_bDisableRegWrite == TRUE)
    {
        return;
    }

    reg_value = (HDMITX_REG8(bank, address) & (~reg_mask)) | (reg_data & reg_mask);
    HDMITX_REG8(bank, address) = reg_value;
}

void MHal_HDMITx_RegsTbl_Write(MSTHDMITX_REG_TYPE *pTable, MS_U8 num)
{
    MS_U8 i;

    for (i = 0; i < num; i++)
    {
        if (pTable->mask != 0xFFFF)
        {
            MHal_HDMITx_Mask_Write(pTable->bank, pTable->address, pTable->mask, pTable->value);
        }
        else
        {
            MHal_HDMITx_Write(pTable->bank, pTable->address, pTable->value);
        }

        pTable++;
    }
}

MS_U16 MHal_HDMITxPM_Read(MS_U32 bank, MS_U16 address)
{
    return MHal_HDMITx_Read(bank, address);
}

void MHal_HDMITxPM_Write(MS_U32 bank, MS_U16 address, MS_U16 reg_data)
{
    MHal_HDMITx_Write(bank, address, reg_data);
}

void MHal_HDMITxPM_Mask_Write(MS_U32 bank, MS_U16 address, MS_U16 reg_mask, MS_U16 reg_data)
{
    MHal_HDMITx_Mask_Write(bank, address, reg_mask, reg_data);
}

MS_BOOL MHal_HDMITx_HDCPKeyReadByte(MS_U32 u32Addr, MS_U8 *pu8Buf, MS_U32 u32Size)
{
    return TRUE;
}

void MHal_HDMITx_UtilDebugEnable(MS_BOOL benable)
{
    bDebugUtilFlag = benable;
}

MS_U32 MHal_HDMITx_GetDDCDelayCount(void)
{
    return u32DDCDelayCount;
}
EXPORT_SYMBOL(MHal_HDMITx_GetDDCDelayCount);

void MHal_HDMITx_SetDDCDelayCount(MS_U32 u32Delay)
{
    u32DDCDelayCount = u32Delay;
}

MS_BOOL MHal_HDMITx_AdjustDDCFreq(MS_U32 u32Speed_K)
{
#define DELAY_CNT(SpeedKHz)  ((u32FactorDelay/(SpeedKHz))-((u32Parameter1+u32AdjParam)-((SpeedKHz)/u32AdjParam))+((1<<((u32Parameter2-SpeedKHz)/40))))

    MS_U32 u32FactorDelay = 50400UL;
    MS_U32 u32FactorAdjust = 11040UL;
    MS_U32 u32ParamBase1 = 130UL;
    MS_U32 u32Parameter1 = 130UL;
    MS_U32 u32Parameter2 = 440UL;
    MS_U32 u32AdjParam = 0;
    MS_U32 u32CpuSpeedMHz = 0;

    u32CpuSpeedMHz = DrvHdmitxOsGetCpuSpeedMhz();
    u32FactorDelay = u32CpuSpeedMHz * 100;
    u32FactorAdjust = (u32CpuSpeedMHz>=312)? 10000UL :13000UL;

    if (u32CpuSpeedMHz > 0)
    {
        u32AdjParam = u32FactorAdjust/u32CpuSpeedMHz;
        DBG_HDMIUTIL(CamOsPrintf("[%s][%d] u32AdjParam = 0x%X, u32CpuSpeedMHz = 0x%X \n", __FUNCTION__, 893, u32AdjParam, u32CpuSpeedMHz));
    }
    else
    {
        DBG_HDMIUTIL(CamOsPrintf("%s, Error parameter u32CpuSpeedMHz = 0x%X",__FUNCTION__, u32CpuSpeedMHz));
        return FALSE;
    }

    if (u32AdjParam == 0)
    {
        u32DDCDelayCount = 250;
        return FALSE;
    }

    u32Parameter2 = 440UL;

    if(u32CpuSpeedMHz>=1000) u32ParamBase1 = 150UL;
    else if(u32CpuSpeedMHz>=900) u32ParamBase1 = 140UL;
    else if(u32CpuSpeedMHz>=780) u32ParamBase1 = 135UL;
    else if(u32CpuSpeedMHz>=720) u32ParamBase1 = 130UL;
    else if(u32CpuSpeedMHz>=650) u32ParamBase1 = 125UL;
    else if(u32CpuSpeedMHz>=600) u32ParamBase1 = 110UL;
    else if(u32CpuSpeedMHz>=560) u32ParamBase1 = 100UL;
    else if(u32CpuSpeedMHz>=530) u32ParamBase1 = 95UL;
    else if(u32CpuSpeedMHz>=500) u32ParamBase1 = 90UL;
    else if(u32CpuSpeedMHz>=480) u32ParamBase1 = 85UL;
    else if(u32CpuSpeedMHz>=430) u32ParamBase1 = 80UL;
    else if(u32CpuSpeedMHz>=400) u32ParamBase1 = 75UL;
    else if(u32CpuSpeedMHz>=384) u32ParamBase1 = 70UL;
    else if(u32CpuSpeedMHz>=360) u32ParamBase1 = 65UL;
    else if(u32CpuSpeedMHz>=336) u32ParamBase1 = 60UL;
    else if(u32CpuSpeedMHz>=312) u32ParamBase1 = 40UL;
    else if(u32CpuSpeedMHz>=240) u32ParamBase1 = 10UL;
    else if(u32CpuSpeedMHz>=216) u32ParamBase1 = 0UL;
    else u32ParamBase1 = 0UL;
    if(u32Speed_K>=100)
    {
        u32Parameter1 = u32ParamBase1 + 250;
    }
    else if (u32Speed_K>=75)
    {
        u32Parameter1 = u32ParamBase1 + 340;
    }
    else if (u32Speed_K>=50)
    {
        u32Parameter1 = u32ParamBase1 + 560;
    }
    else
    {
        u32Parameter1 = u32ParamBase1 + 860;
    }

    DBG_HDMIUTIL(CamOsPrintf("[%s][%d] u32Speed_K = 0x%X , u32AdjParam = 0x%X \n", __FUNCTION__, 948, u32Speed_K, u32AdjParam));

    if ((u32Speed_K>0) && (u32AdjParam>0))
    {
        u32DDCDelayCount = DELAY_CNT(u32Speed_K);
        DBG_HDMIUTIL(CamOsPrintf("[%s][%d] u32DDCDelayCount = 0x%X \n", __FUNCTION__, 954, u32DDCDelayCount));
    }
    else
    {
        DBG_HDMIUTIL(CamOsPrintf("[%s][%d] Error parameter u32Speed_K = 0x%X , u32AdjParam = 0x%X",__FUNCTION__,  958, u32Speed_K, u32AdjParam));
        return FALSE;
    }
    return TRUE;
}
EXPORT_SYMBOL(MHal_HDMITx_AdjustDDCFreq);

void Mhal_HDMITx_SCDCSetTmdsConfig(MS_BOOL bClkRatio, MS_BOOL bScrambleEn)
{
    MS_U8 ucTmpVal = (bScrambleEn == TRUE)? 0x01 : 0x00;

    ucTmpVal |= ((bClkRatio == TRUE) ? 0x02 : 0x00);

    i2cBurstWriteBytes(HDMITX_SCDC_ADDR, E_SCDC_TMDS_CONFIG_IDX, &ucTmpVal, 1);
}

MS_BOOL Mhal_HDMITx_SCDCAccessField(enMsHDMITX_SCDC_FIELD_OFFSET_LIST enField, MS_BOOL bReadAction, MS_U8 *pucData, MS_U8 ucLen)
{
    if (bReadAction)
    {
        return i2cBurstReadBytes(HDMITX_SCDC_ADDR, (MS_U8)enField, pucData, ucLen);
    }
    else
    {
        return i2cBurstWriteBytes(HDMITX_SCDC_ADDR, (MS_U8)enField, pucData, ucLen);
    }
}

MS_BOOL Mhal_HDMITx_GetSwI2cEn(void)
{
    return gbSwI2cEn;
}

MS_U8 Mhal_HDMITx_GetSwI2cSdaPin(void)
{
    return gu8SwI2cSdaPin;
}

MS_U8 Mhal_HDMITx_GetSwI2cSclPin(void)
{
    return gu8SwI2cSclPin;
}
