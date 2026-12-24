#ifndef __VG_INTERNAL_H__
#define __VG_INTERNAL_H__

#include "mi_vg.h"
#include "vg_log.h"
#include "vg_mve.h"

#define VG_LINES   MAX_NUMBER
#define VG_BOXES   MI_VG_BOX_MAX
#define VG_OBJECTS 20
#define VG_VERSION 0x134b1e3
#define VG_BUILD   0x134b6b5
#define VG_MAGIC   0x01010101

#define VG_MAGIC_LINE    0x55555555
#define VG_MAGIC_REGION  0x5a5a5a5a
#define VG_MAGIC_POLYGON 0x5f5f5f5f

enum vg_error
{
    VG_ERR_FUNCTION_STATE = 1,
    VG_ERR_SOURCE         = 2,
    VG_ERR_OBJECT_THD     = 3,
    VG_ERR_LINE_NUMBER    = 4,
    VG_ERR_ENVIRONMENT    = 5,
    VG_ERR_REGION_DIR     = 6,
    VG_ERR_REGION         = 7,
    VG_ERR_LINE           = 8,
    VG_ERR_DIRECTION      = 9,
    VG_ERR_IC             = 10,
    VG_ERR_BUFFER         = 11,
    VG_ERR_BACKGROUND     = 12,
    VG_ERR_POLYGON        = 13,
    VG_ERR_CROSS_COUNT    = 13,
    VG_ERR_CROSS_LINE     = 14,
    VG_ERR_FEATURE        = 15,
};

struct vg_window
{
    int x0;
    int y0;
    int x1;
    int y1;
};

struct vg_line
{
    MI_VG_Point_t first;
    MI_VG_Point_t second;
    MI_VG_Point_t first_dir;
    MI_VG_Point_t second_dir;
};

struct vg_feature
{
    int cx;
    int cy;
    int up;
    int down;
    int left;
    int right;
    int area;
    int reserved[2];
};

struct vg_cross_params
{
    int           function_state;
    int           distance;
    int           margin;
    MI_VG_Point_t first[VG_LINES];
    MI_VG_Point_t second[VG_LINES];
    MI_VG_Point_t first_dir[VG_LINES];
    MI_VG_Point_t second_dir[VG_LINES];
    int           spec_dir;
};

_Static_assert(sizeof(struct vg_feature) == 36, "vg_feature");
_Static_assert(sizeof(struct vg_cross_params) == 336, "vg_cross_params");

struct vg_cross_line
{
    MI_VG_Point_t first;
    MI_VG_Point_t second;
    int           direction;
    int           side;
};

struct vg_tracks
{
    int count;
    int x[VG_OBJECTS];
    int y[VG_OBJECTS];
};

#define VG_EVENTS 10

struct vg_events
{
    int      count;
    int      alarm;
    int      counter;
    uint16_t x[VG_EVENTS];
    uint16_t y[VG_EVENTS];
    uint16_t age[VG_EVENTS];
};

struct vg_cross
{
    int                  function_state;
    int                  count;
    int                  distance;
    int                  margin;
    int                  spec_dir;
    int                  crossed;
    int                  box_count;
    struct vg_cross_line line[VG_LINES];
    struct vg_tracks     track[VG_LINES];
    struct vg_events     event[VG_LINES];
    struct vg_feature    box[VG_BOXES];
};

#define VG_TRAIN_MODES 15

struct vg_train_pixel
{
    uint8_t done;
    uint8_t weight[VG_TRAIN_MODES];
    uint8_t value[VG_TRAIN_MODES];
};

_Static_assert(sizeof(struct vg_train_pixel) == 31, "vg_train_pixel");

struct vg_background_window
{
    struct vg_window       window;
    int                    width;
    int                    height;
    int                    size;
    int                    frames;
    int                    threshold;
    int                    trained;
    int                    done;
    int                    changed;
    struct vg_train_pixel *train;
    uint8_t *              update;
    MI_IVE_Image_t         variance;
    MI_IVE_Image_t         background;
    MI_IVE_Image_t         integral;
    MI_IVE_Image_t         foreground;
};

struct vg_background
{
    struct mve_handle *         mve;
    int                         width;
    int                         height;
    int                         count;
    uint8_t                     fixed_thd;
    uint8_t                     thd;
    int                         done_count;
    int                         trained;
    uint16_t                    state;
    struct vg_background_window window[VG_LINES];
};

struct vg_gate
{
    struct vg_line   line;
    struct vg_window window;
    int              width;
    int              height;
    int              size;
    int              inner_size;
    uint32_t         min_pixels;
    MI_IVE_Image_t   label;
    MI_IVE_Image_t   parent;
    MI_IVE_Image_t   hist;
};

struct vg_object
{
    int                   magic;
    int                   function_state;
    int                   error;
    int                   width;
    int                   height;
    int                   line_number;
    int                   indoor;
    int                   box_margin;
    int                   distance;
    int                   spec_dir;
    float                 min_percent;
    struct mve_handle *   mve;
    struct vg_cross *     cross;
    struct vg_background *background;
    struct vg_gate        gate[VG_LINES];
};

int  IvaVG_RegionInfoCheck(MI_VgSet_t *user);
int  IvaVG_Polygon_RegionInfoCheck(MI_VgSet_t *user);
int  IvaVG_SetParams(struct vg_object *vg, int width, int height, MI_VgSet_t *user);
int  IvaVG_Init(struct vg_object *vg);
int  IvaVG_Run(struct vg_object *vg, uint8_t *image);
int  IvaVG_GetResult(struct vg_object *vg, MI_VgResult_t *result);
void IvaVG_Release(struct vg_object *vg);
int  IvaVG_Reset(struct vg_object *vg);
void IvaVG_SetForegroundThd(struct vg_object *vg, const MI_VgDetectThd *thd);
int  IvaVG_GetDebugInfo(struct vg_object *vg, MI_VgDebug_t *debug);

int  vg_cross_setparams(struct vg_cross *cross, int width, int height, uint32_t count, struct vg_cross_params params);
int  vg_cross_detection(struct vg_cross *cross, int line, int count, const struct vg_feature *feature,
                        const uint8_t *foreground);
void vg_cross_bounding_box_info(struct vg_cross *cross, struct vg_feature feature);
void vg_cross_result(struct vg_cross *cross, int *alarm);

#pragma GCC visibility push(hidden)

int vg_check_ic(void);

int  vg_line_side(int index, MI_VG_Point_t first, MI_VG_Point_t second);
void vg_window_size(const struct vg_window *window, int *width, int *height);
void vg_flush_image(MI_IVE_Image_t *image, MI_U32 size);

enum vg_background_result
{
    VG_BACKGROUND_TRAINING = 1,
    VG_BACKGROUND_READY    = 2,
};

void vg_background_set_window(struct vg_background *bg, int index, const struct vg_window *window);
int  vg_background_init(struct vg_background *bg);
int  vg_background_reset(struct vg_background *bg);
void vg_background_release(struct vg_background *bg);
int  vg_background_run(struct vg_background *bg, const uint8_t *image);

int  vg_find_objects(struct vg_gate *gate);
int  vg_measure_objects(const struct vg_gate *gate, int labels, int margin, struct vg_feature *feature);
void vg_clear_objects(struct vg_gate *gate);

#pragma GCC visibility pop

#endif
