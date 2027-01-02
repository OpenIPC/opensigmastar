#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/uaccess.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>
#include <linux/device.h>
#include <linux/of.h>
#include "cam_os_wrapper.h"
#include "../../../common/mhal_common.h"
#include "../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../common/mhal_earlyinit_para.h"
#include "../../../common/hal_isp_cmdq_if.h"
#include "../../inc/isplog.h"
#include "../../pub/libcamera.h"
#include "../../pub/ispmid_io.h"
#include "../../../mload/hal/infinity6e/inc/hal_mload.h"
#include "../../../mload/drv/pub/mdrv_mload.h"
#include "../../../ispalgo/hal/infinity6e/inc/camalgo/iq_apiset.h"
#include "../../../cus3a/drv/pub/cus3a_common.h"
#include "../../../isp/hal/infinity6e/pub/hal_isp_af.h"
#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_3dnr0.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_3dnr2.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_3dnr3.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_3dnr4.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_3dnr5.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_af.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_af1.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_alsc.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_bnr.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_bpfc.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_ci.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_ct_spk.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_decomp.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_dpc.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_gain0.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_gain1.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_gnr0.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_gnr1.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_hdr.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_log.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_lsc.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_pxl0.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_pxl1.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_rgbir.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_shp.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_sta.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_wdr0.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_wdr1.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_yee0.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_yee1.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_yee2.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_yuv.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp0.h"
#include "../../../isp/hal/infinity6e/pub/hal_isp.h"
#include "../../../isp/hal/infinity6e/pub/hal_isp_shadow.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../isp/drv/pub/drv_isp.h"
#include "../../../ispalgo/drv/pub/drv_ms_rwcfg.h"
#include "../../../ispalgo/drv/pub/isp_3a_if.h"
#include "../../../sensorif/drv/pub/drv_sensor_if.h"
#include "../../inc/isp_utility.h"
#include "../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../inc/libcamera_private.h"
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "../../../ispalgo/hal/infinity6e/pub/mi_isp_iq_datatype.h"
#include "cam_fs_wrapper.h"

void IspMidEarlyInit(void);
void CameraFinalRelease(void);
MLOAD_HANDLE CameraDebugGetMloadHandle(void);
u8 IspMid_IsFrameMode(CameraMode_e eMode);
int CameraAllocDmaBuffer(void *ptMemAlloc, char *pName, u32 nReqSize, u32 *pPhysAddr, u32 *pVirtAddr, u32 *pMiuAddr, u8 bCache);
int CameraISP_ImageStoreEnable(u32 u32Channel, u32 u32Enable, u32 u32PhysicalAddr, u32 u32Width, u32 u32Height, u32 u32Node);
int CameraIsp_HdrPipeAllocateBuffer(u32 nPipe, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
u8 CameraIsp_MaskVifInput(CameraMode_e eRunningMode, u32 nPipe, u8 u8MaskEn);
void CameraConfig_VIF_Pattern_Gen_Interface(MS_BOOL bVifPatModeEn, u32 u32Width, u32 u32Height);
unsigned int DrvIsp_GetIrqsCnt(unsigned int nId);
int CameraIsp_CaptureRawImage(u32 u32nChannel, u32 u32Pipe, u32 u32PhysicalAddress);
void IspMidRegWM(MHAL_CMDQ_CmdqInterface_t *pCmqInterface_t, u32 uBank, u32 uOffset, u16 uVal, u16 Mask);
int CameraOpen(CameraMode_e eMode);
void CameraClose(void);

extern MHAL_CMDQ_Mmap_Info_t gCmdqTestMmapInfo;

typedef enum
{
    E_ISP_INIT_DEINIT = 0,
    E_ISP_INIT_BY_CREATE = 1,
    E_ISP_INIT_TYPE = 2,
} DrvIspInitType_e;

typedef struct
{
    struct miscdevice ispmid_dev;
    struct device *sysfs_dev;
} ispmid_data;

u32 IspGetRiuAddrBase(void);
u32 GetMiuSelBoundry(void);
const char *_GetIspRootPath(void);
static int ispmid_open(struct inode *inode, struct file *fp);
static int ispmid_release(struct inode *inode, struct file *fp);
static ssize_t ispmid_fread(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t ispmid_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos);
void CameraCmdqAllocateBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);
void CameraCmdqReleaseBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);
int CameraCmdqGetVpeCmdqService(void);
void CameraCmdqReleaseVpeCmdqService(void);
static long int ispmid_ioctl(struct file *fp, unsigned int cmd, long unsigned int arg);
static ssize_t ispmid_info_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ispmid_sclen_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ispmid_sclen_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
static ssize_t ispmid_isproot_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ispmid_isproot_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
int ispmid_create_attr_file(struct device *dev);
static int mstar_ispmid_probe(struct platform_device *pdev);
static int mstar_ispmid_remove(struct platform_device *pdev);
static int ispmid_suspend(struct platform_device *pdev, pm_message_t state);
static int ispmid_resume(struct platform_device *pdev);
struct file *OpenFile(char *path, int flag, int mode);
int ReadFile(struct file *fp, char *buf, int readlen);
int WriteFile(struct file *fp, char *buf, int writelen);
int CloseFile(struct file *fp);
int CameraReadIqData(int nCh, void *pBuf, unsigned int nBufSize);
int IspMid_Driver_Init(void);
void IspMid_Driver_Exit(void);

extern IspMidHandle_t g_tIspMidHandler;
extern unsigned int g_nIspSkipFuncFlag;

static int Major;
static dev_t dev_no;
static dev_t dev;

int ispsclttl;
static char g_IspRoot[128];

module_param(ispsclttl, int, 0660);

u32 IspGetRiuAddrBase(void)
{
    return 0xFD000000;
}

u32 GetMiuSelBoundry(void)
{
    return 0x80000000;
}

const char *_GetIspRootPath(void)
{
    return g_IspRoot;
}

static const struct of_device_id mstar_ispmid_of_match[2] = {{"", "", "sstar,ispmid"}};

static struct platform_device *ispmid_device;
static struct platform_driver mstar_ispmid_driver = {
    mstar_ispmid_probe, mstar_ispmid_remove, NULL, ispmid_suspend, ispmid_resume,
    {"sstar-ispmid", NULL, NULL, NULL, 0, PROBE_DEFAULT_STRATEGY, mstar_ispmid_of_match},
};

struct file_operations ispmid_fops = {
    NULL, NULL, ispmid_fread, ispmid_fwrite, NULL, NULL, NULL, NULL, NULL, ispmid_ioctl, NULL, NULL, ispmid_open,
    NULL, ispmid_release,
};

static int ispmid_open(struct inode *inode, struct file *fp)
{
    return 0;
}

static int ispmid_release(struct inode *inode, struct file *fp)
{
    return 0;
}

static ssize_t ispmid_fread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static ssize_t ispmid_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    char *__s;
    u32 uVar1;
    char *pcVar2;
    u16 *puVar3;
    u8 u8MaskEn;
    char *pcVar5;
    ISP_DATAPRECISION IVar6;
    int iVar8;
    int local_160 = 0;
    int local_15c = 0;
    int local_158 = 0;
    int param[4];
    CameraRawFetchCfg_t _tCtrl;
    CameraRawStoreCfg_t tStoreCfg;
    char cmd[32] = "";
    CameraOpenAttr_t tCtrl;

    memset(param,0,0x10);
    __s = vzalloc(size + 1);
    if (!__s)
        return -ENOMEM;
    if (copy_from_user(__s, buf, size) == 0)
    {
        sscanf(__s,"%31s",cmd);
        ISPMID_LOG(ISP_LOG_DBG, "[%s] CMD : %s\n",__FUNCTION__,cmd);
        uVar1 = strcmp(cmd,"open");
        if (uVar1 == 0)
        {
            CameraOpen(eRealTimeModeNoHDR);
            if (__s != NULL)
                vfree(__s);
            return size;
        }
        uVar1 = strcmp(cmd,"close");
        if (uVar1 == 0)
        {
            CameraClose();
            if (__s != NULL)
                vfree(__s);
            return size;
        }
        uVar1 = strcmp(cmd,"fps");
        if (uVar1 == 0)
        {
            sscanf(__s,"%31s %d %d",cmd,param,param + 1);
            CameraDebugSetSensorFPS(param[0],param[1]);
            if (__s != NULL)
                vfree(__s);
            return size;
        }
        uVar1 = strcmp(cmd,"ctlflag");
        if (uVar1 == 0)
        {
            sscanf(__s,"%31s %d %d %d",cmd,param,param + 1,param + 2);
            CameraDebugSetControlFlag(param[0],param[1],(u8)param[2]);
            if (__s != NULL)
                vfree(__s);
            return size;
        }
        uVar1 = strcmp(cmd,"swch");
        if (uVar1 == 0)
        {
            sscanf(__s,"%31s %d",cmd,param);
            CameraContextSwitch(param[0],0);
            if (__s != NULL)
                vfree(__s);
            return size;
        }
        uVar1 = strcmp(cmd,"hdr_ring_cfg");
        if (uVar1 == 0)
        {
            sscanf(__s,"%31s %d",cmd,param);
            if (param[0] != 0)
                CameraIspSetHdrRingDivider(param[0]);
            if (__s != NULL)
                vfree(__s);
            return size;
        }
        uVar1 = strcmp(cmd,"isp_mload_read");
        if (uVar1 == 0)
        {
            local_160 = param[2];
            local_15c = param[1];
            local_158 = param[0];
            _tCtrl.nPitch = param[3];
            sscanf(__s,"%31s %d %d %d %d",cmd,&local_158,&local_15c,&local_160,&_tCtrl.nPitch);
            uVar1 = IspLogGetEn();
            if (uVar1 & 0x1)
            {
                CamOsPrintf("isp_buf_read fmt=%dBytes, size=%d, id=%d, ch=%d\n", local_158, local_15c, local_160, _tCtrl.nPitch);
            }
            puVar3 = IspMLoadTableGet(CameraDebugGetMloadHandle(),local_160);
            if (puVar3 != NULL)
            {
                for (iVar8 = 0; iVar8 < local_15c; iVar8 = iVar8 + 1)
                {
                    switch (local_158)
                    {
                        case 2:
                            ISPMID_LOG(ISP_LOG_DBG, "%d:0x%.4X\n",iVar8,*puVar3);
                            puVar3 = puVar3 + 1;
                            break;
                        case 4:
                            ISPMID_LOG(ISP_LOG_DBG, "%d:0x%.4X,0x%.4X\n", iVar8, *puVar3, puVar3[1]);
                            puVar3 = puVar3 + 2;
                            break;
                        case 6:
                        case 8:
                            uVar1 = IspLogGetEn();
                            if (uVar1 & 0x1)
                            {
                                CamOsPrintf("%d:0x%.4X,0x%.4X,0x%.4X\n", iVar8, *puVar3, puVar3[1], puVar3[2]);
                            }
                            puVar3 = puVar3 + 4;
                    }
                }
                if (__s != NULL)
                    vfree(__s);
                return size;
            }
            if (__s != NULL)
                vfree(__s);
            return size;
        }
        uVar1 = strcmp(cmd,"log_en");
        if (uVar1 == 0)
        {
            sscanf(__s,"%31s %d %d",cmd,param,param + 1);
            IspLogSetEn(param[0],param[1]);
            if (__s != NULL)
                vfree(__s);
            return size;
        }
        uVar1 = strcmp(cmd,"bypass_cus3a");
        if (uVar1 == 0)
        {
            sscanf(__s,"%31s %d %d",cmd,param,param + 1);
            CameraIspSetCus3ABypass(param[0],param[1]);
            if (__s != NULL)
                vfree(__s);
            return size;
        }
        uVar1 = strcmp(cmd,"isproot");
        if (uVar1 == 0)
        {
            sscanf(__s,"%31s %127s",cmd,g_IspRoot);
            uVar1 = IspLogGetEn();
            if (uVar1 & 0x1)
            {
                pcVar5 = g_IspRoot;
                pcVar2 = "[ISP] Change isp root to %s\n";
                CamOsPrintf(pcVar2,pcVar5);
                if (__s != NULL)
                    vfree(__s);
                return size;
            }
            if (__s != NULL)
                vfree(__s);
            return size;
        }
        uVar1 = strcmp(cmd,"dbgae");
        if (uVar1 == 0)
        {
            sscanf(__s,"%31s %d %d %d",cmd,param,param + 1,param + 2);
            CameraDebugAE(param[0],param[1],param[2]);
            if (__s != NULL)
                vfree(__s);
            return size;
        }
        uVar1 = strcmp(cmd,"dbgawb");
        if (uVar1 == 0)
        {
            sscanf(__s,"%31s %d %d %d",cmd,param,param + 1,param + 2);
            CameraDebugAWB(param[0],param[1],param[2]);
            if (__s != NULL)
                vfree(__s);
            return size;
        }
        uVar1 = strcmp(cmd,"dbgaf");
        if (uVar1 == 0)
        {
            sscanf(__s,"%31s %d %d %d",cmd,param,param + 1,param + 2);
            CameraDebugAF(param[0],param[1],param[2]);
            if (__s != NULL)
                vfree(__s);
            return size;
        }
        uVar1 = strcmp(cmd,"dbgiq");
        if (uVar1 == 0)
        {
            sscanf(__s,"%31s %d %d",cmd,param,param + 1);
            CameraDebugIQ(param[0],param[1],param[2]);
            if (__s != NULL)
                vfree(__s);
            return size;
        }
        uVar1 = strcmp(cmd,"cmdq");
        if (uVar1 == 0)
        {
            ISPMID_LOG(ISP_LOG_DBG, "MHAL_CMDQ_InitCmdqMmapInfo\n");
            memset(&gCmdqTestMmapInfo,0,0x30);
            CameraCmdqAllocateBuffer(&gCmdqTestMmapInfo);
            if (MHAL_CMDQ_InitCmdqMmapInfo(&gCmdqTestMmapInfo) == 0)
            {
                CamOsPrintf("\n[MHAL_CMDQ_InitCmdqMmapInfo] SUCCESS");
                CameraInit();
                if (__s != NULL)
                    vfree(__s);
                return size;
            }
            if (__s != NULL)
                vfree(__s);
            return size;
        }
        uVar1 = strcmp(cmd,"fpga_vif");
        if (uVar1 == 0)
        {
            sscanf(__s,"%31s %d %d %d",cmd,param,param + 1,param + 2);
            CameraIsp_MaskVifInput(eRealTimeModeHDR,0,1);
            CameraConfig_VIF_Pattern_Gen_Interface(1,param[0],param[1]);
            if (param[2] != 0)
            {
                if (__s != NULL)
                    vfree(__s);
                return size;
            }
        LAB_000476e0:
            u8MaskEn = 0;
        }
        else
        {
            uVar1 = strcmp(cmd,"vif_pat_off");
            if (uVar1 == 0)
            {
                CameraIsp_MaskVifInput(eRealTimeModeHDR,0,1);
                CameraConfig_VIF_Pattern_Gen_Interface(0,0,0);
                goto LAB_000476e0;
            }
            uVar1 = strcmp(cmd,"openex");
            if (uVar1 == 0)
            {
                memset(&tCtrl,0,0xb0);
                tCtrl.nCropWidth = 0x780;
                tCtrl.nCropHeight = 0x438;
                tCtrl.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
                tCtrl.nOutCropWidth = 0x780;
                tCtrl.nOutCropHeight = 0x438;
                tCtrl.nOutWidth = 0x780;
                tCtrl.nOutHeight = 0x438;
                MhalCameraOpen(&tCtrl);
                if (__s != NULL)
                    vfree(__s);
                return size;
            }
            uVar1 = strcmp(cmd,"rdma_config");
            if (uVar1 == 0)
            {
                sscanf(__s,"%31s %d",cmd,param);
                _tCtrl.ePixelFmt = (g_tIspMidHandler.pChData[0]->tIspAttr).eIspDataPrecision;
                if (_tCtrl.ePixelFmt == ISP_DATAPRECISION_10)
                {
                    _tCtrl.ePixelFmt = eCameraPixelFormat_Bayer10BPP;
                    uVar1 = IspLogGetEn();
                    if (uVar1 & 0x1)
                    {
                        pcVar5 = "HDR 10-bits\n";
                        goto LAB_00047780;
                    }
                }
                else if (_tCtrl.ePixelFmt == ISP_DATAPRECISION_12)
                {
                    _tCtrl.ePixelFmt = eCameraPixelFormat_Bayer12BPP;
                    uVar1 = IspLogGetEn();
                    if (uVar1 & 0x1)
                    {
                        pcVar5 = "HDR 12-bits\n";
                        goto LAB_00047780;
                    }
                }
                else if (_tCtrl.ePixelFmt == ISP_DATAPRECISION_8)
                {
                    uVar1 = IspLogGetEn();
                    if (uVar1 & 0x1)
                    {
                        pcVar5 = "HDR 8-bits\n";
                    LAB_00047780:
                        CamOsPrintf(pcVar5);
                    }
                }
                else
                {
                    _tCtrl.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
                    uVar1 = IspLogGetEn();
                    if (uVar1 & 0x1)
                    {
                        pcVar5 = "HDR 16-bits\n";
                        goto LAB_00047780;
                    }
                }
                _tCtrl.eBayerID = (g_tIspMidHandler.pChData[0]->tIspAttr).eSnrBayerID;
                _tCtrl.nStartX = 0;
                _tCtrl.nWidth = g_tIspMidHandler.tP1Buf.nWidth;
                _tCtrl.nHeight = g_tIspMidHandler.tP1Buf.nHeight;
                _tCtrl.nPhysAddr = g_tIspMidHandler.tP1Buf.nMiuAddr;
                _tCtrl.nPitch = g_tIspMidHandler.tP1Buf.nPitch;
                _tCtrl.nIsRawFetchAutoMode = (u32)(param[0] == 9);
                _tCtrl.nIsRawFetchRingMode = (g_tIspMidHandler.pChData[0]->tIspAttr).eHdrType;
                CameraRawFetch(g_tIspMidHandler.nCurSerialCh,eRawFetchNode_P0HEAD,&_tCtrl);
                if (__s != NULL)
                    vfree(__s);
                return size;
            }
            uVar1 = strcmp(cmd,"wdma_config");
            if (uVar1 == 0)
            {
                memset(&tStoreCfg,0,sizeof(tStoreCfg));
                IVar6 = (g_tIspMidHandler.pChData[0]->tIspAttr).eIspDataPrecision;
                if (IVar6 == ISP_DATAPRECISION_10)
                {
                    tStoreCfg.ePixelFmt = IVar6;
                    uVar1 = IspLogGetEn();
                    if (uVar1 & 0x1)
                    {
                        pcVar5 = "HDR 10-bits\n";
                        goto LAB_0004787e;
                    }
                }
                else if (IVar6 == ISP_DATAPRECISION_12)
                {
                    tStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer12BPP;
                    uVar1 = IspLogGetEn();
                    if (uVar1 & 0x1)
                    {
                        pcVar5 = "HDR 12-bits\n";
                        goto LAB_0004787e;
                    }
                }
                else if (IVar6 == ISP_DATAPRECISION_8)
                {
                    uVar1 = IspLogGetEn();
                    if (uVar1 & 0x1)
                    {
                        pcVar5 = "HDR 8-bits\n";
                    LAB_0004787e:
                        CamOsPrintf(pcVar5);
                    }
                }
                else
                {
                    tStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
                    uVar1 = IspLogGetEn();
                    if (uVar1 & 0x1)
                    {
                        pcVar5 = "HDR 16-bits\n";
                        goto LAB_0004787e;
                    }
                }
                tStoreCfg.eBayerID = (g_tIspMidHandler.pChData[0]->tIspAttr).eSnrBayerID;
                tStoreCfg.nWidth = g_tIspMidHandler.tP1Buf.nWidth;
                tStoreCfg.nHeight = g_tIspMidHandler.tP1Buf.nHeight;
                tStoreCfg.nPhysAddr[0] = g_tIspMidHandler.tP1Buf.nMiuAddr;
                tStoreCfg.nPitch[0] = g_tIspMidHandler.tP1Buf.nPitch >> 1;
                tStoreCfg.nIsRawStoreAutoMode = 1;
                tStoreCfg.nIsRawStoreRingMode = 0;
                CameraRawStore(g_tIspMidHandler.nCurSerialCh,eRawStoreNode_P0HEAD, &tStoreCfg);
                if (__s != NULL)
                    vfree(__s);
                return size;
            }
            uVar1 = strcmp(cmd,"rdma_trigger");
            if (uVar1 == 0)
            {
                CameraRawFetchTrigger(g_tIspMidHandler.nCurSerialCh,eRawFetchNode_P0HEAD);
                if (__s != NULL)
                    vfree(__s);
                return size;
            }
            uVar1 = strcmp(cmd,"vif_mask_on");
            if (uVar1 != 0)
            {
                uVar1 = strcmp(cmd,"vif_mask_off");
                if (uVar1 != 0)
                {
                    uVar1 = strcmp(cmd,"skip_func");
                    if (uVar1 == 0)
                    {
                        sscanf(__s,"%31s %d",cmd,param);
                        CamOsPrintf("\n[Isp Skip] %d\n", param[0]);
                        if (param[0] == 0)
                        {
                            g_nIspSkipFuncFlag = param[0];
                        }
                        else
                            g_nIspSkipFuncFlag = g_nIspSkipFuncFlag | param[0];
                        if (__s != NULL)
                            vfree(__s);
                        return size;
                    }
                    uVar1 = strcmp(cmd,"delay_100");
                    if (uVar1 == 0)
                    {
                        CamOsMsDelay(100);
                        if (__s != NULL)
                            vfree(__s);
                        return size;
                    }
                    uVar1 = IspLogGetEn();
                    if (!(uVar1 & 0x2))
                    {
                        if (__s != NULL)
                            vfree(__s);
                        return size;
                    }
                    pcVar2 = "Invalid command %s!!\n";
                    pcVar5 = cmd;
                    CamOsPrintf(pcVar2,pcVar5);
                    if (__s != NULL)
                        vfree(__s);
                    return size;
                }
                goto LAB_000476e0;
            }
            u8MaskEn = 1;
        }
        CameraIsp_MaskVifInput(eRealTimeModeHDR,0,u8MaskEn);
        if (__s != NULL)
            vfree(__s);
        return size;
    }
    uVar1 = IspLogGetEn();
    if (!(uVar1 & 0x2))
    {
        if (__s != NULL)
            vfree(__s);
        return size;
    }
    pcVar5 = __FUNCTION__;
    pcVar2 = "[%s] copy user data failed!!!\n";
    CamOsPrintf(pcVar2,pcVar5);
    if (__s != NULL)
        vfree(__s);
    return size;
}

MHAL_CMDQ_Mmap_Info_t gCmdqTestMmapInfo;
struct MHAL_CMDQ_CmdqInterface_s *pVpeMhalCmdQ;
MS_S32 g_VpeMhalCmdqAvailableID = -1;
static DrvIspInitType_e gIspCmdqInit;

void CameraCmdqAllocateBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    CamOsRet_e eRet;
    void *pVirtPtr = NULL;
    void *pMiuAddr = NULL;
    void *pPhysAddr = NULL;

    eRet = CamOsDirectMemAlloc("CMDMEM", 0x80000, &pVirtPtr, &pPhysAddr, &pMiuAddr);
    if (eRet != CAM_OS_OK)
    {
        ISPMID_ERR("[CMDQ]can't allocate cmdq memory\n");
        return;
    }

    pCmdqMmapInfo->u32CmdqMmapPhyAddr = (MS_U32)pPhysAddr;
    pCmdqMmapInfo->u32CmdqMmapVirAddr = (MS_U32)pVirtPtr;
    pCmdqMmapInfo->u32CmdqMmapSize = 0x80000;

    memset(pVirtPtr, 0, 0x80000);

    eRet = CamOsDirectMemAlloc("MLOADMEM", 0x80000, &pVirtPtr, &pPhysAddr, &pMiuAddr);
    if (eRet != CAM_OS_OK)
    {
        ISPMID_ERR("[CMDQ]can't allocate MLOAD memory\n");
        return;
    }

    pCmdqMmapInfo->u32MloadMmapPhyAddr = (MS_U32)pPhysAddr;
    pCmdqMmapInfo->u32MloadMmapVirAddr = (MS_U32)pVirtPtr;
    pCmdqMmapInfo->u32MloadMmapSize = 0x80000;

    memset(pVirtPtr, 0, 0x80000);
}

void CameraCmdqReleaseBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    CamOsDirectMemRelease((void *)pCmdqMmapInfo->u32CmdqMmapVirAddr, pCmdqMmapInfo->u32CmdqMmapSize);
    CamOsDirectMemRelease((void *)pCmdqMmapInfo->u32MloadMmapVirAddr, pCmdqMmapInfo->u32MloadMmapSize);
}

int CameraCmdqGetVpeCmdqService(void)
{
    int sRet = 0;

    if (pVpeMhalCmdQ == NULL)
    {
        MHAL_CMDQ_BufDescript_t tCmdqBufDesp;
        memset(&tCmdqBufDesp, 0, sizeof(tCmdqBufDesp));
        tCmdqBufDesp.u32CmdqBufSizeAlign = 32;
        tCmdqBufDesp.u32CmdqBufSize = 0x20000;
        g_VpeMhalCmdqAvailableID = MHAL_CMDQ_GetFreeId();
        pVpeMhalCmdQ = MHAL_CMDQ_GetSysCmdqService(g_VpeMhalCmdqAvailableID, &tCmdqBufDesp, 0);
        if (pVpeMhalCmdQ == NULL)
        {
            ISPMID_ERR("[%s] Error, Can't get VPE CmdQ Service!! CmdQ ID = %d\n", __FUNCTION__, g_VpeMhalCmdqAvailableID);
            return -1;
        }
        ISPMID_DBG("VPE CmdQ Free ID = %d, VpeCmdQHnd = 0x%x\n", g_VpeMhalCmdqAvailableID, pVpeMhalCmdQ);
    }
    return sRet;
}

void CameraCmdqReleaseVpeCmdqService(void)
{
    if (pVpeMhalCmdQ)
    {
        MHAL_CMDQ_ReleaseSysCmdqService(g_VpeMhalCmdqAvailableID);
        MHAL_CMDQ_ReleaseId(g_VpeMhalCmdqAvailableID);

        pVpeMhalCmdQ = NULL;
        g_VpeMhalCmdqAvailableID = -1;
    }
}

static long int ispmid_ioctl(struct file *fp, unsigned int cmd, long unsigned int arg)
{
    int ret = 0;

    if (_IOC_TYPE(cmd) != IOCTL_ISPMID_MAGIC && _IOC_TYPE(cmd) != 'q')
        return -ENOTTY;

    switch (cmd)
    {
        case IOCTL_ISPMID_CAMERA_OPEN:
        {
            CameraCtrl_t tCtrl;

            if (copy_from_user(&tCtrl, (void __user *)arg, sizeof(tCtrl)))
                return -EFAULT;

            CameraOpen(tCtrl.eMode);
        }
        break;
        case IOCTL_ISPMID_CAMERA_OPEN_EX:
        {
            CamIoctlOpenAttr_t tIoctlCtrl;
            CameraOpenAttr_t tCtrl;

            memset(&tCtrl, 0, sizeof(tCtrl));
            if (copy_from_user(&tIoctlCtrl, (void __user *)arg, sizeof(tIoctlCtrl)))
                return -EFAULT;

            tCtrl.nCropX = tIoctlCtrl.nCropX;
            tCtrl.nCropY = tIoctlCtrl.nCropY;
            tCtrl.nCropWidth = tIoctlCtrl.nCropWidth;
            tCtrl.nCropHeight = tIoctlCtrl.nCropHeight;
            tCtrl.eBayerID = tIoctlCtrl.eBayerID;
            tCtrl.ePixelFmt = tIoctlCtrl.ePixelFmt;
            tCtrl.ptMemAlloc = NULL;
            tCtrl.nOutCropX = 0;
            tCtrl.nOutCropY = 0;
            tCtrl.nOutCropWidth = tCtrl.nCropWidth;
            tCtrl.nOutCropHeight = tCtrl.nCropHeight;
            tCtrl.nOutWidth = tCtrl.nCropWidth;
            tCtrl.nOutHeight = tCtrl.nCropHeight;
            tCtrl.nSerialCh = tIoctlCtrl.nCh;
            tCtrl.eMode = tIoctlCtrl.eMode;
            tCtrl.eHdrType = tIoctlCtrl.eHdrType;
            tCtrl.nHdrBufAddrByMI = 0;
            tCtrl.n3DNRLevel = tIoctlCtrl.n3DNRLevel;
            tCtrl.eRotationType = tIoctlCtrl.eRotationType;
            tCtrl.u8ForceIspSclAckEnable = tIoctlCtrl.u8ForceIspSclAckEnable;

            MhalCameraOpen(&tCtrl);
        }
        break;
        case IOCTL_ISPMID_CAMERA_CLOSE:
            CameraClose();
            break;
        case IOCTL_ISPMID_RAW_FETCH_CTL:
        {
            CamIoctlRawFetchCtrl_t tCtrl;
            CameraRawFetchCfg_t _tCtrl;

            if (copy_from_user(&tCtrl, (void __user *)arg, sizeof(tCtrl)))
                return -EFAULT;

            _tCtrl.ePixelFmt = tCtrl.ePixelFmt;
            _tCtrl.eBayerID = tCtrl.eBayerID;
            _tCtrl.nWidth = tCtrl.nWidth;
            _tCtrl.nHeight = tCtrl.nHeight;
            _tCtrl.nPhysAddr = tCtrl.nSrcPhysAddr;
            _tCtrl.nPitch = tCtrl.nPitch;
            _tCtrl.nStartX = 0;
            _tCtrl.nIsRawFetchAutoMode = tCtrl.nIsRawFetchAutoMode;
            _tCtrl.nIsRawFetchRingMode = tCtrl.nIsRawFetchRingMode;
            _tCtrl.eHdrType = eCameraHDRType_OFF;

            ISPMID_DBG("IOCTL_ISPMID_RAW_FETCH_CTL, Node=%d, fmt: %d\n", tCtrl.eCh, _tCtrl.ePixelFmt);
            CameraRawFetch(g_tIspMidHandler.nCurSerialCh, tCtrl.eCh, &_tCtrl);
            CameraRawFetchTrigger(g_tIspMidHandler.nCurSerialCh, tCtrl.eCh);
        }
        break;
        case IOCTL_ISPMID_RAW_STORE_CTL:
        {
            CamIoctlRawStoreCtrl_t tCtrl;
            CameraRawStoreCfg_t _tCtrl;

            if (copy_from_user(&tCtrl, (void __user *)arg, sizeof(tCtrl)))
                return -EFAULT;

            _tCtrl.ePixelFmt = tCtrl.ePixelFmt;
            _tCtrl.eBayerID = tCtrl.eBayerID;
            _tCtrl.nWidth = tCtrl.nWidth;
            _tCtrl.nHeight = tCtrl.nHeight;
            _tCtrl.nPhysAddr[0] = tCtrl.nDestPhysAddr[0];
            _tCtrl.nPhysAddr[1] = tCtrl.nDestPhysAddr[1];
            _tCtrl.nPitch[0] = tCtrl.nPitch[0];
            _tCtrl.nPitch[1] = tCtrl.nPitch[1];
            _tCtrl.nIsRawStoreAutoMode = tCtrl.nIsRawStoreAutoMode;
            _tCtrl.nIsRawStoreRingMode = tCtrl.nIsRawStoreRingMode;
            _tCtrl.u16DmaEn = tCtrl.u16DmaEn;
            _tCtrl.eExtWdmaFmtDomainMode = tCtrl.eExtWdmaFmtDomainMode;
            _tCtrl.u16CropEn = tCtrl.u16CropEn;
            memcpy(&_tCtrl.tExtWdmaCrop, &tCtrl.tExtWdmaCrop, sizeof(_tCtrl.tExtWdmaCrop));

            ISPMID_DBG("IOCTL_ISPMID_RAW_STORE_CTL, Node=%d\n", tCtrl.eCh);
            CameraRawStore(g_tIspMidHandler.nCurSerialCh, tCtrl.eCh, &_tCtrl);
        }
        break;
        case IOCTL_ISPMID_CMDQ_CTL:
        {
            CamIoctlCmdqCtrl_t tCtrl;

            if (copy_from_user(&tCtrl, (void __user *)arg, sizeof(tCtrl)))
                return -EFAULT;

            switch (tCtrl.nCtl)
            {
                case 0:
                    if (IspMid_IsFrameMode(g_tIspMidHandler.pChData[g_tIspMidHandler.nCurSerialCh]->tIspAttr.eMode))
                        CameraChangeMhalCmdqIF(NULL, 0);
                    else
                        CameraChangeMhalCmdqIF(NULL, 1);
                    CameraCmdqReleaseVpeCmdqService();
                    ISPMID_DBG("VPE CmdQ OFF\n");
                    break;
                case 1:
                    if (CameraCmdqGetVpeCmdqService() == 0)
                    {
                        if (IspMid_IsFrameMode(g_tIspMidHandler.pChData[g_tIspMidHandler.nCurSerialCh]->tIspAttr.eMode))
                            CameraChangeMhalCmdqIF(pVpeMhalCmdQ, 0);
                        else
                            CameraChangeMhalCmdqIF(pVpeMhalCmdQ, 1);
                        ISPMID_DBG("VPE CmdQ ON\n");
                    }
                    break;
                case 2:
                    if (pVpeMhalCmdQ && pVpeMhalCmdQ->MHAL_CMDQ_KickOffCmdq)
                    {
                        pVpeMhalCmdQ->MHAL_CMDQ_KickOffCmdq(pVpeMhalCmdQ);
                        ISPMID_DBG("KickOff VPE CmdQ\n");
                    }
                    else
                        ISPMID_ERR("MHAL_CMDQ_KickOffCmdq is NULL\n");
                    break;
                case 0x80:
                    if (gIspCmdqInit != E_ISP_INIT_BY_CREATE)
                    {
                        ISPMID_DBG("MHAL_CMDQ_InitCmdqMmapInfo\n");
                        memset(&gCmdqTestMmapInfo, 0, sizeof(gCmdqTestMmapInfo));
                        CameraCmdqAllocateBuffer(&gCmdqTestMmapInfo);
                        MHAL_CMDQ_InitCmdqMmapInfo(&gCmdqTestMmapInfo);
                        gIspCmdqInit = E_ISP_INIT_BY_CREATE;
                        ISPMID_DBG("===== MHAL_CMDQ_InitCmdqMmapInfo =====\n");
                    }
                    break;
                case 0x81:
                    CameraInit();
                    break;
                case 0x8F:
                    CameraDeInit();
                    break;
            }
        }
        break;
        case IOCTL_ISPMID_CAMERA_CTX_SW:
        {
            CamIoctlCtxSwCtrl_t tCtrl;
            static u64 u64MetaInfo = 0;

            if (copy_from_user(&tCtrl, (void __user *)arg, sizeof(tCtrl)))
                return -EFAULT;

            CameraContextSwitch(tCtrl.nCh, ++u64MetaInfo);
            ISPMID_DBG("IOCTL_ISPMID_CAMERA_CTX_SW, nCh=%d, MetaInfo = %lld\n", tCtrl.nCh, u64MetaInfo);
        }
        break;
        case IOCTL_ISPMID_GET_3A_STATISTIC:
        {
            CamIoctl3AStatistic_t tCtrl;
            u32 BufType;
            u32 DestPhysAddr;
            u32 DestVirtAddr;

            if (copy_from_user(&tCtrl, (void __user *)arg, sizeof(tCtrl)))
                return -EFAULT;

            BufType = tCtrl.nBufType;
            DestPhysAddr = tCtrl.nDestPhysAddr;
            DestVirtAddr = tCtrl.nDestVirtAddr;
            ISPMID_DBG("IOCTL_ISPMID_GET_3A_STATISTIC, BufType=%d, PhyAddr = 0x%x, VirtAddr = 0x%x\n", BufType, DestPhysAddr, DestVirtAddr);
            if (CameraCapture3AStatistic(BufType, DestVirtAddr) == -EFAULT)
                ret = -EFAULT;
        }
        break;
        default:
            break;
    }

    return ret;
}

static ssize_t ispmid_info_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += CameraDebugShowInfo(0, str, end - str);

    return (str - buf);
}

DEVICE_ATTR(ispmid_info, 0444, ispmid_info_show, NULL);

static ssize_t ispmid_sclen_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;

    str += CamOsSnprintf(str, PAGE_SIZE, "ispsclttl = %d\n", ispsclttl);

    return (str - buf);
}

static ssize_t ispmid_sclen_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    char *str = (char *)buf;
    char *end = (char *)buf + PAGE_SIZE;
    uint32_t assigned_value;

    assigned_value = simple_strtoul(str, &end, 10);
    ispsclttl = assigned_value ? 1 : 0;
    CameraSetSCL2TTL(ispsclttl);
    ISPMID_DBG("[ispmid_sclen_store] ispsclttl = %d\n", ispsclttl);

    return count;
}

DEVICE_ATTR(ispmid_sclen, 0600, ispmid_sclen_show, ispmid_sclen_store);

static ssize_t ispmid_isproot_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;

    str += CamOsSnprintf(str, PAGE_SIZE, "%s", g_IspRoot);

    return (str - buf);
}

static ssize_t ispmid_isproot_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    int n;

    strlcpy(g_IspRoot, buf, sizeof(g_IspRoot));

    for (n = 0; n < sizeof(g_IspRoot); n++)
    {
        if (g_IspRoot[n] == '\0')
            break;

        if (g_IspRoot[n] == '\n' || g_IspRoot[n] == '\r')
        {
            g_IspRoot[n] = '\0';
            break;
        }
    }

    ISPMID_DBG("set isp root: %s\n", g_IspRoot);

    return count;
}

DEVICE_ATTR(isproot, 0600, ispmid_isproot_show, ispmid_isproot_store);

int ispmid_create_attr_file(struct device *dev)
{
    int error = -EINVAL;

    if (dev != NULL)
    {
        error = CamDeviceCreateFile(dev, &dev_attr_ispmid_info);
        error = CamDeviceCreateFile(dev, &dev_attr_ispmid_sclen);
        error = CamDeviceCreateFile(dev, &dev_attr_isproot);
    }

    return error;
}

void AddFeNode(void);
void AddCusApiNode(void);

static int mstar_ispmid_probe(struct platform_device *pdev)
{
    int err;
    ispmid_data *ispmid;

    ispmid = kzalloc(sizeof(ispmid_data), GFP_KERNEL);
    pdev->dev.platform_data = ispmid;
    ispmid->ispmid_dev.minor = MISC_DYNAMIC_MINOR;
    ispmid->ispmid_dev.name = "ispmid";
    ispmid->ispmid_dev.fops = &ispmid_fops;
    ispmid->ispmid_dev.parent = &pdev->dev;
    err = misc_register(&ispmid->ispmid_dev);
    AddFeNode();
    AddCusApiNode();
    if (alloc_chrdev_region(&dev_no, 0, 1, "ispmid0") < 0)
        ISPMID_ERR("ispmid major number allocation is failed\n");
    Major = MAJOR(dev_no);
    dev = MKDEV(Major, 0);
    ispmid->sysfs_dev = CamDeviceCreate(msys_get_sysfs_class(), NULL, dev, NULL, "ispmid0");
    CamSysfsCreateLink(&pdev->dev.parent->kobj, &ispmid->sysfs_dev->kobj, "ispmid0");
    ispmid->sysfs_dev->platform_data = ispmid;
    pdev->dev.platform_data = ispmid;
    ispmid_create_attr_file(ispmid->sysfs_dev);
    ISPMID_DBG("ispsclttl:%d\n", ispsclttl);
    CameraSetSCL2TTL(ispsclttl);
    return 0;
}

static int mstar_ispmid_remove(struct platform_device *pdev)
{
    ispmid_data *ispmid = dev_get_platdata(&pdev->dev);

    misc_deregister(&ispmid->ispmid_dev);
    CamDeviceDestroy(msys_get_sysfs_class(), dev);
    unregister_chrdev_region(dev, 1);
    kfree(ispmid);

    return 0;
}

static int ispmid_suspend(struct platform_device *pdev, pm_message_t state)
{
    if (!pdev)
        return -EINVAL;

    return 0;
}

static int ispmid_resume(struct platform_device *pdev)
{
    if (!pdev)
        return -EINVAL;

    return 0;
}

struct file *OpenFile(char *path, int flag, int mode)
{
    struct file *filp;
    mm_segment_t oldfs;

    oldfs = get_fs();
    set_fs(get_ds());
    filp = filp_open(path, flag, mode);
    set_fs(oldfs);

    if (IS_ERR(filp))
        return NULL;

    return filp;
}

int ReadFile(struct file *fp, char *buf, int readlen)
{
    mm_segment_t oldfs;
    int ret;

    oldfs = get_fs();
    set_fs(get_ds());
    ret = vfs_read(fp, buf, readlen, &fp->f_pos);
    set_fs(oldfs);

    return ret;
}

int WriteFile(struct file *fp, char *buf, int writelen)
{
    mm_segment_t oldfs;
    int ret;

    oldfs = get_fs();
    set_fs(get_ds());
    ret = vfs_write(fp, buf, writelen, &fp->f_pos);
    set_fs(oldfs);

    return ret;
}

int CloseFile(struct file *fp)
{
    filp_close(fp, NULL);
    return 0;
}

int CameraReadIqData(int nCh, void *pBuf, unsigned int nBufSize)
{
    int nRet = 0;
    char szFileName[64];
    struct file *fp;

    ISPMID_DBG("[%s] isp root is %s, nCh = %d\n", __FUNCTION__, g_IspRoot, nCh);
    sprintf(szFileName, "%s/iqfile%d.bin", g_IspRoot, nCh);
    fp = OpenFile(szFileName, O_RDONLY, 0);
    if (fp)
    {
        nRet = ReadFile(fp, pBuf, nBufSize);
        CloseFile(fp);
    }

    return nRet;
}

int IspMid_Driver_Init(void)
{
    int ret;

    ISPMID_DBG("[%s]\n", __FUNCTION__);

    IspMidEarlyInit();

    strcpy(g_IspRoot, "/config/iqfile");
    ret = CamPlatformDriverRegister(&mstar_ispmid_driver);
    if (ret)
    {
        ISPMID_ERR("[%s] Driver register fail !!!\n", __FUNCTION__);
    }

    return ret;
}

void IspMid_Driver_Exit(void)
{
    CameraFinalRelease();
    CamPlatformDriverUnregister(&mstar_ispmid_driver);
    ISPMID_DBG("[%s]\n", __FUNCTION__);
}

subsys_initcall(IspMid_Driver_Init);
module_exit(IspMid_Driver_Exit);

EXPORT_SYMBOL(CameraOpen);
EXPORT_SYMBOL(CameraClose);
EXPORT_SYMBOL(CameraRawFetch);
EXPORT_SYMBOL(CameraRawFetchTrigger);
EXPORT_SYMBOL(CameraRawStore);
EXPORT_SYMBOL(MhalCameraOpen);
EXPORT_SYMBOL(CameraIsp_SetNextFramePTS);
EXPORT_SYMBOL(CameraIspAssignMetadataBuffer);
EXPORT_SYMBOL(CameraIspEnableIrq);
EXPORT_SYMBOL(CameraIspCheckIrq);
EXPORT_SYMBOL(CameraIsp_GetIrqNum);
EXPORT_SYMBOL(CameraInit);
EXPORT_SYMBOL(CameraDeInit);

EXPORT_SYMBOL(g_tIspMidHandler);
