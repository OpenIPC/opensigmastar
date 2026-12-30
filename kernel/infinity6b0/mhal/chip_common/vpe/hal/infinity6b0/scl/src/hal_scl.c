#include "../../../../drv/scl/inc/scl_dbg.h"
#include "../../../common/inc/hal_scl_enum.h"
#include "../inc/hal_scl_st.h"
#include "../inc/hal_scl_capability.h"
#include "../inc/hal_utility.h"
#include "cam_os_wrapper.h"
#include "../../../../drv/scl/inc/linux/drv_scl_os.h"
#include "../inc/hal_scl_irq.h"

void HalUtilityW2BYTEMSKDirect(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);

typedef struct
{
    void *pCtx;
    HalVpeDmaPort_e enPortId;
    long unsigned int u32Val1;
    long unsigned int u32Val2;
} HalSetHwConfig_t;

typedef struct
{
    long unsigned int u32ClkSpeed;
    long unsigned int u32ClkIdx;
} HalSclClk_t;

void HalUtilityW2BYTEMSKRegBuf(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);
static void _HalUtilityFillCmdqStruct(HalUtilityInquire_t *pstInq, long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, HalSclHandlerConfig_t *pCtx);
static short unsigned int _HalUtilityWrite2ByteRegBuffer(HalUtilityInquire_t *pstInq);
static short unsigned int _HalUtilityWrite2ByteInquireBufferWithoutRegBuf(HalUtilityInquire_t *pstInq);
static short unsigned int _HalUtilityWrite2ByteInquireBuffer(HalUtilityInquire_t *pstInq);
void _HalSclHvspSetSWReset(void *pCtx, unsigned char bEn);
void _HalSclHvspSetCropConfig(HalSclHandlerConfig_t *pCtx, HalSetSizeConfig_t *pCfg);
void _HalSclHvspSetBypassEn(HalSetHwConfig_t *pstHwCfg);
void _HalSclHvspSetScalingVeEn(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetScalingVeFactor(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetScalingHoEn(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetScalingHoFacotr(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetModeYHo(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetModeYVe(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetModeCHo(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetModeCVe(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetModeLineBuffer(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetHspFixFilterY(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetVspFixFilterY(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetHspDithEn(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetVspDithEn(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetHspCoringEnC(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetHspCoringEnY(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetVspCoringEnC(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetVspCoringEnY(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetHspCoringThrdC(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetHspCoringThrdY(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetVspCoringThrdC(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetVspCoringThrdY(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetHVSPInputSize(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetHVSPOutputSize(HalSetHwConfig_t *pCfg);
static inline long unsigned int _HalSclHvspGetQpHistogram(HalVpeDmaPort_e enHalPortId);
void _HalSclHvspSetPatTgEn(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetTestPatSize(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetPatTgVsyncSt(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetPatTgVsyncEnd(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetPatTgVfdeSt(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetPatTgVfdeEnd(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetPatTgVdeSt(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetPatTgVdeEnd(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetPatTgVtt(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetPatTgHsyncSt(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetPatTgHsyncEnd(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetPatTgHfdeSt(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetPatTgHfdeEnd(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetPatTgHdeSt(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetPatTgHdeEnd(HalSetHwConfig_t *pCfg);
void _HalSclHvspSetPatTgHtt(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetRegLen(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetRegTh(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetPriThd(HalSetHwConfig_t *pCfg);
void _HalSclDmaHkForceAuto(HalSetHwConfig_t *pCfg);
void _HalSclDmaDbHwAuto(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetFrameDoneIntDependOnTrigSync(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetTrigModeRefVsync(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetTrigMode(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetHandshakeForce(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetSC1ToOthersHandshakeForce(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetCheckFrmEndSignal(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetDMATrigger(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetDMAEn(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetIMIEn(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetBufferConfig(HalSetHwConfig_t *pCfg, HalSetProcessConfig_t *pstBufCfg);
void _HalSclHwSetCscY2R(HalSetHwConfig_t *pCfg);
void _HalSclHwSetCscY2RFor264(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetConfig(HalSetHwConfig_t *pCfg, HalSetDmaConfig_t *pstDmaCfg);
unsigned char _HalSclDmaSetOutputMatchline(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetVSyncRegenMode(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetRegenVSyncVariableWidthEn(HalSetHwConfig_t *pCfg);
void _HalSclSetMirror(HalSetHwConfig_t *pCfg);
void _HalSclSetFlip(HalSetHwConfig_t *pCfg);
void _HalSclSetHvsp1Swap(HalSetHwConfig_t *pCfg);
void _HalSclSetHvsp2Swap(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetRegenVSyncRefEdgeMode(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetRegenVSyncWidth(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetRegenVSyncStartPoint(HalSetHwConfig_t *pCfg);
void _HalSclDmaTrigRegenVSync(HalSetHwConfig_t *pCfg);
void _HalSclDmaSetJpeHandShakeConfig(HalSetHwConfig_t *pCfg, HalSetProcessConfig_t *stBufCfg);
void _HalSclDmaSetVencHandShakeConfig(HalSetHwConfig_t *pCfg, HalSetProcessConfig_t *stBufCfg);
void _HalSclDmaHWInit(HalSclHandlerConfig_t *pCtx);
void _HalSclHvspSRAMDumpHSP(long unsigned int u32Sram, long unsigned int u32reg);
void _HalSclHvspSRAMDumpVSP(long unsigned int u32Sram, long unsigned int u32reg);
unsigned char _HalSclHvspSetSRAMDump(HalSclHvspSramDumpType_e endump, long unsigned int u32Sram, long unsigned int u32reg);
unsigned char _HalSclHvspSRAM_Dump(HalSclHvspSramDumpType_e endump, long unsigned int u32Sram);
void _HalSclHvspSetHorizotnalScalingConfig(HalSetHwConfig_t *pCfg, long unsigned int u32Ratio);
void _HalSclHvspSetVerticalScalingConfig(HalSetHwConfig_t *pCfg, long unsigned int u32Ratio);
void _HalSclSetHvspSize(HalSetHwConfig_t *pHwCfg, HalSetSizeConfig_t *pCfg);
void _HalSclSetDmaSize(HalSetHwConfig_t *pHwCfg, HalSetSizeConfig_t *pCfg);
void _HalSclDmaBind(HalSetHwConfig_t *pHwCfg, HalSclHwCtxConfig_t *pvSclHalHwCtx);
void _HalSclHwSetPat(HalSetHwConfig_t *pHwCfg, HalSetInputConfig_t *pCfg);
void _HalSclHwRegFlipWriteDummy(HalSclHandlerConfig_t *pCtx);
void _HalSclHwRegFlipOpenCmdqMsk(HalSclHandlerConfig_t *pCtx);
void _HalSclHwRegFlipThenWaitDoneGet(HalSclHandlerConfig_t *pCtx);
void _HalSclHwWaitDoneCmd(HalSclHandlerConfig_t *pCtx);
void _HalSclHwWaitDone(HalSclHandlerConfig_t *pCtx);
void _HalSclHwSetWaitDoneDummy(HalSclHandlerConfig_t *pCtx);
short unsigned int _HalSclCalPollingTime(MhalSclHandleConfig_t *pMhalCtx);
void _HalSclHwSetDelayToFlipNextFrame(HalSclHandlerConfig_t *pCtx);
void HalSclHvspFclk1(long unsigned int u32Clk);
void HalSclGetAllFclk1Para(void);
void HalSclHwWaitDone(HalSclHandlerConfig_t *pCtx, HalSclWaitDoneType_e enWait);
inline short unsigned int HalSclGetRegVal(long unsigned int u32Reg);
void HalSclSetRegisterForceByInst(HalSclHandlerConfig_t *pCtx, long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);
inline void HalSclSetDummyReg(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);
void HalSclHwInit(void);
void HalSclHwDeInit(void);
void HalSclHwChanOpen(HalSclHandlerConfig_t *pCtx);
void HalSclForceCmdqIrq(HalSclHandlerConfig_t *pCtx, unsigned char bEn);
void HalSclHwClose(HalSclHandlerConfig_t *pCtx);
void HalSclHwGetQpHistogram(HalSclHandlerConfig_t *pCtx, HalSetQpHistogramConfig_t *pstQpCfg);
void HalSclHwSetSizeConfig(HalSclHandlerConfig_t *pCtx, HalSetSizeConfig_t *pstSizeCfg);
void HalSclHwSetPatGenConfig(HalSclHandlerConfig_t *pCtx, HalSetInputConfig_t *pstInputCfg);
void HalSclHwSetInputConfig(HalSclHandlerConfig_t *pCtx, HalSetInputConfig_t *pstInputCfg);
void HalSclHwRegFlip(HalSclHandlerConfig_t *pCtx, HalSetRegFilpConfig_t *pstRegFlipCfg);
void HalSclDmaSetMirror(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg);
void HalSclDmaSetFlip(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg);
void HalSclDmaSetRot(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg);
void HalSclSetHvsp1Swap(HalSclHandlerConfig_t *pCtx, unsigned char bSwap);
void HalSclSetHvsp2Swap(HalSclHandlerConfig_t *pCtx, unsigned char bSwap);
void HalSclDmaSetConfig(HalSclHandlerConfig_t *pCtx, HalSetDmaConfig_t *pstDmaCfg);
void HalSclDmaSetBufferConfig(HalSclHandlerConfig_t *pCtx, HalSetProcessConfig_t *pstProcessCfg);
void HalSclDmaSetCheckFrmEndSignal(HalSclHandlerConfig_t *pCtx, HalSetCheckDmaSignalConfig_t *pstChkDmaSigCfg);
void HalSclHwSetFclk1Clock(long unsigned int u32Clk);
long unsigned int HalSclHwGetDefaultFclk1Clock(long unsigned int u32IsOD, long unsigned int *pu32DefClkIdx);
long unsigned int HalSclHwGetFclk1ClockRateByIdx(long unsigned int u32Idx);
long unsigned int HalSclHwGetSupportFclk1ClockNum(void);
void HalSclHwShowAllFclk1Clock(void);
long unsigned int HalSclClkGetCID(unsigned char ClkNum);

unsigned char MST_SRAM1_Main[2][320] = {
    {
        19, 71, 114, 192, 132, 19, 71, 98, 64, 133, 21, 71, 50, 192, 133, 22, 71, 34, 192, 133, 23, 69, 2, 128, 133, 24,
        69, 34, 0, 134, 26, 69, 82, 128, 134, 27, 67, 114, 128, 134, 28, 67, 130, 128, 134, 29, 65, 178, 0, 135, 30, 65,
        194, 0, 135, 31, 63, 242, 128, 135, 32, 61, 34, 1, 136, 33, 59, 66, 1, 136, 34, 59, 98, 129, 136, 35, 57, 146, 1,
        137, 36, 55, 178, 1, 137, 37, 51, 226, 1, 137, 38, 51, 242, 1, 137, 38, 45, 66, 2, 138, 39, 41, 114, 2, 138, 40,
        43, 130, 130, 138, 41, 39, 178, 130, 138, 41, 35, 226, 2, 139, 42, 33, 18, 131, 139, 42, 27, 66, 131, 139, 43, 25,
        114, 3, 140, 43, 21, 162, 131, 140, 44, 17, 210, 131, 140, 45, 15, 2, 4, 141, 44, 9, 34, 4, 141, 45, 5, 82, 4,
        141, 46, 3, 146, 4, 142, 46, 255, 177, 4, 142, 47, 253, 225, 132, 142, 46, 245, 17, 133, 142, 47, 241, 65, 133,
        142, 47, 239, 113, 133, 143, 48, 235, 161, 133, 143, 47, 229, 209, 5, 144, 48, 225, 1, 6, 144, 48, 219, 49, 6,
        144, 48, 213, 129, 6, 145, 48, 207, 177, 6, 145, 48, 207, 193, 134, 145, 48, 197, 17, 135, 145, 48, 193, 49, 135,
        145, 48, 189, 113, 135, 146, 48, 181, 193, 7, 147, 48, 179, 209, 7, 147, 48, 171, 17, 8, 147, 47, 165, 65, 136,
        147, 48, 161, 113, 136, 147, 48, 155, 161, 136, 147, 47, 149, 209, 8, 148, 47, 143, 1, 9, 148, 47, 137, 65, 137,
        148, 46, 131, 113, 9, 149, 46, 125, 161, 9, 149, 47, 121, 225, 137, 149, 46, 111, 33, 138, 149, 46, 107, 81, 10,
        150, 45, 99, 129, 10, 150, 45, 95, 177, 138, 150,
    },
    {
        19, 71, 114, 192, 132, 19, 71, 98, 64, 133, 21, 71, 50, 192, 133, 22, 71, 34, 192, 133, 23, 69, 2, 128, 133, 24,
        69, 34, 0, 134, 26, 69, 82, 128, 134, 27, 67, 114, 128, 134, 28, 67, 130, 128, 134, 29, 65, 178, 0, 135, 30, 65,
        194, 0, 135, 31, 63, 242, 128, 135, 32, 61, 34, 1, 136, 33, 59, 66, 1, 136, 34, 59, 98, 129, 136, 35, 57, 146, 1,
        137, 36, 55, 178, 1, 137, 37, 51, 226, 1, 137, 38, 51, 242, 1, 137, 38, 45, 66, 2, 138, 39, 41, 114, 2, 138, 40,
        43, 130, 130, 138, 41, 39, 178, 130, 138, 41, 35, 226, 2, 139, 42, 33, 18, 131, 139, 42, 27, 66, 131, 139, 43, 25,
        114, 3, 140, 43, 21, 162, 131, 140, 44, 17, 210, 131, 140, 45, 15, 2, 4, 141, 44, 9, 34, 4, 141, 45, 5, 82, 4,
        141, 46, 3, 146, 4, 142, 46, 255, 177, 4, 142, 47, 253, 225, 132, 142, 46, 245, 17, 133, 142, 47, 241, 65, 133,
        142, 47, 239, 113, 133, 143, 48, 235, 161, 133, 143, 47, 229, 209, 5, 144, 48, 225, 1, 6, 144, 48, 219, 49, 6,
        144, 48, 213, 129, 6, 145, 48, 207, 177, 6, 145, 48, 207, 193, 134, 145, 48, 197, 17, 135, 145, 48, 193, 49, 135,
        145, 48, 189, 113, 135, 146, 48, 181, 193, 7, 147, 48, 179, 209, 7, 147, 48, 171, 17, 8, 147, 47, 165, 65, 136,
        147, 48, 161, 113, 136, 147, 48, 155, 161, 136, 147, 47, 149, 209, 8, 148, 47, 143, 1, 9, 148, 47, 137, 65, 137,
        148, 46, 131, 113, 9, 149, 46, 125, 161, 9, 149, 47, 121, 225, 137, 149, 46, 111, 33, 138, 149, 46, 107, 81, 10,
        150, 45, 99, 129, 10, 150, 45, 95, 177, 138, 150,
    },
};
unsigned char MST_SRAM2_Main[2][320] = {
    {
        61, 0, 225, 131, 2, 61, 0, 225, 131, 2, 60, 0, 241, 131, 2, 59, 0, 1, 132, 2, 58, 0, 17, 132, 2, 58, 0, 17, 132,
        2, 57, 0, 33, 132, 2, 56, 0, 49, 132, 2, 55, 0, 65, 132, 2, 55, 0, 65, 132, 2, 54, 0, 81, 132, 2, 53, 0, 97, 132,
        2, 52, 0, 113, 132, 2, 52, 0, 113, 132, 2, 51, 0, 129, 132, 2, 51, 254, 144, 132, 2, 50, 254, 160, 132, 2, 49,
        254, 176, 132, 2, 48, 254, 176, 4, 3, 47, 254, 192, 4, 3, 47, 252, 208, 4, 3, 46, 252, 224, 4, 3, 45, 252, 240, 4,
        3, 45, 252, 240, 4, 3, 44, 252, 0, 5, 3, 43, 250, 16, 133, 3, 43, 250, 16, 133, 3, 42, 250, 32, 133, 3, 41, 248,
        64, 133, 3, 40, 248, 64, 5, 4, 39, 248, 80, 5, 4, 39, 248, 80, 5, 4, 38, 246, 96, 133, 4, 37, 246, 112, 133, 4,
        37, 244, 128, 133, 4, 37, 244, 128, 133, 4, 36, 244, 144, 133, 4, 35, 242, 160, 5, 5, 35, 242, 160, 5, 5, 34, 242,
        176, 5, 5, 33, 240, 192, 133, 5, 32, 240, 208, 133, 5, 32, 240, 208, 133, 5, 32, 238, 224, 133, 5, 31, 236, 240,
        5, 6, 31, 236, 240, 5, 6, 30, 236, 0, 6, 6, 29, 234, 16, 134, 6, 28, 234, 32, 134, 6, 28, 232, 32, 6, 7, 27, 232,
        48, 6, 7, 27, 230, 64, 6, 7, 26, 230, 64, 134, 7, 26, 228, 80, 134, 7, 25, 226, 96, 6, 8, 25, 226, 96, 6, 8, 24,
        226, 112, 6, 8, 23, 224, 128, 134, 8, 23, 222, 128, 6, 9, 23, 222, 128, 6, 9, 22, 220, 160, 6, 9, 22, 220, 160, 6,
        9, 21, 218, 176, 134, 9, 21, 216, 176, 6, 10,
    },
    {
        57, 20, 145, 3, 2, 56, 20, 161, 3, 2, 55, 20, 177, 3, 2, 55, 20, 193, 131, 1, 54, 20, 209, 131, 1, 53, 20, 225,
        131, 1, 52, 20, 241, 131, 1, 52, 20, 241, 131, 1, 51, 20, 17, 4, 1, 50, 20, 33, 4, 1, 49, 20, 49, 4, 1, 48, 20,
        65, 4, 1, 48, 20, 65, 4, 1, 47, 20, 65, 132, 1, 46, 20, 81, 132, 1, 45, 18, 113, 132, 1, 45, 18, 113, 132, 1, 44,
        18, 129, 132, 1, 43, 18, 145, 132, 1, 42, 16, 177, 132, 1, 42, 16, 177, 132, 1, 41, 16, 193, 132, 1, 40, 16, 193,
        4, 2, 39, 14, 225, 4, 2, 39, 14, 225, 4, 2, 38, 12, 1, 5, 2, 37, 12, 17, 5, 2, 37, 12, 1, 133, 2, 36, 10, 33, 133,
        2, 35, 10, 49, 133, 2, 34, 10, 65, 133, 2, 34, 8, 81, 133, 2, 33, 8, 81, 5, 3, 32, 6, 113, 5, 3, 32, 6, 113, 5, 3,
        31, 4, 145, 5, 3, 31, 4, 145, 5, 3, 30, 2, 161, 133, 3, 29, 2, 177, 133, 3, 29, 0, 193, 133, 3, 28, 0, 209, 133,
        3, 27, 254, 224, 5, 4, 27, 254, 224, 5, 4, 26, 252, 0, 6, 4, 26, 252, 240, 133, 4, 25, 250, 16, 134, 4, 25, 248,
        32, 134, 4, 24, 248, 48, 134, 4, 23, 246, 64, 6, 5, 23, 246, 64, 6, 5, 22, 244, 96, 6, 5, 22, 242, 96, 134, 5, 21,
        242, 112, 134, 5, 21, 240, 128, 134, 5, 20, 238, 144, 6, 6, 20, 238, 144, 6, 6, 19, 236, 160, 134, 6, 19, 234,
        176, 134, 6, 18, 234, 192, 134, 6, 18, 232, 192, 6, 7, 17, 230, 224, 6, 7, 17, 230, 224, 6, 7, 17, 228, 224, 134,
        7, 16, 226, 0, 135, 7,
    },
};

#define HAL_SCL_DBG_LV_HVSP()   (gbDbgMessageLv[8] & 0x80)
#define HAL_SCL_DBG_LV_FLIP()   (gbDbgMessageLv[8] & 0x04)

#define HAL_SCL_DBG(_lv, _fmt, _args...)                   \
    do                                                     \
    {                                                      \
        if (_lv)                                           \
        {                                                  \
            if (gbDbgMessageLv[6])                         \
            {                                              \
                CamOsPrintf(KERN_WARNING _fmt, ##_args);   \
            }                                              \
            else                                           \
            {                                              \
                CamOsPrintf(KERN_DEBUG _fmt, ##_args);     \
            }                                              \
        }                                                  \
    } while (0)

#define HAL_SCL_INFO(_fmt, _args...) CamOsPrintf(KERN_DEBUG _fmt, ##_args)
#define HAL_SCL_ERR(_fmt, _args...)  CamOsPrintf(KERN_WARNING "\x1b[1;31m" _fmt "\x1b[m", ##_args)

#define HAL_SCL_LOCK_RETRY  0x10000

extern MhalSclHandleConfig_t *m_pstJpeHkSclMhalCtx;

static long unsigned int _HalSclGetChipRevision(void);
static short unsigned int _HalSclDmaGetCheckFrmEndSigBit(long unsigned int u32PortId, long unsigned int u32SrcSel);
static void _HalSclHwSetDmaBind(HalSclHandlerConfig_t *pCtx);
static void _HalSclHwSetRdmaPortFormat(HalSetHwConfig_t *pstHwCfg, HalSetInputConfig_t *pstInputCfg);

static const HalSclClk_t m_stSclClkOptionTbl[4] = {{0x1312D000, 3}, {0x112A8800, 2}, {0xE4E1C00, 1}, {0xA408300}};

long unsigned int gbSram[6] = {0, 1, 0, 16, 17, 16};

unsigned char gbForceSram[6];

void _HalSclHvspSetSWReset(void *pCtx, unsigned char bEn)
{
    u16 u16Val;

    u16Val = (u16)bEn;
    if (bEn != 0)
    {
        u16Val = 1;
    }
    HalUtilityW2BYTEMSK(0x121802,u16Val,1,pCtx);
    HalUtilityW2BYTEMSK(0x121802,0,1,pCtx);
}

void _HalSclHvspSetCropConfig(HalSclHandlerConfig_t *pCtx, HalSetSizeConfig_t *pCfg)
{
    u8 bVar1;
    u16 u16Val;
    HalVpeDmaPort_e HVar2;
    int iVar3;

    HVar2 = pCfg->pstInQ->enPortId;
    iVar3 = 0;
    if (HVar2 != E_HAL_SCL_OUTPUT_PORT0)
    {
        if (HVar2 == E_HAL_SCL_OUTPUT_PORT2)
        {
            iVar3 = 0x30;
        }
        else if (HVar2 == E_HAL_SCL_OUTPUT_PORT1)
        {
            iVar3 = 0x20;
        }
        else
        {
            iVar3 = 0x10;
        }
    }
    bVar1 = (pCfg->stPreCropCfg).bCropEn;
    u16Val = (u16)bVar1;
    if (bVar1 != 0)
    {
        u16Val = 1;
    }
    HalUtilityW2BYTEMSK(iVar3 + 0x121900,u16Val,1,pCtx);
    HalUtilityW2BYTEMSK(iVar3 + 0x121902,(pCfg->stSrcSizeCfg).u16Width,0x1fff,pCtx);
    HalUtilityW2BYTEMSK(iVar3 + 0x121904,(pCfg->stSrcSizeCfg).u16Height,0x1fff,pCtx);
    HalUtilityW2BYTEMSK(iVar3 + 0x121906,(pCfg->stPreCropCfg).stCropWin.u16X,0x1fff,pCtx);
    HalUtilityW2BYTEMSK(iVar3 + 0x121908,(pCfg->stPreCropCfg).stCropWin.u16Width,0x1fff,pCtx);
    HalUtilityW2BYTEMSK(iVar3 + 0x12190a,(pCfg->stPreCropCfg).stCropWin.u16Y,0x1fff,pCtx);
    HalUtilityW2BYTEMSK(iVar3 + 0x12190c,(pCfg->stPreCropCfg).stCropWin.u16Height,0x1fff,pCtx);
}

void _HalSclHvspSetBypassEn(HalSetHwConfig_t *pstHwCfg)
{
    unsigned long u32Reg;
    u16 u16Val;
    HalVpeDmaPort_e HVar1;

    HVar1 = pstHwCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121040;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121140;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121240;
    }
    if (pstHwCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x8000;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,0x8000,pstHwCfg->pCtx);
}

void _HalSclHvspSetScalingVeEn(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    u16 u16Val;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121014;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121114;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121214;
    }
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x100;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,0x100,pCfg->pCtx);
}

void _HalSclHvspSetScalingVeFactor(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;
    u32 uVar1;
    HalVpeDmaPort_e HVar2;
    unsigned long u32Reg;

    HVar2 = pCfg->enPortId;
    if (HVar2 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121012;
    }
    else if (HVar2 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121112;
    }
    else
    {
        if (HVar2 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121212;
    }
    HalUtilityW2BYTEMSK(u32Reg,(u16)pCfg->u32Val1,0xffff,pCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg + 2,(u16)*(u8 *)((int)&pCfg->u32Val1 + 2),0xff,pCfg->pCtx);
    uVar1 = pCfg->u32Val1 >> 1;
    if (((uVar1 - 0x80000 & 0xff000000) == 0) && (pCfg->u32Val1 != 0))
    {
        HalUtilityW2BYTEMSK(u32Reg - 0xc,(u16)uVar1,0xffff,pCfg->pCtx);
        u16Val = (u16)(u8)((pCfg->u32Val1 >> 1) - 0x80000 >> 0x10);
    }
    else
    {
        HalUtilityW2BYTEMSK(u32Reg - 0xc,0,0xffff,pCfg->pCtx);
        u16Val = 0;
    }
    HalUtilityW2BYTEMSK(u32Reg - 10,u16Val,0xff,pCfg->pCtx);
}

void _HalSclHvspSetScalingHoEn(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    u16 u16Val;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121010;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121110;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121210;
    }
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x100;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,0x100,pCfg->pCtx);
}

void _HalSclHvspSetScalingHoFacotr(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;
    u32 uVar1;
    HalVpeDmaPort_e HVar2;
    unsigned long u32Reg;

    HVar2 = pCfg->enPortId;
    if (HVar2 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x12100e;
    }
    else if (HVar2 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x12110e;
    }
    else
    {
        if (HVar2 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x12120e;
    }
    HalUtilityW2BYTEMSK(u32Reg,(u16)pCfg->u32Val1,0xffff,pCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg + 2,(u16)*(u8 *)((int)&pCfg->u32Val1 + 2),0xff,pCfg->pCtx);
    uVar1 = pCfg->u32Val1 >> 1;
    if (((uVar1 - 0x80000 & 0xfff00000) == 0) && (pCfg->u32Val1 != 0))
    {
        HalUtilityW2BYTEMSK(u32Reg - 0xc,(u16)uVar1,0xffff,pCfg->pCtx);
        u16Val = (u16)(u8)((pCfg->u32Val1 >> 1) - 0x80000 >> 0x10);
    }
    else
    {
        HalUtilityW2BYTEMSK(u32Reg - 0xc,0,0xffff,pCfg->pCtx);
        u16Val = 0;
    }
    HalUtilityW2BYTEMSK(u32Reg - 10,u16Val,0xff,pCfg->pCtx);
}

void _HalSclHvspSetModeYHo(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;
    HalVpeDmaPort_e HVar1;
    unsigned long u32Reg;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121016;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121116;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121216;
    }
    HalUtilityW2BYTEMSK(u32Reg,(u16)(pCfg->u32Val1 != 0),1,pCfg->pCtx);
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x40;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,0x40,pCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg,0,0x80,pCfg->pCtx);
}

void _HalSclHvspSetModeYVe(HalSetHwConfig_t *pCfg)
{
    u16 uVar1;
    HalVpeDmaPort_e HVar2;
    unsigned long u32Reg;

    HVar2 = pCfg->enPortId;
    if (HVar2 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121016;
    }
    else if (HVar2 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121116;
    }
    else
    {
        if (HVar2 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121216;
    }
    if (pCfg->u32Val1 == 0)
    {
        uVar1 = 0;
    }
    else
    {
        uVar1 = 0x100;
    }
    HalUtilityW2BYTEMSK(u32Reg,uVar1,0x100,pCfg->pCtx);
    if (pCfg->u32Val1 == 0)
    {
        uVar1 = 0;
    }
    else
    {
        uVar1 = 0x4000;
    }
    HalUtilityW2BYTEMSK(u32Reg,uVar1,0x4000,pCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg,0,0x8000,pCfg->pCtx);
}

void _HalSclHvspSetModeCHo(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;
    HalVpeDmaPort_e HVar1;
    unsigned long u32Reg;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121016;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121116;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121216;
    }
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 2;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,0xe,pCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg,0,0x10,pCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg,0,0x20,pCfg->pCtx);
}

void _HalSclHvspSetModeCVe(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;
    HalVpeDmaPort_e HVar1;
    unsigned long u32Reg;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121016;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121116;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121216;
    }
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x200;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,0xe00,pCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg,0,0x1000,pCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg,0,0x2000,pCfg->pCtx);
}

void _HalSclHvspSetModeLineBuffer(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;

    if (pCfg->enPortId != E_HAL_SCL_OUTPUT_PORT2)
    {
        return;
    }
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x800;
    }
    HalUtilityW2BYTEMSK(0x121216,u16Val,0x800,pCfg->pCtx);
}

void _HalSclHvspSetHspFixFilterY(HalSetHwConfig_t *pCfg)
{
    u16 uVar1;
    HalVpeDmaPort_e HVar2;
    unsigned long u32Reg;

    HVar2 = pCfg->enPortId;
    if (HVar2 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121018;
    }
    else if (HVar2 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121118;
    }
    else
    {
        if (HVar2 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121218;
    }
    if (pCfg->u32Val2 == 0)
    {
        uVar1 = 0;
    }
    else
    {
        uVar1 = 0x40;
    }
    HalUtilityW2BYTEMSK(u32Reg,uVar1,0x40,pCfg->pCtx);
    if (pCfg->u32Val1 == 0)
    {
        uVar1 = 0;
    }
    else
    {
        uVar1 = 0x80;
    }
    HalUtilityW2BYTEMSK(u32Reg,uVar1,0x80,pCfg->pCtx);
}

void _HalSclHvspSetVspFixFilterY(HalSetHwConfig_t *pCfg)
{
    u16 uVar1;
    HalVpeDmaPort_e HVar2;
    unsigned long u32Reg;

    HVar2 = pCfg->enPortId;
    if (HVar2 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121018;
    }
    else if (HVar2 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121118;
    }
    else
    {
        if (HVar2 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121218;
    }
    if (pCfg->u32Val2 == 0)
    {
        uVar1 = 0;
    }
    else
    {
        uVar1 = 0x4000;
    }
    HalUtilityW2BYTEMSK(u32Reg,uVar1,0x4000,pCfg->pCtx);
    if (pCfg->u32Val1 == 0)
    {
        uVar1 = 0;
    }
    else
    {
        uVar1 = 0x8000;
    }
    HalUtilityW2BYTEMSK(u32Reg,uVar1,0x8000,pCfg->pCtx);
}

void _HalSclHvspSetHspDithEn(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121018;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121118;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121218;
    }
    HalUtilityW2BYTEMSK(u32Reg,(u16)(pCfg->u32Val1 != 0),1,pCfg->pCtx);
}

void _HalSclHvspSetVspDithEn(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    u16 u16Val;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121018;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121118;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121218;
    }
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 2;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,2,pCfg->pCtx);
}

void _HalSclHvspSetHspCoringEnC(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    u16 u16Val;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121018;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121118;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121218;
    }
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x100;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,0x100,pCfg->pCtx);
}

void _HalSclHvspSetHspCoringEnY(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    u16 u16Val;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121018;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121118;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121218;
    }
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x200;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,0x200,pCfg->pCtx);
}

void _HalSclHvspSetVspCoringEnC(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    u16 u16Val;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121018;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121118;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121218;
    }
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x400;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,0x400,pCfg->pCtx);
}

void _HalSclHvspSetVspCoringEnY(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    u16 u16Val;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121018;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121118;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121218;
    }
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x800;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,0x800,pCfg->pCtx);
}

void _HalSclHvspSetHspCoringThrdC(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x12101a;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x12111a;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x12121a;
    }
    HalUtilityW2BYTEMSK(u32Reg,(u16)pCfg->u32Val1,0xff,pCfg->pCtx);
}

void _HalSclHvspSetHspCoringThrdY(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x12101a;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x12111a;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x12121a;
    }
    HalUtilityW2BYTEMSK(u32Reg,(u16)(pCfg->u32Val1 << 8),0xff00,pCfg->pCtx);
}

void _HalSclHvspSetVspCoringThrdC(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x12101c;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x12111c;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x12121c;
    }
    HalUtilityW2BYTEMSK(u32Reg,(u16)pCfg->u32Val1,0xff,pCfg->pCtx);
}

void _HalSclHvspSetVspCoringThrdY(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x12101c;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x12111c;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x12121c;
    }
    HalUtilityW2BYTEMSK(u32Reg,(u16)(pCfg->u32Val1 << 8),0xff00,pCfg->pCtx);
}

void _HalSclHvspSetHVSPInputSize(HalSetHwConfig_t *pCfg)
{
    HalVpeDmaPort_e HVar1;
    unsigned long u32Reg;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121040;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121140;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121240;
    }
    HalUtilityW2BYTEMSK(u32Reg,(u16)pCfg->u32Val1,0x1fff,pCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg + 2,(u16)pCfg->u32Val2,0xfff,pCfg->pCtx);
}

void _HalSclHvspSetHVSPOutputSize(HalSetHwConfig_t *pCfg)
{
    HalVpeDmaPort_e HVar1;
    unsigned long u32Reg;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121044;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121144;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121244;
    }
    HalUtilityW2BYTEMSK(u32Reg,(u16)pCfg->u32Val1,0x1fff,pCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg + 2,(u16)pCfg->u32Val2,0xfff,pCfg->pCtx);
}

void _HalSclHvspSetPatTgEn(HalSetHwConfig_t *pCfg)
{
    u16 uVar1;

    if (pCfg->u32Val1 == 0)
    {
        uVar1 = 0;
    }
    else
    {
        uVar1 = 0x8003;
    }
    HalUtilityW2BYTEMSK(0x121880,uVar1,0x8003,pCfg->pCtx);
    if ((pCfg->u32Val2 & 2) == 0)
    {
        uVar1 = 0;
    }
    else
    {
        uVar1 = 4;
    }
    HalUtilityW2BYTEMSK(0x121880,uVar1,4,pCfg->pCtx);
    if ((pCfg->u32Val2 & 1) == 0)
    {
        uVar1 = 0;
    }
    else
    {
        uVar1 = 3;
    }
    HalUtilityW2BYTEMSK(0x1218e0,uVar1,3,pCfg->pCtx);
    HalUtilityW2BYTEMSK(0x121888,(u16)(pCfg->u32Val1 != 0),1,pCfg->pCtx);
}

void _HalSclHvspSetTestPatSize(HalSetHwConfig_t *pCfg)
{
    HalUtilityW2BYTEMSK(0x121884,(u16)pCfg->u32Val1 | (short)pCfg->u32Val2 << 8,0xffff,pCfg->pCtx);
}

void _HalSclHvspSetPatTgVsyncSt(HalSetHwConfig_t *pCfg)
{
    HalUtilityW2BYTEMSK(0x1218e2,(u16)pCfg->u32Val1,0xffff,pCfg->pCtx);
}

void _HalSclHvspSetPatTgVsyncEnd(HalSetHwConfig_t *pCfg)
{
    HalUtilityW2BYTEMSK(0x1218e4,(u16)pCfg->u32Val1,0xffff,pCfg->pCtx);
}

void _HalSclHvspSetPatTgVfdeSt(HalSetHwConfig_t *pCfg)
{
    HalUtilityW2BYTEMSK(0x1218e6,(u16)pCfg->u32Val1,0xffff,pCfg->pCtx);
}

void _HalSclHvspSetPatTgVfdeEnd(HalSetHwConfig_t *pCfg)
{
    HalUtilityW2BYTEMSK(0x1218e8,(u16)pCfg->u32Val1,0xffff,pCfg->pCtx);
}

void _HalSclHvspSetPatTgVdeSt(HalSetHwConfig_t *pCfg)
{
    HalUtilityW2BYTEMSK(0x1218ea,(u16)pCfg->u32Val1,0xffff,pCfg->pCtx);
}

void _HalSclHvspSetPatTgVdeEnd(HalSetHwConfig_t *pCfg)
{
    HalUtilityW2BYTEMSK(0x1218ec,(u16)pCfg->u32Val1,0xffff,pCfg->pCtx);
}

void _HalSclHvspSetPatTgVtt(HalSetHwConfig_t *pCfg)
{
    HalUtilityW2BYTEMSK(0x1218ee,(u16)pCfg->u32Val1,0xffff,pCfg->pCtx);
}

void _HalSclHvspSetPatTgHsyncSt(HalSetHwConfig_t *pCfg)
{
    HalUtilityW2BYTEMSK(0x1218f2,(u16)pCfg->u32Val1,0xffff,pCfg->pCtx);
}

void _HalSclHvspSetPatTgHsyncEnd(HalSetHwConfig_t *pCfg)
{
    HalUtilityW2BYTEMSK(0x1218f4,(u16)pCfg->u32Val1,0xffff,pCfg->pCtx);
}

void _HalSclHvspSetPatTgHfdeSt(HalSetHwConfig_t *pCfg)
{
    HalUtilityW2BYTEMSK(0x1218f6,(u16)pCfg->u32Val1,0xffff,pCfg->pCtx);
}

void _HalSclHvspSetPatTgHfdeEnd(HalSetHwConfig_t *pCfg)
{
    HalUtilityW2BYTEMSK(0x1218f8,(u16)pCfg->u32Val1,0xffff,pCfg->pCtx);
}

void _HalSclHvspSetPatTgHdeSt(HalSetHwConfig_t *pCfg)
{
    HalUtilityW2BYTEMSK(0x1218fa,(u16)pCfg->u32Val1,0xffff,pCfg->pCtx);
}

void _HalSclHvspSetPatTgHdeEnd(HalSetHwConfig_t *pCfg)
{
    HalUtilityW2BYTEMSK(0x1218fc,(u16)pCfg->u32Val1,0xffff,pCfg->pCtx);
}

void _HalSclHvspSetPatTgHtt(HalSetHwConfig_t *pCfg)
{
    HalUtilityW2BYTEMSK(0x1218fe,(u16)pCfg->u32Val1,0xffff,pCfg->pCtx);
}

void _HalSclDmaSetRegLen(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121332;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x1213c2;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121432;
    }
    HalUtilityW2BYTEMSK(u32Reg,(u16)(pCfg->u32Val1 << 8),0xff00,pCfg->pCtx);
}

void _HalSclDmaSetRegTh(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121332;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x1213c2;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121432;
    }
    HalUtilityW2BYTEMSK(u32Reg,(u16)pCfg->u32Val1,0xff,pCfg->pCtx);
}

void _HalSclDmaSetPriThd(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121330;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x1213c0;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121430;
    }
    HalUtilityW2BYTEMSK(u32Reg,(u16)(pCfg->u32Val1 << 8),0xff00,pCfg->pCtx);
}

void _HalSclDmaHkForceAuto(HalSetHwConfig_t *pCfg)
{
    HalUtilityW2BYTEMSK(0x121806,0x303,0x303,pCfg->pCtx);
}

void _HalSclDmaDbHwAuto(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;

    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 8;
    }
    HalUtilityW2BYTEMSK(0x12180c,u16Val,8,pCfg->pCtx);
}

void _HalSclDmaSetFrameDoneIntDependOnTrigSync(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    u16 u16Val;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121302;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121308;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121402;
    }
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x1000;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,0x1000,pCfg->pCtx);
}

void _HalSclDmaSetTrigModeRefVsync(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    u16 u16Val;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121302;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121308;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121402;
    }
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x80;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,0x80,pCfg->pCtx);
}

void _HalSclDmaSetTrigMode(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    u16 u16Val;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121302;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121308;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121402;
    }
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x800;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,0x800,pCfg->pCtx);
}

void _HalSclDmaSetHandshakeForce(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;
    u16 u16Mask;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u16Mask = 1;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u16Mask = 0x100;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u16Mask = 0x200;
    }
    u16Val = u16Mask;
    if (pCfg->u32Val1 != 0)
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSK(0x121804,u16Val,u16Mask,pCfg->pCtx);
}

void _HalSclDmaSetSC1ToOthersHandshakeForce(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;

    if (pCfg->u32Val1 == 0)
    {
        u16Val = 2;
    }
    else
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSK(0x121804,u16Val,2,pCfg->pCtx);
}

void _HalSclDmaSetCheckFrmEndSignal(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;
    u16 u16Mask;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u16Mask = 1;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u16Mask = 8;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u16Mask = 0x20;
    }
    u16Val = u16Mask;
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSK(0x121566,u16Val,u16Mask,pCfg->pCtx);
}

void _HalSclDmaSetDMATrigger(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    u16 uVar1;
    HalVpeDmaPort_e HVar2;

    HVar2 = pCfg->enPortId;
    if (HVar2 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121302;
    }
    else if (HVar2 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121308;
    }
    else
    {
        if (HVar2 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121402;
    }
    if (pCfg->u32Val1 == 0)
    {
        uVar1 = 0;
    }
    else
    {
        uVar1 = 0x40;
    }
    HalUtilityW2BYTEMSKDirectCmdq(u32Reg,uVar1,0x40);
    if (pCfg->u32Val1 == 0)
    {
        return;
    }
    uVar1 = (u16)(1 << (pCfg->enPortId & 0xff));
    HalUtilityW2BYTEMSKDirectCmdq(0x1211b6,uVar1,uVar1);
}

void _HalSclDmaSetDMAEn(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;
    HalVpeDmaPort_e HVar1;
    unsigned long u32Reg;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121302;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121308;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121402;
    }
    _HalSclDmaSetCheckFrmEndSignal(pCfg);
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x8000;
    }
    HalUtilityW2BYTEMSK(u32Reg,u16Val,0x8000,pCfg->pCtx);
}

void _HalSclDmaSetIMIEn(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;
    u16 u16Mask;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u16Mask = 1;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u16Mask = 2;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u16Mask = 8;
    }
    u16Val = u16Mask;
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSK(0x121570,u16Val,u16Mask,pCfg->pCtx);
}

void _HalSclDmaSetBufferConfig(HalSetHwConfig_t *pCfg, HalSetProcessConfig_t *pstBufCfg)
{
    unsigned long u32Reg;
    u16 u16Val;
    HalVpeDmaPort_e HVar1;
    unsigned long uVar2;
    u32 uVar3;
    int iVar4;
    unsigned long uVar5;
    unsigned long u32Reg_00;
    unsigned long u32Reg_01;
    u16 uVar6;
    u32 uVar7;
    unsigned long u32Reg_02;
    unsigned long u32Reg_03;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg_03 = 0x1215a8;
        u32Reg_00 = 0x121320;
        u32Reg_01 = 0x122570;
        u32Reg = 0x121310;
        u32Reg_02 = 0x1215b4;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x1213a0;
        u32Reg_01 = 0x122590;
        u32Reg_00 = 0x1213b0;
        u32Reg_03 = 0x1215b0;
        u32Reg_02 = 0x1215bc;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT2)
    {
        u32Reg = 0x121410;
        u32Reg_01 = 0x1225b0;
        u32Reg_00 = 0x121420;
        u32Reg_03 = 0x1215e2;
        u32Reg_02 = 0x1215e6;
    }
    else
    {
        u32Reg = 0;
        u32Reg_01 = 0;
        u32Reg_00 = 0;
        u32Reg_03 = 0;
        u32Reg_02 = 0;
    }
    if (pstBufCfg->enWdmaType - E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI < 2)
    {
        uVar6 = (pstBufCfg->stDmaBufCfg).stJpeHkInfo.u16FrameIdx;
LAB_0001a89c:
        uVar3 = uVar6 & 3;
        if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
        {
            uVar7 = 1;
        }
        else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
        {
            uVar7 = 0x10;
        }
        else if (HVar1 == E_HAL_SCL_OUTPUT_PORT2)
        {
            uVar7 = 0x80;
        }
        else
        {
            uVar7 = 0;
        }
    }
    else
    {
        if (pstBufCfg->enWdmaType - E_HAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL < 2)
        {
            uVar6 = (pstBufCfg->stDmaBufCfg).stVencHkInfo.u16FrameIdx;
            goto LAB_0001a89c;
        }
        uVar2 = u32Reg_00;
        uVar5 = u32Reg_01;
        if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
        {
            uVar6 = 1;
            goto LAB_0001a922;
        }
        if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
        {
            uVar6 = 0x10;
            goto LAB_0001a922;
        }
        if (HVar1 == E_HAL_SCL_OUTPUT_PORT2)
        {
            uVar6 = 0x80;
            goto LAB_0001a922;
        }
        uVar3 = 0;
        uVar7 = uVar3;
    }
    uVar6 = (u16)uVar7;
    iVar4 = uVar3 * 4;
    uVar2 = iVar4 + u32Reg_00;
    uVar5 = iVar4 + u32Reg_01;
    if (iVar4 + u32Reg != u32Reg)
    {
        HalUtilityW4BYTE(u32Reg,(u32)(pstBufCfg->stDmaBufCfg).u64PhyAddr[0] >> 3 | *(int *)((int)(pstBufCfg->stDmaBufCfg).u64PhyAddr + 4) << 0x1d, pCfg->pCtx);
        HalUtilityW4BYTE(u32Reg_00, (u32)(pstBufCfg->stDmaBufCfg).u64PhyAddr[1] >> 3 | *(int *)((int)(pstBufCfg->stDmaBufCfg).u64PhyAddr + 0xc) << 0x1d,pCfg->pCtx);
        HalUtilityW4BYTE(u32Reg_01, (u32)(pstBufCfg->stDmaBufCfg).u64PhyAddr[2] >> 3 | *(int *)((int)(pstBufCfg->stDmaBufCfg).u64PhyAddr + 0x14) << 0x1d,pCfg->pCtx);
        u32Reg = iVar4 + u32Reg;
    }
LAB_0001a922:
    HalUtilityW4BYTE(u32Reg,(u32)(pstBufCfg->stDmaBufCfg).u64PhyAddr[0] >> 3 | *(int *)((int)(pstBufCfg->stDmaBufCfg).u64PhyAddr + 4) << 0x1d,pCfg->pCtx) ;
    HalUtilityW4BYTE(uVar2,(u32)(pstBufCfg->stDmaBufCfg).u64PhyAddr[1] >> 3 | *(int *)((int)(pstBufCfg->stDmaBufCfg).u64PhyAddr + 0xc) << 0x1d,pCfg->pCtx );
    HalUtilityW4BYTE(uVar5,(u32)(pstBufCfg->stDmaBufCfg).u64PhyAddr[2] >> 3 | *(int *)((int)(pstBufCfg->stDmaBufCfg).u64PhyAddr + 0x14) << 0x1d, pCfg->pCtx);
    u16Val = uVar6;
    if (pstBufCfg->bLineOffset == 0)
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSK(0x1215a6,u16Val,uVar6,pCfg->pCtx);
    HalUtilityW2BYTE(u32Reg_03,(u16)(pstBufCfg->stDmaBufCfg).u32Stride[0],pCfg->pCtx);
    HalUtilityW2BYTE(u32Reg_02,(u16)(pstBufCfg->stDmaBufCfg).u32Stride[1],pCfg->pCtx);
}

void _HalSclHwSetCscY2R(HalSetHwConfig_t *pCfg)
{
    HalUtilityW2BYTE(0x122fa2,0x1001,pCfg->pCtx);
    HalUtilityW2BYTE(0x122fa4,0x8080,pCfg->pCtx);
    HalUtilityW2BYTE(0x122fa6,0xcc4,pCfg->pCtx);
    HalUtilityW2BYTE(0x122fa8,0x950,pCfg->pCtx);
    HalUtilityW2BYTE(0x122faa,0x3ffc,pCfg->pCtx);
    HalUtilityW2BYTE(0x122fac,0x397e,pCfg->pCtx);
    HalUtilityW2BYTE(0x122fae,0x950,pCfg->pCtx);
    HalUtilityW2BYTE(0x122fb0,0x3cde,pCfg->pCtx);
    HalUtilityW2BYTE(0x122fb2,0x3ffe,pCfg->pCtx);
    HalUtilityW2BYTE(0x122fb4,0x950,pCfg->pCtx);
    HalUtilityW2BYTE(0x122fb6,0x1024,pCfg->pCtx);
}

void _HalSclHwSetCscY2RFor264(HalSetHwConfig_t *pCfg)
{
    HalUtilityW2BYTE(0x122fa2,0x1077,pCfg->pCtx);
    HalUtilityW2BYTE(0x122fa4,0x8080,pCfg->pCtx);
    HalUtilityW2BYTE(0x122fa6,0x707,pCfg->pCtx);
    HalUtilityW2BYTE(0x122fa8,0,pCfg->pCtx);
    HalUtilityW2BYTE(0x122faa,0,pCfg->pCtx);
    HalUtilityW2BYTE(0x122fac,0,pCfg->pCtx);
    HalUtilityW2BYTE(0x122fae,0x6de,pCfg->pCtx);
    HalUtilityW2BYTE(0x122fb0,0,pCfg->pCtx);
    HalUtilityW2BYTE(0x122fb2,0,pCfg->pCtx);
    HalUtilityW2BYTE(0x122fb4,0,pCfg->pCtx);
    HalUtilityW2BYTE(0x122fb6,0x707,pCfg->pCtx);
}

void _HalSclDmaSetConfig(HalSetHwConfig_t *pCfg, HalSetDmaConfig_t *pstDmaCfg)
{
    u16 u16Val;
    u16 u16Mask;
    u16 u16Val_00;
    u16 u16Val_01;
    HalSclDmaColorType_e HVar1;
    u16 u16Val_02;
    HalVpeDmaPort_e HVar2;
    u16 u16Val_03;
    u16 u16Val_04;
    u16 u16Val_05;
    u16 u16Val_06;
    u16 uVar3;
    u16 u16Mask_00;
    unsigned long u32Reg;
    unsigned long local_44;
    unsigned long local_40;
    unsigned long local_3c;
    unsigned long local_34;

    HVar2 = pCfg->enPortId;
    if (HVar2 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121302;
        local_40 = 0x12133c;
        local_44 = 0x121330;
        local_34 = 0x122540;
    }
    else if (HVar2 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121308;
        local_40 = 0x1213cc;
        local_44 = 0x1213c0;
        local_34 = 0x122548;
    }
    else if (HVar2 == E_HAL_SCL_OUTPUT_PORT2)
    {
        u32Reg = 0x121402;
        local_40 = 0x12143c;
        local_44 = 0x121430;
        local_34 = 0x122550;
    }
    else
    {
        u32Reg = 0;
        local_40 = 0;
        local_44 = 0;
        local_34 = 0;
    }
    u16Val_01 = 0;
    if (pstDmaCfg->enWdmaType != E_HAL_VPE_WDMA_TYPE_NORMAL)
    {
        if (pstDmaCfg->enWdmaType == E_HAL_VPE_WDMA_TYPE_LOW_LATENCY)
        {
            u16Val_01 = 0;
        }
        else
        {
            u16Val_01 = 0x20;
        }
    }
    HVar1 = pstDmaCfg->enPortFormat;
    if (HVar1 == E_HAL_SCLDMA_COLOR_NV12)
    {
        u16Val = 8;
LAB_0001abf0:
        if (HVar2 != E_HAL_SCL_OUTPUT_PORT0)
        {
            u16Val_00 = 0;
            goto LAB_0001abf6;
        }
        u16Mask_00 = 3;
        local_3c = 0x122fc4;
        u16Mask = 1;
        u16Val_00 = 0;
LAB_0001ac32:
        if (HVar1 - E_HAL_SCLDMA_COLOR_ARGB < 4)
        {
            if (HVar2 == E_HAL_SCL_OUTPUT_PORT0)
            {
                u16Val_05 = 0;
                if (HVar1 == E_HAL_SCLDMA_COLOR_ARGB)
                {
                    u16Val_03 = 1;
                    u16Val_04 = 3;
                    uVar3 = 2;
                    u16Val_02 = 1;
                }
                else
                {
                    u16Val_03 = 1;
                    uVar3 = 1;
                    if (HVar1 != E_HAL_SCLDMA_COLOR_ABGR) goto LAB_0001ac8a;
                    u16Val_04 = 1;
                    uVar3 = 2;
                    u16Val_02 = 3;
                }
            }
            else
            {
                if (HVar2 == E_HAL_SCL_OUTPUT_PORT1)
                {
                    u16Val_03 = 0x10;
                }
                else if (HVar2 == E_HAL_SCL_OUTPUT_PORT2)
                {
                    u16Val_03 = 0x40;
                }
                else
                {
                    u16Val_03 = 0;
                }
                if (HVar1 == E_HAL_SCLDMA_COLOR_ARGB)
                {
                    u16Val_05 = 0;
                    if (HVar2 == E_HAL_SCL_OUTPUT_PORT1)
                    {
                        uVar3 = 0x200;
                        u16Val_02 = 0x100;
                        u16Val_04 = 0x300;
                    }
                    else
                    {
                        if (HVar2 != E_HAL_SCL_OUTPUT_PORT2)
                        {
LAB_0001ac80:
                            u16Val_05 = 0;
                            uVar3 = u16Val_05;
                            goto LAB_0001acaa;
                        }
                        uVar3 = 0x2000;
                        u16Val_02 = 0x1000;
                        u16Val_04 = 0x3000;
                    }
                }
                else
                {
                    uVar3 = u16Val_03;
                    if (HVar1 == E_HAL_SCLDMA_COLOR_ABGR)
                    {
                        u16Val_05 = 0;
                        if (HVar2 == E_HAL_SCL_OUTPUT_PORT1)
                        {
                            u16Val_04 = 0x100;
                            uVar3 = 0x200;
                            u16Val_02 = 0x300;
                        }
                        else
                        {
                            if (HVar2 != E_HAL_SCL_OUTPUT_PORT2) goto LAB_0001ac80;
                            u16Val_04 = 0x1000;
                            uVar3 = 0x2000;
                            u16Val_02 = 0x3000;
                        }
                    }
                    else
                    {
LAB_0001ac8a:
                        u16Val_03 = uVar3;
                        u16Val_05 = 3;
                        if (HVar1 == E_HAL_SCLDMA_COLOR_RGBA)
                        {
                            if (HVar2 == E_HAL_SCL_OUTPUT_PORT0)
                            {
                                uVar3 = 2;
                                u16Val_02 = 0;
                                u16Val_04 = 2;
                            }
                            else
                            {
                                if (HVar2 == E_HAL_SCL_OUTPUT_PORT1)
                                {
                                    uVar3 = 0x200;
                                }
                                else if (HVar2 == E_HAL_SCL_OUTPUT_PORT2)
                                {
                                    uVar3 = 0x2000;
                                }
                                else
                                {
                                    uVar3 = 0;
                                }
LAB_0001acaa:
                                u16Val_02 = 0;
                                u16Val_04 = uVar3;
                            }
                        }
                        else if (HVar2 == E_HAL_SCL_OUTPUT_PORT0)
                        {
                            uVar3 = 1;
                            u16Val_02 = 2;
                            u16Val_04 = 0;
                        }
                        else
                        {
                            u16Val_04 = 0;
                            if (HVar2 == E_HAL_SCL_OUTPUT_PORT1)
                            {
                                uVar3 = 0x100;
                                u16Val_02 = 0x200;
                            }
                            else
                            {
                                uVar3 = u16Val_04;
                                if (HVar2 != E_HAL_SCL_OUTPUT_PORT2) goto LAB_0001acaa;
                                uVar3 = 0x1000;
                                u16Val_02 = 0x2000;
                                u16Val_04 = 0;
                            }
                        }
                    }
                }
            }
            u16Val_06 = 0x4000;
            goto LAB_0001acd6;
        }
        if (HVar1 == E_HAL_SCLDMA_COLOR_YUYV422)
        {
            u16Val_03 = 0;
            u16Val_05 = 0;
            uVar3 = 0;
            goto LAB_0001acaa;
        }
    }
    else
    {
        if (HVar1 == E_HAL_SCLDMA_COLOR_YUVSep420)
        {
            u16Val = 8;
            u16Val_00 = 1;
        }
        else
        {
            u16Val = 0;
            if (HVar1 == E_HAL_SCLDMA_COLOR_YCSep422)
            {
                u16Val_00 = 2;
            }
            else
            {
                if (HVar1 != E_HAL_SCLDMA_COLOR_YUVSep422) goto LAB_0001abf0;
                u16Val_00 = 4;
            }
        }
        if (HVar2 != E_HAL_SCL_OUTPUT_PORT0)
        {
LAB_0001abf6:
            if (HVar2 == E_HAL_SCL_OUTPUT_PORT1)
            {
                u16Mask_00 = 0x300;
                local_3c = 0x122fc8;
                u16Mask = 0x10;
            }
            else if (HVar2 == E_HAL_SCL_OUTPUT_PORT2)
            {
                u16Mask_00 = 0x3000;
                local_3c = 0x122fca;
                u16Mask = 0x40;
            }
            else
            {
                u16Mask_00 = 0;
                local_3c = 0;
                u16Mask = 0;
            }
            goto LAB_0001ac32;
        }
        u16Mask_00 = 3;
        local_3c = 0x122fc4;
        u16Mask = 1;
    }
    u16Val_03 = 0;
    u16Val_05 = u16Val_03;
    u16Val_06 = u16Val_03;
    uVar3 = u16Val_03;
    u16Val_04 = u16Val_03;
    u16Val_02 = u16Val_03;
LAB_0001acd6:
    HalUtilityW2BYTEMSK(local_44,0,0x18,pCfg->pCtx);
    HalUtilityW2BYTEMSK(local_44,u16Val_01,0x20,pCfg->pCtx);
    HalUtilityW2BYTEMSK(local_40,u16Val,8,pCfg->pCtx);
    HalUtilityW2BYTEMSK(local_40,4,4,pCfg->pCtx);
    HalUtilityW2BYTEMSK(u32Reg,u16Val_06,0x4000,pCfg->pCtx);
    HalUtilityW2BYTEMSK(local_34,u16Val_00,7,pCfg->pCtx);
    HalUtilityW2BYTEMSK(0x122fbe,uVar3,u16Mask_00,pCfg->pCtx);
    HalUtilityW2BYTEMSK(0x122fc0,u16Val_04,u16Mask_00,pCfg->pCtx);
    HalUtilityW2BYTEMSK(0x122fc2,u16Val_02,u16Mask_00,pCfg->pCtx);
    HalUtilityW2BYTEMSK(local_3c,u16Val_05,0xf,pCfg->pCtx);
    HalUtilityW2BYTEMSK(0x122fb8,u16Val_03,u16Mask,pCfg->pCtx);
    HalUtilityW2BYTEMSK(0x122fbc,u16Val_03,u16Mask,pCfg->pCtx);
}

unsigned char _HalSclDmaSetOutputMatchline(HalSetHwConfig_t *pCfg)
{
    unsigned long u32Reg;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        HalUtilityW2BYTEDirect(0x1215c8,(u16)pCfg->u32Val1,pCfg->pCtx);
        u32Reg = 0x1215d4;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        HalUtilityW2BYTEDirect(0x1215c0,(u16)pCfg->u32Val1,pCfg->pCtx);
        u32Reg = 0x1215cc;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return 0;
        }
        HalUtilityW2BYTEDirect(0x1215da,(u16)pCfg->u32Val1,pCfg->pCtx);
        u32Reg = 0x1215de;
    }
    HalUtilityW2BYTEDirect(u32Reg,(u16)pCfg->u32Val2,pCfg->pCtx);
    return 1;
}

void _HalSclDmaSetVSyncRegenMode(HalSetHwConfig_t *pCfg)
{
    unsigned long uVar1;
    unsigned long u32Reg;
    unsigned long uVar2;
    u16 u16Mask;
    unsigned long uVar3;

    uVar3 = pCfg->u32Val1;
    if (uVar3 == 0)
    {
        u32Reg = 0x12184c;
        uVar3 = 0;
        if (pCfg->u32Val2 != 0)
        {
            u16Mask = 3;
            if (pCfg->u32Val2 == 2)
            {
                uVar3 = 1;
            }
            else
            {
                uVar3 = 2;
            }
            goto LAB_0001af38;
        }
LAB_0001af36:
        u16Mask = 3;
    }
    else
    {
        if (uVar3 == 1)
        {
            uVar2 = pCfg->u32Val2;
            u16Mask = 0x300;
            u32Reg = 0x12184c;
            uVar3 = 0;
            if (uVar2 == 0) goto LAB_0001af38;
            if (uVar2 == 1)
            {
                uVar3 = 0x100;
                goto LAB_0001af38;
            }
            uVar1 = 0x300;
            if (uVar2 == 2)
            {
                uVar3 = 0x200;
                goto LAB_0001af38;
            }
        }
        else
        {
            if (uVar3 != 4)
            {
                return;
            }
            uVar3 = pCfg->u32Val2;
            u32Reg = 0x121848;
            if ((uVar3 == 0) || (uVar3 == 1)) goto LAB_0001af36;
            u16Mask = 3;
            uVar1 = 3;
            if (uVar3 == 2) goto LAB_0001af38;
        }
        uVar3 = uVar1;
        u16Mask = (u16)uVar3;
    }
LAB_0001af38:
    HalUtilityW2BYTEMSK(u32Reg,(u16)uVar3,u16Mask,pCfg->pCtx);
}

void _HalSclDmaSetRegenVSyncVariableWidthEn(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;

    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x80;
    }
    HalUtilityW2BYTEMSK(0x12185a,u16Val,0x80,pCfg->pCtx);
}

void _HalSclSetMirror(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;
    u16 u16Mask;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u16Mask = 1;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u16Mask = 0x10;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u16Mask = 0x40;
    }
    u16Val = u16Mask;
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSK(0x122fba,u16Val,u16Mask,pCfg->pCtx);
}

void _HalSclSetFlip(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;
    u16 u16Mask;
    HalVpeDmaPort_e HVar1;

    HVar1 = pCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u16Mask = 1;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u16Mask = 0x10;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u16Mask = 0x40;
    }
    u16Val = u16Mask;
    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSK(0x122f22,u16Val,u16Mask,pCfg->pCtx);
}

void _HalSclSetHvsp1Swap(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;

    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x8000;
    }
    HalUtilityW2BYTEMSK(0x121806,u16Val,0x8000,pCfg->pCtx);
}

void _HalSclSetHvsp2Swap(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;

    if (pCfg->u32Val1 == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x4000;
    }
    HalUtilityW2BYTEMSK(0x121806,u16Val,0x4000,pCfg->pCtx);
}

void _HalSclDmaSetRegenVSyncRefEdgeMode(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;

    u16Val = (u16)(pCfg->u32Val1 == 1) << (pCfg->u32Val2 & 0xff) & 0xff;
    HalUtilityW2BYTEMSK(0x12185a,u16Val,u16Val,pCfg->pCtx);
}

void _HalSclDmaSetRegenVSyncWidth(HalSetHwConfig_t *pCfg)
{
    unsigned long uVar1;

    uVar1 = pCfg->u32Val1;
    if (uVar1 == 0)
    {
        uVar1 = 0x121850;
    }
    else if (uVar1 == 1)
    {
        uVar1 = 0x121852;
    }
    else
    {
        if (uVar1 != 4)
        {
            return;
        }
        uVar1 = 0x121858;
    }
    HalUtilityW2BYTE(uVar1,(u16)pCfg->u32Val2,pCfg->pCtx);
}

void _HalSclDmaSetJpeHandShakeConfig(HalSetHwConfig_t *pCfg, HalSetProcessConfig_t *stBufCfg)
{
    HalVpeDmaPort_e HVar1;
    HalVpeDmaPort_e HVar2;
    u32 uVar3;
    unsigned long u32Val;
    u32 uVar4;
    unsigned long u32Val_00;
    unsigned long u32Reg;
    u16 uVar5;
    unsigned long u32Reg_00;

    HVar2 = pCfg->enPortId;
    if (HVar2 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121580;
        u32Reg_00 = 0x121584;
    }
    else if (HVar2 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x121588;
        u32Reg_00 = 0x12158c;
    }
    else if (HVar2 == E_HAL_SCL_OUTPUT_PORT2)
    {
        u32Reg = 0x121598;
        u32Reg_00 = 0x12159c;
    }
    else
    {
        u32Reg = 0;
        u32Reg_00 = 0;
    }
    pCfg->u32Val1 = 0;
    if ((stBufCfg->stDmaBufCfg).stJpeHkInfo.bJpeHkEn == 0)
    {
        u32Val = 0;
        u32Val_00 = 0;
        uVar5 = 0;
    }
    else
    {
        HVar1 = (stBufCfg->stDmaBufCfg).stJpeHkInfo.enPortId;
        if ((stBufCfg->stDmaBufCfg).stJpeHkInfo.bEmi == 0)
        {
            uVar5 = 0x88;
        }
        else
        {
            uVar5 = 0x80;
        }
        uVar5 = uVar5 | (u16)HVar1;
        if (HVar2 == HVar1)
        {
            uVar4 = (stBufCfg->stDmaBufCfg).u32Stride[0];
            uVar3 = (stBufCfg->stDmaBufCfg).u32Stride[1];
            pCfg->u32Val1 = 1;
            u32Val_00 = (uVar4 & 0x7ffffff) * 4 - 1;
            u32Val = (uVar3 & 0xfffffff) * 2 - 1;
        }
        else
        {
            u32Val = 0;
            u32Val_00 = 0;
        }
    }
    _HalSclDmaSetIMIEn(pCfg);
    uVar3 = (stBufCfg->stDmaBufCfg).stJpeHkInfo.enPortId << 2;
    HalUtilityW2BYTEMSK(0x1218cc,(u16)(((stBufCfg->stDmaBufCfg).stJpeHkInfo.u16FrameIdx & 0xf) << (uVar3 & 0xff)),(u16)(0xf << (uVar3 & 0xff)),pCfg->pCtx);
    HalUtilityW2BYTE(0x1218c8,uVar5,pCfg->pCtx);
    if (u32Reg != 0)
    {
        HalUtilityW4BYTE(u32Reg,u32Val_00,pCfg->pCtx);
    }
    if (u32Reg_00 == 0)
    {
        return;
    }
    HalUtilityW4BYTE(u32Reg_00,u32Val,pCfg->pCtx);
}

void _HalSclDmaSetVencHandShakeConfig(HalSetHwConfig_t *pCfg, HalSetProcessConfig_t *stBufCfg)
{
    short sVar1;
    u16 uVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    int iVar6;
    int iVar7;

    *(u8 *)((char *)&sVar1 + 0) = (stBufCfg->stDmaBufCfg).stVencHkInfo.bHkRing;
    *(u8 *)((char *)&sVar1 + 1) = (stBufCfg->stDmaBufCfg).stVencHkInfo.bHkDual;
    if (sVar1 == 0)
    {
        uVar2 = E_HAL_DMA_PORT_MAX;
        iVar6 = 0;
        iVar7 = 0;
        uVar5 = 0;
        uVar4 = 0;
    }
    else
    {
        if ((stBufCfg->stDmaBufCfg).stVencHkInfo.bHkDual == 0)
        {
            uVar2 = 0x88;
        }
        else
        {
            uVar2 = 0x84;
        }
        uVar2 = uVar2 | (short)(stBufCfg->stDmaBufCfg).stVencHkInfo.enPortId;
        uVar4 = (u32)((stBufCfg->stDmaBufCfg).stVencHkInfo.u64PhyRingStartAddr[0] >> 3);
        uVar5 = (u32)((stBufCfg->stDmaBufCfg).stVencHkInfo.u64PhyRingStartAddr[1] >> 3);
        iVar7 = ((u32)((stBufCfg->stDmaBufCfg).stVencHkInfo.u64PhyEndAddr[0] >> 3)) - 1;
        iVar6 = ((u32)((stBufCfg->stDmaBufCfg).stVencHkInfo.u64PhyEndAddr[1] >> 3)) - 1;
    }
    HalUtilityW2BYTE(0x1218ca,uVar2,pCfg->pCtx);
    uVar3 = (stBufCfg->stDmaBufCfg).stVencHkInfo.enPortId << 2;
    HalUtilityW2BYTEMSK(0x1218cc,(u16)(((stBufCfg->stDmaBufCfg).stVencHkInfo.u16FrameIdx & 0xf) << (uVar3 & 0xff)),(u16)(0xf << (uVar3 & 0xff)),pCfg->pCtx);
    HalUtilityW4BYTE(0x1218d0,uVar4 << 4,pCfg->pCtx);
    HalUtilityW4BYTE(0x1218d4,iVar7 << 4,pCfg->pCtx);
    HalUtilityW4BYTE(0x1218d8,uVar5 << 4,pCfg->pCtx);
    HalUtilityW4BYTE(0x1218dc,iVar6 << 4,pCfg->pCtx);
}

void _HalSclDmaHWInit(HalSclHandlerConfig_t *pCtx)
{
    HalVpeDmaPort_e HVar1;
    HalSetHwConfig_t stCfg;

    HVar1 = E_HAL_SCL_OUTPUT_PORT0;
    stCfg.u32Val1 = 1;
    stCfg.pCtx = pCtx;
    _HalSclDmaHkForceAuto(&stCfg);
    _HalSclDmaDbHwAuto(&stCfg);
    stCfg.u32Val1 = 0;
    stCfg.u32Val2 = 0;
    _HalSclDmaSetVSyncRegenMode(&stCfg);
    stCfg.u32Val1 = 1;
    _HalSclDmaSetVSyncRegenMode(&stCfg);
    stCfg.u32Val1 = 0;
    _HalSclDmaSetRegenVSyncVariableWidthEn(&stCfg);
    stCfg.u32Val1 = 0;
    _HalSclHwSetCscY2R(&stCfg);
    do
    {
        stCfg.u32Val1 = 0x20;
        stCfg.enPortId = HVar1;
        _HalSclDmaSetRegLen(&stCfg);
        HVar1 = HVar1 + E_HAL_SCL_OUTPUT_PORT1;
        stCfg.u32Val1 = 0x1f;
        _HalSclDmaSetRegTh(&stCfg);
        stCfg.u32Val1 = 1;
        _HalSclDmaSetTrigMode(&stCfg);
        _HalSclDmaSetTrigModeRefVsync(&stCfg);
        stCfg.u32Val1 = 1;
        _HalSclDmaSetFrameDoneIntDependOnTrigSync(&stCfg);
    } while (HVar1 != E_HAL_DMA_PORT_MAX);
}

void _HalSclHvspSRAMDumpHSP(long unsigned int u32Sram, long unsigned int u32reg)
{
    u8 bVar1;
    u8 bVar2;
    u32 uVar3;
    u8 *puVar4;
    u8 *puVar5;
    int iVar6;

    uVar3 = (u32Sram & 0xff) >> 4;
    iVar6 = 0;
    puVar4 = MST_SRAM2_Main[uVar3] + 4;
    puVar5 = MST_SRAM1_Main[uVar3] + 4;
    do
    {
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32reg,1,1);
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32reg + 2,(short)iVar6 + 0x40,0xff);
        uVar3 = u32Sram & 1;
        if (uVar3 == 0)
        {
            bVar1 = puVar4[-3];
            bVar2 = (*(u8 (*) [320])(puVar4 + -4))[0];
        }
        else
        {
            bVar1 = puVar5[-3];
            bVar2 = (*(u8 (*) [320])(puVar5 + -4))[0];
        }
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32reg + 4,((u16)((u8)(bVar1) << 8) | (u8)(bVar2)),0xffff);
        if (uVar3 == 0)
        {
            bVar1 = puVar4[-1];
            bVar2 = puVar4[-2];
        }
        else
        {
            bVar1 = puVar5[-1];
            bVar2 = puVar5[-2];
        }
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32reg + 6,((u16)((u8)(bVar1) << 8) | (u8)(bVar2)),0xffff);
        if (uVar3 == 0)
        {
            bVar1 = *puVar4;
        }
        else
        {
            bVar1 = *puVar5;
        }
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32reg + 8,(u16)bVar1,0xff);
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32reg,0x301,0x301);
        iVar6 = iVar6 + 1;
        puVar5 = puVar5 + 5;
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32reg,0,1);
        puVar4 = puVar4 + 5;
    } while (iVar6 != 0x40);
}

void _HalSclHvspSRAMDumpVSP(long unsigned int u32Sram, long unsigned int u32reg)
{
    u8 bVar1;
    u8 bVar2;
    u32 uVar3;
    u8 *puVar4;
    u8 *puVar5;
    int iVar6;

    uVar3 = (u32Sram & 0xff) >> 4;
    iVar6 = 0;
    puVar4 = MST_SRAM2_Main[uVar3] + 4;
    puVar5 = MST_SRAM1_Main[uVar3] + 4;
    do
    {
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32reg,1,1);
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32reg + 2,(u16)iVar6,0xff);
        uVar3 = u32Sram & 1;
        if (uVar3 == 0)
        {
            bVar1 = puVar4[-3];
            bVar2 = (*(u8 (*) [320])(puVar4 + -4))[0];
        }
        else
        {
            bVar1 = puVar5[-3];
            bVar2 = (*(u8 (*) [320])(puVar5 + -4))[0];
        }
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32reg + 4,((u16)((u8)(bVar1) << 8) | (u8)(bVar2)),0xffff);
        if (uVar3 == 0)
        {
            bVar1 = puVar4[-1];
            bVar2 = puVar4[-2];
        }
        else
        {
            bVar1 = puVar5[-1];
            bVar2 = puVar5[-2];
        }
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32reg + 6,((u16)((u8)(bVar1) << 8) | (u8)(bVar2)),0xffff);
        if (uVar3 == 0)
        {
            bVar1 = *puVar4;
        }
        else
        {
            bVar1 = *puVar5;
        }
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32reg + 8,(u16)bVar1,0xff);
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32reg,0x301,0x301);
        iVar6 = iVar6 + 1;
        puVar5 = puVar5 + 5;
        HalUtilityW2BYTEMSKDirectAndNoshadow(u32reg,0,1);
        puVar4 = puVar4 + 5;
    } while (iVar6 != 0x40);
}

unsigned char _HalSclHvspSetSRAMDump(HalSclHvspSramDumpType_e endump, long unsigned int u32Sram, long unsigned int u32reg)
{
    if (endump < E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H)
    {
        _HalSclHvspSRAMDumpVSP(u32Sram,u32reg);
    }
    else if (endump - E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H < 3)
    {
        _HalSclHvspSRAMDumpHSP(u32Sram,u32reg);
    }
    return 1;
}

unsigned char _HalSclHvspSRAM_Dump(HalSclHvspSramDumpType_e endump, long unsigned int u32Sram)
{
    u16 uVar1;
    u8 uVar2;
    unsigned long u32reg;

    uVar1 = (*(volatile u16 *)0xFD207190);
    if (endump == E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_V)
    {
LAB_0001b4ba:
        u32reg = 0x121082;
    }
    else
    {
        if (endump != E_HAL_SCL_HVSP_SRAM_DUMP_HVSP1_V)
        {
            if (endump == E_HAL_SCL_HVSP_SRAM_DUMP_HVSP2_V)
            {
                u32reg = 0x121282;
                goto LAB_0001b4c0;
            }
            if (endump == E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H) goto LAB_0001b4ba;
            if (endump != E_HAL_SCL_HVSP_SRAM_DUMP_HVSP1_H)
            {
                u32reg = 0x121282;
                if (endump != E_HAL_SCL_HVSP_SRAM_DUMP_HVSP2_H)
                {
                    u32reg = 0;
                }
                goto LAB_0001b4c0;
            }
        }
        u32reg = 0x121182;
    }
LAB_0001b4c0:
    (*(volatile u16 *)0xFD207190) = 0;
    uVar2 = _HalSclHvspSetSRAMDump(endump,u32Sram,u32reg);
    (*(volatile u16 *)0xFD207190) = uVar1;
    return uVar2;
}

void _HalSclHvspSetHorizotnalScalingConfig(HalSetHwConfig_t *pCfg, long unsigned int u32Ratio)
{
    _HalSclHvspSetScalingHoEn(pCfg);
    _HalSclHvspSetModeYHo(pCfg);
    _HalSclHvspSetModeCHo(pCfg);
    _HalSclHvspSetHspDithEn(pCfg);
    _HalSclHvspSetHspCoringEnC(pCfg);
    _HalSclHvspSetHspCoringEnY(pCfg);
    pCfg->u32Val2 = (u32)(0x100000 < u32Ratio);
    pCfg->u32Val1 = (u32)(u32Ratio - 0x100001 < 0xfffff);
    _HalSclHvspSetHspFixFilterY(pCfg);
    pCfg->u32Val1 = u32Ratio;
    _HalSclHvspSetScalingHoFacotr(pCfg);
}

void _HalSclHvspSetVerticalScalingConfig(HalSetHwConfig_t *pCfg, long unsigned int u32Ratio)
{
    _HalSclHvspSetScalingVeEn(pCfg);
    _HalSclHvspSetModeYVe(pCfg);
    _HalSclHvspSetModeCVe(pCfg);
    _HalSclHvspSetVspDithEn(pCfg);
    _HalSclHvspSetVspCoringEnC(pCfg);
    _HalSclHvspSetVspCoringEnY(pCfg);
    pCfg->u32Val2 = (u32)(0x100000 < u32Ratio);
    pCfg->u32Val1 = (u32)(u32Ratio - 0x100001 < 0xfffff);
    _HalSclHvspSetVspFixFilterY(pCfg);
    pCfg->u32Val1 = u32Ratio;
    _HalSclHvspSetScalingVeFactor(pCfg);
}

void _HalSclSetHvspSize(HalSetHwConfig_t *pHwCfg, HalSetSizeConfig_t *pCfg)
{
    u16 uVar1;
    unsigned long uVar2;

    pHwCfg->u32Val1 = (u32)(pCfg->u32HspRatio != 0);
    _HalSclHvspSetHorizotnalScalingConfig(pHwCfg,pCfg->u32HspRatio);
    pHwCfg->u32Val1 = (u32)(pCfg->u32VspRatio != 0);
    _HalSclHvspSetVerticalScalingConfig(pHwCfg,pCfg->u32VspRatio);
    if (pCfg->u32HspRatio == 0)
    {
        uVar2 = (unsigned long)(pCfg->u32VspRatio == 0);
    }
    else
    {
        uVar2 = 0;
    }
    pHwCfg->u32Val1 = uVar2;
    if ((pCfg->stPreCropCfg).bCropEn == 0)
    {
        uVar1 = (pCfg->stSrcSizeCfg).u16Width;
    }
    else
    {
        uVar1 = (pCfg->stPreCropCfg).stCropWin.u16Width;
    }
    pHwCfg->u32Val1 = (u32)uVar1;
    if ((pCfg->stPreCropCfg).bCropEn == 0)
    {
        uVar1 = (pCfg->stSrcSizeCfg).u16Height;
    }
    else
    {
        uVar1 = (pCfg->stPreCropCfg).stCropWin.u16Height;
    }
    pHwCfg->u32Val2 = (u32)uVar1;
    _HalSclHvspSetHVSPInputSize(pHwCfg);
    pHwCfg->u32Val1 = (u32)(pCfg->stHvspOutputSizeCfg).u16Width;
    pHwCfg->u32Val2 = (u32)(pCfg->stHvspOutputSizeCfg).u16Height;
    _HalSclHvspSetHVSPOutputSize(pHwCfg);
    pHwCfg->u32Val1 = (u32)(0x3c0 < (pCfg->stHvspOutputSizeCfg).u16Width);
    _HalSclHvspSetModeLineBuffer(pHwCfg);
}

void _HalSclSetDmaSize(HalSetHwConfig_t *pHwCfg, HalSetSizeConfig_t *pCfg)
{
    HalVpeDmaPort_e HVar1;
    unsigned long u32Reg;

    HVar1 = pHwCfg->enPortId;
    if (HVar1 == E_HAL_SCL_OUTPUT_PORT0)
    {
        u32Reg = 0x121334;
    }
    else if (HVar1 == E_HAL_SCL_OUTPUT_PORT1)
    {
        u32Reg = 0x1213c4;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_OUTPUT_PORT2)
        {
            return;
        }
        u32Reg = 0x121434;
    }
    HalUtilityW2BYTE(u32Reg,(pCfg->stHvspOutputSizeCfg).u16Width,pHwCfg->pCtx);
    HalUtilityW2BYTE(u32Reg + 2,(pCfg->stHvspOutputSizeCfg).u16Height,pHwCfg->pCtx);
}

void _HalSclDmaBind(HalSetHwConfig_t *pHwCfg, HalSclHwCtxConfig_t *pvSclHalHwCtx)
{
    HalVpeDmaPort_e HVar1;
    HalSclHwCtxConfig_t *pHVar2;

    HVar1 = E_HAL_SCL_OUTPUT_PORT0;
    pHVar2 = pvSclHalHwCtx;
    do
    {
        if (pHVar2->stPortCfg[0].bBind != 0)
        {
            pHwCfg->enPortId = HVar1;
            pHwCfg->u32Val1 = (u32)pHVar2->stPortCfg[0].bDmaEn;
            _HalSclDmaSetDMAEn(pHwCfg);
            _HalSclDmaSetHandshakeForce(pHwCfg);
        }
        HVar1 = HVar1 + E_HAL_SCL_OUTPUT_PORT1;
        pHVar2 = (HalSclHwCtxConfig_t *)(pHVar2->stPortCfg + 1);
    } while (HVar1 != E_HAL_DMA_PORT_MAX);
    if ((pvSclHalHwCtx->stPortCfg[1].bDmaEn == 0) && (pvSclHalHwCtx->stPortCfg[2].bDmaEn == 0))
    {
        return;
    }
    pHwCfg->u32Val1 = 1;
    _HalSclDmaSetSC1ToOthersHandshakeForce(pHwCfg);
}

void _HalSclHwSetPat(HalSetHwConfig_t *pHwCfg, HalSetInputConfig_t *pCfg)
{
    u32 uVar1;
    u32 uVar2;
    unsigned long uVar3;
    unsigned long uVar4;
    int iVar5;
    unsigned long uVar6;
    u32 uVar7;
    unsigned long uVar8;
    unsigned long uVar9;
    u32 uVar10;

    uVar3 = pHwCfg->u32Val2;
    uVar9 = pHwCfg->u32Val1;
    if (uVar9 == 0)
    {
        pHwCfg->u32Val2 = 0;
    }
    else
    {
        uVar10 = (u32)(pCfg->stSrcSizeCfg).u16Height;
        uVar7 = (u32)(pCfg->stSrcSizeCfg).u16Width;
        uVar1 = ((int)(uVar10 * 0xd) / (int)(10));
        uVar2 = ((int)(uVar7 * 0xd) / (int)(10));
        iVar5 = ((uVar1 & 0xffff) - uVar10) + -5;
        uVar6 = ((iVar5 - (iVar5 >> 0x1f) & 0x1ffffU) >> 1) + 6;
        uVar8 = (uVar6 + uVar10) - 1;
        if ((int)uVar8 < 0x465)
        {
            pHwCfg->u32Val1 = 0xffff;
            _HalSclHvspSetPatTgVtt(pHwCfg);
        }
        pHwCfg->u32Val1 = uVar1 & 0xffff;
        _HalSclHvspSetPatTgVtt(pHwCfg);
        pHwCfg->u32Val1 = 1;
        _HalSclHvspSetPatTgVsyncSt(pHwCfg);
        pHwCfg->u32Val1 = 5;
        _HalSclHvspSetPatTgVsyncEnd(pHwCfg);
        pHwCfg->u32Val1 = uVar6;
        _HalSclHvspSetPatTgVdeSt(pHwCfg);
        pHwCfg->u32Val1 = uVar8;
        uVar4 = ((int)(((uVar2 & 0xffff) - uVar7) + -0x2c) / 2 & 0xffffU) + 0x30;
        _HalSclHvspSetPatTgVdeEnd(pHwCfg);
        pHwCfg->u32Val1 = uVar6;
        _HalSclHvspSetPatTgVfdeSt(pHwCfg);
        pHwCfg->u32Val1 = uVar8;
        uVar6 = (uVar4 + uVar7) - 1;
        _HalSclHvspSetPatTgVfdeEnd(pHwCfg);
        pHwCfg->u32Val1 = uVar2 & 0xffff;
        _HalSclHvspSetPatTgHtt(pHwCfg);
        pHwCfg->u32Val1 = 4;
        _HalSclHvspSetPatTgHsyncSt(pHwCfg);
        pHwCfg->u32Val1 = 0x2f;
        _HalSclHvspSetPatTgHsyncEnd(pHwCfg);
        pHwCfg->u32Val1 = uVar4;
        _HalSclHvspSetPatTgHdeSt(pHwCfg);
        pHwCfg->u32Val1 = uVar6;
        _HalSclHvspSetPatTgHdeEnd(pHwCfg);
        pHwCfg->u32Val1 = uVar4;
        _HalSclHvspSetPatTgHfdeSt(pHwCfg);
        pHwCfg->u32Val1 = uVar6;
        _HalSclHvspSetPatTgHfdeEnd(pHwCfg);
        if (uVar7 < 0x800)
        {
            uVar6 = (uVar7 & 0x7ff) >> 3;
        }
        else
        {
            uVar6 = (uVar7 & 0xfff) >> 4;
        }
        if (uVar10 < 0x800)
        {
            uVar8 = (uVar10 & 0x7ff) >> 3;
        }
        else
        {
            uVar8 = (uVar10 & 0xfff) >> 4;
        }
        pHwCfg->u32Val1 = uVar6;
        pHwCfg->u32Val2 = uVar8;
        _HalSclHvspSetTestPatSize(pHwCfg);
        pHwCfg->u32Val1 = uVar9;
        pHwCfg->u32Val2 = uVar3;
    }
    _HalSclHvspSetPatTgEn(pHwCfg);
}

void _HalSclHwRegFlipWriteDummy(HalSclHandlerConfig_t *pCtx)
{
    void *pvVar1;

    pvVar1 = pCtx->pvSclMhalCtx;
    if ((*(int *)((int)pvVar1 + 0x2a4) == 3) && (*(int *)((int)pvVar1 + 0x2a0) == 0))
    {
        HalUtilityW2BYTEMSKDirectCmdq(0x1210b0,0,1);
        HalUtilityW2BYTEMSKDirectCmdq(0x1210b4,*(u16 *)((int)pvVar1 + 0x296),0xffff);
        HalUtilityW2BYTEMSKDirectCmdq(0x1210b2,0,2);
    }
    HalUtilityW2BYTEMSKDirectCmdqWrite(pCtx);
}

void _HalSclHwRegFlipOpenCmdqMsk(HalSclHandlerConfig_t *pCtx)
{
    HalUtilityW2BYTEMSKDirectCmdq(0x121838,0xfffd,0xffff);
    HalUtilityW2BYTEMSKDirectCmdq(0x12183c,2,0xffff);
    HalUtilityW2BYTEMSKDirectCmdq(0x12183c,0xfffd,0xffff);
    HalUtilityW2BYTEMSKDirectCmdqWrite(pCtx);
}

void _HalSclDmaSetRegenVSyncStartPoint(HalSetHwConfig_t *pCfg)
{
    unsigned long uVar1;

    uVar1 = pCfg->u32Val1;
    if (uVar1 == 0)
    {
        return;
    }
    if (uVar1 == 1)
    {
        uVar1 = 0x12184e;
    }
    else
    {
        if (uVar1 != 4)
        {
            return;
        }
        uVar1 = 0x12184a;
    }
    HalUtilityW2BYTE(uVar1,(u16)pCfg->u32Val2,pCfg->pCtx);
}

void _HalSclDmaTrigRegenVSync(HalSetHwConfig_t *pCfg)
{
    u16 u16Val;
    u16 u16Mask;
    unsigned long uVar1;

    uVar1 = pCfg->u32Val1;
    if (uVar1 == 0)
    {
        return;
    }
    if (uVar1 == 1)
    {
        uVar1 = 0x12184c;
        u16Mask = 0x400;
    }
    else
    {
        if (uVar1 != 4)
        {
            return;
        }
        uVar1 = 0x121848;
        u16Mask = 4;
    }
    u16Val = u16Mask;
    if (pCfg->u32Val2 == 0)
    {
        u16Val = 0;
    }
    HalUtilityW2BYTEMSK(uVar1,u16Val,u16Mask,pCfg->pCtx);
}

void _HalSclHwRegFlipThenWaitDoneGet(HalSclHandlerConfig_t *pCtx)
{
    HalUtilityW2BYTEMSKDirectCmdq(0x12183c,0xffff,0xffff);
    HalUtilityW2BYTEMSKDirectCmdq(0x1210b0,1,1);
    HalUtilityW2BYTEMSKDirectCmdqWrite(pCtx);
}

void _HalSclHwWaitDoneCmd(HalSclHandlerConfig_t *pCtx)
{
    u8 uVar1;

    if (*(void **)pCtx->pvSclMhalCtx != NULL)
    {
        HalUtilityAddWaitCmd(*(void **)pCtx->pvSclMhalCtx);
        return;
    }
    uVar1 = HalUtilityPollWait(NULL,0x12183e,2,2,100000);
    if (uVar1 != 0)
    {
        CamOsPrintf("\0017[%s] Wait Time Out\n",__FUNCTION__);
        return;
    }
}

void _HalSclHwWaitDone(HalSclHandlerConfig_t *pCtx)
{
    _HalSclHwWaitDoneCmd(pCtx);
    _HalSclHwRegFlipThenWaitDoneGet(pCtx);
}

void _HalSclHwSetWaitDoneDummy(HalSclHandlerConfig_t *pCtx)
{
    u16 u16Val;
    void *pvVar1;

    pvVar1 = pCtx->pvSclMhalCtx;
    if (gbHistints != 0)
    {
        u16Val = (u16)*(u8 *)((int)pvVar1 + 0x25f);
        if (*(u8 *)((int)pvVar1 + 0x25f) != 0)
        {
            u16Val = 1;
        }
        if (*(char *)((int)pvVar1 + 0x260) != 0)
        {
            u16Val = u16Val | 2;
        }
        if (*(char *)((int)pvVar1 + 0x261) != 0)
        {
            u16Val = u16Val | 4;
        }
        HalUtilityW2BYTEMSKDirectCmdq(0x1210b6,u16Val,0xf);
        HalUtilityW2BYTEMSKDirectCmdq(0x1211b6,0,u16Val);
    }
    if ((*(int *)((int)pvVar1 + 0x2a4) == 3) && (*(int *)((int)pvVar1 + 0x2a0) == 0))
    {
        HalUtilityW2BYTEMSKDirectCmdq(0x1210b2,2,2);
    }
    HalUtilityW2BYTEMSKDirectCmdqWrite(pCtx);
}

short unsigned int _HalSclCalPollingTime(MhalSclHandleConfig_t *pMhalCtx)
{
    u16 uVar1;
    int iVar2;
    u32 uVar3;
    MhalSclHandleConfig_t *pMVar4;
    u8 *puVar5;
    u32 uVar6;

    uVar3 = 0;
    puVar5 = (pMhalCtx->stCtx).bUserSetPortSize + 2;
    pMVar4 = pMhalCtx;
    do
    {
        puVar5 = puVar5 + 1;
        if ((*puVar5 != 0) && (uVar6 = (u32)(pMVar4->stCtx).stPortSizeCfg[0].u16Height, uVar3 < uVar6))
        {
            uVar3 = uVar6;
        }
        pMVar4 = (MhalSclHandleConfig_t *)&pMVar4->stCtx;
    } while (puVar5 != (pMhalCtx->stCtx).bEn + 2);
    if (uVar3 != 0)
    {
        uVar1 = (pMhalCtx->stCtx).stInputCfg.u16Height;
        uVar6 = (u32)uVar1;
        if (uVar6 != 0)
        {
            uVar3 = ((u32)(uVar6) / (u32)(uVar3));
            iVar2 = ((int)(33000) / (int)(uVar6));
            return (short)uVar3 * (short)iVar2;
        }
        return uVar1;
    }
    return 0;
}

void _HalSclHwSetDelayToFlipNextFrame(HalSclHandlerConfig_t *pCtx)
{
    u16 u16pollingTime;
    MhalSclHandleConfig_t *pMhalCtx;
    void *pcmdqCtx;

    pMhalCtx = pCtx->pvSclMhalCtx;
    pcmdqCtx = pMhalCtx->CmdqHandler;
    if (1 < pMhalCtx->enTopIn - E_HAL_VPE_INPUT_MODE_FRAMEBUF_CAM_MODE)
    {
        return;
    }
    u16pollingTime = _HalSclCalPollingTime(pMhalCtx);
    if (u16pollingTime == 0)
    {
        u16pollingTime = 1;
    }
    else if (999 < u16pollingTime)
    {
        u16pollingTime = 1000;
    }
    HalUtilityAddDelayCmd(pcmdqCtx,u16pollingTime);
}

void HalSclHvspFclk1(long unsigned int u32Clk)
{
    u16 u16Val;

    if (u32Clk == 0)
    {
        u16Val = 1;
    }
    else if (u32Clk == 172000000)
    {
        u16Val = 0xc;
    }
    else if (u32Clk == 240000000)
    {
        u16Val = 0;
    }
    else if (u32Clk == 288000000)
    {
        u16Val = 4;
    }
    else if (u32Clk < 0x1312d001)
    {
        u16Val = 8;
    }
    else
    {
        u16Val = 0xc;
    }
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x1038c8,u16Val,0x1f);
}

void HalSclGetAllFclk1Para(void)
{
    int a1;
    int iVar1;

    iVar1 = 0;
    do
    {
        if (iVar1 == 0)
        {
            a1 = 172000000;
        }
        else if (iVar1 == 1)
        {
            a1 = 240000000;
        }
        else if (iVar1 == 2)
        {
            a1 = 288000000;
        }
        else
        {
            a1 = 320000000;
        }
        iVar1 = iVar1 + 1;
        CamOsPrintf("%d\n",a1);
    } while (iVar1 != 4);
}

void HalSclSetRegisterForceByInst(HalSclHandlerConfig_t *pCtx, long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask)
{
    HalUtilityW2BYTEMSK(u32Reg,u16Val,u16Mask,pCtx);
}

inline void HalSclSetDummyReg(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask)
{
    HalUtilityW2BYTEMSKDirectAndNoshadow(u32Reg,u16Val,u16Mask);
}

void HalSclHwSetFclk1Clock(long unsigned int u32Clk)
{
    u16 u16Val;

    if (u32Clk == 0)
    {
        u16Val = 1;
    }
    else if (u32Clk == 172000000)
    {
        u16Val = 0xc;
    }
    else if (u32Clk == 240000000)
    {
        u16Val = 0;
    }
    else if (u32Clk == 288000000)
    {
        u16Val = 4;
    }
    else if (u32Clk < 0x1312d001)
    {
        u16Val = 8;
    }
    else
    {
        u16Val = 0xc;
    }
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x1038c8,u16Val,0x1f);
}

long unsigned int HalSclHwGetDefaultFclk1Clock(long unsigned int u32IsOD, long unsigned int *pu32DefClkIdx)
{
    unsigned long uVar1;

    uVar1 = 288000000;
    *pu32DefClkIdx = (u32)(u32IsOD != 0);
    if ((u32IsOD != 0) == 0)
    {
        uVar1 = 240000000;
    }
    return uVar1;
}

long unsigned int HalSclHwGetFclk1ClockRateByIdx(long unsigned int u32Idx)
{
    return m_stSclClkOptionTbl[u32Idx].u32ClkSpeed;
}

long unsigned int HalSclHwGetSupportFclk1ClockNum(void)
{
    return sizeof(m_stSclClkOptionTbl) / sizeof(HalSclClk_t);
}

void HalSclHwShowAllFclk1Clock(void)
{
    unsigned int u32Idx;

    for (u32Idx = 0; u32Idx < sizeof(m_stSclClkOptionTbl) / sizeof(HalSclClk_t); u32Idx++)
    {
        HAL_SCL_INFO("[%s] Clock Idx [%d] Val [%d]\r\n ", "HAL_SCL", u32Idx, m_stSclClkOptionTbl[u32Idx].u32ClkSpeed);
    }
}

void HalSclHwInit(void)
{
    u16 uVar1;
    HalSclHandlerConfig_t *pCtx;

    uVar1 = HalUtilityR2BYTEDirect(0x1210be);
    pCtx = (HalSclHandlerConfig_t *)(uVar1 & 1);
    if ((uVar1 & 1) == 0)
    {
        HalUtilityW2BYTEMSKDirectAndNoshadow(1,1,1);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121884,0x1010,0xffff);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121886,8,0xffff);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121888,0xc20,0xffff);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121900,0x80,0x80);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121804,0x303,0xffff);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x1218e0,(u16)pCtx,2);
        HalUtilityW2BYTEMSK(0x1218c6,1,1,pCtx);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x1210a2,8,8);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x1211a2,8,8);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x1212a2,8,8);
        _HalSclDmaHWInit(pCtx);
        _HalSclHvspSRAM_Dump((HalSclHvspSramDumpType_e)pCtx,gbSram[0]);
        _HalSclHvspSRAM_Dump(E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H,gbSram[3]);
        _HalSclHvspSRAM_Dump(E_HAL_SCL_HVSP_SRAM_DUMP_HVSP1_V,gbSram[1]);
        _HalSclHvspSRAM_Dump(E_HAL_SCL_HVSP_SRAM_DUMP_HVSP1_H,gbSram[4]);
        _HalSclHvspSRAM_Dump(E_HAL_SCL_HVSP_SRAM_DUMP_HVSP2_V,gbSram[2]);
        _HalSclHvspSRAM_Dump(E_HAL_SCL_HVSP_SRAM_DUMP_HVSP2_H,gbSram[5]);
        return;
    }
}

void HalSclForceCmdqIrq(HalSclHandlerConfig_t *pCtx, unsigned char bEn)
{
    u16 uVar1;

    uVar1 = (u16)bEn;
    if (bEn != 0)
    {
        uVar1 = 1;
    }
    HalUtilityW2BYTEMSKDirectAndNoshadow(0x12183a,-uVar1,0xffff);
    if (bEn == 0)
    {
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x12183c,0xffff,0xffff);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x12183c,0,0xffff);
        return;
    }
}

void HalSclHwDeInit(void)
{
    u16 uVar1;

    uVar1 = HalUtilityR2BYTEDirect(0x1210be);
    if ((int)((u32)uVar1 << 0x1f) < 0)
    {
        HalUtilityW2BYTEMSKDirectAndNoshadow(1,0,1);
        return;
    }
}

void HalSclHwChanOpen(HalSclHandlerConfig_t *pCtx)
{
    HalSetHwConfig_t stCfg;

    stCfg.pCtx = pCtx;
    _HalSclDmaBind(&stCfg,pCtx->pvSclHalHwCtx);
}

void HalSclHwClose(HalSclHandlerConfig_t *pCtx)
{
    void *pvVar1;

    pvVar1 = pCtx->pvSclHalHwCtx;
    if (*(char *)((int)pvVar1 + 0xed) != 0)
    {
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121302,0,0x8000);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121566,0,1);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121804,1,1);
    }
    if (*(char *)((int)pvVar1 + 0x1dd) != 0)
    {
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121308,0,0x8000);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121566,0,8);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121804,0x102,0x102);
    }
    if (*(char *)((int)pvVar1 + 0x2cd) != 0)
    {
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121402,0,0x8000);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121566,0,0x20);
        HalUtilityW2BYTEMSKDirectAndNoshadow(0x121804,0x202,0x202);
        return;
    }
}

void HalSclHwGetQpHistogram(HalSclHandlerConfig_t *pCtx, HalSetQpHistogramConfig_t *pstQpCfg)
{
    unsigned long uVar1;
    HalVpeDmaPort_e HVar2;

    if (pstQpCfg == NULL)
    {
        return;
    }
    HVar2 = pstQpCfg->pstInQ->enPortId;
    if (HVar2 == E_HAL_SCL_OUTPUT_PORT0)
    {
        uVar1 = 0x1210a4;
    }
    else if (HVar2 == E_HAL_SCL_OUTPUT_PORT1)
    {
        uVar1 = 0x1211a4;
    }
    else
    {
        if (HVar2 != E_HAL_SCL_OUTPUT_PORT2)
        {
            uVar1 = 0;
            goto LAB_0001b89a;
        }
        uVar1 = 0x1212a4;
    }
    uVar1 = HalUtilityR4BYTEDirect(uVar1);
LAB_0001b89a:
    pstQpCfg->u32QpHistogram = uVar1;
}

void HalSclHwSetInputConfig(HalSclHandlerConfig_t *pCtx, HalSetInputConfig_t *pstInputCfg)
{
    HalSetHwConfig_t stHwCfg;

    stHwCfg.enPortId = pstInputCfg->pstInQ->enPortId;
    stHwCfg.u32Val1 = (unsigned long)(pstInputCfg->enPortIPMux == E_HAL_SCL_IP_MUX_PAT_TGEN);
    stHwCfg.u32Val2 = 1;
    stHwCfg.pCtx = pCtx;
    _HalSclHwSetPat(&stHwCfg,pstInputCfg);
}

void HalSclHwSetPatGenConfig(HalSclHandlerConfig_t *pCtx, HalSetInputConfig_t *pstInputCfg)
{
    HalSetHwConfig_t stHwCfg;

    stHwCfg.u32Val1 = (unsigned long)(pstInputCfg->enPortIPMux == E_HAL_SCL_IP_MUX_PAT_TGEN);
    stHwCfg.u32Val2 = pstInputCfg->enCompress & E_HAL_COMPRESS_MODE_FRAME;
    stHwCfg.pCtx = pCtx;
    stHwCfg.enPortId = (HalVpeDmaPort_e)pstInputCfg;
    _HalSclHwSetPat(&stHwCfg,pstInputCfg);
}

void HalSclHwSetSizeConfig(HalSclHandlerConfig_t *pCtx, HalSetSizeConfig_t *pstSizeCfg)
{
    HalSetHwConfig_t stHwCfg;

    stHwCfg.enPortId = pstSizeCfg->pstInQ->enPortId;
    stHwCfg.pCtx = pCtx;
    _HalSclHvspSetCropConfig(pCtx,pstSizeCfg);
    _HalSclSetHvspSize(&stHwCfg,pstSizeCfg);
    _HalSclSetDmaSize(&stHwCfg,pstSizeCfg);
}

void HalSclHwRegFlip(HalSclHandlerConfig_t *pCtx, HalSetRegFilpConfig_t *pstRegFlipCfg)
{
    HalVpeDmaPort_e HVar1;
    HalVpeDmaPort_e HVar2;
    u8 *pbVar3;
    HalSetHwConfig_t stHwCfg;

    stHwCfg.pCtx = pCtx;
    _HalSclHwRegFlipWriteDummy(pCtx);
    pbVar3 = (u8 *)((int)&pstRegFlipCfg->CmdqHandler + 3);
    HalUtilityFilpRegFire(pCtx);
    HVar1 = E_HAL_SCL_OUTPUT_PORT0;
    do
    {
        pbVar3 = pbVar3 + 1;
        stHwCfg.u32Val1 = (unsigned long)*pbVar3;
        HVar2 = HVar1 + E_HAL_SCL_OUTPUT_PORT1;
        stHwCfg.enPortId = HVar1;
        _HalSclDmaSetDMATrigger(&stHwCfg);
        HVar1 = HVar2;
    } while (HVar2 != E_HAL_DMA_PORT_MAX);
    _HalSclHwRegFlipOpenCmdqMsk(pCtx);
}

void HalSclDmaSetMirror(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg)
{
    HalSetHwConfig_t stHwCfg;

    stHwCfg.enPortId = pstImgCfg->pstInQ->enPortId;
    stHwCfg.u32Val1 = (unsigned long)pstImgCfg->bMirror;
    stHwCfg.pCtx = pCtx;
    _HalSclSetMirror(&stHwCfg);
}

void HalSclDmaSetFlip(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg)
{
    HalSetHwConfig_t stHwCfg;

    stHwCfg.enPortId = pstImgCfg->pstInQ->enPortId;
    stHwCfg.u32Val1 = (unsigned long)pstImgCfg->bFlip;
    stHwCfg.pCtx = pCtx;
    _HalSclSetFlip(&stHwCfg);
}

void HalSclDmaSetRot(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg)
{

}

void HalSclSetHvsp1Swap(HalSclHandlerConfig_t *pCtx, unsigned char bSwap)
{
    HalSetHwConfig_t stHwCfg;

    stHwCfg.u32Val1 = (unsigned long)bSwap;
    stHwCfg.enPortId = E_HAL_SCL_OUTPUT_PORT1;
    stHwCfg.pCtx = pCtx;
    _HalSclSetHvsp1Swap(&stHwCfg);
}

void HalSclSetHvsp2Swap(HalSclHandlerConfig_t *pCtx, unsigned char bSwap)
{
    HalSetHwConfig_t stHwCfg;

    stHwCfg.u32Val1 = (unsigned long)bSwap;
    stHwCfg.enPortId = E_HAL_SCL_OUTPUT_PORT2;
    stHwCfg.pCtx = pCtx;
    _HalSclSetHvsp2Swap(&stHwCfg);
}

void HalSclDmaSetConfig(HalSclHandlerConfig_t *pCtx, HalSetDmaConfig_t *pstDmaCfg)
{
    HalSetHwConfig_t stHwCfg;

    stHwCfg.enPortId = pstDmaCfg->pstInQ->enPortId;
    stHwCfg.pCtx = pCtx;
    _HalSclDmaSetConfig(&stHwCfg,pstDmaCfg);
}

void HalSclDmaSetBufferConfig(HalSclHandlerConfig_t *pCtx, HalSetProcessConfig_t *pstProcessCfg)
{
    HalSetHwConfig_t stHwCfg;

    stHwCfg.enPortId = pstProcessCfg->pstInQ->enPortId;
    stHwCfg.pCtx = pCtx;
    _HalSclDmaSetBufferConfig(&stHwCfg,pstProcessCfg);
    if ((pstProcessCfg->stDmaBufCfg).stVencHkInfo.enPortId == stHwCfg.enPortId)
    {
        _HalSclDmaSetVencHandShakeConfig(&stHwCfg,pstProcessCfg);
    }
    if ((pstProcessCfg->stDmaBufCfg).stJpeHkInfo.enPortId == stHwCfg.enPortId)
    {
        _HalSclDmaSetJpeHandShakeConfig(&stHwCfg,pstProcessCfg);
    }
}

void HalSclDmaSetCheckFrmEndSignal(HalSclHandlerConfig_t *pCtx, HalSetCheckDmaSignalConfig_t *pstChkDmaSigCfg)
{
    HalVpeDmaPort_e HVar1;
    u8 *pbVar2;
    HalSetHwConfig_t stHwCfg;

    pbVar2 = (u8 *)((int)&pstChkDmaSigCfg->CmdqHandler + 3);
    stHwCfg.enPortId = E_HAL_SCL_OUTPUT_PORT0;
    stHwCfg.pCtx = pCtx;
    do
    {
        pbVar2 = pbVar2 + 1;
        stHwCfg.u32Val1 = (unsigned long)*pbVar2;
        HVar1 = stHwCfg.enPortId + E_HAL_SCL_OUTPUT_PORT1;
        _HalSclDmaSetCheckFrmEndSignal(&stHwCfg);
        stHwCfg.enPortId = HVar1;
    } while (HVar1 != E_HAL_DMA_PORT_MAX);
}

void HalSclHwWaitDone(HalSclHandlerConfig_t *pCtx, HalSclWaitDoneType_e enWait)
{
    _HalSclHwWaitDone(pCtx);
    _HalSclHwSetWaitDoneDummy(pCtx);
    _HalSclHwSetDelayToFlipNextFrame(pCtx);
}

inline short unsigned int HalSclGetRegVal(long unsigned int u32Reg)
{
    u16 uVar1;

    uVar1 = HalUtilityR2BYTEDirect(u32Reg);
    return uVar1;
}

long unsigned int HalSclClkGetCID(unsigned char ClkNum)
{
    static const u8 au32Tbl429[] = {0xa5, 0xa6, 0xa7};
    u32 uVar1;

    if (ClkNum < 3)
    {
        uVar1 = (u32)*(u8 *)((int)((u8 *)au32Tbl429) + (u32)ClkNum);
    }
    else
    {
        uVar1 = 0;
    }
    return uVar1;
}
