#ifndef _MDRV_RQCT_ST_H_
#define _MDRV_RQCT_ST_H_

#define RQCTIF_MAJ 1
#define RQCTIF_MIN 1
#define RQCTIF_EXT 1

#define RQCTIF_VERSION_ID ((RQCTIF_MAJ<<22)|(RQCTIF_MIN<<12)|(RQCTIF_EXT))

#define RQCTIF_GET_VER(v) (((v)>>12))

#define RQCTIF_GET_MJR(v) (((v)>>22)&0x3FF)

#define RQCTIF_GET_MNR(v) (((v)>>12)&0x3FF)

#define RQCTIF_GET_EXT(v) (((v)>> 0)&0xFFF)

enum rqct_method {
	RQCT_METHOD_CQP=0,
	RQCT_METHOD_CBR,
	RQCT_METHOD_VBR,
};

enum rqct_superfrm_mode {
	RQCT_SUPERFRM_NONE=0,
	RQCT_SUPERFRM_DISCARD,
	RQCT_SUPERFRM_REENCODE,
};

typedef union rqct_conf {
	enum rqct_conf_e {
		RQCT_CONF_SEQ=0,
		RQCT_CONF_DQP,
		RQCT_CONF_QPR,
		RQCT_CONF_LOG,
		RQCT_CONF_PEN,
		RQCT_CONF_SPF,
		RQCT_CONF_LTR,
		RQCT_CONF_END,
	} type;

	struct _seq {
		enum rqct_conf_e i_type;
		enum rqct_method i_method;
		int i_period;
		int i_leadqp;
		int i_btrate;
	} seq;

	struct _ltr {
		enum rqct_conf_e i_type;
		int i_period;
	} ltr;

	struct _dqp {
		enum rqct_conf_e i_type;
		int i_dqp;
	} dqp;

	struct _qpr {
		enum rqct_conf_e i_type;
		int i_iupperq;
		int i_ilowerq;
		int i_pupperq;
		int i_plowerq;
	} qpr;

	struct _log {
		enum rqct_conf_e i_type;
		int b_logm;
	} log;

	struct _pen {
		enum rqct_conf_e i_type;
		short b_i16pln;
		short i_peni4x;
		short i_peni16;
		short i_penint;
		short i_penYpl;
		short i_penCpl;
	} pen;

	struct _spf {
		enum rqct_conf_e i_type;
		enum rqct_superfrm_mode i_spfrm;
		int i_IFrmBitsThr;
		int i_PFrmBitsThr;
		int i_BFrmBitsThr;
	} spf;
} rqct_conf;

#endif
