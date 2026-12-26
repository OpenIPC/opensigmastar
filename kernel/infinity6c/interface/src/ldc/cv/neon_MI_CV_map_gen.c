#include <linux/string.h>
#include <asm/neon.h>
#include "cam_os_wrapper.h"
#include "../../../include/ldc/cjson.h"
#include "alg_cv.h"

#define ALG_GET_INT(line, name, value, def)                    \
    do                                                         \
    {                                                          \
        pItem = cJSON_GetObjectItem(pCalib, name);             \
        if (pItem == NULL)                                     \
        {                                                      \
            (value) = (def);                                   \
            ALG_WRN(line, "warning:Cjson no items %s\n", name); \
        }                                                      \
        else                                                   \
        {                                                      \
            (value) = pItem->valueint;                         \
        }                                                      \
    } while (0)

#define ALG_GET_OBJECT(line, item, object, name)                                                            \
    do                                                                                                      \
    {                                                                                                       \
        (item) = cJSON_GetObjectItem(object, name);                                                         \
        if ((item) == NULL)                                                                                 \
        {                                                                                                   \
            ALG_WRN(line, "warning:cJSON_GetObjectItem no items %s,%s,%d\n", name, __func__, line);         \
            s32Ret = E_MI_CV_ERROR;                                                                         \
            goto EXIT;                                                                                      \
        }                                                                                                   \
    } while (0)

#define ALG_GET_ARRAY_ITEM(line, item, array, index)                                                        \
    do                                                                                                      \
    {                                                                                                       \
        (item) = cJSON_GetArrayItem(array, index);                                                          \
        if ((item) == NULL)                                                                                 \
        {                                                                                                   \
            ALG_WRN(line, "warning:cJSON_GetArrayItem no item %s,%s,%d\n", #index, __func__, line);         \
            s32Ret = E_MI_CV_ERROR;                                                                         \
            goto EXIT;                                                                                      \
        }                                                                                                   \
    } while (0)

static noinline void MI_CV_GetJsFloat(const cJSON *pItem, float *pfValue)
{
    kernel_neon_begin();
    *pfValue = (float)pItem->valuedouble;
    kernel_neon_end();
}

int MI_CV_ParseMapJsBuf(MI_CV_BufBlock_t *pstJsonBuf, MI_CV_Map_Gen_Conf *pConf)
{
    int        s32Ret = E_MI_CV_SUCCESS;
    MI_CV_Intr stIntr;
    MI_CV_Extr stExtr;
    cJSON *    pRoot;
    cJSON *    pCalib;
    cJSON *    pItem;
    cJSON *    pArray;
    cJSON *    pSub;
    char *     pszText = NULL;
    float *    pfDist = stIntr.D;
    int        s32Num;
    int        i, j;

    if (pstJsonBuf->pBufAddr && pstJsonBuf->u32BufSz && memchr(pstJsonBuf->pBufAddr, 0, pstJsonBuf->u32BufSz) == NULL)
    {
        pszText = CamOsMemAlloc(pstJsonBuf->u32BufSz + 1);
        if (pszText == NULL)
        {
            ALG_ERR(156, "Malloc %s failed.\n", "pszText");
            return E_MI_CV_ERROR;
        }
        memcpy(pszText, pstJsonBuf->pBufAddr, pstJsonBuf->u32BufSz);
        pszText[pstJsonBuf->u32BufSz] = '\0';
    }
    pRoot = cJSON_Parse(pszText ? pszText : pstJsonBuf->pBufAddr);
    if (pszText)
    {
        CamOsMemRelease(pszText);
    }
    ALG_GET_OBJECT(156, pCalib, pRoot, "CalibInfo");
    ALG_GET_OBJECT(157, pItem, pCalib, "module");
    if (pItem->valuestring == NULL)
    {
        ALG_ERR(158, "module is not a string!\n");
        s32Ret = E_MI_CV_ERROR;
        goto EXIT;
    }
    if (strcmp(pItem->valuestring, "Single") == 0)
    {
        pConf->moduleType = ALG_MODULE_SINGLE;
    }

    ALG_GET_INT(167, "imgWidth", pConf->imgWidth, 2);
    ALG_GET_INT(168, "imgHeight", pConf->imgHeight, 2);
    ALG_GET_INT(169, "gridSize", pConf->gridSize, 1);
    if (pConf->gridSize != 16 && pConf->gridSize != 32)
    {
        ALG_ERR(171, "pConf->gridSize can not be divided by 16 or 32!\n");
        s32Ret = E_MI_CV_INVALID_PARA;
        goto EXIT;
    }
    ALG_GET_INT(174, "rotationtype", pConf->rotationtype, 1);
    ALG_GET_INT(175, "crop_En", pConf->crop_En, 1);
    ALG_GET_INT(176, "correctAlpha", pConf->correctAlpha, 1);
    ALG_GET_INT(177, "correctBeta", pConf->correctBeta, 1);
    ALG_GET_INT(178, "cropwidth", pConf->cropwidth, 1);
    ALG_GET_INT(179, "cropheight", pConf->cropheight, 1);
    ALG_GET_INT(180, "offx", pConf->offx, 1);
    ALG_GET_INT(181, "offy", pConf->offy, 1);

    ALG_GET_OBJECT(184, pArray, pRoot, "intrinsic");
    ALG_GET_ARRAY_ITEM(186, pSub, pArray, 0);
    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
        {
            ALG_GET_ARRAY_ITEM(191, pItem, pSub, i * 3 + j);
            MI_CV_GetJsFloat(pItem, &stIntr.K[i][j]);
        }
    }

    ALG_GET_ARRAY_ITEM(196, pSub, pArray, 1);
    s32Num = cJSON_GetArraySize(pSub);
    if (s32Num == 0 || s32Num > ARRAY_SIZE(stIntr.D))
    {
        ALG_WRN(197, "warning:cJSON_GetArraySize array size %d,%s,%d\n", s32Num, __func__, 197);
        s32Ret = E_MI_CV_ERROR;
        goto EXIT;
    }
    for (i = 0; i < s32Num; i++)
    {
        ALG_GET_ARRAY_ITEM(200, pItem, pSub, i);
        MI_CV_GetJsFloat(pItem, &pfDist[i]);
    }
    for (i = s32Num; i < 14; i++)
    {
        pfDist[i] = 0;
    }

    ALG_GET_ARRAY_ITEM(210, pSub, pArray, 2);
    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
        {
            ALG_GET_ARRAY_ITEM(216, pItem, pSub, i * 3 + j);
            MI_CV_GetJsFloat(pItem, &stIntr.P[i][j]);
        }
    }
    pConf->arrIntr[0] = stIntr;

    ALG_GET_OBJECT(224, pArray, pRoot, "extrinsic");
    ALG_GET_ARRAY_ITEM(228, pSub, pArray, 0);
    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
        {
            ALG_GET_ARRAY_ITEM(233, pItem, pSub, i * 3 + j);
            MI_CV_GetJsFloat(pItem, &stExtr.R[i][j]);
        }
    }
    ALG_GET_ARRAY_ITEM(238, pSub, pArray, 1);
    for (i = 0; i < 3; i++)
    {
        ALG_GET_ARRAY_ITEM(241, pItem, pSub, i);
        MI_CV_GetJsFloat(pItem, &stExtr.T[i]);
    }
    stExtr.depth = 0;
    pConf->arrExtr[0] = stExtr;

EXIT:
    cJSON_Delete(pRoot);
    return s32Ret;
}
