#include <stdio.h>
#include <string.h>
#include "pf_draw.h"
#include "bypass.h"
#include "donut.h"
#include "eptz.h"
#include "equirectangular.h"
#include "math-sll.h"
#include "q15.h"
#include "world2cam.h"

void const_set_3DtoSrc(mode_const *aptconst, eptz_data *apteptzData)
{
    int xc = 0;
    int yc = 0;

    memset(aptconst, 0, 144);
    xc = apteptzData->calib_img.ulxc;
    yc = apteptzData->calib_img.ulyc;
    aptconst->src_xc_Q15 = IntoQ15(xc);
    aptconst->src_yc_Q15 = IntoQ15(yc);
    aptconst->rs_ratio_x_Q15 = apteptzData->calib_img.rs_ratio_x_Q15;
    aptconst->rs_ratio_y_Q15 = apteptzData->calib_img.rs_ratio_y_Q15;
    aptconst->calib_type = apteptzData->para.tconfig_para.calib_type;
    aptconst->world2cam_data = &apteptzData->world2cam_data;
}

void const_set_SrctoO(mode_const *aptconst, eptz_data *apteptzData)
{
    int width = 0;
    int height = 0;
    int width2 = 0;
    int height2 = 0;
    unsigned int xc = 0;
    unsigned int yc = 0;
    unsigned int out_rot = 0;
    float out_rot_mul = 0.0f;
    float v40 = 0.0f;

    v40 = 3.1415927f;
    width = apteptzData->src_img.ulwidth;
    height = apteptzData->src_img.ulheight;
    width2 = apteptzData->out_table.ulwidth;
    height2 = apteptzData->out_table.ulheight;
    xc = apteptzData->out_table.ulxc;
    yc = apteptzData->out_table.ulyc;
    out_rot = apteptzData->out_tile.out_rot;
    out_rot_mul = out_rot * v40 / 1.8e2f;
    aptconst->ratio_x_Q15 = FloatoQ15((float)width / (float)width2);
    aptconst->ratio_y_Q15 = FloatoQ15((float)height / (float)height2);
    aptconst->xc_Q15 = IntoQ15(xc);
    aptconst->yc_Q15 = IntoQ15(yc);
    aptconst->cos_rot_Q15 = FloatoQ15(cosine_sll(out_rot_mul));
    aptconst->sin_rot_Q15 = FloatoQ15(sine_sll(out_rot_mul));
}

void coordination_3DtoSrc(Q15 x_Q15, Q15 y_Q15, Q15 z_Q15, pointQ15 *xy_Q15, mode_const *aptconst)
{
    pointQ15 atpxy_Q15;
    pointQ15 m_Q15;

    m_Q15.x = x_Q15;
    m_Q15.y = y_Q15;
    m_Q15.z = z_Q15;
    world2cam_table(aptconst->world2cam_data, aptconst->src_xc_Q15, aptconst->src_yc_Q15, &m_Q15, &atpxy_Q15, aptconst->calib_type);
    xy_Q15->x = Q15_mul(atpxy_Q15.x, aptconst->rs_ratio_x_Q15);
    xy_Q15->y = Q15_mul(atpxy_Q15.y, aptconst->rs_ratio_y_Q15);
}

int pf_draw_process(pf_handle *aptpf)
{
    pf_to3D_func to3D;
    pf_from3D_func from3D;
    int i = 0;
    int j = 0;
    mi_LDC_MODE v32 = LDC_MODE_4R_CM;
    mi_LDC_MODE v36 = LDC_MODE_4R_CM;
    int *edgePointNum = aptpf->edgePointNum;
    int **in_x = aptpf->in_x;
    int **in_y = aptpf->in_y;
    int **out_x = aptpf->out_x;
    int **out_y = aptpf->out_y;
    pointQ15 m_Q15;
    pointQ15 xy_Q15;
    mode_const const2;
    mode_const const3;

    if (!aptpf->ptin)
    {
        puts("pf mode data in can't be none");
        return MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ;
    }
    if (!aptpf->ptout)
    {
        puts("pf mode data out can't be none");
        return MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ;
    }
    v32 = aptpf->ptin->para.tconfig_para.ldc_mode;
    if (v32 == LDC_MODE_1P_CM || v32 == LDC_MODE_1P_DM || v32 == LDC_MODE_2P_CM || v32 == LDC_MODE_2P_DM)
    {
        donut_mode_const_set(&const2, aptpf->ptin);
        to3D = donut_coordination_Pto3D;
    }
    else if (v32 == LDC_MODE_1P_WM)
    {
        erp_mode_const_set(&const2, aptpf->ptin);
        to3D = erp_coordination_Rto3D;
    }
    else if (v32 == LDC_MODE_1R || v32 == LDC_MODE_1R_WM || v32 == LDC_MODE_4R_CM || v32 == LDC_MODE_4R_WM)
    {
        eptz_mode_const_set(&const2, aptpf->ptin);
        to3D = eptz_coordination_Rto3D;
    }
    else
    {
        return MI_EPTZ_ERR_PF_INCONFIG;
    }
    v36 = aptpf->ptout->para.tconfig_para.ldc_mode;
    if (v36 == LDC_MODE_1P_CM || v36 == LDC_MODE_1P_DM || v36 == LDC_MODE_2P_CM || v36 == LDC_MODE_2P_DM)
    {
        donut_mode_const_set(&const3, aptpf->ptout);
        from3D = donut_coordination_3DtoP;
    }
    else if (v36 == LDC_MODE_1P_WM)
    {
        erp_mode_const_set(&const3, aptpf->ptout);
        from3D = erp_coordination_3DtoERP;
    }
    else if (v36 == LDC_MODE_1O)
    {
        const_set_3DtoSrc(&const3, aptpf->ptin);
        from3D = coordination_3DtoSrc;
    }
    else
    {
        return MI_EPTZ_ERR_PF_OUTCONFIG;
    }
    for (i = 0; i <= 3; i++)
    {
        for (j = 0; j < edgePointNum[i]; j++)
        {
            to3D(in_x[i][j], in_y[i][j], &m_Q15, &const2);
            from3D(m_Q15.x, m_Q15.y, m_Q15.z, &xy_Q15, &const3);
            out_x[i][j] = Q15toFloat(xy_Q15.x);
            out_y[i][j] = Q15toFloat(xy_Q15.y);
        }
    }
    if (v36 == LDC_MODE_1O)
    {
        const_set_SrctoO(&const3, aptpf->ptout);
        for (i = 0; i <= 3; i++)
        {
            for (j = 0; j < edgePointNum[i]; j++)
            {
                bypass_coordination_SrctoO(IntoQ15(out_x[i][j]), IntoQ15(out_y[i][j]), 0, &xy_Q15, &const3);
                out_x[i][j] = Q15toFloat(xy_Q15.x);
                out_y[i][j] = Q15toFloat(xy_Q15.y);
            }
        }
    }
    return MI_EPTZ_ERR_NONE;
}
