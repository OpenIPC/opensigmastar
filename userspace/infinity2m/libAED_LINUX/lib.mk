# AGC_HISTORY: gain control of the 2019-09-25 version
# APC_STALE_TOP_BIN: the FFT of the noise reduction leaves out the bin of half the sample rate
# AED_PLAIN_WARNING: the warning of a loud sound has no prefix
# SIGMASTAR_BUGS: the detector state is shared by all handles and survives MI_AED_Uninit,
# a wrong sample rate ends the program, MI_AED_Uninit keeps the buffer of the rate converter
# NE10_PLAIN_ORDER: Ne10 adds in the order of its published source, as in SigmaStar's library
I2M_LIBS += libAED_LINUX
I2M_SRC_libAED_LINUX := $(I2M)/libAED_LINUX/aed_agc_api.c \
	$(wildcard $(CURDIR)/infinity6e/libAED_LINUX/*.c $(CURDIR)/infinity6e/libSRC_LINUX/*.c) \
	$(addprefix $(CURDIR)/infinity6c/libAED_LINUX/aed_,ann.c detector.c tables.c) \
	$(wildcard $(CURDIR)/infinity6b0/libAPC_LINUX/*.c $(CURDIR)/infinity6e/libAPC_common/*.c) \
	$(addprefix $(CURDIR)/infinity6c/libaudio_common/,audio_tables.c NE10_fft.c NE10_rfft_float32.neonintrinsic.c) \
	$(CURDIR)/infinity6e/libaudio_common/audio_ic.c
I2M_CFLAGS_libAED_LINUX := -O3 -DNE10_PLAIN_ORDER -include $(I2M)/libAED_LINUX/aed_names.h -DSIGMASTAR_BUGS -DAED_API_2019 \
	-DAED_VERSION_YEAR=0x2019 -DAED_VERSION_DATE=0x0925 -DAPC_VERSION_DATE=0x0925 -DSRC_VERSION_DATE=0x0925 -DSRC_POINT_MAX=1032 \
	-DAPC_POINTS=256 -DAGC_RATIO -DAGC_FIXED_POINT -DAGC_HISTORY -DAPC_STALE_TOP_BIN -DAED_PLAIN_WARNING -DIC_VERSION=0xf0 -DIC_VERSION_SHOW \
	-I$(CURDIR)/infinity6c/libAED_LINUX -I$(CURDIR)/infinity6e/libAED_LINUX -I$(CURDIR)/infinity6e/libSRC_LINUX \
	-I$(CURDIR)/infinity6b0/libAPC_LINUX -I$(CURDIR)/infinity6e/libAPC_common -I$(CURDIR)/infinity6c/libaudio_common
I2M_LDLIBS_libAED_LINUX := -lm -Wl,--version-script=$(I2M)/libAED_LINUX/exports.map
