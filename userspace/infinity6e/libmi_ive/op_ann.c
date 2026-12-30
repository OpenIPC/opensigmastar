#include <stdio.h>
#include <stdlib.h>

#include "mve_extra.h"

MI_S32 MI_MVE_ANN_CreateTable(void)
{
    return MVE_ERR_NOT_SUPPORTED;
}

MI_S32 MI_MVE_ANN_MLP_LoadModel(const char *pFileName, MVE_IVE_AnnMlpModel_t *pstModel)
{
    FILE *file = fopen(pFileName, "rb");

    if (fread(pstModel, 1, sizeof(*pstModel), file) >= sizeof(*pstModel))
    {
        pstModel->pWeight = malloc(pstModel->u32WeightSize);
        if (fread(pstModel->pWeight, pstModel->u32WeightSize, 1, file) >= pstModel->u32WeightSize)
        {
            fclose(file);
            return MVE_OK;
        }
    }
    puts("Error while reading model file");
    return MVE_ERR_ILLEGAL_PARAM;
}

MI_S32 MI_MVE_ANN_MLP_Predict(void)
{
    return MVE_ERR_NOT_SUPPORTED;
}

MI_S32 MI_MVE_ANN_MLP_UnloadModel(MVE_IVE_AnnMlpModel_t *pstModel)
{
    free(pstModel->pWeight);
    free(pstModel);
    return MVE_OK;
}
