#ifndef _ALG_CV_H_
#define _ALG_CV_H_

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "mi_cv.h"

#define ALG_ERR(line, fmt, ...) CamOsPrintf("\033[31mALG_ERR:[Func: %s, line: %d]: " fmt "\033[0m", __FUNCTION__, line, ##__VA_ARGS__)
#define ALG_WRN(line, fmt, ...) CamOsPrintf("\033[33mALG_WRN:[Func: %s, line: %d]: " fmt "\033[0m", __FUNCTION__, line, ##__VA_ARGS__)

#define ALG_ALIGN_UP(x, a)   (((x) + (a) - 1) & -(a))
#define ALG_ALIGN_DOWN(x, a) ((x) & -(a))

typedef enum
{
    E_ALG_ROTATE_NONE       = 0,
    E_ALG_ROTATE_90         = 1,
    E_ALG_ROTATE_180        = 2,
    E_ALG_ROTATE_270        = 3,
    E_ALG_ROTATE_MIRROR     = 4,
    E_ALG_ROTATE_FLIP       = 5,
    E_ALG_ROTATE_90_MIRROR  = 6,
    E_ALG_ROTATE_270_MIRROR = 7,
} ALG_RotateType_e;

#define ALG_MODULE_SINGLE 3
#define ALG_MAP_FIX_POINT_BITS 4

typedef struct
{
    int K[3][3];
    int D[14];
    int P[3][3];
} ALG_IntrQ15_t;

typedef struct
{
    int R[3][3];
    int T[3];
    int depth;
} ALG_ExtrQ15_t;

typedef struct
{
    int      s32Width;
    int      s32Height;
    int      as32Reserved0[2];
    int16_t *ps16Data;
    const MI_CV_CallBack_t *pstMemCb;
} ALG_MapBuf_t;

typedef struct
{
    ALG_IntrQ15_t stIntr;
    ALG_ExtrQ15_t stExtr;
    ALG_MapBuf_t  stMap;
} ALG_MapGenPara_t;

typedef struct
{
    MI_CV_Map_Gen_Conf *pstMapGenConf;
    ALG_MapGenPara_t *  pstMapGenPara;
    MI_CV_CallBack_t    stMemCb;
} ALG_Handle_t;

typedef struct
{
    void *          pBufAddr;
    MI_CV_Free_t    CVFree;
    MI_CV_PhyAddr_t phyAddr;
    MI_CV_U32       u32BufSz;
    MI_CV_BufType_e eBufType;
} ALG_BufHead_t;

extern MI_CV_CallBack_t g_memCallBacks;

void kernel_neon_begin(void);
void kernel_neon_end(void);

MI_CV_RetCode_e default_MemAlloc(MI_CV_BufBlock_t *pstBufBlock);
MI_CV_RetCode_e default_MemFree(MI_CV_BufBlock_t *pstBufBlock);
MI_CV_RetCode_e default_MemFlush(MI_CV_BufBlock_t *pstBufBlock);
int             GetStrLen(const char *pszStr, char cEnd);
void *          ALG_Malloc(MI_CV_U32 u32Size);
void            ALG_Free(void *pBuf);

static inline void *ALG_MallocBy(const MI_CV_CallBack_t *pstMemCb, MI_CV_U32 u32Size)
{
    MI_CV_BufBlock_t stBufBlock;
    ALG_BufHead_t    stHead;

    if (pstMemCb == NULL)
    {
        pstMemCb = &g_memCallBacks;
    }
    memset(&stBufBlock, 0, sizeof(stBufBlock));
    stBufBlock.u32BufSz = u32Size + sizeof(ALG_BufHead_t);
    stBufBlock.eBufType = E_MI_CV_BUFTYPE_CONTINUED;

    if (pstMemCb->CVMalloc(&stBufBlock) != E_MI_CV_SUCCESS)
    {
        return NULL;
    }
    stHead.pBufAddr = stBufBlock.pBufAddr;
    stHead.CVFree   = pstMemCb->CVFree;
    stHead.phyAddr  = stBufBlock.phyAddr;
    stHead.u32BufSz = stBufBlock.u32BufSz;
    stHead.eBufType = stBufBlock.eBufType;
    memcpy(stBufBlock.pBufAddr, &stHead, sizeof(stHead));
    return (char *)stBufBlock.pBufAddr + sizeof(ALG_BufHead_t);
}
int             dumpBufToFile(const char *fileName, const void *pBuf, int s32Size);

int MI_CV_GetVersion(char *pszVersion, int s32Size);
int MI_CV_map_gen_getConf(MI_CV_Handle_t hCv, MI_CV_Map_Gen_Conf *pstConf);
int MI_CV_ParseMapJsBuf(MI_CV_BufBlock_t *pstJsonBuf, MI_CV_Map_Gen_Conf *pConf);

int  ALG_MAP_Multi_3x1(const int *ps32Mat, const int *ps32Vec, int *ps32Out);
int  ALG_MAP_Invert_3x3(const int *ps32Mat, int *ps32Inv);
int  ALG_MAP_Undist_Map_Model_1D_TestBD_Dynamic(MI_CV_Map_Gen_Conf *pstConf, ALG_IntrQ15_t stIntr, ALG_ExtrQ15_t stRot, ALG_MapBuf_t *pstMap);
int  ALG_MAP_Process(MI_CV_Map_Gen_Conf *pstConf, ALG_MapGenPara_t *pstPara, int s32Mode);
int  ALG_MAP_Release(MI_CV_Map_Gen_Conf *pstConf, ALG_MapGenPara_t *pstPara);
int  ALG_MAP_Prepare(MI_CV_Map_Gen_Conf *pstConf, ALG_MapGenPara_t *pstPara);
void ALG_MapX_Correction(int s32Rows, int s32Cols, int *ps32Map, float *pfTmp, int s32Cx, int s32Cy, int s32Grid, int s32InW, int s32InH, int s32OffX, int s32OffY, int s32OutW, int s32OutH, int s32Alpha, int s32Beta, int bCropEn);

int   sat16(int s32Val);
int   Q15_div(int s32A, int s32B);
int   Q15_mul(int s32A, int s32B);
int   Q15_sub(int s32A, int s32B);
int   Q15_add(int s32A, int s32B);
int   FloatoQ15(float fVal);
float Q15toFloat(int s32Val);
int   IntoQ15(int s32Val);
int   Q15toInt(int s32Val);
int   Q15toQn(int s32Val);

#endif
