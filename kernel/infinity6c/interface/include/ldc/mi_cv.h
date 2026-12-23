#ifndef _INTERFACE_INCLUDE_LDC_MI_CV_H_
#define _INTERFACE_INCLUDE_LDC_MI_CV_H_

#include <linux/types.h>

typedef void *MI_CV_Handle_t;

typedef long long unsigned int MI_CV_PhyAddr_t;

typedef unsigned int MI_CV_U32;

struct MI_CV_Intr_t
{
    float K[3][3];
    float D[14];
    float P[3][3];
};

typedef struct MI_CV_Intr_t MI_CV_Intr;

struct MI_CV_Extr_t
{
    float R[3][3];
    float T[3];
    float depth;
};

typedef struct MI_CV_Extr_t MI_CV_Extr;

struct MI_CV_Map_Gen_Conf_t
{
    int moduleType;
    int imgWidth;
    int imgHeight;
    int gridSize;
    int cropwidth;
    int cropheight;
    int rotationtype;
    bool crop_En;
    int offx;
    int offy;
    int correctAlpha;
    int correctBeta;
    MI_CV_Intr arrIntr[1];
    MI_CV_Extr arrExtr[1];
};

typedef struct MI_CV_Map_Gen_Conf_t MI_CV_Map_Gen_Conf;

typedef struct
{
    uint32_t cropW;
    uint32_t cropH;
    uint32_t ldcInW;
    uint32_t ldcInH;
    uint32_t u32MapGridBits;
    uint32_t u32MapFixPointBits;
} __attribute__((aligned(32))) MI_Header_t;

typedef enum
{
    E_MI_CV_SUCCESS = 0,
    E_MI_CV_INVALID_PARA = 1,
    E_MI_CV_ERROR = 2,
} MI_CV_RetCode_e;

typedef enum
{
    E_MI_CV_BUFTYPE_NONCONTINUED = 0,
    E_MI_CV_BUFTYPE_CONTINUED = 1,
} MI_CV_BufType_e;

typedef struct
{
    void *pBufAddr;
    MI_CV_PhyAddr_t phyAddr;
    MI_CV_U32 u32BufSz;
    MI_CV_BufType_e eBufType;
} MI_CV_BufBlock_t;

typedef MI_CV_RetCode_e (*MI_CV_Malloc_t)(MI_CV_BufBlock_t *);

typedef MI_CV_RetCode_e (*MI_CV_Free_t)(MI_CV_BufBlock_t *);

typedef MI_CV_RetCode_e (*MI_CV_Flush_t)(MI_CV_BufBlock_t *);

typedef struct
{
    MI_CV_Malloc_t CVMalloc;
    MI_CV_Free_t CVFree;
    MI_CV_Flush_t CVFlush;
} MI_CV_CallBack_t;

typedef struct
{
    MI_CV_CallBack_t stCVCb;
} MI_CV_InitPara_t;

MI_CV_RetCode_e MI_CV_Init(MI_CV_Handle_t *phCv, MI_CV_InitPara_t *pstInitPara);

MI_CV_RetCode_e MI_CV_Deinit(MI_CV_Handle_t hCv);

MI_CV_RetCode_e MI_CV_ParseStaticPara(MI_CV_BufBlock_t *pstJsonBuf, MI_CV_Map_Gen_Conf *pstConf);

MI_CV_RetCode_e MI_CV_GenMap(MI_CV_Handle_t hCv, MI_CV_Map_Gen_Conf *pstConf);

MI_CV_RetCode_e MI_CV_GenBIN(MI_CV_Handle_t hCv, MI_CV_BufBlock_t *pstBinBuf);

void MI_CV_FreeBufBlock(MI_CV_BufBlock_t *pstBufBlock);

#endif
