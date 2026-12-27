#ifndef _DRV_VIF_LINK_H_
#define _DRV_VIF_LINK_H_

typedef struct DRV_VIF_LinkHandle_s VifLinkHandle_t;
typedef struct DRV_VIF_LinkPathNode_s VifLinkPathNode_t;
typedef struct DRV_VIF_Link_s VifLink_t;
typedef struct DRV_VIF_Output_s VifOutput_t;
typedef struct VifSubdev_s VifSubdev_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "drv_vif_datatype.h"
#include "hal_vif_datatype_pub.h"

struct DRV_VIF_Output_s
{
    u32 output_id;
    VifSubdev_t *sd;
};

typedef struct DRV_VIF_Output_s VifOutput_t;

typedef enum
{
    E_VIF_LINK_PATH_NODE_TYPE_SOURCE = 0,
    E_VIF_LINK_PATH_NODE_TYPE_TUNNEL = 1,
    E_VIF_LINK_PATH_NODE_TYPE_DEST = 2,
    E_VIF_LINK_PATH_NODE_TYPE_MAX = 3,
} VifLinkPathNodeType_e;

typedef enum
{
    E_VIF_LINK_PATH_TYPE_FRAME_WDMA = 0,
    E_VIF_LINK_PATH_TYPE_REAL_ISP = 1,
    E_VIF_LINK_PATH_TYPE_REAL_SCL = 2,
    E_VIF_LINK_PATH_TYPE_MAX = 3,
} VifLinkPathType_e;

struct DRV_VIF_LinkPathNode_s
{
    struct CamOsListHead_t path_list_node;
    VifLinkPathNodeType_e node_type;
    VifSubdev_t *sd_node;
};

typedef struct DRV_VIF_LinkPathNode_s VifLinkPathNode_t;

struct DRV_VIF_Link_s
{
    struct CamOsListHead_t link_list_node;
    struct CamOsListHead_t path_list_head;
    VifLinkPathType_e link_type;
};

typedef struct DRV_VIF_Link_s VifLink_t;

struct DRV_VIF_LinkHandle_s
{
    struct CamOsListHead_t link_list_head;
    u32 link_num;
    VifOutput_t *output_list;
};

typedef struct DRV_VIF_LinkHandle_s VifLinkHandle_t;

s32 DRV_VIF_LinkInit(void);

void DRV_VIF_LinkDeInit(void);

VifLink_t *DRV_VIF_LinkCreate(VifSubdev_t *src_sd, VifSubdev_t *dest_sd);

s32 DRV_VIF_LinkDestroy(VifLink_t *link);

void DRV_VIF_LinkResetByAff(u32 afifoId);

s32 DRV_VIF_LinkResetByChn(u32 ch_id);

VifLink_t *DRV_VIF_FindLinkBySubdev(VifSubdev_t *sd);

VifLink_t *DRV_VIF_FindLinkByDestSubdev(VifSubdev_t *dest_sd);

VifSubdev_t *DRV_VIF_FindSrcSubdevByDestSubdev(VifSubdev_t *dest_sd);

VifSubdev_t *DRV_VIF_FindSubdevInLink(VifLink_t *link, VifDeviceType_e dev_type);

VifSubdev_t *DRV_VIF_LinkGetSubdevByOutputId(u32 output_id);

u32 DRV_VIF_LinkGetOutputIdBySubdev(VifSubdev_t *sd);

VifOutputType_e DRV_VIF_LinkGetOutputType(u32 output_id);

#endif
