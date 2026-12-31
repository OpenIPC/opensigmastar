# NE10_PLAIN_ORDER: Ne10 adds in the order of its published source, as in SigmaStar's library
I2M_LIBS += libAEC_LINUX
I2M_SRC_libAEC_LINUX := $(wildcard $(I2M)/libAEC_LINUX/*.c) $(CURDIR)/infinity6c/libAEC_LINUX/aec_tables.c \
	$(addprefix $(CURDIR)/infinity6c/libaudio_common/,audio_math.c audio_noise.c audio_tables.c NE10_fft.c NE10_rfft_float32.neonintrinsic.c) \
	$(addprefix $(CURDIR)/infinity6e/libaudio_common/,audio_fft.c audio_ic.c)
I2M_CFLAGS_libAEC_LINUX := -O3 -DNE10_PLAIN_ORDER -DIC_VERSION=0xf0 -DIC_VERSION_SHOW -I$(CURDIR)/infinity6e/libAEC_LINUX \
	-I$(CURDIR)/infinity6c/libaudio_common
I2M_LDLIBS_libAEC_LINUX := -lm
