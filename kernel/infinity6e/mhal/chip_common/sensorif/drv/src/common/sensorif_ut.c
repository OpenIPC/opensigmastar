#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/sensorif/mhal_sensorif_datatype.h"
#include "../../pub/drv_sensor_if.h"
#include "../../../../../include/sensorif/mhal_sensorif.h"
#include "../../inc/sensorif_ut.h"

MS_S32 MHal_SNR_SensorDisable(MHal_SNR_PAD_ID_e eSNRPADId);

void DrvSensorIfUt(const char *pCmdStr);

MS_S32 MHal_SNR_GetEarlyInitSnrInfo(MHal_SNR_PAD_ID_e eSNRPADId, Mhal_SNR_EarlyInitInfo *pInfo);

void DrvSensorIfUt(const char *pCmdStr)
{
    u32 uVar1;
    u32 local_78;
    MHalPixelFormat_e local_74;
    MHalDataPrecision_e local_70;
    MHalDataPrecision_e local_6c;
    MHal_SNR_PAD_ID_e local_68;
    MHal_SNR_PAD_ID_e local_64;
    Mhal_SNR_EarlyInitInfo Info;
    char cmd[32];

    CamOsPrintf("[%s] , arg=%s\n", __FUNCTION__, pCmdStr);
    sscanf(pCmdStr,"%31s",cmd);
    uVar1 = strcmp(cmd,"planemode");
    if (uVar1 == 0)
    {
        sscanf(pCmdStr,"%31s %u %u",cmd,&local_64,&Info);
        MHal_SNR_SetPlaneMode(local_64,Info.eBayerID);
    }
    else
    {
        uVar1 = strcmp(cmd,"enable");
        if (uVar1 == 0)
        {
            sscanf(pCmdStr,"%31s %u",cmd,&Info);
            CamOsPrintf("SensorID=%u, FpsX1000=%d\n", Info.eBayerID);
            MHal_SNR_SensorEnable(Info.eBayerID);
        }
        else
        {
            uVar1 = strcmp(cmd,"fps");
            if (uVar1 == 0)
            {
                sscanf(pCmdStr,"%31s %u %u",cmd,&Info,&local_64);
                CamOsPrintf("SensorID=%u, FpsX1000=%d\n", Info.eBayerID, local_64);
                MHal_SNR_SetFPS(Info.eBayerID,local_64);
            }
            else
            {
                uVar1 = strcmp(cmd,"early_info");
                if (uVar1 == 0)
                {
                    sscanf(pCmdStr,"%31s %u",cmd,&local_64);
                    MHal_SNR_GetEarlyInitSnrInfo(local_64,&Info);
                    CamOsPrintf("ImgW=%u, ImgH=%u, Fps=%u, Shutter=%u, Gain=%u \n", Info.u32Width, Info.u32Height, Info.u32FpsX1000, Info.u32ShutterUs, Info.u32GainX1024);
                    CamOsPrintf("\n");
                }
                else
                {
                    uVar1 = strcmp(cmd,"shutter");
                    if (uVar1 == 0)
                    {
                        sscanf(pCmdStr,"%31s %u %u",cmd,&local_64,&Info);
                        CamOsPrintf("nCh=%u, ShutterUs=%d\n", local_64, Info.eBayerID);
                        DrvSensorSetUs(local_64,Info.eBayerID);
                    }
                    else
                    {
                        uVar1 = strcmp(cmd,"gain");
                        if (uVar1 == 0)
                        {
                            sscanf(pCmdStr,"%31s %u %u",cmd,&local_64,&Info);
                            CamOsPrintf("nCh=%u, GainX1024=%d\n", local_64, Info.eBayerID);
                            DrvSensorSetGain(local_64,Info.eBayerID);
                        }
                        else
                        {
                            uVar1 = strcmp(cmd,"notify");
                            if (uVar1 == 0)
                            {
                                sscanf(pCmdStr,"%31s %u %u",cmd,&local_64,&Info);
                                CamOsPrintf("nCh=%u, Stage=%u\n", local_64, Info.eBayerID);
                                DrvSensorAeNotify(local_64,Info.eBayerID);
                            }
                            else
                            {
                                uVar1 = strcmp(cmd,"i2c_read");
                                if (uVar1 == 0)
                                {
                                    sscanf(pCmdStr,"%31s %u %x %u %u %x",cmd,&local_74,&local_70,&local_6c,&local_68, &local_64);
                                    CamOsPrintf("I2C Read: PAD=%u, SlaveAddr=0x%X, Fmt=A%uD%u, Reg=0x%X,", local_74, local_70, local_6c << 3, local_68 << 3, local_64);
                                    CamOsPrintf("\n");
                                    Info.u32Height = 200000;
                                    Info.eBayerID = local_70;
                                    Info.ePixelDepth = local_6c;
                                    Info.u32Width = local_68;
                                    Info.u32FpsX1000 = local_64;
                                    Info.u32ShutterUs = uVar1;
                                    DrvSensorI2cRead(local_74,(SensorI2cParam *)&Info);
                                    CamOsPrintf("Data=0x%X", Info.u32ShutterUs);
                                }
                                else
                                {
                                    uVar1 = strcmp(cmd,"i2c_write");
                                    if (uVar1 == 0)
                                    {
                                        sscanf(pCmdStr,"%31s %u %x %u %u %x %x",cmd,&local_78,&local_74,&local_70, &local_6c,&local_68,&local_64);
                                        CamOsPrintf("I2C Read: PAD=%u, SlaveAddr=0x%X, Fmt=A%uD%u, Reg=0x%X, Data=0x%X", local_78, local_74, local_70 << 3, local_6c << 3, local_68, local_64);
                                        CamOsPrintf("\n");
                                        Info.u32Height = 200000;
                                        Info.eBayerID = local_74;
                                        Info.ePixelDepth = local_70;
                                        Info.u32Width = local_6c;
                                        Info.u32FpsX1000 = local_68;
                                        Info.u32ShutterUs = local_64;
                                        DrvSensorI2cWrite(local_78,(SensorI2cParam *)&Info);
                                    }
                                    else
                                    {
                                        uVar1 = strcmp(cmd,"mf");
                                        if (uVar1 == 0)
                                        {
                                            sscanf(pCmdStr,"%31s %u %u %u",cmd,&local_68,&local_64,&Info);
                                            MHal_SNR_SetOrien(local_68,local_64,Info.eBayerID);
                                        }
                                        uVar1 = strcmp(cmd,"setpos");
                                        if (uVar1 == 0)
                                        {
                                            sscanf(pCmdStr,"%31s %u %u",cmd,&local_64,&Info);
                                            CamOsPrintf("nCh=%u, nPos=%u\n", local_64, Info.eBayerID);
                                            DrvVcmSetPos(local_64,Info.eBayerID);
                                        }
                                        else
                                        {
                                            uVar1 = strcmp(cmd,"getcurpos");
                                            if (uVar1 == 0)
                                            {
                                                sscanf(pCmdStr,"%31s %u",cmd,&local_64);
                                                DrvVcmGetCurPos(local_64,&Info.eBayerID);
                                                CamOsPrintf("nCh=%u, CurPos=%u\n", local_64, Info.eBayerID);
                                            }
                                            else
                                            {
                                                uVar1 = strcmp(cmd,"getposrange");
                                                if (uVar1 == 0)
                                                {
                                                    sscanf(pCmdStr,"%31s %u",cmd,&local_68);
                                                    DrvVcmGetMinMaxPos(local_68,&local_64,&Info.eBayerID);
                                                    CamOsPrintf("nCh=%u, min Pos=%u, max Pos=%u\n", local_68, local_64, Info.eBayerID);
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
