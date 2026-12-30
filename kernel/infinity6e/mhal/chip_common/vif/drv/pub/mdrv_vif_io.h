#ifndef _CHIP_COMMON_VIF_DRV_PUB_MDRV_VIF_IO_H_
#define _CHIP_COMMON_VIF_DRV_PUB_MDRV_VIF_IO_H_

#include "../../hal/infinity6e/pub/vif_datatype.h"
#include "int-ll64.h"
#include "mhal_vif_datatype.h"

union VIF_IOCTL_CMD
{
    struct
    {
        u32 u32VifDev;
        MHal_VIF_DevCfg_t pstDevAttr;
    } MCU_DevSetConfig;
    struct
    {
        u32 u32VifDev;
    } MCU_DevEnable;
    struct
    {
        u32 u32VifDev;
    } MCU_DevDisable;
    struct
    {
        u32 u32VifChn;
        MHal_VIF_ChnCfg_t pstAttr;
    } MCU_ChnSetConfig;
    struct
    {
        u32 u32VifChn;
    } MCU_ChnEnable;
    struct
    {
        u32 u32VifChn;
    } MCU_ChnDisable;
    struct
    {
        u32 u32VifChn;
        MHal_VIF_ChnStat_t pstStat;
    } MCU_ChnQuery;
    struct
    {
        u32 u32VifChn;
        MHal_VIF_SubChnCfg_t pstAttr;
    } MCU_SubChnSetConfig;
    struct
    {
        u32 u32VifChn;
    } MCU_SubChnEnable;
    struct
    {
        u32 u32VifChn;
    } MCU_SubChnDisable;
    struct
    {
        u32 u32VifChn;
        MHal_VIF_ChnStat_t pstStat;
    } MCU_SubChnQuery;
    struct
    {
        u32 u32VifChn;
        MHal_VIF_PORT u32ChnPort;
        MHal_VIF_RingBufElm_t ptFbInfo __attribute__((aligned(4)));
    } __attribute__((aligned(4))) MCU_Queue_Frame __attribute__((aligned(1)));
    struct
    {
        u32 u32VifChn;
        MHal_VIF_PORT u32ChnPort;
        u32 pNumBuf;
    } MCU_Query_Frame;
    struct
    {
        u32 u32VifChn;
        MHal_VIF_PORT u32ChnPort;
        MHal_VIF_RingBufElm_t ptFbInfo __attribute__((aligned(4)));
    } __attribute__((aligned(4))) MCU_DeQueue_Frame __attribute__((aligned(1)));
    struct
    {
        u32 u32VifChn;
        VIF_SENSOR_INPUT_FORMAT_e svif_sensor_in_format;
        VIF_SENSOR_FORMAT_e PixDepth;
        VIF_CLK_POL PclkPol;
        VIF_CLK_POL VsyncPol;
        VIF_CLK_POL HsyncPol;
        VIF_PIN_POL RstPol;
        u32 CropX;
        u32 CropY;
        u32 CropW;
        u32 CropH;
        u32 CropEnable;
        VifPclk_e Mclk;
    } ParallelCfg_t;
    struct
    {
        u32 u32VifChn;
        u32 group;
        VIF_SENSOR_INPUT_FORMAT_e svif_sensor_in_format;
        VIF_SENSOR_FORMAT_e PixDepth;
        u32 CropX;
        u32 CropY;
        u32 CropW;
        u32 CropH;
        u32 CropEnable;
        u32 HdrEn;
        u32 vc;
    } MipiCfg_t;
    struct
    {
        u32 u32VifChn;
        u32 ImgW;
        u32 ImgH;
        u32 BufMiuAddr;
    } RawStoreCfg_t;
    struct
    {
        u32 u32VifChn;
        u32 uEn;
    } RawDmaEnable_t;
    struct
    {
        u32 u32VifChn;
        u32 nRsePol;
        u32 nMclk;
    } HWReset_t;
    struct
    {
        u32 snrpad_id[4];
        u32 plane_id[4];
    } Dev2SNRPadMux_t;
} __attribute__((packed));

typedef union VIF_IOCTL_CMD VIF_CMD_st;

#endif
