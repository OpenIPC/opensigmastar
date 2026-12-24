#ifndef _FBC_DECODE_H_
#define _FBC_DECODE_H_

#define FBC_PIXELS   8
#define FBC_BITS     64
#define FBC_EDGE_MIN 2
#define FBC_EDGE_MAX 7
#define FBC_EDGES    (FBC_EDGE_MAX - FBC_EDGE_MIN + 1)

typedef enum
{
    E_FBC_MODE_HADAMA   = 0,
    E_FBC_MODE_MINMAX   = 2,
    E_FBC_MODE_DPCM     = 3,
    E_FBC_MODE_TRUNCATE = 4,
    E_FBC_MODE_EDGE2    = 5,
    E_FBC_MODE_EDGE3    = 6,
    E_FBC_MODE_EDGE4    = 7,
    E_FBC_MODE_EDGE5    = 8,
    E_FBC_MODE_EDGE6    = 9,
    E_FBC_MODE_EDGE7    = 10,
} FBC_Mode_e;

typedef struct
{
    int compress_enable;
    int compress_edgefisrt_enable;
    int compress_edgefisrt_finalth;
    int compress_edgemin_th;
    int compress_edgemin_ratio;
    int edge_diffmin_th;
    int comp_enc_trun_rnd;
    int comp_de_tr_round_md;
    int comp_de_tr_round_zero;
    int inFrameWidth;
} CompressParam;

typedef struct
{
    CompressParam _reg;
    unsigned char _noExec;
    int           phadama6B[FBC_PIXELS];
    int           LS;
    int           Pmin;
    int           Pmax;
    int           mode;
    int           SAD_hadama_6B;
    int           SAD_truncate_6B;
    int           SAD_dpcm;
    int           SAD_minmax;
    int           SAD_edge[FBC_EDGES];
    int           Diffmin[FBC_PIXELS];
    int           DiffminmaxFlag[FBC_PIXELS];
    int           Diffmax_hadama_6B;
    int           Diffmax_minmax;
    int           Diffmax_truncate_6B;
    int           Diffmax_dpcm;
    int           Diffmax_edge[FBC_EDGES];
    int           StepSize;
    int           StepSize_edge[FBC_EDGES];
    int           edge_pos[FBC_EDGES];
    int           Pminmax_edge_l[FBC_EDGES];
    int           Pminmax_edge_r[FBC_EDGES];
    unsigned char flagEdge[FBC_EDGES];
} Compression1x8;

#define Compression1x8_ctor       _ZN14Compression1x8C1Ev
#define Compression1x8_ctor_base  _ZN14Compression1x8C2Ev
#define Compression1x8_dtor       _ZN14Compression1x8D1Ev
#define Compression1x8_dtor_base  _ZN14Compression1x8D2Ev
#define CalculateHadama           _ZN14Compression1x815CalculateHadamaEPi
#define CalculateMinMaxSAD        _ZN14Compression1x818CalculateMinMaxSADEPi
#define CalculateDPCMSAD          _ZN14Compression1x816CalculateDPCMSADEPi
#define CalculateTruncateSAD      _ZN14Compression1x820CalculateTruncateSADEPi
#define CalculateEdge2SAD         _ZN14Compression1x817CalculateEdge2SADEPi
#define CalculateEdge3SAD         _ZN14Compression1x817CalculateEdge3SADEPi
#define CalculateEdge4SAD         _ZN14Compression1x817CalculateEdge4SADEPi
#define CalculateEdge5SAD         _ZN14Compression1x817CalculateEdge5SADEPi
#define CalculateEdge6SAD         _ZN14Compression1x817CalculateEdge6SADEPi
#define CalculateEdge7SAD         _ZN14Compression1x817CalculateEdge7SADEPi
#define EncodeCalculateSAD        _ZN14Compression1x818EncodeCalculateSADEPi
#define Encode_modeselect         _ZN14Compression1x817Encode_modeselectEv
#define encodeHadama              _ZN14Compression1x812encodeHadamaEPiPb
#define encodeMinMax              _ZN14Compression1x812encodeMinMaxEPiPb
#define encodeDPCM                _ZN14Compression1x810encodeDPCMEPiPb
#define encodeTruncate            _ZN14Compression1x814encodeTruncateEPiPb
#define encodeEdge2               _ZN14Compression1x811encodeEdge2EPiPb
#define encodeEdge3               _ZN14Compression1x811encodeEdge3EPiPb
#define encodeEdge4               _ZN14Compression1x811encodeEdge4EPiPb
#define encodeEdge5               _ZN14Compression1x811encodeEdge5EPiPb
#define encodeEdge6               _ZN14Compression1x811encodeEdge6EPiPb
#define encodeEdge7               _ZN14Compression1x811encodeEdge7EPiPb
#define Encode_bitstream          _ZN14Compression1x816Encode_bitstreamEPiPb
#define EncodePixel8              _ZN14Compression1x812EncodePixel8EPiPb
#define decodeHadama              _ZN14Compression1x812decodeHadamaEPbPi
#define decodeMinMax              _ZN14Compression1x812decodeMinMaxEPbPi
#define decodeDPCM                _ZN14Compression1x810decodeDPCMEPbPi
#define decodeTruncate            _ZN14Compression1x814decodeTruncateEPbPi
#define decodeEdge2               _ZN14Compression1x811decodeEdge2EPbPi
#define decodeEdge3               _ZN14Compression1x811decodeEdge3EPbPi
#define decodeEdge4               _ZN14Compression1x811decodeEdge4EPbPi
#define decodeEdge5               _ZN14Compression1x811decodeEdge5EPbPi
#define decodeEdge6               _ZN14Compression1x811decodeEdge6EPbPi
#define decodeEdge7               _ZN14Compression1x811decodeEdge7EPbPi
#define Decode_bitstream          _ZN14Compression1x816Decode_bitstreamEPbPi
#define DecompressFrame           _ZN14Compression1x815DecompressFrameEPhPtiii

Compression1x8 *Compression1x8_ctor(Compression1x8 *self);
Compression1x8 *Compression1x8_ctor_base(Compression1x8 *self);
Compression1x8 *Compression1x8_dtor(Compression1x8 *self);
Compression1x8 *Compression1x8_dtor_base(Compression1x8 *self);

void CalculateHadama(Compression1x8 *self, int *pixel);
void CalculateMinMaxSAD(Compression1x8 *self, int *pixel);
void CalculateDPCMSAD(Compression1x8 *self, int *pixel);
void CalculateTruncateSAD(Compression1x8 *self, int *pixel);
void CalculateEdge2SAD(Compression1x8 *self, int *pixel);
void CalculateEdge3SAD(Compression1x8 *self, int *pixel);
void CalculateEdge4SAD(Compression1x8 *self, int *pixel);
void CalculateEdge5SAD(Compression1x8 *self, int *pixel);
void CalculateEdge6SAD(Compression1x8 *self, int *pixel);
void CalculateEdge7SAD(Compression1x8 *self, int *pixel);
void EncodeCalculateSAD(Compression1x8 *self, int *pixel);
void Encode_modeselect(Compression1x8 *self);
void encodeHadama(Compression1x8 *self, int *pixel, unsigned char *bits);
void encodeMinMax(Compression1x8 *self, int *pixel, unsigned char *bits);
void encodeDPCM(Compression1x8 *self, int *pixel, unsigned char *bits);
void encodeTruncate(Compression1x8 *self, int *pixel, unsigned char *bits);
void encodeEdge2(Compression1x8 *self, int *pixel, unsigned char *bits);
void encodeEdge3(Compression1x8 *self, int *pixel, unsigned char *bits);
void encodeEdge4(Compression1x8 *self, int *pixel, unsigned char *bits);
void encodeEdge5(Compression1x8 *self, int *pixel, unsigned char *bits);
void encodeEdge6(Compression1x8 *self, int *pixel, unsigned char *bits);
void encodeEdge7(Compression1x8 *self, int *pixel, unsigned char *bits);
void Encode_bitstream(Compression1x8 *self, int *pixel, unsigned char *bits);
void EncodePixel8(Compression1x8 *self, int *pixel, unsigned char *bits);
void decodeHadama(Compression1x8 *self, unsigned char *bits, int *pixel);
void decodeMinMax(Compression1x8 *self, unsigned char *bits, int *pixel);
void decodeDPCM(Compression1x8 *self, unsigned char *bits, int *pixel);
void decodeTruncate(Compression1x8 *self, unsigned char *bits, int *pixel);
void decodeEdge2(Compression1x8 *self, unsigned char *bits, int *pixel);
void decodeEdge3(Compression1x8 *self, unsigned char *bits, int *pixel);
void decodeEdge4(Compression1x8 *self, unsigned char *bits, int *pixel);
void decodeEdge5(Compression1x8 *self, unsigned char *bits, int *pixel);
void decodeEdge6(Compression1x8 *self, unsigned char *bits, int *pixel);
void decodeEdge7(Compression1x8 *self, unsigned char *bits, int *pixel);
void Decode_bitstream(Compression1x8 *self, unsigned char *bits, int *pixel);
void DecompressFrame(Compression1x8 *self, unsigned char *in, unsigned short *out, int width, int height, int reserved);

int FBD_Execute(unsigned char *in, unsigned short *out, int width, int height);

#endif
