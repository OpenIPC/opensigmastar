#ifndef _IMPL_VIF_DRV_INC_DRV_VIF_LINK_H_
#define _IMPL_VIF_DRV_INC_DRV_VIF_LINK_H_

#include "../pub/drv_vif_datatype.h"
#include "cam_os_wrapper.h"
#include "drv_vif_subdev.h"

struct VifOutput_s
{
    u32 output_id;
    VifSubdev_t *sd;
};

typedef struct VifOutput_s VifOutput_t;

typedef enum
{
    E_VIF_LINK_PATH_NODE_TYPE_SOURCE = 0,
    E_VIF_LINK_PATH_NODE_TYPE_TUNNEL = 1,
    E_VIF_LINK_PATH_NODE_TYPE_DEST = 2,
    E_VIF_LINK_PATH_NODE_TYPE_MAX = 3,
} LinkPathNodeType_e;

typedef enum
{
    E_VIF_LINK_PATH_TYPE_FRAME_WDMA = 0,
    E_VIF_LINK_PATH_TYPE_REAL_ISP = 1,
    E_VIF_LINK_PATH_TYPE_REAL_SCL = 2,
    E_VIF_LINK_PATH_TYPE_MAX = 3,
} LinkPathType_e;

struct VifLinkPathNode_s
{
    struct CamOsListHead_t path_list_node;
    LinkPathNodeType_e node_type;
    VifSubdev_t *sd_node;
};

typedef struct VifLinkPathNode_s VifLinkPathNode_t;

struct VifLink_s
{
    struct CamOsListHead_t link_list_node;
    struct CamOsListHead_t path_list_head;
    LinkPathType_e link_type;
};

typedef struct VifLink_s VifLink_t;

struct VifLinkHandle_s
{
    struct CamOsListHead_t link_list_head;
    u32 link_num;
    VifOutput_t *output_list;
};

typedef struct VifLinkHandle_s VifLinkHandle_t;

s32 DRV_VIF_LinkInit(void);

void DRV_VIF_LinkDeInit(void);

VifLink_t *DRV_VIF_LinkCreate(VifSubdev_t *src_sd, VifSubdev_t *dest_sd);

s32 DRV_VIF_LinkDestroy(VifLink_t *link);

void DRV_VIF_LinkResetByAff(u32 afifo_id);

VifLink_t *DRV_VIF_FindLinkBySubdev(VifSubdev_t *sd);

VifLink_t *DRV_VIF_FindLinkByDestSubdev(VifSubdev_t *dest_sd);

VifSubdev_t *DRV_VIF_FindSrcSubdevByDestSubdev(VifSubdev_t *dest_sd);

VifSubdev_t *DRV_VIF_FindSubdevInLink(VifLink_t *link, VifDeviceType_e dev_type);

VifLink_t *DRV_VIF_FindLinkBySrcSubdev(VifSubdev_t *src_sd);

u32 DRV_VIF_LinkGetOutputIdBySubdev(VifSubdev_t *sd);

VifSubdev_t *DRV_VIF_LinkGetSubdevByOutputId(u32 output_id);

DRV_VIF_OutputType_e DRV_VIF_LinkGetOutputType(u32 output_id);

#endif
