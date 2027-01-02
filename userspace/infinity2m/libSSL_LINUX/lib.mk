# SIGMASTAR_BUGS: IaaSsl_Run reports a missing sound buffer and then works on the old one
# NE10_PLAIN_ORDER: Ne10 adds in the order of its published source, as in SigmaStar's library
I2M_LIBS += libSSL_LINUX
I2M_SRC_libSSL_LINUX := $(wildcard $(CURDIR)/infinity6e/libSSL_LINUX/*.c) \
	$(addprefix $(CURDIR)/infinity6c/libaudio_common/,NE10_fft.c NE10_rfft_float32.neonintrinsic.c) \
	$(addprefix $(CURDIR)/infinity6e/libaudio_common/,audio_fft.c audio_ic.c)
I2M_CFLAGS_libSSL_LINUX := -O3 -DNE10_PLAIN_ORDER -DSIGMASTAR_BUGS -DSSL_VERSION_DATE=0x0723 -DIC_VERSION=0xf0 -DIC_VERSION_SHOW \
	-I$(CURDIR)/infinity6c/libaudio_common
I2M_LDLIBS_libSSL_LINUX := -lm
