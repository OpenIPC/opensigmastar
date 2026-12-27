#include "mhal_rgn_datatype.h"
#include "cam_os_wrapper.h"
#include "ge_header.h"
#include "atan2_lut.h"
#include "cosine_lut.h"
#include "sine_lut.h"

#define GE_LIB_LUT_NUM 361

#define GE_LIB_MAX(a, b) ((a) > (b) ? (a) : (b))
#define GE_LIB_MIN(a, b) ((a) < (b) ? (a) : (b))
#define GE_LIB_ABS(a)    ((a) < 0 ? -(a) : (a))

typedef struct GE_LIB_Triangle_s
{
    ATAN2_LUT_Handle_t *   ptatan2_handle;
    SINE_LUT_SineHandle_t *ptsineHandle;
    int *                  buffer1;
    int *                  buffer2;
} GE_LIB_Triangle_t;

static const int g_q15TanLut[GE_LIB_LUT_NUM] = {
    0, 93207, 186412, 279614, 372812, 466004, 559189, 652365, 745531, 838686,
    931828, 1024955, 1118067, 1211162, 1304237, 1397293, 1490327, 1583339, 1676326, 1769287,
    1862221, 1955126, 2048002, 2140846, 2233657, 2326434, 2419176, 2511880, 2604546, 2697172,
    2789757, 2882299, 2974798, 3067251, 3159658, 3252016, 3344325, 3436584, 3528790, 3620942,
    3713040, 3805082, 3897066, 3988992, 4080857, 4172661, 4264403, 4356080, 4447692, 4539237,
    4630714, 4722122, 4813460, 4904725, 4995918, 5087036, 5178079, 5269045, 5359933, 5450742,
    5541470, 5632117, 5722681, 5813160, 5903555, 5993862, 6084082, 6174213, 6264255, 6354205,
    6444062, 6533826, 6623496, 6713070, 6802547, 6891926, 6981206, 7070385, 7159464, 7248440,
    7337313, 7426080, 7514743, 7603299, 7691748, 7780087, 7868317, 7956436, 8044444, 8132339,
    8220120, 8307787, 8395338, 8482771, 8570088, 8657287, 8744366, 8831323, 8918161, 9004876,
    9091468, 9177935, 9264279, 9350496, 9436587, 9522550, 9608385, 9694091, 9779668, 9865112,
    9950426, 10035608, 10120656, 10205570, 10290350, 10374994, 10459502, 10543873, 10628106, 10712201,
    10796157, 10879973, 10963649, 11047183, 11130576, 11213825, 11296932, 11379895, 11462714, 11545387,
    11627915, 11710296, 11792531, 11874617, 11956556, 12038346, 12119987, 12201478, 12282818, 12364008,
    12445047, 12525933, 12606667, 12687248, 12767676, 12847949, 12928068, 13008032, 13087842, 13167495,
    13246991, 13326332, 13405516, 13484542, 13563409, 13642119, 13720670, 13799062, 13877294, 13955367,
    14033280, 14111032, 14188623, 14266053, 14343322, 14420429, 14497374, 14574156, 14650776, 14727234,
    14803527, 14879657, 14955624, 15031426, 15107064, 15182538, 15257847, 15332991, 15407970, 15482784,
    15557432, 15631914, 15706232, 15780382, 15854367, 15928184, 16001835, 16075321, 16148638, 16221789,
    16294774, 16367590, 16440241, 16512722, 16585036, 16657184, 16729163, 16800974, 16872618, 16944094,
    17015402, 17086542, 17157514, 17228318, 17298954, 17369422, 17439722, 17509852, 17579816, 17649612,
    17719238, 17788698, 17857988, 17927110, 17996064, 18064850, 18133470, 18201920, 18270202, 18338318,
    18406264, 18474042, 18541654, 18609098, 18676374, 18743482, 18810424, 18877198, 18943806, 19010246,
    19076518, 19142624, 19208564, 19274336, 19339942, 19405384, 19470656, 19535766, 19600708, 19665482,
    19730094, 19794538, 19858818, 19922934, 19986882, 20050668, 20114288, 20177744, 20241036, 20304162,
    20367126, 20429926, 20492562, 20555036, 20617346, 20679492, 20741478, 20803300, 20864960, 20926460,
    20987796, 21048972, 21109984, 21170836, 21231528, 21292060, 21352428, 21412640, 21472690, 21532582,
    21592314, 21651886, 21711302, 21770556, 21829654, 21888592, 21947374, 22006000, 22064464, 22122774,
    22180928, 22238924, 22296766, 22354450, 22411980, 22469356, 22526574, 22583638, 22640550, 22697306,
    22753908, 22810358, 22866654, 22922798, 22978788, 23034626, 23090314, 23145848, 23201234, 23256466,
    23311548, 23366480, 23421262, 23475894, 23530378, 23584712, 23638898, 23692936, 23746824, 23800566,
    23854160, 23907606, 23960908, 24014062, 24067070, 24119932, 24172648, 24225222, 24277648, 24329932,
    24382072, 24434066, 24485920, 24537628, 24589194, 24640620, 24691902, 24743042, 24794042, 24844900,
    24895620, 24946198, 24996636, 25046934, 25097094, 25147116, 25196998, 25246742, 25296350, 25345820,
    25395152, 25444348, 25493408, 25542332, 25591120, 25639772, 25688292, 25736674, 25784924, 25833040,
    25881022, 25928872, 25976590, 26024174, 26071626, 26118946, 26166136, 26213196, 26260122, 26306922,
    26353590,
};

static const int g_q15SinLut[GE_LIB_LUT_NUM] = {
    0, 146408, 292814, 439214, 585606, 731986, 878353, 1024702, 1171033, 1317341,
    1463624, 1609879, 1756103, 1902294, 2048449, 2194565, 2340639, 2486668, 2632650, 2778582,
    2924461, 3070285, 3216050, 3361754, 3507393, 3652966, 3798470, 3943901, 4089257, 4234535,
    4379732, 4524846, 4669874, 4814813, 4959661, 5104414, 5249070, 5393625, 5538079, 5682426,
    5826666, 5970795, 6114810, 6258708, 6402487, 6546145, 6689678, 6833083, 6976359, 7119501,
    7262508, 7405377, 7548105, 7690689, 7833127, 7975415, 8117552, 8259534, 8401359, 8543024,
    8684526, 8825863, 8967032, 9108030, 9248855, 9389504, 9529974, 9670262, 9810366, 9950284,
    10090012, 10229548, 10368890, 10508034, 10646978, 10785719, 10924255, 11062582, 11200700, 11338604,
    11476292, 11613761, 11751010, 11888035, 12024833, 12161403, 12297740, 12433844, 12569711, 12705339,
    12840725, 12975867, 13110761, 13245406, 13379799, 13513936, 13647817, 13781438, 13914796, 14047890,
    14180716, 14313272, 14445555, 14577564, 14709295, 14840746, 14971914, 15102798, 15233393, 15363699,
    15493712, 15623431, 15752852, 15881973, 16010791, 16139305, 16267511, 16395408, 16522993, 16650263,
    16777216, 16903850, 17030161, 17156149, 17281810, 17407142, 17532143, 17656809, 17781140, 17905132,
    18028783, 18152091, 18275053, 18397668, 18519932, 18641844, 18763400, 18884600, 19005440, 19125918,
    19246032, 19365779, 19485158, 19604166, 19722800, 19841059, 19958941, 20076442, 20193561, 20310296,
    20426644, 20542603, 20658171, 20773346, 20888125, 21002507, 21116488, 21230068, 21343243, 21456013,
    21568373, 21680323, 21791860, 21902983, 22013688, 22123974, 22233839, 22343281, 22452297, 22560886,
    22669046, 22776773, 22884068, 22990926, 23097347, 23203328, 23308867, 23413963, 23518612, 23622814,
    23726566, 23829867, 23932714, 24035105, 24137038, 24238512, 24339525, 24440074, 24540158, 24639775,
    24738922, 24837599, 24935803, 25033531, 25130784, 25227558, 25323851, 25419663, 25514990, 25609832,
    25704186, 25798051, 25891425, 25984305, 26076691, 26168581, 26259972, 26350864, 26441253, 26531140,
    26620521, 26709395, 26797761, 26885617, 26972960, 27059791, 27146106, 27231904, 27317184, 27401944,
    27486182, 27569896, 27653086, 27735750, 27817885, 27899491, 27980565, 28061107, 28141115, 28220586,
    28299521, 28377917, 28455772, 28533086, 28609856, 28686082, 28761762, 28836894, 28911477, 28985510,
    29058991, 29131918, 29204291, 29276108, 29347367, 29418068, 29488209, 29557788, 29626805, 29695258,
    29763145, 29830465, 29897218, 29963401, 30029014, 30094055, 30158524, 30222418, 30285737, 30348479,
    30410643, 30472228, 30533234, 30593657, 30653499, 30712757, 30771430, 30829517, 30887018, 30943930,
    31000253, 31055986, 31111128, 31165677, 31219633, 31272995, 31325761, 31377931, 31429503, 31480477,
    31530852, 31580627, 31629800, 31678371, 31726339, 31773703, 31820462, 31866615, 31912161, 31957100,
    32001431, 32045152, 32088263, 32130763, 32172652, 32213928, 32254590, 32294639, 32334073, 32372891,
    32411092, 32448677, 32485644, 32521993, 32557722, 32592831, 32627320, 32661188, 32694434, 32727058,
    32759058, 32790435, 32821187, 32851315, 32880817, 32909693, 32937943, 32965565, 32992560, 33018927,
    33044665, 33069774, 33094253, 33118102, 33141321, 33163909, 33185866, 33207190, 33227883, 33247942,
    33267369, 33286163, 33304322, 33321848, 33338739, 33354996, 33370617, 33385603, 33399954, 33413669,
    33426747, 33439189, 33450995, 33462164, 33472695, 33482589, 33491846, 33500465, 33508447, 33515790,
    33522496, 33528563, 33533992, 33538782, 33542934, 33546447, 33549321, 33551557, 33553154, 33554113,
    33554432,
};

void *GE_LIB_MemMalloc(int bufSz)
{
    return CamOsMemAlloc(bufSz);
}

void GE_LIB_MemFree(void *pBuf)
{
    if (pBuf)
    {
        CamOsMemRelease(pBuf);
    }
}

int GE_LIB_InitTriangleLut(GE_LIB_Triangle_t *pstTriangle)
{
    int i;

    if (!pstTriangle->ptatan2_handle)
    {
        pstTriangle->ptatan2_handle = (ATAN2_LUT_Handle_t *)GE_LIB_MemMalloc(sizeof(ATAN2_LUT_Handle_t));
        if (!pstTriangle->ptatan2_handle)
        {
            return -1;
        }
        CamOsMemset(pstTriangle->ptatan2_handle, 0, sizeof(ATAN2_LUT_Handle_t));
    }
    if (!pstTriangle->buffer1)
    {
        pstTriangle->buffer1 = (int *)GE_LIB_MemMalloc(GE_LIB_LUT_NUM * sizeof(int));
        if (!pstTriangle->buffer1)
        {
            return -1;
        }
        CamOsMemset(pstTriangle->buffer1, 0, GE_LIB_LUT_NUM * sizeof(int));
    }
    for (i = 0; i < GE_LIB_LUT_NUM; i++)
    {
        pstTriangle->buffer1[i] = g_q15TanLut[i];
    }
    ATAN2_LUT_Init(pstTriangle->ptatan2_handle, pstTriangle->buffer1);

    if (!pstTriangle->ptsineHandle)
    {
        pstTriangle->ptsineHandle = (SINE_LUT_SineHandle_t *)GE_LIB_MemMalloc(sizeof(SINE_LUT_SineHandle_t));
        if (!pstTriangle->ptsineHandle)
        {
            return -1;
        }
        CamOsMemset(pstTriangle->ptsineHandle, 0, sizeof(SINE_LUT_SineHandle_t));
    }
    if (!pstTriangle->buffer2)
    {
        pstTriangle->buffer2 = (int *)GE_LIB_MemMalloc(GE_LIB_LUT_NUM * sizeof(int));
        if (!pstTriangle->buffer2)
        {
            return -1;
        }
        CamOsMemset(pstTriangle->buffer2, 0, GE_LIB_LUT_NUM * sizeof(int));
    }
    for (i = 0; i < GE_LIB_LUT_NUM; i++)
    {
        pstTriangle->buffer2[i] = g_q15SinLut[i];
    }
    SINE_LUT_Init(pstTriangle->ptsineHandle, pstTriangle->buffer2);
    return 0;
}

int GE_LIB_DeInitTriangleLut(GE_LIB_Triangle_t *pstTriangle)
{
    if (pstTriangle->ptatan2_handle)
    {
        GE_LIB_MemFree(pstTriangle->ptatan2_handle);
    }
    if (pstTriangle->buffer1)
    {
        GE_LIB_MemFree(pstTriangle->buffer1);
    }
    if (pstTriangle->ptsineHandle)
    {
        GE_LIB_MemFree(pstTriangle->ptsineHandle);
    }
    if (pstTriangle->buffer2)
    {
        GE_LIB_MemFree(pstTriangle->buffer2);
    }
    return 0;
}

#define GE_LIB_ROUND(q)   (((q) + (1 << (25 - frac - 1))) >> (25 - frac))
#define GE_LIB_CLIP(q)    GE_LIB_MAX(GE_LIB_MIN(GE_LIB_ROUND(q), clip), -clip)
#define GE_LIB_COORD(q)   (((q) + (1 << (frac - 1))) >> frac)
#define GE_LIB_CLIP_16(q) (GE_LIB_COORD(q) < -32768 ? -32768 : GE_LIB_COORD(q) > 32767 ? 32767 : GE_LIB_COORD(q))

MS_S32 GE_HEADER_CffConvertCoordAlg(MHAL_RGN_PointS16_t *pstCoord, MHAL_RGN_OutCoordInfo_t *pstOutCoord)
{
    MHAL_RGN_PointS16_t *stCoords = pstCoord;
    GE_LIB_Triangle_t    stTriangle;
    int                  dx11, dy11, dy12;
    int                  dx21, dx22, dy22;
    long long            k1, k2;
    int                  dis1, dis2;
    Q15                  rotAngle;
    Q15                  rotFixH[2][2];
    int                  tmpX1, tmpY1, tmpX2, tmpY2;
    int                  s32ErrorCode = 0;
    int                  frac         = 16;
    int                  clip         = 65535;

    stTriangle.ptatan2_handle = NULL;
    stTriangle.ptsineHandle   = NULL;
    stTriangle.buffer1        = NULL;
    stTriangle.buffer2        = NULL;
    pstOutCoord->bRotate      = 1;

    dx11 = stCoords[1].s16X - stCoords[0].s16X;
    dy11 = stCoords[1].s16Y - stCoords[0].s16Y;
    dy12 = stCoords[2].s16Y - stCoords[3].s16Y;
    dx21 = stCoords[3].s16X - stCoords[0].s16X;
    dx22 = stCoords[2].s16X - stCoords[1].s16X;
    dy22 = stCoords[3].s16Y - stCoords[0].s16Y;
    if (dy11 == 0 && dy12 == 0 && dx22 == 0 && dx21 == 0)
    {
        pstOutCoord->bRotate      = 0;
        pstOutCoord->s32SinVal    = 0;
        pstOutCoord->s32CosVal    = 0;
        pstOutCoord->stStart.s16X = GE_LIB_MIN(stCoords[0].s16X, stCoords[2].s16X);
        pstOutCoord->stStart.s16Y = GE_LIB_MIN(stCoords[0].s16Y, stCoords[2].s16Y);
        pstOutCoord->stEnd.s16X   = GE_LIB_MAX(stCoords[0].s16X, stCoords[2].s16X);
        pstOutCoord->stEnd.s16Y   = GE_LIB_MAX(stCoords[0].s16Y, stCoords[2].s16Y);
        return s32ErrorCode;
    }

    k1           = (dx11 == 0 || dy11 == 0) ? 0 : ((long long)dy11 << 25) / dx11;
    k2           = (dx21 == 0 || dy22 == 0) ? 0 : ((long long)dy22 << 25) / dx21;
    s32ErrorCode = GE_LIB_InitTriangleLut(&stTriangle);
    if (s32ErrorCode != 0)
    {
        goto deinit;
    }

    dis1 = GE_LIB_ABS(dx11) + GE_LIB_ABS(dy11);
    dis2 = GE_LIB_ABS(dx21) + GE_LIB_ABS(dy22);
    if (dis1 >= dis2)
    {
        rotAngle = ATAN2_LUT_Lut(stTriangle.ptatan2_handle, k1, stTriangle.ptatan2_handle->D1_Q15);
    }
    else
    {
        rotAngle = ATAN2_LUT_Lut(stTriangle.ptatan2_handle, k2, stTriangle.ptatan2_handle->D1_Q15);
    }

    rotFixH[0][0] = GE_LIB_CLIP(COSINE_LUT_Lut(stTriangle.ptsineHandle, rotAngle));
    rotFixH[0][1] = GE_LIB_CLIP(SINE_LUT_Lut(stTriangle.ptsineHandle, rotAngle));
    rotFixH[1][0] = -rotFixH[0][1];
    rotFixH[1][1] = rotFixH[0][0];

    pstOutCoord->s32SinVal = rotFixH[0][1];
    pstOutCoord->s32CosVal = rotFixH[0][0];

    tmpX1 = GE_LIB_CLIP_16(rotFixH[0][0] * stCoords[0].s16X + rotFixH[0][1] * stCoords[0].s16Y);
    tmpY1 = GE_LIB_CLIP_16(rotFixH[1][0] * stCoords[0].s16X + rotFixH[1][1] * stCoords[0].s16Y);
    tmpX2 = GE_LIB_CLIP_16(rotFixH[0][0] * stCoords[2].s16X + rotFixH[0][1] * stCoords[2].s16Y);
    tmpY2 = GE_LIB_CLIP_16(rotFixH[1][0] * stCoords[2].s16X + rotFixH[1][1] * stCoords[2].s16Y);

    pstOutCoord->stStart.s16X = GE_LIB_MIN(tmpX1, tmpX2);
    pstOutCoord->stStart.s16Y = GE_LIB_MIN(tmpY1, tmpY2);
    pstOutCoord->stEnd.s16X   = GE_LIB_MAX(tmpX1, tmpX2);
    pstOutCoord->stEnd.s16Y   = GE_LIB_MAX(tmpY1, tmpY2);

deinit:
    GE_LIB_DeInitTriangleLut(&stTriangle);
    return s32ErrorCode;
}

unsigned int GE_LIB_BinarySqrt(unsigned int x)
{
    unsigned long rem  = 0;
    int           root = 0;
    int           i;

    for (i = 0; i < 16; i++)
    {
        root <<= 1;
        rem = (rem << 2) + (x >> 30);
        x <<= 2;
        if (root < rem)
        {
            rem -= root + 1;
            root += 2;
        }
    }
    return root >> 1;
}

void GE_HEADER_GetRectCoords(const MHAL_RGN_WindowLineConfig_t *pstLine, MHAL_RGN_PointS16_t *pastPoint)
{
    int          startX = pstLine->stPointFrom.s16X;
    int          startY = pstLine->stPointFrom.s16Y;
    int          endX   = pstLine->stPointTo.s16X;
    int          endY   = pstLine->stPointTo.s16Y;
    unsigned int width  = pstLine->u32Width;
    int          deltaX, deltaY;
    unsigned int length;
    int          dx, dy;
    int          xflag, yflag;

    if (startY > endY)
    {
        startX = pstLine->stPointTo.s16X;
        startY = pstLine->stPointTo.s16Y;
        endX   = pstLine->stPointFrom.s16X;
        endY   = pstLine->stPointFrom.s16Y;
    }
    if (startX == endX)
    {
        dx                = (width % 2) ? -(width / 2) : 1 - width / 2;
        pastPoint[0].s16X = startX + dx;
        pastPoint[0].s16Y = startY;
        pastPoint[1].s16X = startX + width / 2;
        pastPoint[1].s16Y = startY;
        pastPoint[2].s16X = startX + width / 2;
        pastPoint[2].s16Y = endY;
        pastPoint[3].s16X = startX + dx;
        pastPoint[3].s16Y = endY;
    }
    else if (startY == endY)
    {
        dy                = (width % 2) ? -(width / 2) : 1 - width / 2;
        pastPoint[0].s16X = GE_LIB_MIN(startX, endX);
        pastPoint[0].s16Y = startY + dy;
        pastPoint[1].s16X = GE_LIB_MAX(startX, endX);
        pastPoint[1].s16Y = startY + dy;
        pastPoint[2].s16X = GE_LIB_MAX(startX, endX);
        pastPoint[2].s16Y = startY + width / 2;
        pastPoint[3].s16X = GE_LIB_MIN(startX, endX);
        pastPoint[3].s16Y = startY + width / 2;
    }
    else
    {
        deltaX = endX - startX;
        deltaY = endY - startY;
        length = GE_LIB_BinarySqrt(deltaX * deltaX + deltaY * deltaY);
        dx     = (width / 2) * GE_LIB_ABS(deltaY) / length;
        xflag  = ((width / 2) * GE_LIB_ABS(deltaY) % length) ? 1 : 0;
        dy     = (width / 2) * GE_LIB_ABS(deltaX) / length;
        yflag  = ((width / 2) * GE_LIB_ABS(deltaX) % length) ? 1 : 0;
        if (startX < endX)
        {
            pastPoint[0].s16X = startX + xflag + dx;
            pastPoint[0].s16Y = startY - yflag - dy;
            pastPoint[1].s16X = endX + xflag + dx;
            pastPoint[1].s16Y = endY - yflag - dy;
            pastPoint[2].s16X = endX - dx;
            pastPoint[2].s16Y = endY + dy;
            pastPoint[3].s16X = startX - dx;
            pastPoint[3].s16Y = startY + dy;
        }
        else
        {
            pastPoint[0].s16X = startX - dx;
            pastPoint[0].s16Y = startY - dy;
            pastPoint[1].s16X = startX + xflag + dx;
            pastPoint[1].s16Y = startY + yflag + dy;
            pastPoint[2].s16X = endX + xflag + dx;
            pastPoint[2].s16Y = endY + yflag + dy;
            pastPoint[3].s16X = endX - dx;
            pastPoint[3].s16Y = endY - dy;
        }
    }
}
