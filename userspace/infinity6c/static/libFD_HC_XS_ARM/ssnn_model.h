#ifndef _SSNN_MODEL_H
#define _SSNN_MODEL_H

#include "../libFD_ARM/FD_model.h"
#include "../libHC_XS_ARM/HC_map_model.h"

#define SSNN_MAX_PROBS 1

static const ModelInfo models[] = {
    FD_MODEL(0),
    HC_MAP_MODEL(1),
};

#endif
