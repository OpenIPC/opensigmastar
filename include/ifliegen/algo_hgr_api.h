#ifndef _ALGO_HGR_API_H_
#define _ALGO_HGR_API_H_

#include "mi_common_datatype.h"

#define IPU_MAX_LENGTH (256)
#define MODEL_MAX_LENGTH (256)

typedef void *MI_HGR_HANDLE;

typedef struct HgrCropInfo_
{
    MI_S32 x;
    MI_S32 y;
    MI_S32 width;
    MI_S32 height;
} HgrCropInfo_t;

typedef struct HgrBbox_
{
    MI_S32 x;
    MI_S32 y;
    MI_S32 width;
    MI_S32 height;
    MI_FLOAT score;
    MI_S32 label;
} HgrBbox_t;

typedef struct HgrPoint_
{
    MI_FLOAT x;
    MI_FLOAT y;
} HgrPoint_t;

typedef struct AlgoHgrResult_
{
    MI_BOOL hg_ok;
    MI_BOOL hg_L;
    MI_BOOL hg_yes;
    MI_BOOL hg_stop;
    HgrBbox_t bbox;
} AlgoHgrResult_t;

typedef struct AlgoHgrInputInfo_
{
    void *pt_tensor_data;
    MI_PHY phy_tensor_addr;
    MI_U32 bufsize;
    MI_U32 width;
    MI_U32 height;
    MI_S64 pts;
} AlgoHgrInputInfo_t;

typedef struct AlgoHgrInitParam_
{
    MI_U8 ipu_firmware_path[IPU_MAX_LENGTH];
    MI_U8 det_model[MODEL_MAX_LENGTH];
    MI_U8 land_model[MODEL_MAX_LENGTH];
    HgrCropInfo_t disp_area;
    MI_FLOAT thredhold;
} AlgoHgrInitParam_t;

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 ALGO_HGR_CreateHandle(MI_HGR_HANDLE *handle);
MI_S32 ALGO_HGR_HandleInit(MI_HGR_HANDLE handle, AlgoHgrInitParam_t *initParam);
MI_S32 ALGO_HGR_HandPersonDetect(MI_HGR_HANDLE handle, AlgoHgrInputInfo_t *stBufInfo, HgrBbox_t **resultBox,
                                 MI_S32 *count);
MI_S32 ALGO_HGR_HandPoseRecognition(MI_HGR_HANDLE handle, AlgoHgrInputInfo_t *stBufInfo, HgrBbox_t resultBox,
                                    HgrPoint_t **output, MI_S32 *count, AlgoHgrResult_t *hgrResult);
MI_S32 ALGO_HGR_HandleDeinit(MI_HGR_HANDLE handle);
MI_S32 ALGO_HGR_ReleaseHandle(MI_HGR_HANDLE handle);

#ifdef __cplusplus
}
#endif

#endif
