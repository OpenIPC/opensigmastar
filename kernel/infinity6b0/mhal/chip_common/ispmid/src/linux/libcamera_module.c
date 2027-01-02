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
#include "../../../mload/hal/infinity6b0/inc/hal_mload.h"
#include "../../../mload/drv/pub/mdrv_mload.h"
#include "../../../ispalgo/hal/infinity6b0/inc/camalgo/iq_apiset.h"
#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr0.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr2.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr3.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr4.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr5.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_af.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_af1.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_alsc.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_bnr.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_bpfc.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_ci.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_ct_spk.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_decomp.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_dpc.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gain0.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gain1.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gnr0.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gnr1.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_hdr.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_log.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_lsc.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_pxl0.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_pxl1.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_rgbir.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_shp.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_sta.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_wdr0.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_wdr1.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yee0.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yee1.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yee2.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yuv.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp0.h"
#include "../../../isp/hal/infinity6b0/pub/hal_isp.h"
#include "../../../isp/hal/infinity6b0/pub/hal_isp_shadow.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../isp/drv/pub/drv_isp.h"
#include "../../../ispalgo/drv/pub/drv_ms_rwcfg.h"
#include "../../../ispalgo/drv/pub/isp_3a_if.h"
#include "../../../sensorif/drv/pub/drv_sensor_if.h"
#include "../../inc/isp_utility.h"
#include "../../inc/libcamera_private.h"
#include "../../../cus3a/drv/pub/cus3a_common.h"
#include "../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "../../../ispalgo/hal/infinity6b0/pub/mi_isp_iq_datatype.h"
#include "cam_fs_wrapper.h"

void CameraIspAlgo_3A_StatisticInit(IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
void CameraIspChangeCmdqIfCallBack(IspCmdqIfCbMode_e eIspCmdqIfCbMode);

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

unsigned int IspGetRiuAddrBase(void);
unsigned int GetMiuSelBoundry(void);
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
inline void IspMid_Driver_Exit(void);

CameraOpenAttr_t g_tIspFpgaOpenAttr;

CamFsFd fIsp_UT_Report_File;

char tIsp_UT_Report_Buf[128];

extern IspMidHandle_t g_tIspMidHandler;
extern unsigned int g_nIspSkipFuncFlag;

static int Major;
static dev_t dev_no;
static dev_t dev;

int ispsclttl;
static char g_IspRoot[128];

module_param(ispsclttl, int, 0660);

unsigned int IspGetRiuAddrBase(void)
{
    return 0xFD000000;
}

unsigned int GetMiuSelBoundry(void)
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
    IspMidChData_t *pChData;
    CamFsFd pvVar1;
    char *a0;
    u32 uVar3;
    char *pcVar4;
    MLOAD_HANDLE handle;
    u16 *puVar5;
    MS_S32 MVar6;
    CameraMemAlloctor_t *pCVar7;
    CameraPixelFormat_e CVar8;
    IspInOutAttr_t *ptIspAttr;
    u8 u8MaskEn;
    char *pcVar9;
    u32 uVar10;
    int iVar11;
    u32 u32Node;
    int local_150;
    u32 local_14c;
    u32 local_148;
    int param[4];
    CameraRawFetchCfg_t _tCtrl;
    char cmd[32];
    CameraOpenAttr_t tCtrl;

    memset(param,0,0x10);
    a0 = vmalloc(size);
    uVar3 = copy_from_user(a0,buf,size);
    if (uVar3 == 0) goto LAB_0003e898;
    __memzero(a0 + (size - uVar3),uVar3);
    uVar10 = IspLogGetEn();
    uVar3 = g_nIspSkipFuncFlag;
    if (-1 < (int)(uVar10 << 0x1e)) goto LAB_0003e85a;
    pcVar4 = "[%s] copy user data failed!!!\n";
    pcVar9 = "ispmid_fwrite";
    override_prt_3e856_386867d4: do
    {
        CamOsPrintf(pcVar4,pcVar9);
        uVar3 = g_nIspSkipFuncFlag;
LAB_0003e85a:
        while( true )
        {
            while( true )
            {
                while( true )
                {
                    while( true )
                    {
                        while( true )
                        {
                            while( true )
                            {
                                while( true )
                                {
                                    while( true )
                                    {
                                        while( true )
                                        {
                                            while( true )
                                            {
                                                while( true )
                                                {
                                                    while( true )
                                                    {
                                                        while( true )
                                                        {
                                                            while( true )
                                                            {
                                                                while( true )
                                                                {
                                                                    g_nIspSkipFuncFlag = uVar3;
                                                                    pvVar1 = fIsp_UT_Report_File;
                                                                    if (fIsp_UT_Report_File != (CamFsFd)0x0)
                                                                    {
                                                                        uVar3 = strlen(tIsp_UT_Report_Buf);
                                                                        CamFsWrite(pvVar1,tIsp_UT_Report_Buf,uVar3);
                                                                    }
                                                                    __memzero(tIsp_UT_Report_Buf,0x80);
                                                                    if (a0 != NULL)
                                                                    {
                                                                        vfree(a0);
                                                                    }
                                                                    if (1)
                                                                    {
                                                                        return size;
                                                                    }
LAB_0003e898:
                                                                    sscanf(a0,"%s",cmd);
                                                                    uVar3 = IspLogGetEn();
                                                                    if (uVar3 & 0x1)
                                                                    {
                                                                        CamOsPrintf("[%s] CMD : %s\n","ispmid_fwrite",cmd);
                                                                    }
                                                                    uVar3 = strcmp(cmd,"open");
                                                                    if (uVar3 != 0) break;
                                                                    CameraOpen(eRealTimeModeNoHDR);
                                                                    uVar3 = g_nIspSkipFuncFlag;
                                                                }
                                                                uVar3 = strcmp(cmd,"close");
                                                                if (uVar3 != 0) break;
                                                                CameraClose();
                                                                uVar3 = g_nIspSkipFuncFlag;
                                                            }
                                                            uVar3 = strcmp(cmd,"fps");
                                                            if (uVar3 != 0) break;
                                                            sscanf(a0,"%s %d %d",cmd,param,param + 1);
                                                            CameraDebugSetSensorFPS(param[0],param[1]);
                                                            uVar3 = g_nIspSkipFuncFlag;
                                                        }
                                                        uVar3 = strcmp(cmd,"ctlflag");
                                                        if (uVar3 != 0) break;
                                                        sscanf(a0,"%s %d %d %d",cmd,param,param + 1,param + 2);
                                                        CameraDebugSetControlFlag(param[0],param[1],(u8)param[2]);
                                                        uVar3 = g_nIspSkipFuncFlag;
                                                    }
                                                    uVar3 = strcmp(cmd,"swch");
                                                    if (uVar3 != 0) break;
                                                    sscanf(a0,"%s %d",cmd,param);
                                                    CameraContextSwitch(param[0],0);
                                                    uVar3 = g_nIspSkipFuncFlag;
                                                }
                                                uVar3 = strcmp(cmd,"isp_mload_read");
                                                if (uVar3 != 0) break;
                                                local_150 = param[2];
                                                local_14c = param[1];
                                                local_148 = param[0];
                                                _tCtrl.nPitch = param[3];
                                                sscanf(a0,"%s %d %d %d %d",cmd,&local_148,&local_14c,&local_150,&_tCtrl);
                                                uVar3 = IspLogGetEn();
                                                if (uVar3 & 0x1)
                                                {
                                                    CamOsPrintf("isp_buf_read fmt=%dBytes, size=%d, id=%d, ch=%d\n",local_148, local_14c,local_150,_tCtrl.nPitch);
                                                }
                                                handle = CameraDebugGetMloadHandle();
                                                puVar5 = IspMLoadTableGet(handle,local_150);
                                                uVar3 = g_nIspSkipFuncFlag;
                                                if (puVar5 != NULL)
                                                {
                                                    for (iVar11 = 0; uVar3 = g_nIspSkipFuncFlag, iVar11 < (int)local_14c; iVar11 = iVar11 + 1)
                                                    {
                                                        switch(local_148)
                                                        {
                                                            case 2:
                                                            uVar3 = IspLogGetEn();
                                                            if (uVar3 & 0x1)
                                                            {
                                                                CamOsPrintf("%d:0x%.4X\n",iVar11,(u32)*puVar5);
                                                            }
                                                            puVar5++;
                                                            break;
                                                            case 4:
                                                            uVar3 = IspLogGetEn();
                                                            if (uVar3 & 0x1)
                                                            {
                                                                CamOsPrintf("%d:0x%.4X,0x%.4X\n",iVar11,(u32)*puVar5, (u32)puVar5[1]);
                                                            }
                                                            puVar5 += 2;
                                                            break;
                                                            case 6:
                                                            case 8:
                                                            uVar3 = IspLogGetEn();
                                                            if (uVar3 & 0x1)
                                                            {
                                                                CamOsPrintf("%d:0x%.4X,0x%.4X,0x%.4X\n",iVar11,(u32)*puVar5, (u32)puVar5[1],(u32)puVar5[2]);
                                                            }
                                                            puVar5 += 4;
                                                        }
                                                    }
                                                }
                                            }
                                            uVar3 = strcmp(cmd,"log_en");
                                            if (uVar3 != 0) break;
                                            sscanf(a0,"%s %d %d",cmd,param,param + 1);
                                            IspLogSetEn(param[0],param[1]);
                                            uVar3 = g_nIspSkipFuncFlag;
                                        }
                                        uVar3 = strcmp(cmd,"bypass_cus3a");
                                        if (uVar3 != 0) break;
                                        sscanf(a0,"%s %d %d",cmd,param,param + 1);
                                        CameraIspSetCus3ABypass(param[0],param[1]);
                                        uVar3 = g_nIspSkipFuncFlag;
                                    }
                                    uVar3 = strcmp(cmd,"isproot");
                                    if (uVar3 != 0) break;
                                    sscanf(a0,"%s %s",cmd,g_IspRoot);
                                    uVar10 = IspLogGetEn();
                                    uVar3 = g_nIspSkipFuncFlag;
                                    if (uVar10 & 0x1)
                                    {
                                        pcVar4 = "[ISP] Change isp root to %s\n";
                                        pcVar9 = g_IspRoot;
                                        goto override_prt_3e856_386867d4;
                                    }
                                }
                                uVar3 = strcmp(cmd,"dbgae");
                                if (uVar3 != 0) break;
                                sscanf(a0,"%s %d %d %d",cmd,param,param + 1,param + 2);
                                CameraDebugAE(param[0],param[1],param[2]);
                                uVar3 = g_nIspSkipFuncFlag;
                            }
                            uVar3 = strcmp(cmd,"dbgawb");
                            if (uVar3 != 0) break;
                            sscanf(a0,"%s %d %d %d",cmd,param,param + 1,param + 2);
                            CameraDebugAWB(param[0],param[1],param[2]);
                            uVar3 = g_nIspSkipFuncFlag;
                        }
                        uVar3 = strcmp(cmd,"dbgaf");
                        if (uVar3 != 0) break;
                        sscanf(a0,"%s %d %d %d",cmd,param,param + 1,param + 2);
                        CameraDebugAF(param[0],param[1],param[2]);
                        uVar3 = g_nIspSkipFuncFlag;
                    }
                    uVar3 = strcmp(cmd,"dbgiq");
                    if (uVar3 != 0) break;
                    sscanf(a0,"%s %d %d",cmd,param,param + 1);
                    CameraDebugIQ(param[0],param[1],param[2]);
                    uVar3 = g_nIspSkipFuncFlag;
                }
                uVar3 = strcmp(cmd,"cmdq");
                if (uVar3 != 0) break;
                uVar3 = IspLogGetEn();
                if (uVar3 & 0x1)
                {
                    CamOsPrintf("MHAL_CMDQ_InitCmdqMmapInfo\n");
                }
                __memzero(&gCmdqTestMmapInfo,0x30);
                CameraCmdqAllocateBuffer(&gCmdqTestMmapInfo);
                MVar6 = MHAL_CMDQ_InitCmdqMmapInfo(&gCmdqTestMmapInfo);
                uVar3 = g_nIspSkipFuncFlag;
                if (MVar6 == 0)
                {
                    CamOsPrintf("\n[MHAL_CMDQ_InitCmdqMmapInfo] SUCCESS");
                    CameraInit();
                    uVar3 = g_nIspSkipFuncFlag;
                }
            }
            uVar3 = strcmp(cmd,"fpga_vif");
            if (uVar3 != 0) break;
            sscanf(a0,"%s %d %d %d",cmd,param,param + 1,param + 2);
            CameraIsp_MaskVifInput(eRealTimeModeHDR,0,1);
            CameraConfig_VIF_Pattern_Gen_Interface(1,param[0],param[1]);
            uVar3 = g_nIspSkipFuncFlag;
            if (param[2] == 0)
            {
LAB_0003ec10:
                u8MaskEn = 0;
LAB_0003ec12:
                CameraIsp_MaskVifInput(eRealTimeModeHDR,0,u8MaskEn);
                uVar3 = g_nIspSkipFuncFlag;
            }
        }
        uVar3 = strcmp(cmd,"vif_pat_off");
        if (uVar3 == 0)
        {
            CameraIsp_MaskVifInput(eRealTimeModeHDR,0,1);
            CameraConfig_VIF_Pattern_Gen_Interface(0,0,0);
            goto LAB_0003ec10;
        }
        uVar3 = strcmp(cmd,"auto_ut_file_open");
        if (uVar3 == 0)
        {
            uVar3 = g_nIspSkipFuncFlag;
            if (fIsp_UT_Report_File == (CamFsFd)0x0)
            {
                CamFsOpen(&fIsp_UT_Report_File,"unittest.report",0x42,0);
                uVar3 = g_nIspSkipFuncFlag;
            }
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"auto_ut_file_close");
        if (uVar3 == 0)
        {
            CamFsClose(fIsp_UT_Report_File);
            fIsp_UT_Report_File = (CamFsFd)0x0;
            uVar3 = g_nIspSkipFuncFlag;
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"fpga_check_frame_start");
        if (uVar3 == 0)
        {
            iVar11 = 0;
            do
            {
                switch(iVar11)
                {
                    case 1:
                    uVar3 = DrvIsp_GetIrqsCnt(1);
                    uVar10 = DrvIsp_GetIrqsCnt(1);
                    pcVar9 = "AWB_DONE";
                    if (uVar10 == 0)
                    {
                        pcVar4 = "FAIL";
                    }
                    else
                    {
                        pcVar4 = "PASS";
                    }
                    break;
                    case 2:
                    uVar3 = DrvIsp_GetIrqsCnt(2);
                    uVar10 = DrvIsp_GetIrqsCnt(2);
                    pcVar9 = "AWB_ROW_DONE";
                    if (uVar10 == 0)
                    {
                        pcVar4 = "FAIL";
                    }
                    else
                    {
                        pcVar4 = "PASS";
                    }
                    break;
                    case 3:
                    uVar3 = DrvIsp_GetIrqsCnt(3);
                    uVar10 = DrvIsp_GetIrqsCnt(3);
                    pcVar9 = "AF_DONE";
                    if (uVar10 == 0)
                    {
                        pcVar4 = "FAIL";
                    }
                    else
                    {
                        pcVar4 = "PASS";
                    }
                    break;
                    case 4:
                    uVar3 = DrvIsp_GetIrqsCnt(4);
                    uVar10 = DrvIsp_GetIrqsCnt(4);
                    pcVar9 = "MENULOAD_DONE";
                    if (uVar10 == 0)
                    {
                        pcVar4 = "FAIL";
                    }
                    else
                    {
                        pcVar4 = "PASS";
                    }
                    break;
                    case 5:
                    uVar3 = DrvIsp_GetIrqsCnt(5);
                    uVar10 = DrvIsp_GetIrqsCnt(5);
                    pcVar9 = "ISPIF_VSYNC";
                    if (uVar10 == 0)
                    {
                        pcVar4 = "FAIL";
                    }
                    else
                    {
                        pcVar4 = "PASS";
                    }
                    break;
                    case 6:
                    uVar3 = DrvIsp_GetIrqsCnt(6);
                    uVar10 = DrvIsp_GetIrqsCnt(6);
                    pcVar9 = "SW_INT_OUTPUT_DONE";
                    if (uVar10 == 0)
                    {
                        pcVar4 = "FAIL";
                    }
                    else
                    {
                        pcVar4 = "PASS";
                    }
                    break;
                    case 7:
                    uVar3 = DrvIsp_GetIrqsCnt(7);
                    uVar10 = DrvIsp_GetIrqsCnt(7);
                    pcVar9 = "AE_WIN0_DONE";
                    if (uVar10 == 0)
                    {
                        pcVar4 = "FAIL";
                    }
                    else
                    {
                        pcVar4 = "PASS";
                    }
                    break;
                    case 8:
                    uVar3 = DrvIsp_GetIrqsCnt(8);
                    uVar10 = DrvIsp_GetIrqsCnt(8);
                    pcVar9 = "ISP_BUSY_RISING_EDGE";
                    if (uVar10 == 0)
                    {
                        pcVar4 = "FAIL";
                    }
                    else
                    {
                        pcVar4 = "PASS";
                    }
                    break;
                    default:
                    uVar3 = DrvIsp_GetIrqsCnt(0);
                    uVar10 = DrvIsp_GetIrqsCnt(0);
                    pcVar9 = "AE_DONE";
                    if (uVar10 == 0)
                    {
                        pcVar4 = "FAIL";
                    }
                    else
                    {
                        pcVar4 = "PASS";
                    }
                }
                sprintf(tIsp_UT_Report_Buf,"GetIsr %s, Counter = %d; %s\n",pcVar9,uVar3,pcVar4);
                pvVar1 = fIsp_UT_Report_File;
                if (fIsp_UT_Report_File != (CamFsFd)0x0)
                {
                    uVar3 = strlen(tIsp_UT_Report_Buf);
                    CamFsWrite(pvVar1,tIsp_UT_Report_Buf,uVar3);
                }
                iVar11++;
                __memzero(tIsp_UT_Report_Buf,0x80);
            } while (iVar11 != 9);
            iVar11 = (int)g_tIspMidHandler.pChData[0]->nFrameCount;
            if (iVar11 == 0 && *(int *)((int)&g_tIspMidHandler.pChData[0]->nFrameCount + 4) == 0)
            {
                iVar11 = 0;
                pcVar9 = "Isp FrameStartProc() Counter : %d, FAIL\n";
            }
            else
            {
                pcVar9 = "Isp FrameStartProc() Counter : %d, PASS\n";
            }
            sprintf(tIsp_UT_Report_Buf,pcVar9,iVar11);
            uVar3 = g_nIspSkipFuncFlag;
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"fpga_enable");
        if (uVar3 == 0)
        {
            CameraSetSCL2TTL(1);
            uVar3 = g_nIspSkipFuncFlag;
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"fpga_yuv");
        if (uVar3 == 0)
        {
            g_tIspFpgaOpenAttr.ePixelFmt = eCameraPixelFormat_YUYV;
            g_tIspFpgaOpenAttr.nCropWidth = 0x500;
            g_tIspFpgaOpenAttr.eYuvOrder = E_CAMERA_YUV422_UYVY;
            g_tIspFpgaOpenAttr.nOutCropWidth = 0x500;
            g_tIspFpgaOpenAttr.nCropHeight = 0x2d0;
            g_tIspFpgaOpenAttr.nOutCropHeight = 0x2d0;
            g_tIspFpgaOpenAttr.nOutWidth = 0x500;
            g_tIspFpgaOpenAttr.nOutHeight = 0x2d0;
            g_tIspFpgaOpenAttr.eBayerID = eCamerBayerID_RG;
            uVar3 = g_nIspSkipFuncFlag;
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"fpga_init");
        if (uVar3 == 0)
        {
            sscanf(a0,"%s %d %d %d %d",cmd,param,param + 1,param + 2,param + 3);
            __memzero(&g_tIspFpgaOpenAttr,0xa0);
            g_tIspFpgaOpenAttr.nCropWidth = 0x780;
            g_tIspFpgaOpenAttr.nCropHeight = 0x438;
            g_tIspFpgaOpenAttr.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
            g_tIspFpgaOpenAttr.nOutCropWidth = 0x780;
            g_tIspFpgaOpenAttr.nOutCropHeight = 0x438;
            g_tIspFpgaOpenAttr.nOutWidth = 0x780;
            g_tIspFpgaOpenAttr.nOutHeight = 0x438;
            g_tIspFpgaOpenAttr.nCropX = 0;
            g_tIspFpgaOpenAttr.nCropY = 0;
            g_tIspFpgaOpenAttr.eBayerID = eCamerBayerID_RG;
            g_tIspFpgaOpenAttr.eMode = eRealTimeModeNoHDR;
            g_tIspFpgaOpenAttr.ptMemAlloc = NULL;
            g_tIspFpgaOpenAttr.nSerialCh = 0;
            g_tIspFpgaOpenAttr.nOutCropX = 0;
            g_tIspFpgaOpenAttr.nOutCropY = 0;
            g_tIspFpgaOpenAttr.nHdrBufAddrByMI = 0;
            g_tIspFpgaOpenAttr.n3DNRLevel = 0;
            g_tIspFpgaOpenAttr.eRotationType = E_CAMERA_ROTATION_OFF;
            uVar3 = g_nIspSkipFuncFlag;
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"fpga_hdr");
        if (uVar3 == 0)
        {
            g_tIspFpgaOpenAttr.eMode = eRealTimeModeHDR;
            uVar3 = g_nIspSkipFuncFlag;
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"fpga_tie1");
        if (uVar3 == 0)
        {
            g_tIspFpgaOpenAttr.u8ForceIspSclAckEnable = 1;
            uVar3 = g_nIspSkipFuncFlag;
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"fpga_3dnr");
        if (uVar3 == 0)
        {
            g_tIspFpgaOpenAttr.n3DNRLevel = 2;
            uVar3 = g_nIspSkipFuncFlag;
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"fpga_rot");
        if (uVar3 == 0)
        {
            sscanf(a0,"%s %d",cmd,param);
            g_tIspFpgaOpenAttr.n3DNRLevel = 1;
            if (param[0] == 0x5a)
            {
                g_tIspFpgaOpenAttr.eRotationType = E_CAMERA_ROTATION_90;
            }
            else if (param[0] == 0xb4)
            {
                g_tIspFpgaOpenAttr.eRotationType = E_CAMERA_ROTATION_180;
            }
            else if (param[0] == 0x10e)
            {
                g_tIspFpgaOpenAttr.eRotationType = E_CAMERA_ROTATION_270;
            }
            else if (param[0] == 0x168)
            {
                g_tIspFpgaOpenAttr.eRotationType = E_CAMERA_ROTATION_MIRROR;
            }
            else if (param[0] == 0x2d0)
            {
                g_tIspFpgaOpenAttr.eRotationType = E_CAMERA_ROTATION_FLIP;
            }
            else
            {
                g_tIspFpgaOpenAttr.eRotationType = E_CAMERA_ROTATION_OFF;
            }
            uVar3 = g_nIspSkipFuncFlag;
            if ((g_tIspFpgaOpenAttr.eRotationType & ~E_CAMERA_ROTATION_180) == E_CAMERA_ROTATION_90)
            {
                g_tIspFpgaOpenAttr.nOutWidth = g_tIspFpgaOpenAttr.nCropHeight;
                g_tIspFpgaOpenAttr.nOutHeight = g_tIspFpgaOpenAttr.nCropWidth;
            }
            else
            {
                g_tIspFpgaOpenAttr.nOutWidth = g_tIspFpgaOpenAttr.nCropWidth;
                g_tIspFpgaOpenAttr.nOutHeight = g_tIspFpgaOpenAttr.nCropHeight;
            }
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"fpga_open");
        if (uVar3 == 0)
        {
            iVar11 = MhalCameraOpen(&g_tIspFpgaOpenAttr);
            if (iVar11 == 0)
            {
                pcVar9 = "Isp CameraOpen() Pipe PASS\n";
            }
            else
            {
                pcVar9 = "Isp CameraOpen() Pipe FAIL\n";
            }
            strcpy(tIsp_UT_Report_Buf,pcVar9);
            uVar3 = g_nIspSkipFuncFlag;
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"hdr_buf");
        if (uVar3 == 0)
        {
            g_tIspFpgaOpenAttr.eMode = eRealTimeModeHDR;
            g_tIspFpgaOpenAttr.nHdrBufAddrByMI = uVar3;
            iVar11 = CameraIsp_HdrPipeAllocateBuffer (0,&g_tIspFpgaOpenAttr,g_tIspMidHandler.pChData[0], &g_tIspMidHandler.pChData[0]->tIspAttr);
            if (iVar11 == 0)
            {
                strcpy(tIsp_UT_Report_Buf,"ISP_FRAME_BUF PASS\n");
                CamOsPrintf("\nHDR buffer vir=0x%x, miu=0x%x, phy=0x%x",g_tIspMidHandler.tP1Buf.nVirt, g_tIspMidHandler.tP1Buf.nMiuAddr,g_tIspMidHandler.tP1Buf.nPhysAddr);
                uVar3 = g_nIspSkipFuncFlag;
            }
            else
            {
                strcpy(tIsp_UT_Report_Buf,"ISP_FRAME_BUF FAIL\n");
                uVar10 = IspLogGetEn();
                uVar3 = g_nIspSkipFuncFlag;
                if (uVar10 & 0x2)
                {
                    CamOsPrintf("[%s] line: %d CameraIsp_HdrPipeAllocateBuffer Error!!!!!\n","ispmid_fwrite", 0x235);
                    uVar3 = g_nIspSkipFuncFlag;
                }
            }
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"fill_buf");
        if (uVar3 == 0)
        {
            _tCtrl.nPitch = uVar3;
            CamFsOpen(&_tCtrl,"isp_wdma0.bin",0,0);
            uVar3 = g_nIspSkipFuncFlag;
            if (_tCtrl.nPitch != 0)
            {
                CamFsRead((void *)_tCtrl.nPitch,(void *)g_tIspMidHandler.tP1Buf.nVirt,0x3f4800);
                CamFsClose((void *)_tCtrl.nPitch);
                uVar3 = g_nIspSkipFuncFlag;
            }
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"isp_raw");
        if (uVar3 == 0)
        {
            local_14c = uVar3;
            local_148 = uVar3;
            _tCtrl.nPitch = uVar3;
            iVar11 = CameraAllocDmaBuffer (NULL,"isp_raw",0x7e9000,&local_14c,&local_148,&_tCtrl.nPitch,0);
            uVar3 = g_nIspSkipFuncFlag;
            if (iVar11 == 0)
            {
                CamOsPrintf("\nIsp RAW: Phs:0x%x, Virt:0x%x, Miu:0x%x\n",local_14c,local_148,_tCtrl.nPitch);
                g_tIspFpgaOpenAttr.nHdrBufAddrByMI = local_148;
                sscanf(a0,"%s %d",cmd,param);
                CamOsPrintf("CameraIsp_CaptureRawImage Pipe: %d Start...\n",param[0]);
                CameraIsp_CaptureRawImage(0,(u32)(param[0] != 0),_tCtrl.nPitch);
                uVar3 = g_nIspSkipFuncFlag;
            }
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"isp_dma");
        if (uVar3 == 0)
        {
            local_14c = uVar3;
            local_148 = uVar3;
            _tCtrl.nPitch = uVar3;
            iVar11 = CameraAllocDmaBuffer (NULL,"Isp_dma",0x7e9000,&local_14c,&local_148,&_tCtrl.nPitch,0);
            uVar3 = g_nIspSkipFuncFlag;
            if (iVar11 == 0)
            {
                CamOsPrintf("Isp Dma: Phs:0x%x, Virt:0x%x, Miu:0x%x",local_14c,local_148,_tCtrl.nPitch);
                u32Node = 4;
                uVar3 = g_tIspFpgaOpenAttr.nOutWidth;
                uVar10 = g_tIspFpgaOpenAttr.nOutHeight;
LAB_0003f23e:
                g_tIspFpgaOpenAttr.nHdrBufAddrByMI = local_148;
                CameraISP_ImageStoreEnable(0,1,_tCtrl.nPitch,uVar3,uVar10,u32Node);
                uVar3 = g_nIspSkipFuncFlag;
            }
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"isp_dma_crop");
        if (uVar3 == 0)
        {
            local_14c = uVar3;
            local_148 = uVar3;
            _tCtrl.nPitch = uVar3;
            iVar11 = CameraAllocDmaBuffer (NULL,"Isp_dma",0x7e9000,&local_14c,&local_148,&_tCtrl.nPitch,0);
            uVar3 = g_nIspSkipFuncFlag;
            if (iVar11 == 0)
            {
                CamOsPrintf("Isp Dma: Phs:0x%x, Virt:0x%x, Miu:0x%x",local_14c,local_148,_tCtrl.nPitch);
                uVar10 = 0x1e0;
                u32Node = 8;
                uVar3 = 800;
                goto LAB_0003f23e;
            }
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"save_dma");
        if (uVar3 == 0)
        {
            if ((g_tIspFpgaOpenAttr.eRotationType & ~E_CAMERA_ROTATION_180) == E_CAMERA_ROTATION_90)
            {
                pcVar9 = "IspOutput_ROT.Bin";
            }
            else
            {
                pcVar9 = "IspOutput.Bin";
            }
            _tCtrl.nPitch = uVar3;
            CamFsOpen(&_tCtrl,pcVar9,0x42,0);
            uVar3 = g_nIspSkipFuncFlag;
            if (_tCtrl.nPitch != 0)
            {
                if (g_tIspFpgaOpenAttr.nHdrBufAddrByMI != 0)
                {
                    CamFsWrite((void *)_tCtrl.nPitch,(void *)g_tIspFpgaOpenAttr.nHdrBufAddrByMI,0x7e9000);
                }
                CamFsClose((void *)_tCtrl.nPitch);
                CamOsPrintf("\n[save_dma] Done");
                uVar3 = g_nIspSkipFuncFlag;
            }
            goto LAB_0003e85a;
        }
        pCVar7 = (CameraMemAlloctor_t *)strcmp(cmd,"openex");
        if (pCVar7 == NULL)
        {
            __memzero(&tCtrl,0xa0);
            tCtrl.nCropWidth = 0x780;
            tCtrl.nCropHeight = 0x438;
            tCtrl.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
            tCtrl.nOutCropWidth = 0x780;
            tCtrl.nOutCropHeight = 0x438;
            tCtrl.nOutWidth = 0x780;
            tCtrl.nOutHeight = 0x438;
            tCtrl.nCropX = (u32)pCVar7;
            tCtrl.nCropY = (u32)pCVar7;
            tCtrl.eBayerID = (CameraBayerID_e)pCVar7;
            tCtrl.eMode = (CameraMode_e)pCVar7;
            tCtrl.ptMemAlloc = pCVar7;
            tCtrl.nSerialCh = (u32)pCVar7;
            tCtrl.nOutCropX = (u32)pCVar7;
            tCtrl.nOutCropY = (u32)pCVar7;
            tCtrl.nHdrBufAddrByMI = (u32)pCVar7;
            tCtrl.n3DNRLevel = (u32)pCVar7;
            tCtrl.eRotationType = (CameraRotationType_e)pCVar7;
            MhalCameraOpen(&tCtrl);
            uVar3 = g_nIspSkipFuncFlag;
            goto LAB_0003e85a;
        }
        CVar8 = strcmp(cmd,"rdma_config");
        if (CVar8 == eCameraPixelFormat_Bayer8BPP)
        {
            sscanf(a0,"%s %d",cmd,param);
            _tCtrl.ePixelFmt = (g_tIspMidHandler.pChData[0]->tIspAttr).eIspDataPrecision;
            if (_tCtrl.ePixelFmt == ISP_DATAPRECISION_10)
            {
                uVar3 = IspLogGetEn();
                if (uVar3 & 0x1)
                {
                    pcVar9 = "HDR 10-bits\n";
                    goto override_prt_3f3b2_1caeecd2;
                }
            }
            else if (_tCtrl.ePixelFmt == ISP_DATAPRECISION_8)
            {
                _tCtrl.ePixelFmt = CVar8;
                uVar3 = IspLogGetEn();
                if (uVar3 & 0x1)
                {
                    pcVar9 = "HDR 8-bits\n";
                    goto override_prt_3f3b2_1caeecd2;
                }
            }
            else if (_tCtrl.ePixelFmt == ISP_DATAPRECISION_12)
            {
                _tCtrl.ePixelFmt = eCameraPixelFormat_Bayer12BPP;
                uVar3 = IspLogGetEn();
                if (uVar3 & 0x1)
                {
                    pcVar9 = "HDR 12-bits\n";
                    goto override_prt_3f3b2_1caeecd2;
                }
            }
            else
            {
                _tCtrl.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
                uVar3 = IspLogGetEn();
                if (uVar3 & 0x1)
                {
                    pcVar9 = "HDR 16-bits\n";
                    override_prt_3f3b2_1caeecd2: CamOsPrintf(pcVar9);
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
            uVar3 = g_nIspSkipFuncFlag;
            goto LAB_0003e85a;
        }
        CVar8 = strcmp(cmd,"wdma_config");
        if (CVar8 == eCameraPixelFormat_Bayer8BPP)
        {
            __memzero(&_tCtrl,0x48);
            _tCtrl.ePixelFmt = (g_tIspMidHandler.pChData[0]->tIspAttr).eIspDataPrecision;
            if (_tCtrl.ePixelFmt == ISP_DATAPRECISION_10)
            {
                uVar3 = IspLogGetEn();
                if (uVar3 & 0x1)
                {
                    pcVar9 = "HDR 10-bits\n";
                    goto override_prt_3f460_1caeecd2;
                }
            }
            else if (_tCtrl.ePixelFmt == ISP_DATAPRECISION_8)
            {
                _tCtrl.ePixelFmt = CVar8;
                uVar3 = IspLogGetEn();
                if (uVar3 & 0x1)
                {
                    pcVar9 = "HDR 8-bits\n";
                    goto override_prt_3f460_1caeecd2;
                }
            }
            else if (_tCtrl.ePixelFmt == ISP_DATAPRECISION_12)
            {
                _tCtrl.ePixelFmt = eCameraPixelFormat_Bayer12BPP;
                uVar3 = IspLogGetEn();
                if (uVar3 & 0x1)
                {
                    pcVar9 = "HDR 12-bits\n";
                    goto override_prt_3f460_1caeecd2;
                }
            }
            else
            {
                _tCtrl.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
                uVar3 = IspLogGetEn();
                if (uVar3 & 0x1)
                {
                    pcVar9 = "HDR 16-bits\n";
                    override_prt_3f460_1caeecd2: CamOsPrintf(pcVar9);
                }
            }
            _tCtrl.eBayerID = (g_tIspMidHandler.pChData[0]->tIspAttr).eSnrBayerID;
            _tCtrl.nIsRawFetchRingMode = 0;
            _tCtrl.nHeight = g_tIspMidHandler.tP1Buf.nWidth;
            _tCtrl.nStartX = g_tIspMidHandler.tP1Buf.nHeight;
            _tCtrl.eYuvOrder = g_tIspMidHandler.tP1Buf.nMiuAddr;
            _tCtrl.nPitch = g_tIspMidHandler.tP1Buf.nPitch >> 1;
            _tCtrl.nIsRawFetchAutoMode = 1;
            CameraRawStore(g_tIspMidHandler.nCurSerialCh,eRawStoreNode_P0HEAD, (CameraRawStoreCfg_t *)&_tCtrl);
            uVar3 = g_nIspSkipFuncFlag;
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"rdma_trigger");
        if (uVar3 == 0)
        {
            CameraRawFetchTrigger(g_tIspMidHandler.nCurSerialCh,eRawFetchNode_P0HEAD);
            uVar3 = g_nIspSkipFuncFlag;
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"vif_mask_on");
        if (uVar3 == 0)
        {
            u8MaskEn = 1;
            goto LAB_0003ec12;
        }
        uVar3 = strcmp(cmd,"vif_mask_off");
        if (uVar3 == 0) goto LAB_0003ec10;
        uVar3 = strcmp(cmd,"skip_func");
        if (uVar3 == 0)
        {
            sscanf(a0,"%s %d",cmd,param);
            CamOsPrintf("\n[Isp Skip] %d\n",param[0]);
            uVar3 = param[0];
            if (param[0] != 0)
            {
                uVar3 = g_nIspSkipFuncFlag | param[0];
            }
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"delay_100");
        if (uVar3 == 0)
        {
            CamOsMsDelay(100);
            uVar3 = g_nIspSkipFuncFlag;
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"ae_done_ratio");
        if (uVar3 == 0)
        {
            sscanf(a0,"%s %d",cmd,param);
            CamOsPrintf("\n[ae_done] ratio = %d",param[0]);
            CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_NULL);
            pChData = g_tIspMidHandler.pChData[0];
            ptIspAttr = &g_tIspMidHandler.pChData[0]->tIspAttr;
            (g_tIspMidHandler.pChData[0]->tIspAttr).nIspEarlyAeDoneRatio = (u16)param[0];
            CameraIspAlgo_3A_StatisticInit(pChData,ptIspAttr);
            if (g_tIspMidHandler.nCmdQBufMode != 0)
            {
                CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
            }
LAB_0003f56e:
            CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
            uVar3 = g_nIspSkipFuncFlag;
            goto LAB_0003e85a;
        }
        uVar3 = strcmp(cmd,"ae_done_en");
        if (uVar3 == 0)
        {
            sscanf(a0,"%s %d",cmd,param);
            CamOsPrintf("\n[ae_done] En = %d",param[0]);
            CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
            if (param[0] == 0)
            {
                uVar3 = g_tIspMidHandler.pChData[0]->nFlagCus3A & 0xffffff7f;
            }
            else
            {
                uVar3 = g_tIspMidHandler.pChData[0]->nFlagCus3A | 0x80;
            }
            g_tIspMidHandler.pChData[0]->nFlagCus3A = uVar3;
            goto LAB_0003f56e;
        }
        uVar10 = IspLogGetEn();
        uVar3 = g_nIspSkipFuncFlag;
        if (-1 < (int)(uVar10 << 0x1e)) goto LAB_0003e85a;
        pcVar4 = "Invalid command %s!!\n";
        pcVar9 = cmd;
    } while( true );
}

MHAL_CMDQ_Mmap_Info_t gCmdqTestMmapInfo;
struct MHAL_CMDQ_CmdqInterface_s *pVpeMhalCmdQ;
int g_VpeMhalCmdqAvailableID = -1;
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
                    if (pVpeMhalCmdQ->MHAL_CMDQ_KickOffCmdq)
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
            if (CameraCapture3AStatistic(BufType, DestVirtAddr))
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

    strcpy(g_IspRoot, buf);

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
    ispmid_device = pdev;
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

inline void IspMid_Driver_Exit(void)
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
