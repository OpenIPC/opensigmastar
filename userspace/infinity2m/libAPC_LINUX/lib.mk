# AGC_RATIO and AGC_FIXED_POINT: gain control of the 2019-11-04 version
# AGC_FIRST_BLOCK: gain control below 48 kHz measures the first block of a frame only, as SigmaStar's does
# EQ_FLAT_START: the equalizer without gains of the user (user_mode 0) leaves the sound as it is
# -Bsymbolic-functions: libAED_LINUX exports the same IaaAgc_ names, each library calls its own
# NE10_PLAIN_ORDER: Ne10 adds in the order of its published source, as in SigmaStar's library
I2M_LIBS += libAPC_LINUX
I2M_SRC_libAPC_LINUX := $(wildcard $(CURDIR)/infinity6b0/libAPC_LINUX/*.c $(CURDIR)/infinity6e/libAPC_common/*.c) \
	$(addprefix $(CURDIR)/infinity6c/libaudio_common/,audio_tables.c NE10_fft.c NE10_rfft_float32.neonintrinsic.c) \
	$(CURDIR)/infinity6e/libaudio_common/audio_ic.c
I2M_CFLAGS_libAPC_LINUX := -O3 -DNE10_PLAIN_ORDER -DAGC_FIRST_BLOCK -DEQ_FLAT_START -DAPC_VERSION_DATE=0x1104 -DAGC_RATIO -DAGC_FIXED_POINT \
	-DIC_VERSION=0xf0 -DIC_VERSION_SHOW \
	-I$(CURDIR)/infinity6b0/libAPC_LINUX -I$(CURDIR)/infinity6e/libAPC_common -I$(CURDIR)/infinity6c/libaudio_common
I2M_LDLIBS_libAPC_LINUX := -lm -Wl,-Bsymbolic-functions
