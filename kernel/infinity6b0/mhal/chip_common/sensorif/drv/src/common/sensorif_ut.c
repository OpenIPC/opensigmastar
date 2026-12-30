#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/sensorif/mhal_sensorif_datatype.h"
#include "../../pub/drv_sensor_if.h"
#include "../../../../../include/sensorif/mhal_sensorif.h"
#include "cam_os_wrapper.h"
#include "../../inc/sensorif_ut.h"

MS_S32 MHal_SNR_SensorDisable(MHal_SNR_PAD_ID_e eSNRPADId);

void DrvSensorIfUt(const char *pCmdStr);

MS_S32 MHal_SNR_GetEarlyInitSnrInfo(MHal_SNR_PAD_ID_e eSNRPADId, Mhal_SNR_EarlyInitInfo *pInfo);

void DrvSensorIfUt(const char *pCmdStr)
{
    u32 uVar2;
    u32 local_78;
    MHalPixelFormat_e local_74;
    MHalDataPrecision_e local_70;
    MHalDataPrecision_e local_6c;
    u32 nPad;
    MHal_SNR_PAD_ID_e local_64;
    Mhal_SNR_EarlyInitInfo Info;
    char cmd[32];

    CamOsPrintf("[%s] , arg=%s\n",__FUNCTION__,pCmdStr);
    sscanf(pCmdStr,"%s",cmd);
    uVar2 = strcmp(cmd,"planemode");
    if (uVar2 == 0)
    {
        sscanf(pCmdStr,"%s %u %u",cmd,&local_64,&Info);
        MHal_SNR_SetPlaneMode(local_64,Info.eBayerID);
    }
    else
    {
        uVar2 = strcmp(cmd,"enable");
        if (uVar2 == 0)
        {
            sscanf(pCmdStr,"%s %u",cmd,&Info);
            CamOsPrintf("SensorID=%u, FpsX1000=%d\n",Info.eBayerID);
            MHal_SNR_SensorEnable(Info.eBayerID);
        }
        else
        {
            uVar2 = strcmp(cmd,"fps");
            if (uVar2 == 0)
            {
                sscanf(pCmdStr,"%s %u %u",cmd,&Info,&local_64);
                CamOsPrintf("SensorID=%u, FpsX1000=%d\n",Info.eBayerID,local_64);
                MHal_SNR_SetFPS(Info.eBayerID,local_64);
            }
            else
            {
                uVar2 = strcmp(cmd,"early_info");
                if (uVar2 == 0)
                {
                    sscanf(pCmdStr,"%s %u",cmd,&local_64);
                    MHal_SNR_GetEarlyInitSnrInfo(local_64,&Info);
                    CamOsPrintf("ImgW=%u, ImgH=%u, Fps=%u, Shutter=%u, Gain=%u \n",Info.u32Width, Info.u32Height,Info.u32FpsX1000,Info.u32ShutterUs,Info.u32GainX1024);
                    CamOsPrintf("\n");
                }
                else
                {
                    uVar2 = strcmp(cmd,"shutter");
                    if (uVar2 == 0)
                    {
                        sscanf(pCmdStr,"%s %u %u",cmd,&local_64,&Info);
                        CamOsPrintf("nCh=%u, ShutterUs=%d\n",local_64,Info.eBayerID);
                        DrvSensorSetUs(local_64,Info.eBayerID);
                    }
                    else
                    {
                        uVar2 = strcmp(cmd,"gain");
                        if (uVar2 == 0)
                        {
                            sscanf(pCmdStr,"%s %u %u",cmd,&local_64,&Info);
                            CamOsPrintf("nCh=%u, GainX1024=%d\n",local_64,Info.eBayerID);
                            DrvSensorSetGain(local_64,Info.eBayerID);
                        }
                        else
                        {
                            uVar2 = strcmp(cmd,"notify");
                            if (uVar2 == 0)
                            {
                                sscanf(pCmdStr,"%s %u %u",cmd,&local_64,&Info);
                                CamOsPrintf("nCh=%u, Stage=%u\n",local_64,Info.eBayerID);
                                DrvSensorAeNotify(local_64,Info.eBayerID);
                            }
                            else
                            {
                                uVar2 = strcmp(cmd,"i2c_read");
                                if (uVar2 == 0)
                                {
                                    sscanf(pCmdStr,"%s %u %x %u %u %x",cmd,&local_74,&local_70,&local_6c,&nPad, &local_64);
                                    CamOsPrintf("I2C Read: PAD=%u, SlaveAddr=0x%X, Fmt=A%uD%u, Reg=0x%X,",local_74, local_70,local_6c << 3,nPad << 3,local_64);
                                    CamOsPrintf("\n");
                                    Info.u32Height = 200000;
                                    Info.eBayerID = local_70;
                                    Info.ePixelDepth = local_6c;
                                    Info.u32Width = nPad;
                                    Info.u32FpsX1000 = local_64;
                                    Info.u32ShutterUs = uVar2;
                                    DrvSensorI2cRead(local_74,(SensorI2cParam *)&Info);
                                    CamOsPrintf("Data=0x%X",Info.u32ShutterUs);
                                }
                                else
                                {
                                    uVar2 = strcmp(cmd,"i2c_write");
                                    if (uVar2 == 0)
                                    {
                                        sscanf(pCmdStr,"%s %u %x %u %u %x %x",cmd,&local_78,&local_74,&local_70, &local_6c,&nPad,&local_64);
                                        CamOsPrintf("I2C Read: PAD=%u, SlaveAddr=0x%X, Fmt=A%uD%u, Reg=0x%X, Data=0x%X", local_78,local_74,local_70 << 3,local_6c << 3,nPad,local_64);
                                        CamOsPrintf("\n");
                                        Info.u32Height = 200000;
                                        Info.eBayerID = local_74;
                                        Info.ePixelDepth = local_70;
                                        Info.u32Width = local_6c;
                                        Info.u32FpsX1000 = nPad;
                                        Info.u32ShutterUs = local_64;
                                        DrvSensorI2cWrite(local_78,(SensorI2cParam *)&Info);
                                    }
                                    else
                                    {
                                        uVar2 = strcmp(cmd,"mf");
                                        if (uVar2 == 0)
                                        {
                                            sscanf(pCmdStr,"%s %u %u %u",cmd,&nPad,&local_64,&Info);
                                            MHal_SNR_SetOrien(nPad,(u8)local_64,(u8)Info.eBayerID);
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
    if (0)
    {
    }
}
