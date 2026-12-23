#include "cam_os_wrapper.h"
#include "../../../drv/pub/mhal_audio_common.h"
#include "../../common/hal_audio_common.h"
#include "../pub/hal_audio_sys.h"

const U16 g_aMicInCombineGainTable[22][2] = {
    {0, 0}, {1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {8, 0}, {9, 0}, {8, 1},
    {9, 1}, {2, 4}, {3, 4}, {2, 5}, {3, 5}, {4, 5}, {5, 5}, {6, 5}, {7, 5}, {8, 5}, {9, 5},
};
