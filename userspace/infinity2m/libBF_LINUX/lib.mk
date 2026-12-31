# BF_NO_VAD: the version of 2019-06-10, before it had a voice detector
# NE10_PLAIN_ORDER: Ne10 adds in the order of its published source, as in SigmaStar's library
I2M_LIBS += libBF_LINUX
I2M_SRC_libBF_LINUX := $(addprefix $(CURDIR)/infinity6e/libBF_LINUX/,bf_api.c bf_array.c bf_enhancer.c) \
	$(wildcard $(CURDIR)/infinity6e/libBF_LINUX/*.s $(CURDIR)/infinity6c/libBF_common/NE10_*.neon.s) \
	$(CURDIR)/infinity6c/libANR_LINUX/nr_vector.c \
	$(addprefix $(CURDIR)/infinity6c/libaudio_common/,audio_math.c NE10_fft.c NE10_rfft_float32.neonintrinsic.c) \
	$(CURDIR)/infinity6e/libaudio_common/audio_ic.c
I2M_CFLAGS_libBF_LINUX := -O3 -DNE10_PLAIN_ORDER -DBF_NO_VAD -DBF_VERSION_DATE=0x0610 -DIC_VERSION=0xf0 -DIC_VERSION_SHOW -Wa,--noexecstack \
	-I$(CURDIR)/infinity6c/libaudio_common -I$(CURDIR)/infinity6c/libANR_LINUX -I$(CURDIR)/infinity6c/libBF_common
I2M_LDLIBS_libBF_LINUX := -lm
