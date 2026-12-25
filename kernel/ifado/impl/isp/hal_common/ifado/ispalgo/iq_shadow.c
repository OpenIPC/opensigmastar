#include "../../ispalgo_types.h"
#include "cam_os_wrapper.h"
#include "../../iq_utility.h"
#include "../iq_apiset.h"
#include "../iq_struct.h"
#include "../../../../common/hal_common/mhal_common.h"
#include "../../../../sys/hal_common/mhal_cmdq.h"
#include "mi_sys_datatype.h"
#include "../../drv_ms_isp_general.h"
#include "../dbg_id.h"
#include "../../drv_ms_rwcfg.h"
#include "../ifado_reg_isp0.h"
#include "../ifado_reg_isp1.h"
#include "../ifado_reg_isp2.h"
#include "../ifado_reg_isp_af1.h"
#include "../ifado_reg_isp_af.h"
#include "../ifado_reg_isp_alsc.h"
#include "../ifado_reg_isp_ci.h"
#include "../ifado_reg_isp_ct_spk.h"
#include "../ifado_reg_isp_decomp.h"
#include "../ifado_reg_isp_dnr00.h"
#include "../ifado_reg_isp_dnr01.h"
#include "../ifado_reg_isp_dnr02.h"
#include "../ifado_reg_isp_dnr03.h"
#include "../ifado_reg_isp_dnr04.h"
#include "../ifado_reg_isp_dnr05.h"
#include "../ifado_reg_isp_dnr06.h"
#include "../ifado_reg_isp_dnr07.h"
#include "../ifado_reg_isp_dobc.h"
#include "../ifado_reg_isp_dpc.h"
#include "../ifado_reg_isp_ee.h"
#include "../ifado_reg_isp_fbcd.h"
#include "../ifado_reg_isp_gain1.h"
#include "../ifado_reg_isp_hdr1.h"
#include "../ifado_reg_isp_hdr.h"
#include "../ifado_reg_isp_tnr.h"
#include "../ifado_reg_isp_log.h"
#include "../ifado_reg_isp_lsc.h"
#include "../ifado_reg_isp_mlnr0.h"
#include "../ifado_reg_isp_mlnr1.h"
#include "../ifado_reg_isp_mload.h"
#include "../ifado_reg_isp_patgen.h"
#include "../ifado_reg_isp_pxl0.h"
#include "../ifado_reg_isp_pxl1.h"
#include "../ifado_reg_isp_rgbir.h"
#include "../ifado_reg_isp_rot.h"
#include "../ifado_reg_isp_shp0.h"
#include "../ifado_reg_isp_sta.h"
#include "../ifado_reg_isp_tnr_log.h"
#include "../ifado_reg_isp_wdr0.h"
#include "../ifado_reg_isp_wdr1.h"
#include "../ifado_reg_isp_wdr2.h"
#include "../ifado_reg_isp_wdr3.h"
#include "../ifado_reg_isp_wdr4.h"
#include "../ifado_reg_isp_wdr5.h"
#include "../ifado_reg_isp_wdr6.h"
#include "../ifado_reg_isp_xnr.h"
#include "../ifado_reg_isp_xvr2.h"
#include "../ifado_reg_isp_xvr.h"
#include "../ifado_reg_isp_yee0.h"
#include "../ifado_reg_isp_yee10.h"
#include "../ifado_reg_isp_yee11.h"
#include "../ifado_reg_isp_yee12.h"
#include "../ifado_reg_isp_yee1.h"
#include "../ifado_reg_isp_yee2.h"
#include "../ifado_reg_isp_yuv0.h"
#include "../hal_isp.h"
#include "../hal_isp_shadow.h"
#include "../hal_mload.h"
#include "../../drv_isp_shadow.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_ae_datatype.h"
#include "../../isp_3a_if.h"
#include "../iq_regset.h"
#include "../iq_reg_map.h"
#include "../iq_shadow.h"

#ifndef MIN
#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#endif
#ifndef MINMAX
#define MINMAX(v, a, b) (((v) < (a)) ? (a) : (((v) > (b)) ? (b) : (v)))
#endif

static const MS_U32 u4DefaultH[129] = {
    0xfd369736, 0xfd369736, 0xfd379735, 0xfd379735, 0xfd389734, 0xfd389734, 0xfd399733, 0xfd399733,
    0xfd3a9732, 0xfd3a9732, 0xfd3b9731, 0xfd3b9731, 0xfd3c9730, 0xfc3d9730, 0xfc3e972f, 0xfc3e972f,
    0xfc3f972e, 0xfc3f972e, 0xfd3f972d, 0xfd3f972d, 0xfd3f972d, 0xfd40972c, 0xfd40972c, 0xfd42962b,
    0xfd42962b, 0xfd43962a, 0xfd43962a, 0xfd449629, 0xfd449629, 0xfd459628, 0xfd459628, 0xfd459628,
    0xfd469627, 0xfd479527, 0xfd489526, 0xfd489526, 0xfd499525, 0xfd499525, 0xfd499525, 0xfd4a9524,
    0xfd4b9424, 0xfd4c9423, 0xfd4c9423, 0xfd4d9422, 0xfd4d9422, 0xfd4d9422, 0xfd4f9321, 0xfd4f9321,
    0xfd509320, 0xfd509320, 0xfd509320, 0xfd51931f, 0xfd52921f, 0xfe52921e, 0xfe52921e, 0xfe52921e,
    0xfe53921d, 0xfe54911d, 0xfe55911c, 0xfe55911c, 0xfe55911c, 0xfe57901b, 0xfe57901b, 0xfe57901b,
    0xfe58901a, 0xfe598f1a, 0xfe5a8f19, 0xfe5a8f19, 0xfe5a8f19, 0xff5b8e18, 0xff5b8e18, 0xff5b8e18,
    0xff5c8e17, 0xff5d8d17, 0xff5d8d17, 0xff5e8d16, 0xff5f8c16, 0xff5f8c16, 0x005f8c15, 0x00608b15,
    0x00608b15, 0x00618b14, 0x00618b14, 0x00628a14, 0x00638a13, 0x00638a13, 0x00648913, 0x01648912,
    0x01648912, 0x01658812, 0x01668811, 0x01668811, 0x01678711, 0x01688710, 0x01688710, 0x02688610,
    0x02688610, 0x026a850f, 0x026a850f, 0x026a850f, 0x026c840e, 0x026c840e, 0x026c840e, 0x026d830e,
    0x036d830d, 0x036e820d, 0x036e820d, 0x036d820c, 0x046f810c, 0x046f810c, 0x0470800c, 0x0471800b,
    0x0471800b, 0x04727f0b, 0x04727f0b, 0x06727e0a, 0x05737e0a, 0x05747d0a, 0x05747d0a, 0x06747d09,
    0x06757c09, 0x06757c09, 0x06767b09, 0x07767b08, 0x07777a08, 0x07777a08, 0x07777a08, 0x07787908,
    0x07787908,
};

static const MS_U32 u4DefaultV[129] = {
    0xfd369736, 0xfd369736, 0xfd379735, 0xfd379735, 0xfd389734, 0xfd389734, 0xfd399733, 0xfd399733,
    0xfd3a9732, 0xfd3a9732, 0xfd3b9731, 0xfd3b9731, 0xfd3c9730, 0xfc3d9730, 0xfc3e972f, 0xfc3e972f,
    0xfc3f972e, 0xfc3f972e, 0xfd3f972d, 0xfd3f972d, 0xfd3f972d, 0xfd40972c, 0xfd40972c, 0xfd42962b,
    0xfd42962b, 0xfd43962a, 0xfd43962a, 0xfd449629, 0xfd449629, 0xfd459628, 0xfd459628, 0xfd459628,
    0xfd469627, 0xfd479527, 0xfd489526, 0xfd489526, 0xfd499525, 0xfd499525, 0xfd499525, 0xfd4a9524,
    0xfd4b9424, 0xfd4c9423, 0xfd4c9423, 0xfd4d9422, 0xfd4d9422, 0xfd4d9422, 0xfd4f9321, 0xfd4f9321,
    0xfd509320, 0xfd509320, 0xfd509320, 0xfd51931f, 0xfd52921f, 0xfe52921e, 0xfe52921e, 0xfe52921e,
    0xfe53921d, 0xfe54911d, 0xfe55911c, 0xfe55911c, 0xfe55911c, 0xfe57901b, 0xfe57901b, 0xfe57901b,
    0xfe58901a, 0xfe598f1a, 0xfe5a8f19, 0xfe5a8f19, 0xfe5a8f19, 0xff5b8e18, 0xff5b8e18, 0xff5b8e18,
    0xff5c8e17, 0xff5d8d17, 0xff5d8d17, 0xff5e8d16, 0xff5f8c16, 0xff5f8c16, 0x005f8c15, 0x00608b15,
    0x00608b15, 0x00618b14, 0x00618b14, 0x00628a14, 0x00638a13, 0x00638a13, 0x00648913, 0x01648912,
    0x01648912, 0x01658812, 0x01668811, 0x01668811, 0x01678711, 0x01688710, 0x01688710, 0x02688610,
    0x02688610, 0x026a850f, 0x026a850f, 0x026a850f, 0x026c840e, 0x026c840e, 0x026c840e, 0x026d830e,
    0x036d830d, 0x036e820d, 0x036e820d, 0x036f820c, 0x046f810c, 0x046f810c, 0x0470800c, 0x0471800b,
    0x0471800b, 0x04727f0b, 0x04727f0b, 0x06727e0a, 0x05737e0a, 0x05747d0a, 0x05747d0a, 0x06747d09,
    0x06757c09, 0x06757c09, 0x06767b09, 0x07767b08, 0x07777a08, 0x07777a08, 0x07777a08, 0x07787908,
    0x07787908,
};

Reginfo Regmap[1110] =
{
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x28, 0x03, 0x10},
    {0x28, 0x03, 0x300},
    {0x28, 0x30, 0x1},
    {0x28, 0x30, 0x1f00},
    {0x16, 0x05, 0x1},
    {0x16, 0x05, 0x2},
    {0x16, 0x05, 0x4},
    {0x16, 0x05, 0x8},
    {0x16, 0x05, 0x10},
    {0x16, 0x05, 0x100},
    {0x16, 0x05, 0x200},
    {0x16, 0x05, 0x400},
    {0x16, 0x05, 0x800},
    {0x16, 0x05, 0x1000},
    {0x21, 0x29, 0x1f},
    {0x21, 0x2a, 0x1f},
    {0x21, 0x2b, 0x1ff},
    {0x21, 0x60, 0xfff},
    {0x21, 0x61, 0x3},
    {0x21, 0x62, 0xfff},
    {0x21, 0x63, 0x3},
    {0x22, 0x00, 0x4},
    {0x22, 0x00, 0x18},
    {0x22, 0x10, 0x1ff},
    {0x22, 0x14, 0x1ff},
    {0x22, 0x18, 0x1ff},
    {0x22, 0x1c, 0x1ff},
    {0x38, 0x03, 0x1},
    {0x38, 0x03, 0x10},
    {0x38, 0x03, 0x100},
    {0x38, 0x04, 0x1},
    {0x38, 0x04, 0x10},
    {0x38, 0x04, 0x100},
    {0x38, 0x05, 0x1},
    {0x38, 0x05, 0x10},
    {0x38, 0x06, 0x1},
    {0x38, 0x06, 0x10},
    {0x38, 0x06, 0x100},
    {0x39, 0x11, 0x1},
    {0x39, 0x11, 0x10},
    {0x39, 0x11, 0x100},
    {0x39, 0x12, 0x10},
    {0x39, 0x12, 0x100},
    {0x39, 0x13, 0x1},
    {0x39, 0x13, 0x10},
    {0x39, 0x14, 0x1},
    {0x39, 0x14, 0x10},
    {0x39, 0x14, 0x100},
    {0x33, 0x01, 0x3f},
    {0x33, 0x01, 0x3f00},
    {0x33, 0x02, 0x3f},
    {0x33, 0x02, 0x3f00},
    {0x33, 0x03, 0x3f},
    {0x33, 0x03, 0x3f00},
    {0x33, 0x04, 0x3f},
    {0x33, 0x04, 0x3f00},
    {0x33, 0x05, 0x3f},
    {0x33, 0x05, 0x3f00},
    {0x33, 0x06, 0x3f},
    {0x33, 0x06, 0x3f00},
    {0x33, 0x10, 0xff},
    {0x33, 0x14, 0xff},
    {0x33, 0x18, 0xff},
    {0x33, 0x1c, 0xff},
    {0x33, 0x20, 0xff},
    {0x33, 0x24, 0xff},
    {0x33, 0x28, 0xff},
    {0x33, 0x30, 0xff},
    {0x33, 0x38, 0xff},
    {0x33, 0x3c, 0xff},
    {0x33, 0x40, 0xff},
    {0x33, 0x48, 0xff},
    {0x33, 0x4b, 0x7},
    {0x33, 0x4b, 0x70},
    {0x33, 0x4b, 0x700},
    {0x33, 0x4b, 0x7000},
    {0x33, 0x4c, 0x7},
    {0x33, 0x4c, 0x70},
    {0x33, 0x4c, 0x700},
    {0x33, 0x4c, 0x7000},
    {0x33, 0x4d, 0x7},
    {0x33, 0x4d, 0x70},
    {0x33, 0x4d, 0x700},
    {0x33, 0x4d, 0x7000},
    {0x33, 0x4e, 0x7f},
    {0x33, 0x4e, 0x7f00},
    {0x33, 0x4f, 0x7f},
    {0x33, 0x4f, 0x7f00},
    {0x33, 0x50, 0x7f},
    {0x33, 0x50, 0x7f00},
    {0x33, 0x51, 0x7f},
    {0x33, 0x51, 0x7f00},
    {0x33, 0x52, 0x7f},
    {0x33, 0x52, 0x7f00},
    {0x33, 0x53, 0x7f},
    {0x33, 0x53, 0x7f00},
    {0x44, 0x02, 0x3f00},
    {0x44, 0x04, 0x3f00},
    {0x44, 0x18, 0xff},
    {0x44, 0x24, 0xff},
    {0x44, 0x4c, 0x700},
    {0x44, 0x4c, 0x7000},
    {0x44, 0x51, 0x7f},
    {0x44, 0x51, 0x7f00},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x11, 0x00, 0x1},
    {0x11, 0x01, 0xffff},
    {0x11, 0x02, 0x1f},
    {0x11, 0x03, 0xffff},
    {0x11, 0x04, 0xffff},
    {0x11, 0x05, 0x1f},
    {0x11, 0x06, 0xffff},
    {0x11, 0x07, 0xffff},
    {0x11, 0x08, 0x1f},
    {0x11, 0x09, 0xffff},
    {0x11, 0x0a, 0xffff},
    {0x11, 0x0b, 0x1f},
    {0x11, 0x0c, 0xffff},
    {0x11, 0x0d, 0xffff},
    {0x11, 0x0e, 0x1f},
    {0x11, 0x0f, 0xffff},
    {0x11, 0x10, 0xffff},
    {0x11, 0x11, 0x1f},
    {0x11, 0x12, 0xffff},
    {0x11, 0x13, 0xffff},
    {0x11, 0x14, 0x1f},
    {0x11, 0x15, 0xffff},
    {0x11, 0x16, 0xffff},
    {0x11, 0x17, 0x1f},
    {0x11, 0x18, 0xffff},
    {0x11, 0x19, 0xffff},
    {0x11, 0x1a, 0x1f},
    {0x11, 0x1b, 0xffff},
    {0x11, 0x1c, 0xffff},
    {0x11, 0x1d, 0x1f},
    {0x11, 0x1e, 0xffff},
    {0x11, 0x1f, 0xffff},
    {0x11, 0x20, 0x1f},
    {0x11, 0x21, 0xffff},
    {0x11, 0x22, 0xffff},
    {0x11, 0x23, 0x1f},
    {0x11, 0x24, 0xffff},
    {0x11, 0x25, 0xffff},
    {0x11, 0x26, 0x1f},
    {0x11, 0x27, 0xffff},
    {0x11, 0x28, 0xffff},
    {0x11, 0x29, 0x1f},
    {0x11, 0x2a, 0xffff},
    {0x11, 0x2b, 0xffff},
    {0x11, 0x2c, 0x1f},
    {0x11, 0x2d, 0xffff},
    {0x11, 0x2e, 0xffff},
    {0x11, 0x2f, 0xffff},
    {0x11, 0x30, 0xffff},
    {0x11, 0x31, 0xffff},
    {0x11, 0x32, 0xffff},
    {0x11, 0x33, 0xffff},
    {0x11, 0x34, 0xffff},
    {0x11, 0x35, 0xffff},
    {0x11, 0x36, 0xffff},
    {0x11, 0x37, 0xffff},
    {0x11, 0x38, 0xffff},
    {0x11, 0x39, 0xffff},
    {0x11, 0x3a, 0xffff},
    {0x11, 0x3b, 0xffff},
    {0x11, 0x3c, 0x3},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x28, 0x03, 0x1},
    {0x28, 0x03, 0x8},
    {0x28, 0x03, 0x20},
    {0x28, 0x03, 0x40},
    {0x28, 0x03, 0x80},
    {0x28, 0x03, 0x8000},
    {0x28, 0x20, 0x7f},
    {0x28, 0x21, 0x3},
    {0x28, 0x21, 0xc},
    {0x28, 0x21, 0x30},
    {0x28, 0x21, 0xc0},
    {0x28, 0x21, 0x700},
    {0x28, 0x26, 0x1f},
    {0x28, 0x27, 0x3e0},
    {0x28, 0x31, 0xfff},
    {0x28, 0x30, 0xf0},
    {0x28, 0x41, 0x7},
    {0x28, 0x45, 0xff},
    {0x28, 0x4e, 0x1},
    {0x28, 0x4e, 0x1fe},
    {0x28, 0x4e, 0xe00},
    {0x28, 0x4e, 0xf000},
    {0x28, 0x50, 0x3fff},
    {0x28, 0x51, 0xf},
    {0x28, 0x51, 0xf0},
    {0x28, 0x60, 0x7fff},
    {0x28, 0x61, 0x7fff},
    {0x28, 0x62, 0x7fff},
    {0x28, 0x63, 0x7fff},
    {0x28, 0x64, 0xf},
    {0x28, 0x66, 0xf},
    {0x28, 0x68, 0x3},
    {0x29, 0x00, 0x3fff},
    {0x29, 0x0d, 0x3fff},
    {0x29, 0x1a, 0x3fff},
    {0x29, 0x27, 0x1fff},
    {0x29, 0x34, 0x1fff},
    {0x29, 0x41, 0x1fff},
    {0x29, 0x4d, 0x3f},
    {0x29, 0x55, 0x3f},
    {0x29, 0x5d, 0x3f},
    {0x29, 0x65, 0x3f},
    {0x2a, 0x00, 0x3fff},
    {0x2a, 0x0d, 0x3fff},
    {0x2a, 0x1a, 0x3fff},
    {0x2a, 0x27, 0x1fff},
    {0x2a, 0x34, 0x1fff},
    {0x2a, 0x41, 0x1fff},
    {0x2a, 0x60, 0xffff},
    {0x75, 0x30, 0x1},
    {0x75, 0x30, 0x2},
    {0x75, 0x31, 0x7f},
    {0x75, 0x31, 0x7f00},
    {0x75, 0x3c, 0x300},
    {0x75, 0x40, 0xff},
    {0xff, 0x64, 0x3fff},
    {0xff, 0x7c, 0x3fff},
    {0xff, 0x94, 0x3fff},
    {0xff, 0x00, 0x3fff},
    {0xff, 0x00, 0x3fff},
    {0xff, 0x00, 0x3fff},
    {0xff, 0x00, 0xff},
    {0xff, 0x00, 0xff},
    {0xff, 0x00, 0xff},
    {0xff, 0x00, 0xff},
    {0xff, 0x00, 0xff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x15, 0x00, 0x1},
    {0x15, 0x00, 0x2},
    {0x15, 0x00, 0x8},
    {0x15, 0x50, 0xffff},
    {0x15, 0x51, 0xffff},
    {0x15, 0x52, 0xffff},
    {0x15, 0x53, 0xffff},
    {0x15, 0x40, 0x3fff},
    {0x15, 0x41, 0x3fff},
    {0x15, 0x42, 0x3fff},
    {0x15, 0x43, 0x3fff},
    {0x15, 0x10, 0xffff},
    {0x15, 0x18, 0xffff},
    {0x15, 0x20, 0xffff},
    {0x15, 0x30, 0x1f},
    {0x15, 0x32, 0x3e0},
    {0x15, 0x34, 0x7c00},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x19, 0x00, 0x1},
    {0x19, 0x00, 0x2},
    {0x19, 0x01, 0x1fff},
    {0x19, 0x02, 0x1fff},
    {0x19, 0x03, 0x1f},
    {0x19, 0x04, 0xff},
    {0x19, 0x05, 0x7ff},
    {0x19, 0x06, 0x7ff},
    {0x19, 0x10, 0xfff},
    {0x19, 0x30, 0xfff},
    {0x19, 0x50, 0xfff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x1d, 0x40, 0x1},
    {0x1d, 0x40, 0x2},
    {0x1d, 0x40, 0x4},
    {0x1d, 0x41, 0xfff},
    {0x1d, 0x42, 0xfff},
    {0x1d, 0x43, 0xff},
    {0x1d, 0x43, 0xff00},
    {0x1d, 0x44, 0xff},
    {0x1d, 0x4a, 0xfff},
    {0x1d, 0x4b, 0xfff},
    {0x1d, 0x50, 0xff},
    {0x1d, 0x60, 0xff},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x20, 0x00, 0x1},
    {0x20, 0x01, 0xffff},
    {0x20, 0x10, 0xfff},
    {0x20, 0x20, 0x7ff},
    {0x20, 0x30, 0xfffff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x16, 0x00, 0x1},
    {0x16, 0x00, 0x20},
    {0x16, 0x00, 0x40},
    {0x16, 0x00, 0x100},
    {0x16, 0x00, 0x200},
    {0x16, 0x10, 0xfff},
    {0x16, 0x11, 0xfff},
    {0x16, 0x12, 0xfff},
    {0x16, 0x13, 0xfff},
    {0x16, 0x14, 0xfff},
    {0x16, 0x15, 0xfff},
    {0x16, 0x16, 0xfff},
    {0x16, 0x17, 0xfff},
    {0x16, 0x18, 0xfff},
    {0x16, 0x19, 0xfff},
    {0x16, 0x1a, 0xfff},
    {0x16, 0x1f, 0x7ff},
    {0x16, 0x24, 0xffff},
    {0x16, 0x2a, 0xfff},
    {0x16, 0x2f, 0x7ff},
    {0x16, 0x34, 0xffff},
    {0x16, 0x3a, 0xf},
    {0x16, 0x3c, 0xfff},
    {0x16, 0x50, 0x1},
    {0x16, 0x50, 0x2},
    {0x16, 0x50, 0x4},
    {0x16, 0x50, 0x8},
    {0x16, 0x50, 0x10},
    {0x16, 0x51, 0xf},
    {0x16, 0x53, 0xfff},
    {0x16, 0x59, 0xfff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x17, 0x00, 0x1},
    {0x17, 0x00, 0x2},
    {0x17, 0x00, 0x4},
    {0x17, 0x00, 0x8},
    {0x17, 0x04, 0xff},
    {0x17, 0x05, 0xff},
    {0x17, 0x06, 0xfff},
    {0x17, 0x07, 0xf},
    {0x17, 0x08, 0xff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0x22, 0x00, 0x1},
    {0x21, 0x26, 0x700},
    {0xff, 0x00, 0x0},
    {0x21, 0x00, 0xff},
    {0x21, 0x01, 0xff},
    {0x21, 0x02, 0xfff},
    {0x21, 0x03, 0xfff},
    {0x21, 0x08, 0xf},
    {0x21, 0x08, 0xf0},
    {0x21, 0x08, 0xf00},
    {0x21, 0x10, 0xff},
    {0x21, 0x18, 0xff},
    {0x22, 0x00, 0x2},
    {0x22, 0x00, 0x40},
    {0x22, 0x00, 0x200},
    {0x22, 0x00, 0x400},
    {0x22, 0x00, 0x800},
    {0x22, 0x00, 0x1000},
    {0x22, 0x01, 0xff},
    {0x22, 0x01, 0x3000},
    {0x22, 0x02, 0x2},
    {0x22, 0x02, 0xff00},
    {0x22, 0x03, 0x7e},
    {0x22, 0x03, 0x3f00},
    {0x22, 0x04, 0x1ff},
    {0x22, 0x05, 0xff},
    {0x22, 0x06, 0xfff},
    {0x22, 0x07, 0xfff},
    {0x22, 0x08, 0x1f},
    {0x22, 0x08, 0x1f00},
    {0x22, 0x09, 0x1fff},
    {0x22, 0x0a, 0x1fff},
    {0x22, 0x0d, 0xffff},
    {0x22, 0x0e, 0x1},
    {0x22, 0x0e, 0x2},
    {0x22, 0x0e, 0x4},
    {0x22, 0x0e, 0x8},
    {0x22, 0x0e, 0x10},
    {0x22, 0x0f, 0xff},
    {0x22, 0x23, 0x7f},
    {0x22, 0x23, 0x100},
    {0x22, 0x30, 0xff},
    {0x22, 0x32, 0xff},
    {0x22, 0x34, 0xff},
    {0x22, 0x35, 0xfff},
    {0x22, 0x36, 0xfff},
    {0x22, 0x37, 0xff},
    {0x22, 0x50, 0x7},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x17, 0x20, 0x1},
    {0x17, 0x20, 0x2},
    {0x17, 0x20, 0x30},
    {0x17, 0x21, 0x1f},
    {0x17, 0x24, 0xf},
    {0x17, 0x27, 0xfff},
    {0x17, 0x34, 0x1fff},
    {0x17, 0x40, 0xf},
    {0x17, 0x41, 0xff},
    {0x17, 0x49, 0xff},
    {0x17, 0x61, 0x1f},
    {0x17, 0x61, 0xf00},
    {0x17, 0x62, 0x7f},
    {0x17, 0x64, 0x3ff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x25, 0x00, 0x1},
    {0x25, 0x00, 0x10},
    {0x25, 0x00, 0x40},
    {0x25, 0x00, 0x100},
    {0x25, 0x00, 0x400},
    {0x25, 0x00, 0x3000},
    {0x25, 0x00, 0x8000},
    {0x25, 0x01, 0xffff},
    {0x25, 0x02, 0x3f},
    {0x25, 0x03, 0x1f},
    {0x25, 0x04, 0x3f},
    {0x25, 0x05, 0xf},
    {0x25, 0x06, 0xf},
    {0x25, 0x08, 0x1ff},
    {0x25, 0x10, 0xf},
    {0x25, 0x12, 0xff},
    {0x25, 0x1b, 0x7},
    {0x25, 0x1c, 0xff},
    {0x25, 0x1d, 0x1},
    {0x25, 0x1d, 0x2},
    {0x25, 0x1d, 0x4},
    {0x25, 0x1d, 0x70},
    {0x25, 0x1e, 0xff},
    {0x25, 0x1f, 0x1f},
    {0x25, 0x20, 0x7},
    {0x25, 0x21, 0xff},
    {0x25, 0x22, 0x1f},
    {0x25, 0x23, 0xf},
    {0x25, 0x24, 0xff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x38, 0x00, 0x1},
    {0x38, 0x08, 0x1fff},
    {0x38, 0x11, 0x1fff},
    {0x38, 0x12, 0x1fff},
    {0x38, 0x13, 0x1fff},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x38, 0x20, 0x1},
    {0x38, 0x21, 0xff},
    {0x38, 0x2d, 0xff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x39, 0x00, 0x1},
    {0xff, 0x00, 0xfff},
    {0xff, 0x00, 0xfff},
    {0xff, 0x00, 0xfff},
    {0x39, 0x02, 0x1},
    {0x39, 0x03, 0x3ff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x39, 0x10, 0x1},
    {0x39, 0x15, 0x1fff},
    {0x39, 0x12, 0x1},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x33, 0x00, 0x1},
    {0x33, 0x00, 0x2},
    {0x33, 0x00, 0x4},
    {0x33, 0x00, 0x8},
    {0x33, 0x00, 0x300},
    {0x33, 0x54, 0x7f},
    {0x33, 0x54, 0x7f00},
    {0x33, 0x55, 0x7f},
    {0x33, 0x55, 0x7f00},
    {0x33, 0x5a, 0x7f},
    {0x33, 0x5a, 0x7f00},
    {0x33, 0x60, 0x1ff},
    {0x33, 0x70, 0x1ff},
    {0x34, 0x00, 0xff},
    {0x34, 0x01, 0x1f00},
    {0x34, 0x02, 0x3},
    {0x34, 0x03, 0xff},
    {0x34, 0x04, 0x1f00},
    {0x34, 0x05, 0x3},
    {0x34, 0x06, 0x1ff},
    {0x34, 0x08, 0x1ff},
    {0x34, 0x0a, 0x1ff},
    {0x34, 0x0c, 0x1ff},
    {0x34, 0x0e, 0xf},
    {0x34, 0x0f, 0x1ff},
    {0x34, 0x18, 0xff},
    {0x34, 0x30, 0xff},
    {0x34, 0x40, 0xf},
    {0x34, 0x42, 0xff},
    {0x34, 0x46, 0xf},
    {0x34, 0x48, 0xff},
    {0x34, 0x60, 0xf},
    {0x34, 0x62, 0x3ff},
    {0x34, 0x69, 0x7ff},
    {0x34, 0x70, 0xf},
    {0x34, 0x72, 0x3ff},
    {0x34, 0x79, 0x7ff},
    {0x35, 0x00, 0xff},
    {0x35, 0x05, 0xff},
    {0x35, 0x0a, 0x3ff},
    {0x35, 0x10, 0xff},
    {0x35, 0x18, 0xff},
    {0x35, 0x38, 0x7ff},
    {0x35, 0x41, 0x7ff},
    {0x35, 0x4a, 0xf},
    {0x35, 0x4c, 0xf},
    {0x35, 0x4e, 0xff},
    {0x35, 0x52, 0xff},
    {0x35, 0x56, 0xff},
    {0x35, 0x5e, 0xf},
    {0x35, 0x5e, 0xf0},
    {0x35, 0x60, 0xff},
    {0x35, 0x68, 0xff},
    {0x35, 0x70, 0xff},
    {0x3c, 0x00, 0x2},
    {0x3c, 0x00, 0x4},
    {0x3c, 0x00, 0x8},
    {0x3c, 0x00, 0x10},
    {0x3c, 0x10, 0xff},
    {0x3c, 0x14, 0xf},
    {0x3c, 0x17, 0xff},
    {0x3c, 0x23, 0xff},
    {0x3c, 0x24, 0x1fff},
    {0x3c, 0x25, 0x3ff},
    {0x3c, 0x26, 0x3ff},
    {0x3c, 0x27, 0xff},
    {0x3c, 0x28, 0xf},
    {0x3c, 0x2a, 0xff},
    {0x3c, 0x30, 0xfff},
    {0x3c, 0x39, 0xfff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x3d, 0x00, 0x1},
    {0x3d, 0x04, 0x3ff},
    {0x3d, 0x05, 0x3ff},
    {0x3d, 0x06, 0x3ff},
    {0x3d, 0x07, 0x3ff},
    {0x3d, 0x08, 0x3ff},
    {0x3d, 0x09, 0x3ff},
    {0x3d, 0x0a, 0x3ff},
    {0x3d, 0x0b, 0x3ff},
    {0x3d, 0x0c, 0x3ff},
    {0x3d, 0x0d, 0x3ff},
    {0x3d, 0x10, 0x3},
    {0x3d, 0x12, 0x3ff},
    {0x3d, 0x13, 0xf},
    {0x3d, 0x16, 0x7f},
    {0x3d, 0x17, 0x7f},
    {0x3d, 0x18, 0x7f},
    {0x3d, 0x1b, 0xff},
    {0x3d, 0x1c, 0x1ff},
    {0x3d, 0x1d, 0x1},
    {0x3d, 0x20, 0xff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x3a, 0x00, 0x1},
    {0x3a, 0x01, 0x1},
    {0x3a, 0x01, 0x30},
    {0x3a, 0x02, 0xff},
    {0x3a, 0x03, 0xff},
    {0x3a, 0x03, 0x3f00},
    {0x3a, 0x04, 0xff},
    {0x3a, 0x05, 0xff},
    {0x3a, 0x05, 0x3f00},
    {0x3a, 0x06, 0x7ff},
    {0x3a, 0x07, 0xff},
    {0x3a, 0x08, 0xffff},
    {0x3a, 0x10, 0xffff},
    {0x3a, 0x18, 0xffff},
    {0x3a, 0x20, 0xffff},
    {0x3a, 0x28, 0xffff},
    {0x3a, 0x30, 0xff},
    {0x3a, 0x38, 0xff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x22, 0x01, 0x4000},
    {0x22, 0x03, 0x1},
    {0x21, 0x26, 0x7},
    {0x22, 0x0e, 0x20},
    {0x22, 0x0e, 0x40},
    {0x22, 0x0e, 0x80},
    {0x22, 0x0e, 0x1f00},
    {0x22, 0x40, 0x1},
    {0x22, 0x40, 0x2},
    {0x22, 0x40, 0xf0},
    {0x22, 0x41, 0x3},
    {0x22, 0x42, 0xff},
    {0x22, 0x43, 0x3f},
    {0x22, 0x44, 0xff},
    {0x22, 0x45, 0x3f},
    {0x22, 0x46, 0x1},
    {0x22, 0x47, 0xf},
    {0x22, 0x48, 0xf},
    {0x22, 0x49, 0xf},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0xff, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x30, 0x00, 0x1},
    {0x30, 0x00, 0x2},
    {0x30, 0x00, 0x4},
    {0x30, 0x00, 0x8},
    {0x30, 0x00, 0x30},
    {0x30, 0x00, 0x80},
    {0x30, 0x00, 0x100},
    {0x30, 0x00, 0x200},
    {0x30, 0x00, 0x400},
    {0x30, 0x00, 0x800},
    {0x30, 0x00, 0x1000},
    {0x30, 0x00, 0x2000},
    {0x30, 0x00, 0x4000},
    {0x30, 0x00, 0x8000},
    {0x30, 0x01, 0xf},
    {0x30, 0x02, 0xff},
    {0x30, 0x0a, 0xff},
    {0x30, 0x0e, 0x7ff},
    {0x30, 0x0f, 0x7ff},
    {0x30, 0x10, 0x1fff},
    {0x30, 0x11, 0x1fff},
    {0x30, 0x12, 0x1ff},
    {0x30, 0x14, 0xf},
    {0x30, 0x14, 0xff00},
    {0x30, 0x18, 0xff},
    {0x30, 0x20, 0xff},
    {0x30, 0x28, 0xff},
    {0x30, 0x30, 0xff},
    {0x30, 0x32, 0xff},
    {0x30, 0x38, 0xff},
    {0x30, 0x40, 0xff},
    {0x30, 0x4c, 0xff},
    {0x30, 0x4d, 0x1fff},
    {0x30, 0x4e, 0x3ff},
    {0x30, 0x4f, 0x3ff},
    {0x30, 0x54, 0xf},
    {0x30, 0x54, 0xf0},
    {0x30, 0x55, 0x1f},
    {0x30, 0x56, 0xf},
    {0x30, 0x58, 0xff},
    {0x30, 0x60, 0xff},
    {0x30, 0x68, 0xff},
    {0x30, 0x69, 0xf},
    {0x30, 0x6c, 0xff},
    {0x30, 0x6f, 0x1},
    {0x30, 0x6f, 0x2},
    {0x30, 0x70, 0x1fff},
    {0x30, 0x78, 0xf},
    {0x31, 0x40, 0xff},
    {0x31, 0x48, 0xff},
    {0x31, 0x4c, 0xf},
    {0x31, 0x50, 0xff},
    {0x31, 0x58, 0xff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x44, 0x00, 0x1},
    {0x44, 0x00, 0x2},
    {0x44, 0x00, 0x8},
    {0x44, 0x00, 0x10},
    {0x44, 0x00, 0x300},
    {0x44, 0x54, 0x7f00},
    {0x44, 0x55, 0x7f00},
    {0x44, 0x70, 0x1ff},
    {0x45, 0x00, 0xff},
    {0x45, 0x01, 0x1f00},
    {0x45, 0x02, 0x3},
    {0x45, 0x0a, 0x1ff},
    {0x45, 0x0c, 0x1ff},
    {0x45, 0x18, 0xff},
    {0x45, 0x30, 0xff},
    {0x45, 0x36, 0xf},
    {0x45, 0x37, 0x1f00},
    {0x45, 0x38, 0xff},
    {0x46, 0x00, 0xff},
    {0x46, 0x05, 0xff},
    {0x46, 0x0a, 0x3ff},
    {0x46, 0x10, 0xff},
    {0x46, 0x18, 0xff},
    {0x46, 0x1e, 0xfff},
    {0x46, 0x1f, 0xfff},
    {0x46, 0x20, 0x7ff},
    {0x46, 0x21, 0x7ff},
    {0x46, 0x23, 0xf},
    {0x46, 0x25, 0xff},
    {0x46, 0x28, 0xf},
    {0x46, 0x2a, 0x3ff},
    {0x46, 0x31, 0x7ff},
    {0x46, 0x38, 0x7ff},
    {0x46, 0x41, 0x7ff},
    {0x46, 0x4a, 0xf},
    {0x46, 0x4c, 0xf},
    {0x46, 0x4e, 0xff},
    {0x46, 0x52, 0xff},
    {0x46, 0x56, 0xff},
    {0x46, 0x60, 0xff},
    {0x3c, 0x08, 0x2},
    {0x3c, 0x08, 0x4},
    {0x3c, 0x08, 0x8},
    {0x3c, 0x50, 0xff},
    {0x3c, 0x54, 0xf},
    {0x3c, 0x57, 0xff},
    {0x3c, 0x63, 0xff},
    {0x3c, 0x64, 0x1fff},
    {0x3c, 0x65, 0x3ff},
    {0x3c, 0x66, 0x3ff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x3c, 0x08, 0x10},
    {0x3c, 0x67, 0x1fff},
    {0x3c, 0x68, 0x1fff},
    {0x3c, 0x69, 0x7ff},
    {0x3c, 0x6a, 0x7ff},
    {0x3c, 0x6b, 0xffff},
    {0x3c, 0x6c, 0x3ff},
    {0x3c, 0x6d, 0x3ff},
    {0x3c, 0x6e, 0x3ff},
    {0x3c, 0x6f, 0x1f},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x3e, 0x20, 0x1},
    {0x3e, 0x20, 0xc},
    {0x3e, 0x20, 0x10},
    {0x3e, 0x21, 0xf},
    {0x3e, 0x22, 0xf0},
    {0x3e, 0x26, 0xff},
    {0x3e, 0x29, 0xff},
    {0x3e, 0x2c, 0xff},
    {0x3e, 0x2f, 0xff},
    {0x3e, 0x38, 0xff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x3e, 0x40, 0x1},
    {0x3e, 0x41, 0x40},
    {0xff, 0x00, 0x3ff},
    {0xff, 0x00, 0x3ff},
    {0xff, 0x00, 0x3ff},
    {0x3e, 0x4b, 0x1},
    {0x3e, 0x4c, 0x3ff},
    {0x3e, 0x4d, 0x3ff},
    {0x3e, 0x4e, 0x3ff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x3e, 0x60, 0x1},
    {0x3e, 0x60, 0x2},
    {0x3e, 0x61, 0xff},
    {0x3e, 0x62, 0x7f},
    {0x3e, 0x63, 0xffff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x3e, 0x68, 0x1},
    {0x3e, 0x68, 0x2},
    {0x3e, 0x68, 0xc},
    {0x3e, 0x69, 0x3ff},
    {0x3e, 0x72, 0x7ff},
    {0x3e, 0x73, 0x7ff},
    {0x3e, 0x74, 0x7ff},
    {0x3e, 0x76, 0x3ff},
    {0x3e, 0x77, 0x3ff},
    {0x3e, 0x78, 0x3ff},
    {0x3e, 0x79, 0x3ff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x39, 0x30, 0x1},
    {0x39, 0x31, 0x3ff},
    {0x39, 0x32, 0x3ff},
    {0x39, 0x33, 0x3ff},
    {0x39, 0x34, 0xfff},
    {0x39, 0x35, 0xfff},
    {0x39, 0x36, 0xfff},
    {0x39, 0x37, 0x3ff},
    {0x39, 0x38, 0x3ff},
    {0x39, 0x39, 0x3ff},
    {0x39, 0x3a, 0x3ff},
    {0x39, 0x3b, 0x3ff},
    {0x39, 0x3c, 0x3ff},
    {0x39, 0x3d, 0x3ff},
    {0x39, 0x3e, 0x3ff},
    {0x39, 0x3f, 0x3ff},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
};

void WriteRegs(ISP_CFG_BUF_HANDLE iq_dbg, HalIspRegShadow_t *handle, HalIspRegShadowPerFrame_t *handle1, MS_U8 *src, MS_U32 tag);
int IspRegSetINIT(iq_handle_t *handle);
int IspRegSetDECOMP(iq_handle_t *handle, IQ_DECOMP_CFG *cfg);
inline int IspRegSetBNR(iq_handle_t *handle, IQ_BNR_CFG *cfg);
void IspPerframeRegSetNR3D(iq_handle_t *handle);
int IspRegSetNR3D(iq_handle_t *handle, IQ_NR3D_CFG *cfg);
int IspRegSetNR3D_P1(iq_handle_t *handle, IQ_NR3D_P1_CFG *cfg);
int IspRegSetFPN(iq_handle_t *handle, IQ_FPN_CFG *cfg);
int IspRegSetFPN_P1(iq_handle_t *handle, IQ_FPN_P1_CFG *cfg);
int IspRegSetDOBC(iq_handle_t *handle, IQ_DOBC_CFG *cfg);
int IspRegSetOBC_P1(iq_handle_t *handle, void *cfg);
int IspRegSetOBC_P2(iq_handle_t *handle, IQ_OBC_P2_CFG *cfg);
int IspRegSetGAMA_16to16_ISP(iq_handle_t *handle, IQ_GAMA_16to16_ISP_CFG *cfg);
int IspRegSetGAMA_C2C_P1_ISP(iq_handle_t *handle, IQ_GAMA_C2C_P1_ISP_CFG *cfg);
int IspRegSetLSC(iq_handle_t *handle, IQ_LSC_CFG *cfg);
int IspRegSetLSC_P1(iq_handle_t *handle, IQ_LSC_P1_CFG *cfg);
int IspRegSetALSC_MirrorFlipTbl(MS_U16 *src, MS_U16 *dst, IQ_ORIT orit_cur, MS_U8 tblW, MS_U8 tblH);
MS_S32 IspRegSetALSC_MirrorFlip(iq_handle_t *handle, char MirrorFlip);
int IspRegSetALSC_P1(iq_handle_t *handle, IQ_ALSC_P1_CFG *cfg);
int IspRegSetUVM(iq_handle_t *handle, IQ_UVM_CFG *cfg);
int IspRegSetDARK_SHADING(iq_handle_t *handle, IQ_DARK_SHADING_CFG *cfg);
int IspRegSetDEFOG(iq_handle_t *handle, IQ_DEFOG_CFG *cfg);
int IspRegSetYC_CT(iq_handle_t *handle, IQ_YC_CT_CFG *cfg);
int IspRegSetHDR(iq_handle_t *handle, void *cfg);
int IspRegSetGAMA_16to12(iq_handle_t *handle, IQ_GAMA_16to12_CFG *cfg);
int IspRegSetDPC(iq_handle_t *handle, IQ_DPC_CFG *cfg);
int IspRegSetGE(iq_handle_t *handle, IQ_GE_CFG *cfg);
int IspRegSetANTICT(iq_handle_t *handle, IQ_ANTICT_CFG *cfg);
int IspRegSetRGBIR(iq_handle_t *handle, void *cfg);
int IspRegSetLOG(iq_handle_t *handle, IQ_LOG_CFG *cfg);
int IspRegSetGAMA_12to16(iq_handle_t *handle, IQ_GAMA_12to16_CFG *cfg);
void IspRegSetWDRLOC_LocalSizeEX(HalIspRegShadowPerFrame_t *handle, u16 u16Width, u16 u16Height, u16 u16BoxNum, u8 u8BoxToWinRatio, u8 *pu8BoxNumW, u8 *pu8BoxNumH);
void IspRegSetWDRLOC_ef_efr(iq_handle_t *handle);
int IspRegSetSpikeNR(iq_handle_t *handle, IQ_SpikeNR_CFG *cfg);
int IspRegSetSDC(iq_handle_t *handle, IQ_SDC_CFG *cfg);
int IspRegSetDM(iq_handle_t *handle, IQ_DM_CFG *cfg);
int IspRegSetCCM(iq_handle_t *handle, IQ_CCM_CFG *cfg);
int IspRegSetHSV(iq_handle_t *handle, IQ_HSV_CFG *cfg);
int IspRegSetR2Y(iq_handle_t *handle, IQ_R2Y_CFG *cfg);
int IspRegSetNLM(iq_handle_t *handle, IQ_NLM_CFG *cfg);
int IspRegSetXNR(iq_handle_t *handle, IQ_XNR_CFG *cfg);
int IspRegSetYEE(iq_handle_t *handle, IQ_YEE_CFG *cfg);
int IspRegSetYEE1(iq_handle_t *handle, IQ_YEE1_CFG *cfg);
int IspRegSetSIIR(iq_handle_t *handle, IQ_SIIR_CFG *cfg);
int IspRegSetACLUT(iq_handle_t *handle, IQ_ACLUT_CFG *cfg);
int IspRegSetGNR(iq_handle_t *handle, IQ_GNR_CFG *cfg);
int IspRegSetWDRGBL(iq_handle_t *handle, IQ_WDRGBL_CFG *cfg);
int IspRegSetLCE(iq_handle_t *handle, IQ_LCE_CFG *cfg);
int IspRegSetDLC(iq_handle_t *handle, IQ_DLC_CFG *cfg);
int IspRegSetUVC(iq_handle_t *handle, IQ_UVC_CFG *cfg);
int IspRegSetIXC(iq_handle_t *handle, IQ_IXC_CFG *cfg);
int IspRegSetFCC(iq_handle_t *handle, IQ_FCC_CFG *cfg);
int IspRegSetACK(iq_handle_t *handle, IQ_ACK_CFG *cfg);
int IspRegSetADJUV(iq_handle_t *handle, IQ_ADJUV_CFG *cfg);
int IspRegSetMXNR(iq_handle_t *handle, IQ_MXNR_CFG *cfg);
int IspRegSetYCUVM10(iq_handle_t *handle, IQ_YCUVM10_CFG *cfg);
int IspRegSetROI(iq_handle_t *handle);
int IspRegSetCOLORTRANS(iq_handle_t *handle, IQ_COLORTRANS_CFG *cfg);
int IspMLoadSetFPN_DF(iq_handle_t *handle);
inline int IspMLoadSetFPN(iq_handle_t *handle);
int IspMLoadSetFPN_P1(iq_handle_t *handle);
int IspMLoadSetGAMA_16to16_ISP(iq_handle_t *handle);
int IspMLoadSetGAMA_C2C_P1_ISP(iq_handle_t *handle);
int IspMLoadSetALSC_H(iq_handle_t *handle);
int IspMLoadSetALSC_V(iq_handle_t *handle);
int IspMLoadSetALSC(iq_handle_t *handle);
int IspRegSetALSC(iq_handle_t *handle, IQ_ALSC_CFG *cfg);
int IspMLoadSetALSC_P1(iq_handle_t *handle);
int IspMLoadSetWDRLOC(iq_handle_t *handle);
int IspRegSetWDRLOC(iq_handle_t *handle, IQ_WDRLOC_CFG *cfg);
int IspMLoadSetDEFOG(iq_handle_t *handle);
int IspMLoadSetPFC(iq_handle_t *handle);
int IspRegSetPFC(iq_handle_t *handle, IQ_PFC_CFG *cfg);
int IspMLoadSetSDC(iq_handle_t *handle);
int IspMLoadSetGAMA_C2A_ISP(iq_handle_t *handle);
int IspRegSetGAMA_C2A_ISP(iq_handle_t *handle, IQ_GAMA_C2A_ISP_CFG *cfg);
int IspMLoadSetROIGAMA(iq_handle_t *handle);
int IspMLoadSetYUVGAMA(iq_handle_t *handle);
int IspRegSetYUVGAMA(iq_handle_t *handle, IQ_YUVGAMA_CFG *cfg);

void WriteRegs(ISP_CFG_BUF_HANDLE iq_dbg, HalIspRegShadow_t *handle, HalIspRegShadowPerFrame_t *handle1, MS_U8 *src, MS_U32 tag)
{
    MS_U16 *dst = NULL;
    MS_U16 src16 = 0;
    iq_cfg_info info;
    int bank, offset, mask, byte, size;
    int tmpMask, i, j, sft;
    int bit, bit_init;
    int size_first, size_general, size_last;
    int reg_written;
    int aa, bb;

    bank = Regmap[tag].bank;
    mask = Regmap[tag].mask;
    offset = Regmap[tag].offset * 2;

    cfg_getcfg_info_byenum(iq_dbg, tag, NULL, &info);
    byte = IQ_PARAMETER_TYPE(info.type);
    size = info.col;

    switch (bank) {
    case 0x02:
        dst = (MS_U16 *)&handle->isp0_cfg + offset;
        break;
    case 0x11:
        dst = (MS_U16 *)&handle->isp_decomp_cfg + offset;
        break;
    case 0x15:
        dst = (MS_U16 *)&handle1->isp_dobc0_cfg + offset;
        break;
    case 0x16:
        dst = (MS_U16 *)&handle->isp_dpc_cfg + offset;
        break;
    case 0x17:
        dst = (MS_U16 *)&handle->isp_ct_spk_cfg + offset;
        break;
    case 0x19:
        dst = (MS_U16 *)&handle->isp_lsc_cfg + offset;
        break;
    case 0x1A:
        dst = (MS_U16 *)&handle->isp_af_cfg + offset;
        break;
    case 0x1B:
        dst = (MS_U16 *)&handle->isp_sta_cfg + offset;
        break;
    case 0x1C:
        dst = (MS_U16 *)&handle->isp_af1_cfg + offset;
        break;
    case 0x1D:
        dst = (MS_U16 *)&handle->isp_alsc_cfg + offset;
        break;
    case 0x20:
        dst = (MS_U16 *)&handle1->isp_log_cfg + offset;
        break;
    case 0x21:
        dst = (MS_U16 *)&handle1->isp_wdr0_cfg + offset;
        break;
    case 0x22:
        dst = (MS_U16 *)&handle1->isp_wdr1_cfg + offset;
        break;
    case 0x25:
        dst = (MS_U16 *)&handle->isp_ci_cfg + offset;
        break;
    case 0x28:
        dst = (MS_U16 *)&handle1->isp_3dnr0_cfg + offset;
        break;
    case 0x29:
        dst = (MS_U16 *)&handle1->isp_3dnr1_cfg + offset;
        break;
    case 0x2A:
        dst = (MS_U16 *)&handle1->isp_3dnr2_cfg + offset;
        break;
    case 0x2B:
        dst = (MS_U16 *)&handle->isp_3dnr3_cfg + offset;
        break;
    case 0x30:
        dst = (MS_U16 *)&handle1->isp_mlnr0_cfg + offset;
        break;
    case 0x31:
        dst = (MS_U16 *)&handle->isp_mlnr1_cfg + offset;
        break;
    case 0x33:
        dst = (MS_U16 *)&handle->isp_yee00_cfg + offset;
        break;
    case 0x34:
        dst = (MS_U16 *)&handle->isp_yee01_cfg + offset;
        break;
    case 0x35:
        dst = (MS_U16 *)&handle1->isp_yee02_cfg + offset;
        break;
    case 0x38:
        dst = (MS_U16 *)&handle->isp_pxl0_cfg + offset;
        break;
    case 0x39:
        dst = (MS_U16 *)&handle->isp_pxl1_cfg + offset;
        break;
    case 0x3A:
        dst = (MS_U16 *)&handle->isp_shp_cfg + offset;
        break;
    case 0x3C:
        dst = (MS_U16 *)&handle->isp_ee_cfg + offset;
        break;
    case 0x3D:
        dst = (MS_U16 *)&handle->isp_xnr_cfg + offset;
        break;
    case 0x3E:
        dst = (MS_U16 *)&handle->isp_yuv_cfg + offset;
        break;
    case 0x44:
        dst = (MS_U16 *)&handle->isp_yee10_cfg + offset;
        break;
    case 0x45:
        dst = (MS_U16 *)&handle->isp_yee11_cfg + offset;
        break;
    case 0x46:
        dst = (MS_U16 *)&handle1->isp_yee12_cfg + offset;
        break;
    case 0x4B:
        dst = (MS_U16 *)&handle1->isp_dobc1_cfg + offset;
        break;
    case 0x75:
        dst = (MS_U16 *)&handle->isp_tnr_cfg + offset;
        break;
    case 0xFF:
        return;
    default:
        break;
    }

    bit = 0;
    tmpMask = mask;
    for (i = 0; i < 16; i++) {
        if (tmpMask & 1)
            bit++;
        tmpMask = tmpMask >> 1;
    }

    tmpMask = mask;
    for (bit_init = 0; bit_init < 16;) {
        if (tmpMask & 1)
            break;
        bit_init++;
        tmpMask = tmpMask >> 1;
    }

    size_first = (16 - bit_init) / bit;
    size_general = 16 / bit;
    size_last = (size - size_first) % size_general;

    for (i = 0, reg_written = 0; i < size;) {
        if (tag == DBG_IQ_NR3D_NPF_NODE_DIST) {
            if (i == 10)
                reg_written += 12;
            src16 = src[i];
            dst[reg_written] = src16;
            i += 1;
            reg_written += 2;
        } else if (tag == DBG_IQ_XNR_DESAT_BYMOT) {
            src16 = src[i];
            dst[reg_written] = src16;
            i += 1;
            reg_written += 2;
        } else if ((tag == DBG_IQ_YEE_EE_SAT_TH) || (tag == DBG_IQ_YEE1_EE_SAT_TH)) {
            dst[reg_written] = (src[i] & 0x7F) | ((src[i + 1] & 0x7F) << 8);
            return;
        } else if ((tag == DBG_IQ_YEE_EE_STDV_GAIN_SFT_X) || (tag == DBG_IQ_YEE1_EE_STDV_GAIN_SFT_X)) {
            if (i == 0) {
                src16 = src[0] & 0xF;
                dst[reg_written] = src16;
                i = 1;
            } else if (i <= 3) {
                src16 = ((src[i] & 0xF) << 4) | ((src[i + 1] & 0xF) << 8) | ((src[i + 2] & 0xF) << 12);
                dst[reg_written] = src16;
                i += 3;
            } else {
                src16 = (src[i] & 0xF) | ((src[i + 1] & 0xF) << 4);
                dst[reg_written] = src16;
                i += 2;
            }
            reg_written += 2;
        } else if (tag == DBG_IQ_NR3D_HIST_UPDATE_PERIOD_M2S) {
            if (i < 15) {
                src16 = (src[i] & 0x7) | ((src[i + 1] & 0x7) << 3) | ((src[i + 2] & 0x7) << 6) | ((src[i + 3] & 0x7) << 9) |
                        ((src[i + 4] & 0x7) << 12);
                dst[reg_written] = src16;
                i += 5;
            } else {
                src16 = src[i] & 0x7;
                dst[reg_written] = src16;
                i += 2;
            }
            reg_written += 2;
        } else if ((bit <= 8) && (size > 1)) {
            if ((bit_init != 0) && (i == 0)) {
                for (i = 0, sft = bit_init; i < size_first; i++, sft += bit) {
                    src16 = src[i] << sft;
                    tmpMask = 0;
                    for (j = 0; j < bit; j++)
                        tmpMask += (1 << (j + sft));
                    dst[reg_written] = (dst[reg_written] & ~tmpMask) | (src16 & tmpMask);
                }
            } else if (i == size - size_last) {
                for (aa = 0, sft = 0; aa < size_last; aa++, sft += bit) {
                    src16 = src[i + aa] << sft;
                    tmpMask = 0;
                    for (bb = 0; bb < bit; bb++)
                        tmpMask += (1 << (bb + sft));
                    dst[reg_written] = (dst[reg_written] & ~tmpMask) | (src16 & tmpMask);
                }
                i += size_last;
            } else {
                for (aa = 0, sft = 0; aa < size_general; aa++, sft += bit) {
                    src16 = src[i + aa] << sft;
                    tmpMask = 0;
                    for (bb = 0; bb < bit; bb++)
                        tmpMask += (1 << (bb + sft));
                    dst[reg_written] = (dst[reg_written] & ~tmpMask) | (src16 & tmpMask);
                }
                i += size_general;
            }
            reg_written += 2;
        } else {
            if (mask > 0xFFFF) {
                src16 = ((MS_U32 *)src)[i] & 0xFFFF;
                dst[reg_written] = src16;
                src16 = ((MS_U32 *)src)[i] >> 16;
                dst[reg_written + 2] = src16;
                i++;
                reg_written += 4;
            } else {
                if (byte == 1)
                    src16 = src[i];
                else if (byte == 2)
                    src16 = ((MS_U16 *)src)[i];

                tmpMask = mask;
                for (sft = 0; sft < 16; sft++) {
                    if (tmpMask & 1)
                        break;
                    src16 = src16 << 1;
                    tmpMask = tmpMask >> 1;
                }
                dst[reg_written] = (dst[reg_written] & ~mask) | (src16 & mask);
                i++;
                reg_written += 2;
            }
        }
    }
}

int IspRegSetINIT(iq_handle_t *handle)
{
    int i;
    int str = DBG_IQ_INIT_START + 1;
    int cnt = DBG_IQ_INIT_END - DBG_IQ_INIT_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, handle->iq.IQ_INIT[0].data + iq_INIT_offset[i], str + i);

    return 0;
}

int IspRegSetDECOMP(iq_handle_t *handle, IQ_DECOMP_CFG *cfg)
{
    int i;
    int str = DBG_IQ_DECOMP_START + 1;
    int cnt = DBG_IQ_DECOMP_END - DBG_IQ_DECOMP_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DECOMP_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_DECOMP] = 1;

    return 0;
}

inline int IspRegSetBNR(iq_handle_t *handle, IQ_BNR_CFG *cfg)
{
    return 0;
}

void IspPerframeRegSetNR3D(iq_handle_t *handle)
{
    int nStr;
    MS_U32 motion_th_zero[12];
    MS_U32 motion_gain_one[12];
    MS_U32 mot_lut_zero[8];

    handle->IspRegShd->ShdPerFrame.isp_3dnr0_cfg.reg_manual_frame_count_en = 1;
    handle->IspRegShd->ShdPerFrame.isp_3dnr0_cfg.reg_manual_frame_count = handle->IqInput->nFrameCount;

    if (handle->D3DCount == 0)
        return;

    handle->IspRegShd->dirty[SHAD_YEE] = 1;
    handle->IspRegShd->dirty[SHAD_YEE1] = 1;
    handle->IspRegShd->dirty[SHAD_GNR] = 1;

    nStr = *(MS_U16 *)&handle->iq_sub.IQ_YEE.data[253] * (100 - handle->D3DPercentValue) / 100;
    nStr = MIN(MAX(nStr, 0), 1023);
    handle->IspRegShd->ShdPerFrame.isp_yee02_cfg.reg_yee_edge_gain =
        MinMaxNormalizationS32(handle->D3DCount, handle->D3DCounterThr, 1, nStr, *(MS_U16 *)&handle->iq_sub.IQ_YEE.data[253]);

    nStr = *(MS_U16 *)&handle->iq_sub.IQ_YEE1.data[105] * (100 - handle->D3DPercentValue) / 100;
    nStr = MIN(MAX(nStr, 0), 1023);
    handle->IspRegShd->ShdPerFrame.isp_yee12_cfg.reg_yee_edge_gain =
        MinMaxNormalizationS32(handle->D3DCount, handle->D3DCounterThr, 1, nStr, *(MS_U16 *)&handle->iq_sub.IQ_YEE1.data[105]);

    nStr = *(MS_U16 *)&handle->iq_sub.IQ_GNR.data[48] * (100 + handle->D3DPercentValue) / 100;
    nStr = MIN(MAX(nStr, 0), 256);
    handle->IspRegShd->ShdPerFrame.isp_mlnr0_cfg.reg_mlnr_nrstr0 =
        MinMaxNormalizationS32(handle->D3DCount, handle->D3DCounterThr, 1, nStr, *(MS_U16 *)&handle->iq_sub.IQ_GNR.data[48]);

    nStr = *(MS_U16 *)&handle->iq_sub.IQ_GNR.data[50] * (100 + handle->D3DPercentValue) / 100;
    nStr = MIN(MAX(nStr, 0), 256);
    handle->IspRegShd->ShdPerFrame.isp_mlnr0_cfg.reg_mlnr_nrstr1 =
        MinMaxNormalizationS32(handle->D3DCount, handle->D3DCounterThr, 1, nStr, *(MS_U16 *)&handle->iq_sub.IQ_GNR.data[50]);

    if (handle->D3DCount == 1) {
        handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_YEE);
        handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_YEE1);
        handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_GNR);
    } else if (handle->D3DCount == handle->D3DCounterThr) {
        int i;

        memset(motion_th_zero, 0, sizeof(motion_th_zero));
        for (i = 0; i < 12; i++)
            motion_gain_one[i] = 4096;
        memset(mot_lut_zero, 0, sizeof(mot_lut_zero));

#define NR3D_REG(cfg, tag) ((MS_U32 *)&handle->IspRegShd->ShdPerFrame.cfg + Regmap[tag].offset)
        CamOsMemcpy(NR3D_REG(isp_3dnr2_cfg, DBG_IQ_NR3D_MOTION_TH_R), motion_th_zero, sizeof(motion_th_zero));
        CamOsMemcpy(NR3D_REG(isp_3dnr2_cfg, DBG_IQ_NR3D_MOTION_TH_G), motion_th_zero, sizeof(motion_th_zero));
        CamOsMemcpy(NR3D_REG(isp_3dnr2_cfg, DBG_IQ_NR3D_MOTION_TH_B), motion_th_zero, sizeof(motion_th_zero));
        CamOsMemcpy(NR3D_REG(isp_3dnr1_cfg, DBG_IQ_NR3D_MOTION_TH_X_R), motion_th_zero, sizeof(motion_th_zero));
        CamOsMemcpy(NR3D_REG(isp_3dnr1_cfg, DBG_IQ_NR3D_MOTION_TH_X_G), motion_th_zero, sizeof(motion_th_zero));
        CamOsMemcpy(NR3D_REG(isp_3dnr1_cfg, DBG_IQ_NR3D_MOTION_TH_X_B), motion_th_zero, sizeof(motion_th_zero));
        CamOsMemcpy(NR3D_REG(isp_3dnr2_cfg, DBG_IQ_NR3D_MOTION_GAIN_R), motion_gain_one, sizeof(motion_gain_one));
        CamOsMemcpy(NR3D_REG(isp_3dnr2_cfg, DBG_IQ_NR3D_MOTION_GAIN_G), motion_gain_one, sizeof(motion_gain_one));
        CamOsMemcpy(NR3D_REG(isp_3dnr2_cfg, DBG_IQ_NR3D_MOTION_GAIN_B), motion_gain_one, sizeof(motion_gain_one));
        CamOsMemcpy(NR3D_REG(isp_3dnr1_cfg, DBG_IQ_NR3D_MOTION_GAIN_X_R), motion_gain_one, sizeof(motion_gain_one));
        CamOsMemcpy(NR3D_REG(isp_3dnr1_cfg, DBG_IQ_NR3D_MOTION_GAIN_X_G), motion_gain_one, sizeof(motion_gain_one));
        CamOsMemcpy(NR3D_REG(isp_3dnr1_cfg, DBG_IQ_NR3D_MOTION_GAIN_X_B), motion_gain_one, sizeof(motion_gain_one));
        CamOsMemcpy(NR3D_REG(isp_3dnr0_cfg, DBG_IQ_NR3D_MOT_LUT), mot_lut_zero, sizeof(mot_lut_zero));
#undef NR3D_REG
    }
}

int IspRegSetNR3D(iq_handle_t *handle, IQ_NR3D_CFG *cfg)
{
    int i;
    int str = DBG_IQ_NR3D_START + 1;
    int cnt = DBG_IQ_NR3D_END - DBG_IQ_NR3D_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_NR3D_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_NR3D] = 1;

    {
        MS_U32 node_tbl_obc[11] = {6, 3, 3, 3, 4, 4, 4, 4, 4, 5, 5};
        MS_U32 obc_offset_cur[4];
        ifado_reg_isp_dnr00 *isp_3dnr0_cfg = &handle->IspRegShd->ShdPerFrame.isp_3dnr0_cfg;
        ifado_reg_isp_tnr *isp_tnr_cfg = &handle->IspRegShd->Shd.isp_tnr_cfg;
        ifado_reg_isp0 *isp0_cfg = &handle->IspRegShd->Shd.isp0_cfg;

        isp_3dnr0_cfg->reg_bn_ratio_x_shift =
            MINMAX(Ceil_Log2(isp_3dnr0_cfg->reg_bn_ratio_x_0 + isp_3dnr0_cfg->reg_bn_ratio_x_1 + isp_3dnr0_cfg->reg_bn_ratio_x_2) - 1, 0, 2);

        isp0_cfg->reg_mask_isp_misc_frame_done = (isp_tnr_cfg->reg_tnr_dbg == 1) ? 1 : 0;

        if ((handle->doIP1st[ENU_NR3D] == 0) && (cfg->data[6] != 0)) {
            handle->doIP1st[ENU_NR3D] = 1;
            handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_NR3D);
        } else {
            isp_3dnr0_cfg->reg_1st_frame = 0;
        }

        IspPerframeRegSetNR3D(handle);

        if (handle->bIsRetrigger == 1) {
            isp_3dnr0_cfg->reg_ob_r = 0xFFF;
            isp_3dnr0_cfg->reg_ob_gr = 0xFFF;
            isp_3dnr0_cfg->reg_ob_gb = 0xFFF;
            isp_3dnr0_cfg->reg_ob_b = 0xFFF;
            handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_NR3D);
            handle->bIsRetrigger = 0;
        } else if ((handle->IqInput->nMode == IQ_MODE_NORMAL) && (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx3 > 0) &&
                   (handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE)) {
            if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx3 == 1) {
                CamOsMemcpy((MS_U32 *)&handle->IspRegShd->ShdPerFrame.isp_3dnr2_cfg + Regmap[DBG_IQ_NR3D_NPF_NODE_DIST].offset, node_tbl_obc, 10 * sizeof(MS_U32));
                handle->IspRegShd->ShdPerFrame.isp_3dnr2_cfg.reg_npf_node_dist_10 = node_tbl_obc[10];

                obc_offset_cur[0] = 0;
                obc_offset_cur[1] = 0;
                obc_offset_cur[2] = 0;
                obc_offset_cur[3] = 0;
            } else {
                int sft = (handle->IqInput->n3dnrBnRatio2 == 0) ? 2 : 1;

                obc_offset_cur[0] = (*(MS_U16 *)&handle->iq_sub.IQ_DOBC.data[3] >> sft) * 7 / 10;
                obc_offset_cur[1] = (*(MS_U16 *)&handle->iq_sub.IQ_DOBC.data[5] >> sft) * 7 / 10;
                obc_offset_cur[2] = (*(MS_U16 *)&handle->iq_sub.IQ_DOBC.data[7] >> sft) * 7 / 10;
                obc_offset_cur[3] = (*(MS_U16 *)&handle->iq_sub.IQ_DOBC.data[9] >> sft) * 7 / 10;
            }
            isp_3dnr0_cfg->reg_ob_r = obc_offset_cur[0];
            isp_3dnr0_cfg->reg_ob_gr = obc_offset_cur[1];
            isp_3dnr0_cfg->reg_ob_gb = obc_offset_cur[2];
            isp_3dnr0_cfg->reg_ob_b = obc_offset_cur[3];
        } else {
            isp_3dnr0_cfg->reg_ob_r = 0;
            isp_3dnr0_cfg->reg_ob_gr = 0;
            isp_3dnr0_cfg->reg_ob_gb = 0;
            isp_3dnr0_cfg->reg_ob_b = 0;
        }
    }

    if (handle->IqInput->n3dnrBnRatio2 == 1) {
        handle->IspRegShd->ShdPerFrame.isp_3dnr0_cfg.reg_bn_log_in_6 = 14;
        handle->IspRegShd->ShdPerFrame.isp_3dnr0_cfg.reg_bn_log_out_4 = 9;
        handle->IspRegShd->ShdPerFrame.isp_3dnr0_cfg.reg_bn_log_out_5 = 9;
        handle->IspRegShd->ShdPerFrame.isp_3dnr0_cfg.reg_bn_log_out_6 = 10;
    }

    return 0;
}

int IspRegSetNR3D_P1(iq_handle_t *handle, IQ_NR3D_P1_CFG *cfg)
{
    return 0;
}

int IspRegSetFPN(iq_handle_t *handle, IQ_FPN_CFG *cfg)
{
    return 0;
}

int IspRegSetFPN_P1(iq_handle_t *handle, IQ_FPN_P1_CFG *cfg)
{
    return 0;
}

static __always_inline void IspDobcSplitOffset(MS_U32 Offset, MS_U32 ISPGain, MS_U32 *pBef, MS_U32 *pAft)
{
    MS_U32 OB_remainder = (Offset * ISPGain) >> 10;

    if (OB_remainder > 1024) {
        *pBef = ((OB_remainder - 1024) << 10) / ISPGain;
        *pAft = OB_remainder - ((*pBef * ISPGain) >> 10);
    } else {
        *pBef = 0;
        *pAft = OB_remainder;
    }
}

int IspRegSetDOBC(iq_handle_t *handle, IQ_DOBC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_DOBC_START + 1;
    int cnt = DBG_IQ_DOBC_END - DBG_IQ_DOBC_START - 1;
    ifado_reg_isp_dobc *isp_dobc0_cfg;
    ifado_reg_isp_dobc *isp_dobc1_cfg;
    MS_U32 ISPGain;
    MS_U8 dobc_en;
    MS_U32 obc_offset_cur[4];
    MS_U16 obc_gain_aft[4];
    MS_U32 obc_offset_bef[4], obc_offset_aft[4];
    MS_U32 obc_luma_r_bef[8], obc_luma_r_aft[8];
    MS_U32 obc_luma_g_bef[8], obc_luma_g_aft[8];
    MS_U32 obc_luma_b_bef[8], obc_luma_b_aft[8];

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DOBC_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_DOBC] = 1;

    isp_dobc0_cfg = &handle->IspRegShd->ShdPerFrame.isp_dobc0_cfg;
    isp_dobc1_cfg = &handle->IspRegShd->ShdPerFrame.isp_dobc1_cfg;
    CamOsMemcpy(isp_dobc1_cfg, isp_dobc0_cfg, sizeof(*isp_dobc1_cfg));

    if ((handle->IqInput->nMode == IQ_MODE_HDR) || (handle->IqInput->nMode == IQ_MODE_HDR_EMBED) || (handle->IqInput->nMode == IQ_MODE_RGBIR)) {
        isp_dobc0_cfg->reg_dobc_ofst_r = *(MS_U16 *)&handle->iq_sub.IQ_DOBC.data[3];
        isp_dobc0_cfg->reg_dobc_ofst_gr = *(MS_U16 *)&handle->iq_sub.IQ_DOBC.data[5];
        isp_dobc0_cfg->reg_dobc_ofst_gb = *(MS_U16 *)&handle->iq_sub.IQ_DOBC.data[7];
        isp_dobc0_cfg->reg_dobc_ofst_b = *(MS_U16 *)&handle->iq_sub.IQ_DOBC.data[9];
        isp_dobc1_cfg->reg_dobc_gain_r = 1024;
        isp_dobc1_cfg->reg_dobc_gain_gr = 1024;
        isp_dobc1_cfg->reg_dobc_gain_gb = 1024;
        isp_dobc1_cfg->reg_dobc_gain_b = 1024;
        if ((handle->iq_sub.IQ_DOBC.data[1] != 0) && ((handle->IqInput->nMode == IQ_MODE_HDR) || (handle->IqInput->nMode == IQ_MODE_HDR_EMBED))) {
            isp_dobc1_cfg->reg_dobc_by_luma_en = 1;
            isp_dobc0_cfg->reg_dobc_by_luma_en = 0;
        } else {
            isp_dobc1_cfg->reg_dobc_en = 0;
        }
    } else if (handle->IqInput->nMode == IQ_MODE_NORMAL) {
        if ((handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx3 > 0) && (handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE)) {
            isp_dobc0_cfg->reg_dobc_en = 0;
            isp_dobc1_cfg->reg_dobc_en = handle->iq_sub.IQ_DOBC.data[0];
            isp_dobc1_cfg->reg_dobc_gain_r = *(MS_U16 *)&handle->iq_sub.IQ_DOBC.data[11];
            isp_dobc1_cfg->reg_dobc_gain_gr = *(MS_U16 *)&handle->iq_sub.IQ_DOBC.data[13];
            isp_dobc1_cfg->reg_dobc_gain_gb = *(MS_U16 *)&handle->iq_sub.IQ_DOBC.data[15];
            isp_dobc1_cfg->reg_dobc_gain_b = *(MS_U16 *)&handle->iq_sub.IQ_DOBC.data[17];
            isp_dobc1_cfg->reg_dobc_ofst_r = *(MS_U16 *)&handle->iq_sub.IQ_DOBC.data[3];
            isp_dobc1_cfg->reg_dobc_ofst_gr = *(MS_U16 *)&handle->iq_sub.IQ_DOBC.data[5];
            isp_dobc1_cfg->reg_dobc_ofst_gb = *(MS_U16 *)&handle->iq_sub.IQ_DOBC.data[7];
            isp_dobc1_cfg->reg_dobc_ofst_b = *(MS_U16 *)&handle->iq_sub.IQ_DOBC.data[9];
        } else {
            ISPGain = handle->IqInput->nIspGain;
            dobc_en = handle->iq_sub.IQ_DOBC.data[0];
            for (i = 0; i < 4; i++)
                obc_offset_cur[i] = ((MS_U16 *)&handle->iq_sub.IQ_DOBC.data[3])[i];

            if (handle->iq_sub.IQ_DOBC.data[1] == 0) {
                for (i = 0; i < 4; i++)
                    IspDobcSplitOffset(obc_offset_cur[i], ISPGain, &obc_offset_bef[i], &obc_offset_aft[i]);
            } else {
                for (i = 0; i < 8; i++)
                    IspDobcSplitOffset(((MS_U16 *)&handle->iq_sub.IQ_DOBC.data[19])[i], ISPGain, &obc_luma_r_bef[i], &obc_luma_r_aft[i]);
                for (i = 0; i < 8; i++)
                    IspDobcSplitOffset(((MS_U16 *)&handle->iq_sub.IQ_DOBC.data[35])[i], ISPGain, &obc_luma_g_bef[i], &obc_luma_g_aft[i]);
                for (i = 0; i < 8; i++)
                    IspDobcSplitOffset(((MS_U16 *)&handle->iq_sub.IQ_DOBC.data[51])[i], ISPGain, &obc_luma_b_bef[i], &obc_luma_b_aft[i]);
            }

            for (i = 0; i < 4; i++)
                obc_gain_aft[i] = ((MS_U16 *)&handle->iq_sub.IQ_DOBC.data[11])[i];

            isp_dobc0_cfg->reg_dobc_en = dobc_en ? 1 : 0;
            isp_dobc1_cfg->reg_dobc_en = dobc_en ? 1 : 0;
            isp_dobc0_cfg->reg_dobc_gain_r = 1024;
            isp_dobc0_cfg->reg_dobc_gain_gr = 1024;
            isp_dobc0_cfg->reg_dobc_gain_gb = 1024;
            isp_dobc0_cfg->reg_dobc_gain_b = 1024;
            isp_dobc1_cfg->reg_dobc_gain_r = obc_gain_aft[0];
            isp_dobc1_cfg->reg_dobc_gain_gr = obc_gain_aft[1];
            isp_dobc1_cfg->reg_dobc_gain_gb = obc_gain_aft[2];
            isp_dobc1_cfg->reg_dobc_gain_b = obc_gain_aft[3];

            if (handle->iq_sub.IQ_DOBC.data[1] == 0) {
                isp_dobc0_cfg->reg_dobc_ofst_r = obc_offset_bef[0];
                isp_dobc0_cfg->reg_dobc_ofst_gr = obc_offset_bef[1];
                isp_dobc0_cfg->reg_dobc_ofst_gb = obc_offset_bef[2];
                isp_dobc0_cfg->reg_dobc_ofst_b = obc_offset_bef[3];
                isp_dobc1_cfg->reg_dobc_ofst_r = obc_offset_aft[0];
                isp_dobc1_cfg->reg_dobc_ofst_gr = obc_offset_aft[1];
                isp_dobc1_cfg->reg_dobc_ofst_gb = obc_offset_aft[2];
                isp_dobc1_cfg->reg_dobc_ofst_b = obc_offset_aft[3];
            } else {
                isp_dobc0_cfg->reg_dobc_luma_ofst_r_0 = obc_luma_r_bef[0];
                isp_dobc0_cfg->reg_dobc_luma_ofst_r_1 = obc_luma_r_bef[1];
                isp_dobc0_cfg->reg_dobc_luma_ofst_r_2 = obc_luma_r_bef[2];
                isp_dobc0_cfg->reg_dobc_luma_ofst_r_3 = obc_luma_r_bef[3];
                isp_dobc0_cfg->reg_dobc_luma_ofst_r_4 = obc_luma_r_bef[4];
                isp_dobc0_cfg->reg_dobc_luma_ofst_r_5 = obc_luma_r_bef[5];
                isp_dobc0_cfg->reg_dobc_luma_ofst_r_6 = obc_luma_r_bef[6];
                isp_dobc0_cfg->reg_dobc_luma_ofst_r_7 = obc_luma_r_bef[7];
                isp_dobc0_cfg->reg_dobc_luma_ofst_g_0 = obc_luma_g_bef[0];
                isp_dobc0_cfg->reg_dobc_luma_ofst_g_1 = obc_luma_g_bef[1];
                isp_dobc0_cfg->reg_dobc_luma_ofst_g_2 = obc_luma_g_bef[2];
                isp_dobc0_cfg->reg_dobc_luma_ofst_g_3 = obc_luma_g_bef[3];
                isp_dobc0_cfg->reg_dobc_luma_ofst_g_4 = obc_luma_g_bef[4];
                isp_dobc0_cfg->reg_dobc_luma_ofst_g_5 = obc_luma_g_bef[5];
                isp_dobc0_cfg->reg_dobc_luma_ofst_g_6 = obc_luma_g_bef[6];
                isp_dobc0_cfg->reg_dobc_luma_ofst_g_7 = obc_luma_g_bef[7];
                isp_dobc0_cfg->reg_dobc_luma_ofst_b_0 = obc_luma_b_bef[0];
                isp_dobc0_cfg->reg_dobc_luma_ofst_b_1 = obc_luma_b_bef[1];
                isp_dobc0_cfg->reg_dobc_luma_ofst_b_2 = obc_luma_b_bef[2];
                isp_dobc0_cfg->reg_dobc_luma_ofst_b_3 = obc_luma_b_bef[3];
                isp_dobc0_cfg->reg_dobc_luma_ofst_b_4 = obc_luma_b_bef[4];
                isp_dobc0_cfg->reg_dobc_luma_ofst_b_5 = obc_luma_b_bef[5];
                isp_dobc0_cfg->reg_dobc_luma_ofst_b_6 = obc_luma_b_bef[6];
                isp_dobc0_cfg->reg_dobc_luma_ofst_b_7 = obc_luma_b_bef[7];
                isp_dobc1_cfg->reg_dobc_luma_ofst_r_0 = obc_luma_r_aft[0];
                isp_dobc1_cfg->reg_dobc_luma_ofst_r_1 = obc_luma_r_aft[1];
                isp_dobc1_cfg->reg_dobc_luma_ofst_r_2 = obc_luma_r_aft[2];
                isp_dobc1_cfg->reg_dobc_luma_ofst_r_3 = obc_luma_r_aft[3];
                isp_dobc1_cfg->reg_dobc_luma_ofst_r_4 = obc_luma_r_aft[4];
                isp_dobc1_cfg->reg_dobc_luma_ofst_r_5 = obc_luma_r_aft[5];
                isp_dobc1_cfg->reg_dobc_luma_ofst_r_6 = obc_luma_r_aft[6];
                isp_dobc1_cfg->reg_dobc_luma_ofst_r_7 = obc_luma_r_aft[7];
                isp_dobc1_cfg->reg_dobc_luma_ofst_g_0 = obc_luma_g_aft[0];
                isp_dobc1_cfg->reg_dobc_luma_ofst_g_1 = obc_luma_g_aft[1];
                isp_dobc1_cfg->reg_dobc_luma_ofst_g_2 = obc_luma_g_aft[2];
                isp_dobc1_cfg->reg_dobc_luma_ofst_g_3 = obc_luma_g_aft[3];
                isp_dobc1_cfg->reg_dobc_luma_ofst_g_4 = obc_luma_g_aft[4];
                isp_dobc1_cfg->reg_dobc_luma_ofst_g_5 = obc_luma_g_aft[5];
                isp_dobc1_cfg->reg_dobc_luma_ofst_g_6 = obc_luma_g_aft[6];
                isp_dobc1_cfg->reg_dobc_luma_ofst_g_7 = obc_luma_g_aft[7];
                isp_dobc1_cfg->reg_dobc_luma_ofst_b_0 = obc_luma_b_aft[0];
                isp_dobc1_cfg->reg_dobc_luma_ofst_b_1 = obc_luma_b_aft[1];
                isp_dobc1_cfg->reg_dobc_luma_ofst_b_2 = obc_luma_b_aft[2];
                isp_dobc1_cfg->reg_dobc_luma_ofst_b_3 = obc_luma_b_aft[3];
                isp_dobc1_cfg->reg_dobc_luma_ofst_b_4 = obc_luma_b_aft[4];
                isp_dobc1_cfg->reg_dobc_luma_ofst_b_5 = obc_luma_b_aft[5];
                isp_dobc1_cfg->reg_dobc_luma_ofst_b_6 = obc_luma_b_aft[6];
                isp_dobc1_cfg->reg_dobc_luma_ofst_b_7 = obc_luma_b_aft[7];
            }
        }
        handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_NR3D);
    }

    return 0;
}

int IspRegSetOBC_P1(iq_handle_t *handle, void *cfg)
{
    return 0;
}

int IspRegSetOBC_P2(iq_handle_t *handle, IQ_OBC_P2_CFG *cfg)
{
    return 0;
}

int IspRegSetGAMA_16to16_ISP(iq_handle_t *handle, IQ_GAMA_16to16_ISP_CFG *cfg)
{
    return 0;
}

int IspRegSetGAMA_C2C_P1_ISP(iq_handle_t *handle, IQ_GAMA_C2C_P1_ISP_CFG *cfg)
{
    return 0;
}

int IspRegSetLSC(iq_handle_t *handle, IQ_LSC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_LSC_START + 1;
    int cnt = DBG_IQ_LSC_END - DBG_IQ_LSC_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_LSC_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_LSC] = 1;

    if (handle->iq_sub.IQ_LSC.data[6] == 0) {
        ifado_reg_isp_lsc *isp_lsc_cfg = &handle->IspRegShd->Shd.isp_lsc_cfg;
        int ImgWidth = handle->IqInput->nCropSizeW;
        int ImgHeight = handle->IqInput->nCropSizeH;
        int Dx = ImgWidth / 2;
        int Dy = ImgHeight / 2;
        int distance = Dx * Dx + Dy * Dy;
        int log2_distance = 0;

        while (distance > 1) {
            distance = distance >> 1;
            log2_distance++;
        }

        isp_lsc_cfg->reg_isp_lsc_center_x = Dx;
        isp_lsc_cfg->reg_isp_lsc_center_y = Dy;
        isp_lsc_cfg->reg_isp_lsc_shift = MINMAX(log2_distance - 8, 0, 31);
    }

    return 0;
}

int IspRegSetLSC_P1(iq_handle_t *handle, IQ_LSC_P1_CFG *cfg)
{
    return 0;
}

int IspRegSetALSC_MirrorFlipTbl(MS_U16 *src, MS_U16 *dst, IQ_ORIT orit_cur, MS_U8 tblW, MS_U8 tblH)
{
    int i, j;
    MS_U16 *pS = src, *pD = dst, *pTemp;

    if ((orit_cur == IQ_ORIT_M1F0R0) || (orit_cur == IQ_ORIT_M1F1R0) || (orit_cur == IQ_ORIT_M1F0R1) || (orit_cur == IQ_ORIT_M1F1R1)) {
        for (i = 0; i < tblH; i++)
            for (j = 0; j < tblW; j++)
                pD[i * tblW + j] = pS[i * tblW + (tblW - 1 - j)];
        pTemp = pS;
        pS = pD;
        pD = pTemp;
    }
    if ((orit_cur == IQ_ORIT_M0F1R0) || (orit_cur == IQ_ORIT_M1F1R0) || (orit_cur == IQ_ORIT_M0F1R1) || (orit_cur == IQ_ORIT_M1F1R1)) {
        for (i = 0; i < tblH; i++)
            for (j = 0; j < tblW; j++)
                pD[i * tblW + j] = pS[(tblH - 1 - i) * tblW + j];
        pTemp = pS;
        pS = pD;
        pD = pTemp;
    }
    if ((orit_cur == IQ_ORIT_M0F0R1) || (orit_cur == IQ_ORIT_M1F0R1) || (orit_cur == IQ_ORIT_M0F1R1) || (orit_cur == IQ_ORIT_M1F1R1)) {
        for (i = 0; i < tblH; i++)
            for (j = 0; j < tblW; j++)
                pD[j * tblH + i] = pS[i * tblW + j];
        pTemp = pS;
        pS = pD;
        pD = pTemp;
    }

    if (pS != dst)
        CamOsMemcpy(dst, pS, tblW * tblH * sizeof(MS_U16));

    return 0;
}

MS_S32 IspRegSetALSC_MirrorFlip(iq_handle_t *handle, char MirrorFlip)
{
    MS_U16 *para_u16Arr_src = CamOsMemCalloc(handle->uALSCTblW * handle->uALSCTblH, sizeof(MS_U16));
    MS_U16 *para_u16Arr_dst = CamOsMemCalloc(handle->uALSCTblW * handle->uALSCTblH, sizeof(MS_U16));

    if (!para_u16Arr_src || !para_u16Arr_dst) {
        if (para_u16Arr_src)
            CamOsMemRelease(para_u16Arr_src);
        if (para_u16Arr_dst)
            CamOsMemRelease(para_u16Arr_dst);
        return -1;
    }

    if (MirrorFlip) {
        CamOsMemcpy(para_u16Arr_src, &handle->iq_sub.IQ_ALSC.data[68], handle->uALSCTblW * handle->uALSCTblH * sizeof(MS_U16));
        IspRegSetALSC_MirrorFlipTbl(para_u16Arr_src, para_u16Arr_dst, MirrorFlip, handle->uALSCTblW, handle->uALSCTblH);
        CamOsMemcpy(&handle->iq_sub.IQ_ALSC.data[68], para_u16Arr_dst, handle->uALSCTblW * handle->uALSCTblH * sizeof(MS_U16));
        CamOsMemcpy(para_u16Arr_src, &handle->iq_sub.IQ_ALSC.data[986], handle->uALSCTblW * handle->uALSCTblH * sizeof(MS_U16));
        IspRegSetALSC_MirrorFlipTbl(para_u16Arr_src, para_u16Arr_dst, MirrorFlip, handle->uALSCTblW, handle->uALSCTblH);
        CamOsMemcpy(&handle->iq_sub.IQ_ALSC.data[986], para_u16Arr_dst, handle->uALSCTblW * handle->uALSCTblH * sizeof(MS_U16));
        CamOsMemcpy(para_u16Arr_src, &handle->iq_sub.IQ_ALSC.data[1904], handle->uALSCTblW * handle->uALSCTblH * sizeof(MS_U16));
        IspRegSetALSC_MirrorFlipTbl(para_u16Arr_src, para_u16Arr_dst, MirrorFlip, handle->uALSCTblW, handle->uALSCTblH);
        CamOsMemcpy(&handle->iq_sub.IQ_ALSC.data[1904], para_u16Arr_dst, handle->uALSCTblW * handle->uALSCTblH * sizeof(MS_U16));
    }

    CamOsMemRelease(para_u16Arr_src);
    CamOsMemRelease(para_u16Arr_dst);

    return 0;
}

int IspRegSetALSC_P1(iq_handle_t *handle, IQ_ALSC_P1_CFG *cfg)
{
    return 0;
}

int IspRegSetUVM(iq_handle_t *handle, IQ_UVM_CFG *cfg)
{
    return 0;
}

int IspRegSetDARK_SHADING(iq_handle_t *handle, IQ_DARK_SHADING_CFG *cfg)
{
    int i;
    int str = DBG_IQ_DARK_SHADING_START + 1;
    int cnt = DBG_IQ_DARK_SHADING_END - DBG_IQ_DARK_SHADING_START - 1;
    ifado_reg_isp_ee *isp_ee_cfg = &handle->IspRegShd->Shd.isp_ee_cfg;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DARK_SHADING_offset[i], str + i);

    isp_ee_cfg->reg_ee1_dark_shading_center_x = handle->IqInput->nCropSizeW >> 1;
    isp_ee_cfg->reg_ee1_dark_shading_center_y = handle->IqInput->nCropSizeH >> 1;
    isp_ee_cfg->reg_ee1_dark_shading_y_val = 0;

    handle->IspRegShd->dirty[SHAD_DARKSHADING] = 1;

    return 0;
}

int IspRegSetDEFOG(iq_handle_t *handle, IQ_DEFOG_CFG *cfg)
{
    return 0;
}

int IspRegSetYC_CT(iq_handle_t *handle, IQ_YC_CT_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YC_CT_START + 1;
    int cnt = DBG_IQ_YC_CT_END - DBG_IQ_YC_CT_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YC_CT_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_YCCT] = 1;

    return 0;
}

int IspRegSetHDR(iq_handle_t *handle, void *cfg)
{
    return 0;
}

int IspRegSetGAMA_16to12(iq_handle_t *handle, IQ_GAMA_16to12_CFG *cfg)
{
    int i;
    int str = DBG_IQ_GAMA_16to12_START + 1;
    int cnt = DBG_IQ_GAMA_16to12_END - DBG_IQ_GAMA_16to12_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_GAMA_16to12_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_GAMA_16to12] = 1;

    return 0;
}

int IspRegSetDPC(iq_handle_t *handle, IQ_DPC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_DPC_START + 1;
    int cnt = DBG_IQ_DPC_END - DBG_IQ_DPC_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DPC_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_DPC] = 1;

    return 0;
}

int IspRegSetGE(iq_handle_t *handle, IQ_GE_CFG *cfg)
{
    return 0;
}

int IspRegSetANTICT(iq_handle_t *handle, IQ_ANTICT_CFG *cfg)
{
    int i;
    int str = DBG_IQ_ANTICT_START + 1;
    int cnt = DBG_IQ_ANTICT_END - DBG_IQ_ANTICT_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_ANTICT_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_ANTICT] = 1;

    return 0;
}

int IspRegSetRGBIR(iq_handle_t *handle, void *cfg)
{
    return 0;
}

int IspRegSetLOG(iq_handle_t *handle, IQ_LOG_CFG *cfg)
{
    return 0;
}

int IspRegSetGAMA_12to16(iq_handle_t *handle, IQ_GAMA_12to16_CFG *cfg)
{
    return 0;
}

void IspRegSetWDRLOC_LocalSizeEX(HalIspRegShadowPerFrame_t *handle, u16 u16Width, u16 u16Height, u16 u16BoxNum, u8 u8BoxToWinRatio, u8 *pu8BoxNumW, u8 *pu8BoxNumH)
{
    u16 u16temp;
    u16 u16BoxW, u16Limit;
    u8 u8Mode;
    u8 u8BoxNumSet[3][4][2] = {
        {{8, 5}, {16, 9}, {24, 14}, {30, 17}},
        {{4, 3}, {8, 6}, {16, 12}, {24, 18}},
        {{4, 4}, {8, 8}, {16, 16}, {24, 24}},
    };

    if (u16Width < 3 || u16Height < 3)
        return;

    u16BoxNum = (u16BoxNum > 0) ? (u8)(MIN(u16BoxNum, 4) - 1) : 0;

    if (u16Width >= u16Height) {
        u16temp = (u16Height << 4) / u16Width;
        if (u16temp < 10)
            u8Mode = 0;
        else if (u16temp < 13)
            u8Mode = 1;
        else
            u8Mode = 2;

        handle->isp_wdr1_cfg.reg_wdr_box_xnum_m1 = u8BoxNumSet[u8Mode][u16BoxNum][0] - 1;
        u16BoxW = ((u16Width - 1 + u8BoxNumSet[u8Mode][u16BoxNum][0]) / u8BoxNumSet[u8Mode][u16BoxNum][0]) & 0xFFF;

        u16Limit = u16Width >> 5;
        if (u16BoxW >= u16Limit)
            u16Limit = MIN(u16BoxW, u16Width / 3);
        handle->isp_wdr1_cfg.reg_wdr_boxw = u16Limit;

        u16Limit = u16Height >> 5;
        if (u16BoxW >= u16Limit)
            u16Limit = MIN(u16BoxW, u16Height / 3);
        handle->isp_wdr1_cfg.reg_wdr_boxh = u16Limit;

        handle->isp_wdr1_cfg.reg_wdr_box_ynum_m1 = (u16Height + (handle->isp_wdr1_cfg.reg_wdr_boxh >> 1)) / handle->isp_wdr1_cfg.reg_wdr_boxh - 1;
    } else {
        u16temp = (u16Width << 4) / u16Height;
        if (u16temp < 10)
            u8Mode = 0;
        else if (u16temp < 13)
            u8Mode = 1;
        else
            u8Mode = 2;

        handle->isp_wdr1_cfg.reg_wdr_box_ynum_m1 = u8BoxNumSet[u8Mode][u16BoxNum][0] - 1;
        u16BoxW = ((u16Height - 1 + u8BoxNumSet[u8Mode][u16BoxNum][0]) / u8BoxNumSet[u8Mode][u16BoxNum][0]) & 0xFFF;

        u16Limit = u16Height >> 5;
        if (u16BoxW >= u16Limit)
            u16Limit = MIN(u16BoxW, u16Height / 3);
        handle->isp_wdr1_cfg.reg_wdr_boxh = u16Limit;

        u16Limit = u16Width >> 5;
        if (u16BoxW >= u16Limit)
            u16Limit = MIN(u16BoxW, u16Width / 3);
        handle->isp_wdr1_cfg.reg_wdr_boxw = u16Limit;

        handle->isp_wdr1_cfg.reg_wdr_box_xnum_m1 = (u16Width + (handle->isp_wdr1_cfg.reg_wdr_boxw >> 1)) / handle->isp_wdr1_cfg.reg_wdr_boxw - 1;
    }

    handle->isp_wdr1_cfg.reg_wdr_reci_mw = 0x10000 / handle->isp_wdr1_cfg.reg_wdr_boxw;
    handle->isp_wdr1_cfg.reg_wdr_reci_mh = 0x10000 / handle->isp_wdr1_cfg.reg_wdr_boxh;

    handle->isp_wdr0_cfg.reg_wdr_winw = handle->isp_wdr1_cfg.reg_wdr_boxw / u8BoxToWinRatio;
    handle->isp_wdr0_cfg.reg_wdr_winh = handle->isp_wdr1_cfg.reg_wdr_boxh / u8BoxToWinRatio;
    handle->isp_wdr0_cfg.reg_wdr_reci_ww = 0x3FFF / handle->isp_wdr0_cfg.reg_wdr_winw;
    handle->isp_wdr0_cfg.reg_wdr_reci_wh = 0x3FFF / handle->isp_wdr0_cfg.reg_wdr_winh;

    *pu8BoxNumW = handle->isp_wdr1_cfg.reg_wdr_box_xnum_m1 + 1;
    *pu8BoxNumH = handle->isp_wdr1_cfg.reg_wdr_box_ynum_m1 + 1;
}

void IspRegSetWDRLOC_ef_efr(iq_handle_t *handle)
{
    MS_U32 TotalGain = handle->IqInput->nTotalGain;
    MS_U32 Shutter = handle->IqInput->nShutter;
    MS_U32 PreTotalGain = handle->PreTotalGain;
    MS_U32 PreShutter = handle->PreShutter;
    MS_U32 tmp, sft;
    MS_U64 nRemainder = 0;

    if ((handle->frameCnt == 0) || (handle->iq_sub.IQ_WDRLOC.data[1] == 0) || ((TotalGain == PreTotalGain) && (Shutter == PreShutter)) ||
        ((handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx1[0] >= 0) && (handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE))) {
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_ef_ratio = 1024;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_ef_base = 0;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_efr_ratio = 1024;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_efr_base = 0;
    } else {
        handle->IspRegShd->ShdPerFrame.isp_3dnr0_cfg.reg_bn_log_out_5 = 9;

        tmp = CamOsMathDivU64(((MS_U64)PreTotalGain * PreShutter) << 10, MAX((MS_U64)TotalGain * Shutter, 1), &nRemainder);
        if (tmp >= 0x4000)
            sft = 3;
        else if (tmp >= 0x2000)
            sft = 2;
        else if (tmp >= 0x1000)
            sft = 1;
        else
            sft = 0;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_ef_ratio = MIN(tmp >> sft, 0xFFF);
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_ef_base = sft;

        tmp = CamOsMathDivU64(((MS_U64)TotalGain * Shutter) << 10, MAX((MS_U64)PreTotalGain * PreShutter, 1), &nRemainder);
        if (tmp >= 0x4000)
            sft = 3;
        else if (tmp >= 0x2000)
            sft = 2;
        else if (tmp >= 0x1000)
            sft = 1;
        else
            sft = 0;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_efr_ratio = MIN(tmp >> sft, 0xFFF);
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_efr_base = sft;
    }

    handle->PreTotalGain = TotalGain;
    handle->PreShutter = Shutter;
}

int IspRegSetSpikeNR(iq_handle_t *handle, IQ_SpikeNR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_SpikeNR_START + 1;
    int cnt = DBG_IQ_SpikeNR_END - DBG_IQ_SpikeNR_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_SpikeNR_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_SpikeNR] = 1;

    return 0;
}

int IspRegSetSDC(iq_handle_t *handle, IQ_SDC_CFG *cfg)
{
    return 0;
}

int IspRegSetDM(iq_handle_t *handle, IQ_DM_CFG *cfg)
{
    int i;
    int str = DBG_IQ_DM_START + 1;
    int cnt = DBG_IQ_DM_END - DBG_IQ_DM_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DM_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_DM] = 1;

    return 0;
}

int IspRegSetCCM(iq_handle_t *handle, IQ_CCM_CFG *cfg)
{
    int i;
    int str = DBG_IQ_CCM_START + 1;
    int cnt = DBG_IQ_CCM_END - DBG_IQ_CCM_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_CCM_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_CCM] = 1;

    return 0;
}

int IspRegSetHSV(iq_handle_t *handle, IQ_HSV_CFG *cfg)
{
    int i;
    int str = DBG_IQ_HSV_START + 1;
    int cnt = DBG_IQ_HSV_END - DBG_IQ_HSV_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_HSV_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_HSV] = 1;

    return 0;
}

int IspRegSetR2Y(iq_handle_t *handle, IQ_R2Y_CFG *cfg)
{
    int i;
    int str = DBG_IQ_R2Y_START + 1;
    int cnt = DBG_IQ_R2Y_END - DBG_IQ_R2Y_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_R2Y_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_R2Y] = 1;

    return 0;
}

int IspRegSetNLM(iq_handle_t *handle, IQ_NLM_CFG *cfg)
{
    return 0;
}

int IspRegSetXNR(iq_handle_t *handle, IQ_XNR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_XNR_START + 1;
    int cnt = DBG_IQ_XNR_END - DBG_IQ_XNR_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_XNR_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_XNR] = 1;

    return 0;
}

int IspRegSetYEE(iq_handle_t *handle, IQ_YEE_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YEE_START + 1;
    int cnt = DBG_IQ_YEE_END - DBG_IQ_YEE_START - 1;
    MS_U8 flt_choose;
    ifado_reg_isp_ee *isp_ee_cfg;

    if (handle->iq_sub.IQ_YEE.data[397] > 1) {
        handle->iq_sub.IQ_YEE.data[4] = MIN(handle->iq_sub.IQ_YEE.data[397] - 1, 3);
        for (i = 0; i < 7; i++)
            handle->iq_sub.IQ_YEE.data[400 + i] = 128;
        for (i = 0; i < 24; i++)
            handle->iq_sub.IQ_YEE.data[413 + i] = 64;
        handle->iq_sub.IQ_YEE.data[397] = 1;
    }

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YEE_offset[i], str + i);

    if (handle->YEE_Copied == 0) {
        CamOsMemcpy(&handle->YEE_FLT[0], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_H_VH_CEN].offset, 2 * sizeof(MS_U32));
        CamOsMemcpy(&handle->YEE_FLT[2], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_H_VH].offset, 11 * sizeof(MS_U32));
        CamOsMemcpy(&handle->YEE_FLT[13], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_H_EI].offset, 6 * sizeof(MS_U32));
        handle->YEE_FLT[19] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_vh_sft;
        handle->YEE_FLT[20] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_vh_gain;
        handle->YEE_FLT[21] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_nz_sft;
        handle->YEE_FLT[22] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_nz_gain;
        handle->YEE_FLT[23] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_ei_sft;
        handle->YEE_FLT[24] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_ei_gain;
        handle->YEE_FLT[25] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_all_sft;
        handle->YEE_FLT[26] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_all_gain;

        CamOsMemcpy(&handle->YEE_FLT[27], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_M_VH_CEN].offset, 2 * sizeof(MS_U32));
        CamOsMemcpy(&handle->YEE_FLT[29], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_M_VH].offset, 11 * sizeof(MS_U32));
        CamOsMemcpy(&handle->YEE_FLT[40], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_M_EI].offset, 6 * sizeof(MS_U32));
        handle->YEE_FLT[46] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_vh_sft;
        handle->YEE_FLT[47] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_vh_gain;
        handle->YEE_FLT[48] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_nz_sft;
        handle->YEE_FLT[49] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_nz_gain;
        handle->YEE_FLT[50] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_ei_sft;
        handle->YEE_FLT[51] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_ei_gain;
        handle->YEE_FLT[52] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_all_sft;
        handle->YEE_FLT[53] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_all_gain;

        CamOsMemcpy(&handle->YEE_FLT[54], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_ML_VH_CEN].offset, 2 * sizeof(MS_U32));
        CamOsMemcpy(&handle->YEE_FLT[56], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_ML_VH].offset, 8 * sizeof(MS_U32));
        CamOsMemcpy(&handle->YEE_FLT[64], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_ML_ALL].offset, 3 * sizeof(MS_U32));
        CamOsMemcpy(&handle->YEE_FLT[67], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_ML_EI].offset, 6 * sizeof(MS_U32));
        handle->YEE_FLT[73] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_vh_sft;
        handle->YEE_FLT[74] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_vh_gain;
        handle->YEE_FLT[75] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_nz_sft;
        handle->YEE_FLT[76] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_nz_gain;
        handle->YEE_FLT[77] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_ei_sft;
        handle->YEE_FLT[78] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_ei_gain;
        handle->YEE_FLT[79] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_all_sft;
        handle->YEE_FLT[80] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_all_gain;

        handle->YEE_Copied = 1;
    }

    flt_choose = 0;
    if ((handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE) && (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[4] >= 0) &&
        (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[4] < 3))
        flt_choose = handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[4];
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_H_VH_CEN].offset, &handle->YEE_FLT[flt_choose * 27 + 0], 2 * sizeof(MS_U32));
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_H_VH].offset, &handle->YEE_FLT[flt_choose * 27 + 2], 11 * sizeof(MS_U32));
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_H_EI].offset, &handle->YEE_FLT[flt_choose * 27 + 13], 6 * sizeof(MS_U32));
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_vh_sft = handle->YEE_FLT[flt_choose * 27 + 19];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_vh_gain = handle->YEE_FLT[flt_choose * 27 + 20];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_nz_sft = handle->YEE_FLT[flt_choose * 27 + 21];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_nz_gain = handle->YEE_FLT[flt_choose * 27 + 22];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_ei_sft = handle->YEE_FLT[flt_choose * 27 + 23];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_ei_gain = handle->YEE_FLT[flt_choose * 27 + 24];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_all_sft = handle->YEE_FLT[flt_choose * 27 + 25];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_all_gain = handle->YEE_FLT[flt_choose * 27 + 26];

    flt_choose = 1;
    if ((handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE) && (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[5] >= 0) &&
        (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[5] < 3))
        flt_choose = handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[5];
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_M_VH_CEN].offset, &handle->YEE_FLT[flt_choose * 27 + 0], 2 * sizeof(MS_U32));
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_M_VH].offset, &handle->YEE_FLT[flt_choose * 27 + 2], 11 * sizeof(MS_U32));
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_M_EI].offset, &handle->YEE_FLT[flt_choose * 27 + 13], 6 * sizeof(MS_U32));
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_vh_sft = handle->YEE_FLT[flt_choose * 27 + 19];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_vh_gain = handle->YEE_FLT[flt_choose * 27 + 20];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_nz_sft = handle->YEE_FLT[flt_choose * 27 + 21];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_nz_gain = handle->YEE_FLT[flt_choose * 27 + 22];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_ei_sft = handle->YEE_FLT[flt_choose * 27 + 23];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_ei_gain = handle->YEE_FLT[flt_choose * 27 + 24];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_all_sft = handle->YEE_FLT[flt_choose * 27 + 25];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_all_gain = handle->YEE_FLT[flt_choose * 27 + 26];

    flt_choose = 2;
    if ((handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE) && (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[6] >= 0) &&
        (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[6] < 3))
        flt_choose = handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[6];
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_ML_VH_CEN].offset, &handle->YEE_FLT[flt_choose * 27 + 0], 2 * sizeof(MS_U32));
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_ML_VH].offset, &handle->YEE_FLT[flt_choose * 27 + 2], 8 * sizeof(MS_U32));
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_ML_ALL].offset, &handle->YEE_FLT[flt_choose * 27 + 10], 3 * sizeof(MS_U32));
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_ML_EI].offset, &handle->YEE_FLT[flt_choose * 27 + 13], 6 * sizeof(MS_U32));
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_vh_sft = handle->YEE_FLT[flt_choose * 27 + 19];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_vh_gain = handle->YEE_FLT[flt_choose * 27 + 20];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_nz_sft = handle->YEE_FLT[flt_choose * 27 + 21];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_nz_gain = handle->YEE_FLT[flt_choose * 27 + 22];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_ei_sft = handle->YEE_FLT[flt_choose * 27 + 23];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_ei_gain = handle->YEE_FLT[flt_choose * 27 + 24];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_all_sft = handle->YEE_FLT[flt_choose * 27 + 25];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_all_gain = handle->YEE_FLT[flt_choose * 27 + 26];

    handle->IspRegShd->dirty[SHAD_YEE] = 1;

    isp_ee_cfg = &handle->IspRegShd->Shd.isp_ee_cfg;
    isp_ee_cfg->reg_ee_sat_slope = 4096 / MAX(isp_ee_cfg->reg_ee_sat_th2 - isp_ee_cfg->reg_ee_sat_th1, 1);

    return 0;
}

int IspRegSetYEE1(iq_handle_t *handle, IQ_YEE1_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YEE1_START + 1;
    int cnt = DBG_IQ_YEE1_END - DBG_IQ_YEE1_START - 1;
    ifado_reg_isp_ee *isp_ee_cfg;

    if (handle->iq_sub.IQ_YEE1.data[275] > 1) {
        handle->iq_sub.IQ_YEE1.data[4] = MIN(handle->iq_sub.IQ_YEE1.data[275] - 1, 2);
        for (i = 0; i < 7; i++)
            handle->iq_sub.IQ_YEE1.data[277 + i] = 128;
        for (i = 0; i < 24; i++)
            handle->iq_sub.IQ_YEE1.data[290 + i] = 64;
        handle->iq_sub.IQ_YEE1.data[275] = 1;
    }

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YEE1_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_YEE1] = 1;

    isp_ee_cfg = &handle->IspRegShd->Shd.isp_ee_cfg;
    isp_ee_cfg->reg_ee1_sat_slope = 4096 / MAX(isp_ee_cfg->reg_ee1_sat_th2 - isp_ee_cfg->reg_ee1_sat_th1, 1);

    return 0;
}

int IspRegSetSIIR(iq_handle_t *handle, IQ_SIIR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_SIIR_START + 1;
    int cnt = DBG_IQ_SIIR_END - DBG_IQ_SIIR_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_SIIR_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_SIIR] = 1;

    return 0;
}

int IspRegSetACLUT(iq_handle_t *handle, IQ_ACLUT_CFG *cfg)
{
    return 0;
}

int IspRegSetGNR(iq_handle_t *handle, IQ_GNR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_GNR_START + 1;
    int cnt = DBG_IQ_GNR_END - DBG_IQ_GNR_START - 1;
    int cenX, cenY, DistSft;
    ifado_reg_isp_mlnr0 *isp_mlnr0_cfg;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_GNR_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_GNR] = 1;

    cenX = handle->IqInput->nCropSizeW >> 1;
    cenY = handle->IqInput->nCropSizeH >> 1;
    isp_mlnr0_cfg = &handle->IspRegShd->ShdPerFrame.isp_mlnr0_cfg;
    DistSft = Ceil_Log2(cenX * cenX + cenY * cenY);

    isp_mlnr0_cfg->reg_mlnr_cen_x = cenX;
    isp_mlnr0_cfg->reg_mlnr_cen_y = cenY;
    isp_mlnr0_cfg->reg_mlnr_dist_sft = DistSft - 10;
    isp_mlnr0_cfg->reg_mlnr_str_by_sat_slope = 4096 / MAX(isp_mlnr0_cfg->reg_mlnr_str_by_sat_th2 - isp_mlnr0_cfg->reg_mlnr_str_by_sat_th1, 1);

    return 0;
}

int IspRegSetWDRGBL(iq_handle_t *handle, IQ_WDRGBL_CFG *cfg)
{
    return 0;
}

int IspRegSetLCE(iq_handle_t *handle, IQ_LCE_CFG *cfg)
{
    return 0;
}

int IspRegSetDLC(iq_handle_t *handle, IQ_DLC_CFG *cfg)
{
    return 0;
}

int IspRegSetUVC(iq_handle_t *handle, IQ_UVC_CFG *cfg)
{
    return 0;
}

int IspRegSetIXC(iq_handle_t *handle, IQ_IXC_CFG *cfg)
{
    return 0;
}

int IspRegSetFCC(iq_handle_t *handle, IQ_FCC_CFG *cfg)
{
    return 0;
}

int IspRegSetACK(iq_handle_t *handle, IQ_ACK_CFG *cfg)
{
    return 0;
}

int IspRegSetADJUV(iq_handle_t *handle, IQ_ADJUV_CFG *cfg)
{
    int i;
    int str = DBG_IQ_ADJUV_START + 1;
    int cnt = DBG_IQ_ADJUV_END - DBG_IQ_ADJUV_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_ADJUV_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_ADJUV] = 1;

    return 0;
}

int IspRegSetMXNR(iq_handle_t *handle, IQ_MXNR_CFG *cfg)
{
    return 0;
}

int IspRegSetYCUVM10(iq_handle_t *handle, IQ_YCUVM10_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YCUVM10_START + 1;
    int cnt = DBG_IQ_YCUVM10_END - DBG_IQ_YCUVM10_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YCUVM10_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_YCUVM10] = 1;

    return 0;
}

int IspRegSetROI(iq_handle_t *handle)
{
    return 0;
}

int IspRegSetCOLORTRANS(iq_handle_t *handle, IQ_COLORTRANS_CFG *cfg)
{
    int i;
    int str = DBG_IQ_COLORTRANS_START + 1;
    int cnt = DBG_IQ_COLORTRANS_END - DBG_IQ_COLORTRANS_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_COLORTRANS_offset[i], str + i);

    handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_YCUVM10);
    handle->IspRegShd->dirty[SHAD_COLORTRANS] = 1;

    return 0;
}

int IspMLoadSetFPN_DF(iq_handle_t *handle)
{
    return 0;
}

inline int IspMLoadSetFPN(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetFPN_P1(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetGAMA_16to16_ISP(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetGAMA_C2C_P1_ISP(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetALSC_H(iq_handle_t *handle)
{
    int i;

    for (i = 0; i < 129; i++) {
        handle->MloadShd->Shd.i6dc_alsc_h[i * 2 + 0] = u4DefaultH[i] & 0xFFFF;
        handle->MloadShd->Shd.i6dc_alsc_h[i * 2 + 1] = u4DefaultH[i] >> 16;
    }

    handle->MloadShd->dirty[E_SHAD_MLOAD_ALSC_H] = 1;

    return 0;
}

int IspMLoadSetALSC_V(iq_handle_t *handle)
{
    int i;

    for (i = 0; i < 129; i++) {
        handle->MloadShd->Shd.i6dc_alsc_v[i * 2 + 0] = u4DefaultV[i] & 0xFFFF;
        handle->MloadShd->Shd.i6dc_alsc_v[i * 2 + 1] = u4DefaultV[i] >> 16;
    }

    handle->MloadShd->dirty[E_SHAD_MLOAD_ALSC_V] = 1;

    return 0;
}

int IspMLoadSetALSC(iq_handle_t *handle)
{
    int i;

    for (i = 0; i < handle->uALSCTblW * handle->uALSCTblH; i++) {
        handle->MloadShd->Shd.i6dc_alsc_p0[i * 4 + 0] = ((MS_U16 *)&handle->iq_sub.IQ_ALSC.data[68])[i];
        handle->MloadShd->Shd.i6dc_alsc_p0[i * 4 + 1] = ((MS_U16 *)&handle->iq_sub.IQ_ALSC.data[986])[i];
        handle->MloadShd->Shd.i6dc_alsc_p0[i * 4 + 2] = ((MS_U16 *)&handle->iq_sub.IQ_ALSC.data[1904])[i];
        handle->MloadShd->Shd.i6dc_alsc_p0[i * 4 + 3] = 0;
    }

    handle->MloadShd->dirty[E_SHAD_MLOAD_ALSC_P0] = 1;

    return 0;
}

int IspRegSetALSC(iq_handle_t *handle, IQ_ALSC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_ALSC_START + 1;
    int cnt = DBG_IQ_ALSC_END - DBG_IQ_ALSC_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_ALSC_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_ALSC] = 1;

    if ((cfg->data[0] == 1) && (handle->orit_cur != IQ_ORIT_M0F0R0))
        IspRegSetALSC_MirrorFlip(handle, handle->orit_cur);
    if (cfg->data[0] == 1) {
        IspMLoadSetALSC_H(handle);
        IspMLoadSetALSC_V(handle);
        IspMLoadSetALSC(handle);
    }

    {
        ifado_reg_isp_alsc *isp_alsc_cfg = &handle->IspRegShd->Shd.isp_alsc_cfg;
        MS_U16 i_del_x_lut = iq_ALSC_offset[DBG_IQ_ALSC_DEL_X_LUT - DBG_IQ_ALSC_START - 1];
        MS_U16 i_del_y_lut = iq_ALSC_offset[DBG_IQ_ALSC_DEL_Y_LUT - DBG_IQ_ALSC_START - 1];
        int scale_tbl_w = 0;
        int scale_tbl_h = 0;

        if ((handle->orit_cur == IQ_ORIT_M0F0R1) || (handle->orit_cur == IQ_ORIT_M1F0R1) || (handle->orit_cur == IQ_ORIT_M0F1R1) || (handle->orit_cur == IQ_ORIT_M1F1R1)) {
            isp_alsc_cfg->reg_alsc_portrait_en = 1;
            isp_alsc_cfg->reg_alsc_gtbl_width_m1 = handle->uALSCTblH - 1;
            isp_alsc_cfg->reg_alsc_gtbl_height_m1 = handle->uALSCTblW - 1;
            isp_alsc_cfg->reg_alsc_gtbl_pitch = handle->uALSCTblH;
            WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[i_del_x_lut], DBG_IQ_ALSC_DEL_Y_LUT);
            WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[i_del_y_lut], DBG_IQ_ALSC_DEL_X_LUT);
            for (i = 0; i < isp_alsc_cfg->reg_alsc_gtbl_width_m1; i++)
                scale_tbl_w += cfg->data[i_del_y_lut + i] * 16;
            for (i = 0; i < isp_alsc_cfg->reg_alsc_gtbl_height_m1; i++)
                scale_tbl_h += cfg->data[i_del_x_lut + i] * 16;
        } else {
            isp_alsc_cfg->reg_alsc_portrait_en = 0;
            isp_alsc_cfg->reg_alsc_gtbl_width_m1 = handle->uALSCTblW - 1;
            isp_alsc_cfg->reg_alsc_gtbl_height_m1 = handle->uALSCTblH - 1;
            isp_alsc_cfg->reg_alsc_gtbl_pitch = handle->uALSCTblW;
            for (i = 0; i < isp_alsc_cfg->reg_alsc_gtbl_width_m1; i++)
                scale_tbl_w += cfg->data[i_del_x_lut + i] * 16;
            for (i = 0; i < isp_alsc_cfg->reg_alsc_gtbl_height_m1; i++)
                scale_tbl_h += cfg->data[i_del_y_lut + i] * 16;
        }

        isp_alsc_cfg->reg_asymlsc_scale_x = (scale_tbl_w << 10) / handle->IqInput->nCropSizeW;
        isp_alsc_cfg->reg_asymlsc_scale_y = (scale_tbl_h << 10) / handle->IqInput->nCropSizeH;
    }

    return 0;
}

int IspMLoadSetALSC_P1(iq_handle_t *handle)
{
    return 0;
}

static __always_inline MS_U64 MLoadPack4(const MS_U8 *src, int num)
{
    MS_U64 val = 0;
    int i;

    for (i = 0; i < num; i++)
        val |= (MS_U64)(src[i] & 0xF) << (i * 4);

    return val;
}

static __always_inline MS_U64 MLoadPack12(const MS_U8 *src, int num)
{
    MS_U64 val = 0;
    int i;

    for (i = 0; i < num; i++)
        val |= (MS_U64)(((const MS_U16 *)src)[i] & 0xFFF) << (i * 12);

    return val;
}

static void MLoadWdrCurve(MS_U16 *dst, MS_U16 first, const MS_U8 *src, int num4, int num12)
{
    MS_U64 val;
    int i;

    dst[0] = (first & 0xFFF) + (src[0] << 12);
    val = MLoadPack4(src + 1, MIN(num4, 8));
    CamOsMemcpy(&dst[1], &val, 3 * sizeof(MS_U16));
    val = (num4 > 8) ? MLoadPack4(src + 9, num4 - 8) : 0;
    val |= MLoadPack12(src + 1 + num4, 2) << 24;
    CamOsMemcpy(&dst[4], &val, 4 * sizeof(MS_U16));

    src += 1 + num4 + 2 * sizeof(MS_U16);
    for (i = 0; i < num12; i += 4) {
        val = MLoadPack12(src + i * sizeof(MS_U16), MIN(num12 - i, 4));
        CamOsMemcpy(&dst[8 + i], &val, 4 * sizeof(MS_U16));
    }
}

int IspMLoadSetWDRLOC(iq_handle_t *handle)
{
    MS_U8 *data = handle->iq_sub.IQ_WDRLOC.data;
    DrvMloadShd_t *shd = handle->MloadShd;
    MS_U64 val;
    int i, j;

    MLoadWdrCurve(&shd->Shd.i6dc_wdr_tbl0[0], *(MS_U16 *)&data[392], &data[394], 11, 24);
    MLoadWdrCurve(&shd->Shd.i6dc_wdr_tbl0[40], *(MS_U16 *)&data[458], &data[460], 11, 24);
    MLoadWdrCurve(&shd->Shd.i6dc_wdr_tbl0[80], *(MS_U16 *)&data[524], &data[526], 11, 24);
    MLoadWdrCurve(&shd->Shd.i6dc_wdr_tbl0[120], *(MS_U16 *)&data[211], &data[213], 14, 14);
    MLoadWdrCurve(&shd->Shd.i6dc_wdr_tbl0[160], *(MS_U16 *)&data[91], &data[93], 6, 6);

    for (i = 0, j = 0; i < 9; i++) {
        if ((i + 1) % 4 == 0) {
            shd->Shd.i6dc_wdr_tbl1[i] = 0;
        } else {
            shd->Shd.i6dc_wdr_tbl1[i] = MLoadPack4(&data[116 + j * 4], 4);
            j++;
        }
    }
    shd->Shd.i6dc_wdr_tbl1[9] = MLoadPack4(&data[144], 3);
    shd->Shd.i6dc_wdr_tbl1[10] = *(MS_U16 *)&data[147] << 4;
    for (i = 0; i < 28; i += 4) {
        val = MLoadPack12(&data[149 + i * 2], 4);
        CamOsMemcpy(&shd->Shd.i6dc_wdr_tbl1[12 + i], &val, 4 * sizeof(MS_U16));
    }
    val = MLoadPack12(&data[205], 3);
    CamOsMemcpy(&shd->Shd.i6dc_wdr_tbl1[40], &val, 4 * sizeof(MS_U16));

    for (i = 0, j = 0; i < 44; i++)
        shd->Shd.i6dc_wdr_tbl2[i] = ((i + 1) % 4 == 0) ? 0 : ((MS_U16 *)&data[260])[j++];
    for (i = 0, j = 0; i < 44; i++)
        shd->Shd.i6dc_wdr_tbl2[44 + i] = ((i + 1) % 4 == 0) ? 0 : ((MS_U16 *)&data[326])[j++];

    handle->MloadShd->dirty[E_SHAD_MLOAD_WDR_LOC] = 1;
    handle->MloadShd->dirty[E_SHAD_MLOAD_WDR_TBL0] = 1;
    handle->MloadShd->dirty[E_SHAD_MLOAD_WDR_TBL1] = 1;
    handle->MloadShd->dirty[E_SHAD_MLOAD_WDR_TBL2] = 1;

    return 0;
}

int IspRegSetWDRLOC(iq_handle_t *handle, IQ_WDRLOC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_WDRLOC_START + 1;
    int cnt = DBG_IQ_WDRLOC_END - DBG_IQ_WDRLOC_START - 1;
    MS_U32 ImgWidth, ImgHeight;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_WDRLOC_offset[i], str + i);

    IspRegSetWDRLOC_ef_efr(handle);

    if (cfg->data[1] == 1) {
        IspMLoadSetWDRLOC(handle);
        handle->IspRegShd->ShdPerFrame.isp_wdr1_cfg.reg_wdr_trunc_en = 1;
        IspRegSetWDRLOC_LocalSizeEX(&handle->IspRegShd->ShdPerFrame, handle->IqInput->nCropSizeW, handle->IqInput->nCropSizeH, cfg->data[3], 3,
                                    &handle->uWDRBg1NumW, &handle->uWDRBg1NumH);
    } else if (cfg->data[0] == 1) {
        ImgWidth = handle->IqInput->nCropSizeW;
        ImgHeight = handle->IqInput->nCropSizeH;
        handle->IspRegShd->ShdPerFrame.isp_wdr1_cfg.reg_wdr_en = 1;
        handle->IspRegShd->ShdPerFrame.isp_wdr1_cfg.reg_22_0e_0 = 0;
        handle->IspRegShd->ShdPerFrame.isp_wdr1_cfg.reg_wdr_strength = 0;
        handle->IspRegShd->ShdPerFrame.isp_wdr1_cfg.reg_22_01_12 = 0;
        handle->IspRegShd->ShdPerFrame.isp_wdr1_cfg.reg_wdr_acdc_en = 0;
        handle->IspRegShd->ShdPerFrame.isp_wdr1_cfg.reg_wdr_blend_gamma = 0;
        handle->IspRegShd->ShdPerFrame.isp_wdr1_cfg.reg_wdr_blend_f = 0;
        IspRegSetWDRLOC_LocalSizeEX(&handle->IspRegShd->ShdPerFrame, ImgWidth, ImgHeight, cfg->data[3], 3, &handle->uWDRBg1NumW, &handle->uWDRBg1NumH);
        IspMLoadSetWDRLOC(handle);
    }

    handle->IspRegShd->dirty[SHAD_WDRLOC] = 1;

    return 0;
}

int IspMLoadSetDEFOG(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetPFC(iq_handle_t *handle)
{
    MS_U8 *data = handle->iq_sub.IQ_PFC.data;
    DrvMloadShd_t *shd = handle->MloadShd;
    int i, j;

    MLoadWdrCurve(&shd->Shd.i6dc_wdr_tbl0[200], *(MS_U16 *)&data[20], &data[22], 12, 26);
    MLoadWdrCurve(&shd->Shd.i6dc_wdr_tbl0[240], data[91], &data[92], 8, 18);

    for (i = 0, j = 0; i < 42; i++)
        shd->Shd.i6dc_wdr_tbl2[88 + i] = ((i + 1) % 4 == 0) ? 0 : data[141 + j++];
    for (i = 0, j = 0; i < 42; i++)
        shd->Shd.i6dc_wdr_tbl2[132 + i] = ((i + 1) % 4 == 0) ? 0 : data[173 + j++];

    handle->MloadShd->dirty[E_SHAD_MLOAD_WDR_TBL0] = 1;
    handle->MloadShd->dirty[E_SHAD_MLOAD_WDR_TBL2] = 1;

    return 0;
}

int IspRegSetPFC(iq_handle_t *handle, IQ_PFC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_PFC_START + 1;
    int cnt = DBG_IQ_PFC_END - DBG_IQ_PFC_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_PFC_offset[i], str + i);

    if (cfg->data[0] == 1)
        IspMLoadSetPFC(handle);
    handle->IspRegShd->dirty[SHAD_PFC] = 1;

    return 0;
}

int IspMLoadSetSDC(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetGAMA_C2A_ISP(iq_handle_t *handle)
{
    int i;

    for (i = 0; i < 256; i++) {
        handle->MloadShd->Shd.i6dc_gm12to10[i * 4 + 0] = ((MS_U16 *)&handle->iq_sub.IQ_GAMA_C2A_ISP.data[1])[i];
        handle->MloadShd->Shd.i6dc_gm12to10[i * 4 + 1] = ((MS_U16 *)&handle->iq_sub.IQ_GAMA_C2A_ISP.data[513])[i];
        handle->MloadShd->Shd.i6dc_gm12to10[i * 4 + 2] = ((MS_U16 *)&handle->iq_sub.IQ_GAMA_C2A_ISP.data[1025])[i];
        handle->MloadShd->Shd.i6dc_gm12to10[i * 4 + 3] = 0;
    }

    handle->MloadShd->dirty[E_SHAD_MLOAD_GM12TO10] = 1;

    return 0;
}

int IspRegSetGAMA_C2A_ISP(iq_handle_t *handle, IQ_GAMA_C2A_ISP_CFG *cfg)
{
    int i;
    int str = DBG_IQ_GAMA_C2A_ISP_START + 1;
    int cnt = DBG_IQ_GAMA_C2A_ISP_END - DBG_IQ_GAMA_C2A_ISP_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_GAMA_C2A_ISP_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_GAMA_C2A_ISP] = 1;
    if (cfg->data[0] == 1)
        IspMLoadSetGAMA_C2A_ISP(handle);

    return 0;
}

int IspMLoadSetROIGAMA(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetYUVGAMA(iq_handle_t *handle)
{
    int i;

    for (i = 0; i < 256; i++) {
        handle->MloadShd->Shd.i6dc_yuv_gm[i * 4 + 2] = ((MS_U16 *)&handle->iq_sub.IQ_YUVGAMA.data[2])[i];
        handle->MloadShd->Shd.i6dc_yuv_gm[i * 4 + 3] = 0;
    }
    for (i = 0; i < 128; i++) {
        handle->MloadShd->Shd.i6dc_yuv_gm[i * 4 + 0] = ((MS_U16 *)&handle->iq_sub.IQ_YUVGAMA.data[514])[i];
        handle->MloadShd->Shd.i6dc_yuv_gm[i * 4 + 1] = ((MS_U16 *)&handle->iq_sub.IQ_YUVGAMA.data[770])[i];
        handle->MloadShd->Shd.i6dc_yuv_gm[i * 4 + 512] = ((MS_U16 *)&handle->iq_sub.IQ_YUVGAMA.data[514])[i];
        handle->MloadShd->Shd.i6dc_yuv_gm[i * 4 + 513] = ((MS_U16 *)&handle->iq_sub.IQ_YUVGAMA.data[770])[i];
    }

    handle->MloadShd->dirty[E_SHAD_MLOAD_YUV_GM] = 1;

    return 0;
}

int IspRegSetYUVGAMA(iq_handle_t *handle, IQ_YUVGAMA_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YUVGAMA_START + 1;
    int cnt = DBG_IQ_YUVGAMA_END - DBG_IQ_YUVGAMA_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YUVGAMA_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_YUVGAMA] = 1;
    if (cfg->data[0] == 1)
        IspMLoadSetYUVGAMA(handle);

    return 0;
}
